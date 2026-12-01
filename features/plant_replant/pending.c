/* Keep the original location until a replacement plant is confirmed. */
#include "pending.h"
#include <stdbool.h>

enum { ChecksPerStep = 8, GameMinutesBetweenSweeps = 5 };

typedef struct {
    void *world;
    ReplantIntent *entries;
    uint32_t *buckets;
    size_t count;
    size_t capacity;
    size_t mask;
    size_t cursor;
    size_t remaining;
    double next_sweep;
    double last_clock;
    unsigned busy;
} PendingState;

extern PendingState ReplantPending;
extern void *ReplantAllocate(size_t bytes);
extern void ReplantFree(void *allocation);
#ifdef ENABLE_SPRINKLER_SEED
extern void ResetHarvestedPlots(void *world);
extern void RunPostHarvestSprinklers(void *world);
#endif

_Static_assert(sizeof(ReplantIntent) == 32, "persistent replant record layout changed");
_Static_assert(sizeof(PendingState) == 88, "native writable state layout changed");

static int32_t world_dimension(const void *world, size_t offset) {
    return *(const int32_t *)((const unsigned char *)world + offset);
}

size_t replant_pending_limit(const void *world) {
    if (!world) return 0;
    const int32_t width = world_dimension(world, 0x60);
    const int32_t height = world_dimension(world, 0x64);
    if (width <= 0 || height <= 0 || width > INT32_MAX / height) return 0;
    return (size_t)width * height;
}

static int valid_handle(uint64_t handle) {
    return (uint32_t)handle != UINT32_MAX && (handle >> 32) <= INT32_MAX;
}

static int valid_intent(const void *world, const ReplantIntent *intent) {
    const uint32_t species = intent->species;
#ifdef ENABLE_SPRINKLER_SEED
    const bool valid_state = (intent->reserved & REPLANT_SEED_WAIT) || !(intent->reserved & ~REPLANT_CANCELLED);
#else
    const int valid_state = !(intent->reserved & ~REPLANT_CANCELLED);
#endif
    return valid_state &&
           (species - 0x175u <= 3 || species - 0x17au <= 6 || species - 0x19eu <= 4) &&
           valid_handle(intent->room_handle) && valid_handle(intent->old_plant_handle) &&
           intent->x >= 0 && intent->x < world_dimension(world, 0x60) &&
           intent->y >= 0 && intent->y < world_dimension(world, 0x64);
}

void replant_pending_reset(void *world) {
    PendingState *state = &ReplantPending;
    if (state->entries) ReplantFree(state->entries);
    *state = (PendingState){ .world = world };
}

void replant_pending_forget(void *world) {
#ifdef ENABLE_SPRINKLER_SEED
    ResetHarvestedPlots(world);
#endif
    if (world && world == ReplantPending.world) replant_pending_reset(NULL);
}

static size_t hash_tile(int32_t x, int32_t y) {
    uint32_t hash = (uint32_t)x * UINT32_C(0x9e3779b1) ^ (uint32_t)y * UINT32_C(0x85ebca77);
    hash ^= hash >> 16;
    hash *= UINT32_C(0x7feb352d);
    return hash ^ (hash >> 15);
}

static size_t hash_plant(uint64_t handle) {
    handle ^= handle >> 33;
    handle *= UINT64_C(0xff51afd7ed558ccd);
    return (size_t)(handle ^ (handle >> 33));
}

static uint32_t *plant_buckets(const PendingState *state) {
    return state->buckets + state->mask + 1;
}

/* Buckets hold a one-based index into the dense array. An empty bucket is zero. */
static size_t find_tile(const PendingState *state, int32_t x, int32_t y) {
    size_t bucket = hash_tile(x, y) & state->mask;
    while (state->buckets[bucket]) {
        const ReplantIntent *entry = &state->entries[state->buckets[bucket] - 1];
        if (entry->x == x && entry->y == y) break;
        bucket = (bucket + 1) & state->mask;
    }
    return bucket;
}

static size_t find_plant(const PendingState *state, uint64_t handle) {
    const uint32_t *table = plant_buckets(state);
    size_t bucket = hash_plant(handle) & state->mask;
    while (table[bucket] && state->entries[table[bucket] - 1].old_plant_handle != handle) {
        bucket = (bucket + 1) & state->mask;
    }
    return bucket;
}

static int reserve(PendingState *state, size_t needed, size_t limit) {
    if (needed <= state->capacity) return 1;
    size_t capacity = state->capacity ? state->capacity * 2 : 16;
    while (capacity < needed) capacity *= 2;
    if (capacity > limit) capacity = limit;
    size_t buckets = 2;
    while (buckets < capacity * 2) buckets *= 2;
    ReplantIntent *entries = ReplantAllocate(capacity * sizeof(*entries) + 2 * buckets * sizeof(uint32_t));
    if (!entries) return 0;

    uint32_t *table = (uint32_t *)(entries + capacity);
    for (size_t index = 0; index < 2 * buckets; ++index) table[index] = 0;
    ReplantIntent *previous = state->entries;
    state->entries = entries;
    state->buckets = table;
    state->capacity = capacity;
    state->mask = buckets - 1;
    for (size_t index = 0; index < state->count; ++index) {
        const ReplantIntent *entry = &previous[index];
        const size_t bucket = find_tile(state, entry->x, entry->y);
        const size_t plant = find_plant(state, entry->old_plant_handle);
        entries[index] = *entry;
        table[bucket] = (uint32_t)(index + 1);
        table[buckets + plant] = (uint32_t)(index + 1);
    }
    if (previous) ReplantFree(previous);
    return 1;
}

static int same_intent(const ReplantIntent *left, const ReplantIntent *right) {
#ifdef ENABLE_SPRINKLER_SEED
    const bool same_state = ((left->reserved ^ right->reserved) & REPLANT_CANCELLED) == 0;
#else
    const int same_state = left->reserved == right->reserved;
#endif
    return left->room_handle == right->room_handle && left->old_plant_handle == right->old_plant_handle &&
           left->species == right->species && same_state;
}

static void clear_bucket(PendingState *state, uint32_t *table, size_t gap, int by_plant) {
    for (size_t scan = (gap + 1) & state->mask; table[scan]; scan = (scan + 1) & state->mask) {
        const ReplantIntent *entry = &state->entries[table[scan] - 1];
        const size_t hash = by_plant ? hash_plant(entry->old_plant_handle) : hash_tile(entry->x, entry->y);
        const size_t home = hash & state->mask;
        if (((gap - home) & state->mask) < ((scan - home) & state->mask)) {
            table[gap] = table[scan];
            gap = scan;
        }
    }
    table[gap] = 0;
}

int replant_pending_record(void *world, int32_t x, int32_t y, uint64_t room_handle,
                           uint32_t species, uint64_t old_plant_handle) {
    const size_t limit = replant_pending_limit(world);
    const ReplantIntent intent = { room_handle, old_plant_handle, x, y, species, 0 };
    if (!limit || !valid_intent(world, &intent)) return 0;
    PendingState *state = &ReplantPending;
    if (world != state->world) replant_pending_reset(world);
    if (state->count) {
        uint32_t *plants = plant_buckets(state);
        const uint32_t old = plants[find_plant(state, old_plant_handle)];
        if (old) {
            const ReplantIntent *original = &state->entries[old - 1];
            return original->x == x && original->y == y && same_intent(original, &intent);
        }
        const size_t bucket = find_tile(state, x, y);
        const uint32_t entry = state->buckets[bucket];
        if (entry) {
            ReplantIntent *replace = &state->entries[entry - 1];
            clear_bucket(state, plants, find_plant(state, replace->old_plant_handle), 1);
            *replace = intent;
            plants[find_plant(state, old_plant_handle)] = entry;
            return 1;
        }
    }
    if (state->count >= limit || !reserve(state, state->count + 1, limit)) return 0;
    if (!state->count) {
        state->remaining = 0;
        state->cursor = 0;
        state->next_sweep = 0;
    }
    const size_t bucket = find_tile(state, x, y);
    state->entries[state->count] = intent;
    state->buckets[bucket] = (uint32_t)++state->count;
    plant_buckets(state)[find_plant(state, old_plant_handle)] = (uint32_t)state->count;
    return 1;
}

static void erase(PendingState *state, size_t bucket) {
    const size_t index = state->buckets[bucket] - 1;
    uint32_t *plants = plant_buckets(state);
    clear_bucket(state, plants, find_plant(state, state->entries[index].old_plant_handle), 1);
    clear_bucket(state, state->buckets, bucket, 0);
    const size_t last = --state->count;
    if (index != last) {
        const ReplantIntent *moved = &state->entries[last];
        state->buckets[find_tile(state, moved->x, moved->y)] = (uint32_t)(index + 1);
        plants[find_plant(state, moved->old_plant_handle)] = (uint32_t)(index + 1);
        state->entries[index] = *moved;
    }
    if (!state->count) {
        state->remaining = 0;
        state->cursor = 0;
        state->next_sweep = 0;
    }
}

int replant_pending_cancel(void *world, int32_t x, int32_t y) {
    PendingState *state = &ReplantPending;
    if (world != state->world || !state->count) return 0;
    const size_t bucket = find_tile(state, x, y);
    if (!state->buckets[bucket]) return 0;
    erase(state, bucket);
    return 1;
}

void replant_pending_mark_cancelled(void *world, int32_t x, int32_t y, uint64_t old_plant_handle) {
    PendingState *state = &ReplantPending;
    if (world != state->world || !state->count) return;
    const uint32_t found = state->buckets[find_tile(state, x, y)];
    if (found && state->entries[found - 1].old_plant_handle == old_plant_handle) {
        state->entries[found - 1].reserved |= REPLANT_CANCELLED;
    }
}

void replant_pending_cancel_area(void *world, int32_t x, int32_t y, int32_t width, int32_t height) {
    PendingState *state = &ReplantPending;
    if (world != state->world || !state->count || width <= 0 || height <= 0) return;
    const int64_t right = (int64_t)x + width;
    const int64_t bottom = (int64_t)y + height;
    for (size_t index = 0; index < state->count; ++index) {
        ReplantIntent *entry = &state->entries[index];
        if (entry->reserved & REPLANT_CANCELLED) continue;
        int32_t left, top, columns, rows;
        if (!replant_pending_footprint(world, entry, &left, &top, &columns, &rows) || columns <= 0 || rows <= 0) {
            left = entry->x;
            top = entry->y;
            columns = rows = 1;
        }
        if (left < right && top < bottom && (int64_t)left + columns > x && (int64_t)top + rows > y) {
            entry->reserved |= REPLANT_CANCELLED;
        }
    }
}

static const ReplantIntent *find_owned(const void *world, uint64_t old_handle) {
    const PendingState *state = &ReplantPending;
    if (world != state->world || !state->count) return NULL;
    const uint32_t found = plant_buckets(state)[find_plant(state, old_handle)];
    return found ? &state->entries[found - 1] : NULL;
}

int replant_pending_is_cancelled(const void *world, int32_t x, int32_t y, uint64_t old_handle) {
    /* A carrier may already have moved the plant from the original plot. */
    (void)x;
    (void)y;
    const ReplantIntent *entry = find_owned(world, old_handle);
    return entry && (entry->reserved & REPLANT_CANCELLED);
}

int replant_pending_owns_old(const void *world, uint64_t old_handle) {
    return find_owned(world, old_handle) != NULL;
}

void replant_pending_step(void *world) {
    PendingState *state = &ReplantPending;
#ifdef ENABLE_SPRINKLER_SEED
    if (world && !state->busy) RunPostHarvestSprinklers(world);
#endif
    if (!world || world != state->world || !state->count || state->busy) return;
    const double now = *(const double *)((const unsigned char *)world + 0x80);
    if (!(now >= 0 && now <= 1.0e12)) return;
    if (now < state->last_clock) {
        state->remaining = 0;
        state->next_sweep = now;
    }
    state->last_clock = now;
    if (!state->remaining) {
        if (now < state->next_sweep) return;
        state->remaining = state->count;
        state->cursor = 0;
    }

    state->busy = 1;
    for (unsigned checks = 0; checks < ChecksPerStep && state->remaining && state->cursor < state->count; ++checks) {
        const ReplantIntent intent = state->entries[state->cursor];
        --state->remaining;
        const int result = valid_intent(world, &intent) ? replant_pending_retry(world, &intent) : REPLANT_CANCEL;
        if (!state->busy || world != state->world) return;
        if (!state->count) break;
        const size_t bucket = find_tile(state, intent.x, intent.y);
        const uint32_t found = state->buckets[bucket];
        if (!found || !same_intent(&state->entries[found - 1], &intent)) continue;
        if (result == REPLANT_COMPLETE || result == REPLANT_CANCEL) erase(state, bucket);
        else if (found - 1 == state->cursor) ++state->cursor;
    }
    state->busy = 0;
    if (!state->remaining || state->cursor >= state->count) {
        state->remaining = 0;
        state->next_sweep = now + GameMinutesBetweenSweeps;
    }
}

size_t replant_pending_export(const void *world, ReplantIntent *out, size_t capacity) {
    const PendingState *state = &ReplantPending;
    if (!world || world != state->world) return 0;
    if (out) {
        if (capacity > state->count) capacity = state->count;
        for (size_t index = 0; index < capacity; ++index) out[index] = state->entries[index];
    }
    return state->count;
}

int replant_pending_import(void *world, const ReplantIntent *records, size_t count) {
#ifdef ENABLE_SPRINKLER_SEED
    ResetHarvestedPlots(world);
#endif
    replant_pending_reset(world);
    if (!count) return world != NULL;
    const size_t limit = replant_pending_limit(world);
    if (!records || count > limit) return 0;
    for (size_t index = 0; index < count; ++index) {
#ifdef ENABLE_SPRINKLER_SEED
        if (records[index].reserved & ~REPLANT_CANCELLED) return 0;
#endif
        if (!valid_intent(world, &records[index])) return 0;
    }

    PendingState *state = &ReplantPending;
    if (!reserve(state, count, limit)) return 0;
    for (size_t index = 0; index < count; ++index) {
        const ReplantIntent *entry = &records[index];
        const size_t bucket = find_tile(state, entry->x, entry->y);
        const size_t plant = find_plant(state, entry->old_plant_handle);
        if (state->buckets[bucket] || plant_buckets(state)[plant]) {
            replant_pending_reset(world);
            return 0;
        }
        state->buckets[bucket] = (uint32_t)(index + 1);
        plant_buckets(state)[plant] = (uint32_t)(index + 1);
        state->entries[index] = *entry;
    }
    state->count = count;
    return 1;
}

#ifdef ENABLE_SPRINKLER_SEED
int replant_pending_peek(const void *world, int32_t x, int32_t y, ReplantIntent *out) {
    const PendingState *state = &ReplantPending;
    if (!world || world != state->world || !out || !state->count) return 0;
    const uint32_t index = state->buckets[find_tile(state, x, y)];
    if (!index || (state->entries[index - 1].reserved & REPLANT_CANCELLED)) return 0;
    *out = state->entries[index - 1];
    return 1;
}

int replant_pending_seed_cancelled_at(const void *world, int32_t x, int32_t y) {
    const PendingState *state = &ReplantPending;
    if (!world || world != state->world || !state->count) return 0;
    const uint32_t index = state->buckets[find_tile(state, x, y)];
    return index && (state->entries[index - 1].reserved & REPLANT_CANCELLED);
}

int replant_pending_wait_for_seed(const void *world, const ReplantIntent *intent, uint32_t minute) {
    PendingState *state = &ReplantPending;
    if (!world || world != state->world || !state->count || minute > (UINT32_MAX >> REPLANT_SEED_TIME_SHIFT)) return 0;
    const uint32_t index = state->buckets[find_tile(state, intent->x, intent->y)];
    if (!index) return 0;
    ReplantIntent *entry = &state->entries[index - 1];
    if (!same_intent(entry, intent) || (entry->reserved & REPLANT_CANCELLED)) return 0;
    const uint32_t wait = REPLANT_SEED_WAIT | (minute << REPLANT_SEED_TIME_SHIFT);
    if (entry->reserved & REPLANT_SEED_WAIT) return entry->reserved == wait;
    entry->reserved = wait;
    return 1;
}

uint64_t replant_pending_room_mask(const void *world, uint64_t room_handle) {
    const PendingState *state = &ReplantPending;
    if (!world || world != state->world) return 0;
    uint64_t species = 0;
    for (size_t index = 0; index < state->count; ++index) {
        const ReplantIntent *entry = &state->entries[index];
        if (entry->room_handle == room_handle && !(entry->reserved & REPLANT_CANCELLED)) {
            species |= UINT64_C(1) << (entry->species - 0x175u);
        }
    }
    return species;
}
#endif
