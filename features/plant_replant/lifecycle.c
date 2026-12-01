/* Record genuine crop loss and transfer persistent intents to native planting. */
#include <stdbool.h>
#include <stdint.h>

#include "pending.h"

typedef uint8_t Byte;

typedef struct {
    const Byte *const *items;
    int32_t capacity;
    int32_t count;
} JobList;

typedef struct {
    uint64_t prefix[9];
    float x, y;
} StockPlantPosition;

typedef struct {
    int32_t left, top, width, height;
} PlantFootprint;

_Static_assert(offsetof(StockPlantPosition, x) == 0x48, "Stock crop coordinates");

extern Byte *Game;
extern const Byte *PlantObjectDefinitions;
extern const int32_t PlantObjectDefinitionCount;
extern void NativeCropDamageCleanup(Byte *crop);
extern void NativeContinuousPlanting(Byte *crop);
extern void NativeQueuePlanting(const StockPlantPosition *position, uint32_t species);
extern const Byte *NativeResolveRoom(const Byte *tile);
extern const Byte *NativeResolveObject(const Byte *world, const uint64_t *handle);
extern bool NativePlantableGround(uint32_t material);
extern int (*const NativeLockPlantJobs)(const Byte *lock);
extern int (*const NativeUnlockPlantJobs)(const Byte *lock);
extern uint8_t NativeCancelConstruction(void *controller, Byte *command);
#ifdef ENABLE_SPRINKLER_SEED
extern int DeferAutomaticSprinklerSeed(const Byte *world, const ReplantIntent *intent);
extern int IsMachineHarvestActive(const Byte *world, uint64_t old_handle);
extern int IsMachineHarvestPending(const Byte *world, uint64_t old_handle);
extern const Byte *NativeResolveSeedRoom(const Byte *world, const uint64_t *handle);
#endif

#define READ(type, object, offset) (*(type const *)((object) + (offset)))

static Byte *plant_world(void) {
    return Game ? READ(Byte *, Game, 0x198) : NULL;
}

static uint32_t planting_room(uint32_t kind) {
    if (kind - 0x175 <= 3) return 0x2d;
    if (kind - 0x17a <= 3) return 0x2e;
    if (kind - 0x17e <= 2) return 0x2f;
    if (kind - 0x19e <= 4) return 0x31;
    return 0;
}

static const Byte *ground_tile(const Byte *world, int32_t x, int32_t y, int32_t *offset) {
    const int32_t width = READ(int32_t, world, 0x60);
    const int32_t height = READ(int32_t, world, 0x64);
    const Byte *tiles = READ(Byte *, world, 0x48e8);
    if (!tiles || x < 0 || y < 0 || x >= width || y >= height) return NULL;
    const int64_t index = (int64_t)y * width + x;
    if (index > INT32_MAX) return NULL;
    *offset = (int32_t)index;
    return tiles + (uint64_t)index * 0xe0;
}

static const Byte *valid_room(const Byte *tile, uint32_t room_kind) {
    if (!tile || tile[0x30] || !NativePlantableGround(READ(uint32_t, tile, 0x18))) return NULL;
    const Byte *room = NativeResolveRoom(tile);
    return room && !room[0xc2] && READ(uint32_t, room, 0x38) == room_kind ? room : NULL;
}

static bool plant_center(float coordinate, int32_t maximum) {
    return coordinate >= 0.0f && coordinate < (float)maximum;
}

static const Byte *plant_definition(uint32_t kind) {
    if (!PlantObjectDefinitions || PlantObjectDefinitionCount <= 0 ||
        kind >= (uint32_t)PlantObjectDefinitionCount) return NULL;
    return PlantObjectDefinitions + (uint64_t)kind * 0x198;
}

static bool planting_footprint(const Byte *world, const ReplantIntent *intent, PlantFootprint *box) {
    const Byte *definition = plant_definition(intent->species);
    if (!definition) return false;
    const int32_t width = READ(int32_t, definition, 0x40);
    const int32_t height = READ(int32_t, definition, 0x44);
    const int32_t world_width = READ(int32_t, world, 0x60);
    const int32_t world_height = READ(int32_t, world, 0x64);
    if (width <= 0 || height <= 0 || width > world_width || height > world_height ||
        intent->x < 0 || intent->x >= world_width || intent->y < 0 || intent->y >= world_height) return false;
    /* Stock places the object at its install anchor plus half the native dimensions. */
    const int32_t left = intent->x - width / 2;
    const int32_t top = intent->y - height / 2;
    if (left < 0 || top < 0 || left > world_width - width || top > world_height - height) return false;
    *box = (PlantFootprint){left, top, width, height};
    return true;
}

int replant_pending_footprint(const void *world, const ReplantIntent *intent,
                             int32_t *left, int32_t *top, int32_t *width, int32_t *height) {
    PlantFootprint box;
    if (!planting_footprint(world, intent, &box)) return 0;
    *left = box.left;
    *top = box.top;
    *width = box.width;
    *height = box.height;
    return 1;
}

static void queue_native_planting(uint32_t species, const PlantFootprint *box) {
    /* This stock routine reads only the tile coordinates at +48/+4C. */
    const StockPlantPosition position = {.x = (float)box->left + 0.5f, .y = (float)box->top + 0.5f};
    NativeQueuePlanting(&position, species);
}

enum SiteState { READY, EXISTING_PLANTING, TEMPORARY_WORK, PLAYER_REPLACEMENT };
enum ResidentState { EMPTY_PLOT, SAME_PLANT, OTHER_OBJECT, UNAVAILABLE_DEFINITION };
enum ObjectProperties { MATERIAL = 1, ENTITY = 2 };

static enum SiteState local_jobs(const Byte *world, int32_t index, const ReplantIntent *intent) {
    const Byte *lock = world + 0x1b0;
    NativeLockPlantJobs(lock);
    const JobList *const *tiles = READ(const JobList *const *, world, 0x1a0);
    const JobList *jobs = tiles ? tiles[index] : NULL;
    enum SiteState state = tiles ? READY : TEMPORARY_WORK;
    if (jobs && jobs->items && jobs->count > 0 && jobs->count <= jobs->capacity) {
        for (int32_t i = 0; i < jobs->count; ++i) {
            const Byte *job = jobs->items[i];
            if (!job) continue;
            const uint32_t type = READ(uint32_t, job, 0x20);
            const uint32_t kind = READ(uint32_t, job, 0x4c);
            if (type == 2) {
                if (kind == intent->species) state = EXISTING_PLANTING;
                else if (kind != 0x174 && kind != 0x1aa) {
                    state = PLAYER_REPLACEMENT;
                    break;
                }
            } else if (state == READY && type != 7 && (type < 0x18 || type > 0x1a)) {
                /* Native dumping and crop care do not replace the plot. Other work may. */
                state = TEMPORARY_WORK;
            }
        }
    } else if (jobs && jobs->count != 0) {
        state = TEMPORARY_WORK;
    }
    NativeUnlockPlantJobs(lock);
    return state;
}

static enum ResidentState resident_crop(const Byte *world, const Byte *tile, int32_t x, int32_t y,
                                      const ReplantIntent *intent, uint64_t planting_handle) {
    const int32_t slots = READ(int32_t, tile, 0x5c);
    const uint64_t *handles = READ(const uint64_t *, tile, 0x60);
    const Byte *occupied = READ(Byte *, tile, 0x68);
    if (!handles || !occupied) return slots ? UNAVAILABLE_DEFINITION : EMPTY_PLOT;
    for (int32_t i = 0; i < slots; ++i) {
        if (!occupied[i] || handles[i] == planting_handle) continue;
        const Byte *object = NativeResolveObject(world, &handles[i]);
        if (!object || !object[0x1e8]) continue;
        const uint32_t kind = READ(uint32_t, object, 0x40);
        if (kind == 0x174 || kind == 0x1aa) continue;
        const float object_x = READ(float, object, 0x48);
        const float object_y = READ(float, object, 0x4c);
        if (!(object_x >= x && object_x < (float)x + 1.0f &&
              object_y >= y && object_y < (float)y + 1.0f)) continue;
        const Byte *definition = plant_definition(kind);
        if (!definition) return UNAVAILABLE_DEFINITION;
        const uint32_t properties = READ(uint32_t, definition, 0x98);
        /* Native loose Ingredients and crates can have Installed set in a tile bucket. */
        if (properties & (MATERIAL | ENTITY)) continue;
        if (planting_room(kind)) {
            if (handles[i] == intent->old_plant_handle && (object[0x6c] || object[0x70])) continue;
            if (object[0x6c] || object[0x70] || !(READ(float, object, 0x68) < 1.0f)) continue;
            return kind == intent->species && x == intent->x && y == intent->y ? SAME_PLANT : OTHER_OBJECT;
        }
        if (!object[0x6c] && !object[0x70]) return OTHER_OBJECT;
    }
    return EMPTY_PLOT;
}

#ifdef ENABLE_SPRINKLER_SEED
static bool unclaimed_planting(const Byte *job, const ReplantIntent *intent, PlantFootprint box) {
    return READ(uint32_t, job, 0x20) == 2 && READ(uint32_t, job, 0x4c) == intent->species &&
           READ(int32_t, job, 0x24) == box.left && READ(int32_t, job, 0x28) == box.top &&
           !job[0x58] && !READ(uint32_t, job, 0x5c) &&
           READ(uint64_t, job, 0x70) == UINT64_MAX && READ(uint64_t, job, 0x78) == UINT64_MAX &&
           READ(uint64_t, job, 0x80) == UINT64_MAX && READ(uint64_t, job, 0xb8) == UINT64_MAX;
}

static const Byte *queued_plan_on_tile(const Byte *world, const JobList *jobs, const Byte *tile,
                                       int32_t x, int32_t y, ReplantIntent *intent) {
    if (!jobs || !jobs->items || jobs->count <= 0 || jobs->count > jobs->capacity) return NULL;
    const Byte *candidate = NULL;
    for (int32_t i = 0; i < jobs->count; ++i) {
        const Byte *job = jobs->items[i];
        if (!job || job == candidate) continue;
        if (candidate || READ(int32_t, job, 0x18) < 0 || READ(uint32_t, job, 0x20) != 2) return NULL;
        candidate = job;
    }
    if (!candidate || replant_pending_seed_cancelled_at(world, x, y)) return NULL;

    const uint32_t species = READ(uint32_t, candidate, 0x4c);
    const uint32_t room_kind = planting_room(species);
    const Byte *room = room_kind ? valid_room(tile, room_kind) : NULL;
    if (!room) return NULL;
    const ReplantIntent plan = {READ(uint64_t, room, 0x30), UINT64_MAX, x, y, species, 0};
    PlantFootprint box;
    if (!planting_footprint(world, &plan, &box) || !unclaimed_planting(candidate, &plan, box)) return NULL;
    *intent = plan;
    return candidate;
}

int replant_native_seed_plan(const void *owner, int32_t x, int32_t y, ReplantIntent *out) {
    const Byte *world = owner;
    int32_t index;
    const Byte *tile = ground_tile(world, x, y, &index);
    if (!tile) return 0;
    const Byte *lock = world + 0x1b0;
    NativeLockPlantJobs(lock);
    const JobList *const *tiles = READ(const JobList *const *, world, 0x1a0);
    const bool found = tiles && queued_plan_on_tile(world, tiles[index], tile, x, y, out);
    NativeUnlockPlantJobs(lock);
    return found;
}

static bool has_seed_material(const Byte *world, const Byte *job, uint32_t species) {
    const Byte *object = NativeResolveObject(world, (const uint64_t *)(job + 0xc0));
    if (!object || object[0x6c] || object[0x70]) return false;
    const uint32_t kind = READ(uint32_t, object, 0x40);
    if (kind == species) return true;
    return (kind == 1 || kind == 2) && READ(uint32_t, object, 0x238) == species &&
           READ(int32_t, object, 0x23c) > 0;
}

uint64_t replant_queued_room_mask(const void *owner, uint64_t room_handle) {
    const Byte *world = owner;
    const Byte *room = NativeResolveSeedRoom(world, &room_handle);
    if (!room || room[0xc2]) return 0;
    const int32_t *coords = READ(const int32_t *, room, 0x98);
    const int32_t count = READ(int32_t, room, 0xa4);
    if (!coords || count <= 0 || count > READ(int32_t, room, 0xa0)) return 0;

    uint64_t seed_kinds = 0;
    const Byte *lock = world + 0x1b0;
    NativeLockPlantJobs(lock);
    const JobList *const *tiles = READ(const JobList *const *, world, 0x1a0);
    if (tiles) for (int32_t i = 0; i < count; ++i) {
        const int32_t x = coords[3 * i], y = coords[3 * i + 1];
        int32_t index;
        const Byte *tile = ground_tile(world, x, y, &index);
        if (!tile) continue;
        ReplantIntent plot;
        const Byte *job = queued_plan_on_tile(world, tiles[index], tile, x, y, &plot);
        if (!job || plot.room_handle != room_handle) continue;
        const uint64_t species_bit = UINT64_C(1) << (plot.species - 0x175u);
        if (!(seed_kinds & species_bit) && !has_seed_material(world, job, plot.species) &&
            resident_crop(world, tile, x, y, &plot, UINT64_MAX) == EMPTY_PLOT) seed_kinds |= species_bit;
    }
    NativeUnlockPlantJobs(lock);
    return seed_kinds;
}

static bool prepare_planting_jobs(const Byte *world, const ReplantIntent *intent, PlantFootprint box,
                                  SprinklerSeedSite *site) {
    const Byte *lock = world + 0x1b0;
    NativeLockPlantJobs(lock);
    const JobList *const *tiles = READ(const JobList *const *, world, 0x1a0);
    const int32_t columns = READ(int32_t, world, 0x60);
    bool ready = tiles != NULL;
    int32_t shared_job = -1;
    uint64_t assigned_material = UINT64_MAX;
    for (int32_t y = box.top; ready && y < box.top + box.height; ++y) {
        for (int32_t x = box.left; ready && x < box.left + box.width; ++x) {
            const JobList *jobs = tiles[(int64_t)y * columns + x];
            if (!jobs || !jobs->count) continue;
            if (!jobs->items || jobs->count < 0 || jobs->count > jobs->capacity) {
                ready = false;
                break;
            }
            for (int32_t i = 0; i < jobs->count; ++i) {
                const Byte *job = jobs->items[i];
                if (!job) continue;
                const int32_t id = READ(int32_t, job, 0x18);
                const uint64_t material = READ(uint64_t, job, 0xc0);
                if (id < 0 || !unclaimed_planting(job, intent, box) ||
                    (shared_job >= 0 && (shared_job != id || assigned_material != material))) {
                    ready = false;
                    break;
                }
                shared_job = id;
                assigned_material = material;
            }
        }
    }
    NativeUnlockPlantJobs(lock);
    *site = (SprinklerSeedSite){box.left, box.top, shared_job, assigned_material};
    return ready;
}

int replant_pending_seed_site(const void *owner, const ReplantIntent *intent, SprinklerSeedSite *site,
                              uint64_t planting_handle) {
    const Byte *world = owner;
    const uint32_t kind = planting_room(intent->species);
    PlantFootprint box;
    if ((intent->reserved & REPLANT_CANCELLED) || !kind || (!world[0x46a8] && intent->old_plant_handle != UINT64_MAX) ||
        !planting_footprint(world, intent, &box)) return 0;
    const Byte *old = NativeResolveObject(world, &intent->old_plant_handle);
    if (old && old[0x1e8]) {
        const float x = READ(float, old, 0x48), y = READ(float, old, 0x4c);
        if (x >= box.left && x < box.left + box.width && y >= box.top && y < box.top + box.height) return 0;
    }
    for (int32_t y = box.top; y < box.top + box.height; ++y) {
        for (int32_t x = box.left; x < box.left + box.width; ++x) {
            int32_t index;
            const Byte *tile = ground_tile(world, x, y, &index);
            const Byte *room = valid_room(tile, kind);
            if (!room || READ(uint64_t, room, 0x30) != intent->room_handle ||
                resident_crop(world, tile, x, y, intent, planting_handle) != EMPTY_PLOT) return 0;
        }
    }
    return prepare_planting_jobs(world, intent, box, site);
}

#endif

static int finish_intent(void *world, const ReplantIntent *intent, int result) {
    const Byte *old = NativeResolveObject(world, &intent->old_plant_handle);
    if (old && (old[0x6c] || (old[0x70] && READ(float, old, 0x68) >= 1.0f))) {
        /* A stock cleanup after reload must not recreate a resolved/cancelled plan. */
        replant_pending_mark_cancelled(world, intent->x, intent->y, intent->old_plant_handle);
        return REPLANT_RETAIN;
    }
    return result;
}

int replant_pending_retry(void *owner, const ReplantIntent *intent) {
    const Byte *world = owner;
    if (intent->reserved & REPLANT_CANCELLED) {
        /* A cancelled order stays suppressed until the old object can no longer reach stock cleanup. */
        return NativeResolveObject(world, &intent->old_plant_handle) ? REPLANT_RETAIN : REPLANT_CANCEL;
    }
#ifdef ENABLE_SPRINKLER_SEED
    if (IsMachineHarvestPending(world, intent->old_plant_handle)) return REPLANT_RETAIN;
#endif
    const uint32_t room_kind = planting_room(intent->species);
    int32_t center_index;
    const Byte *tile = ground_tile(world, intent->x, intent->y, &center_index);
    const Byte *room = room_kind ? valid_room(tile, room_kind) : NULL;
    if (!room || READ(uint64_t, room, 0x30) != intent->room_handle) return finish_intent(owner, intent, REPLANT_CANCEL);

    const enum ResidentState resident = resident_crop(world, tile, intent->x, intent->y, intent, UINT64_MAX);
    if (resident == SAME_PLANT) return finish_intent(owner, intent, REPLANT_COMPLETE);
    if (resident == OTHER_OBJECT) return finish_intent(owner, intent, REPLANT_CANCEL);
    if (resident == UNAVAILABLE_DEFINITION) return REPLANT_RETAIN;
    PlantFootprint box;
    if (!world[0x46a8] || !planting_footprint(world, intent, &box)) return REPLANT_RETAIN;
    bool ready = true;
    for (int32_t y = box.top; y < box.top + box.height; ++y) {
        for (int32_t x = box.left; x < box.left + box.width; ++x) {
            int32_t index = center_index;
            if (x != intent->x || y != intent->y) {
                const Byte *covered = ground_tile(world, x, y, &index);
                if (!covered || covered[0x30] || !NativePlantableGround(READ(uint32_t, covered, 0x18))) {
                    return finish_intent(owner, intent, REPLANT_CANCEL);
                }
                const enum ResidentState neighbor = resident_crop(world, covered, x, y, intent, UINT64_MAX);
                if (neighbor == OTHER_OBJECT) return finish_intent(owner, intent, REPLANT_CANCEL);
                if (neighbor == UNAVAILABLE_DEFINITION) ready = false;
            }
            const enum SiteState state = local_jobs(world, index, intent);
            if (state == PLAYER_REPLACEMENT) return finish_intent(owner, intent, REPLANT_CANCEL);
            if (state != READY) ready = false;
        }
    }
    if (ready) {
#ifdef ENABLE_SPRINKLER_SEED
        if (DeferAutomaticSprinklerSeed(world, intent)) return REPLANT_RETAIN;
#endif
        queue_native_planting(intent->species, &box);
    }
    return REPLANT_RETAIN;
}

static bool capture_loss(Byte *crop) {
    const uint32_t kind = READ(uint32_t, crop, 0x40);
    const uint32_t room_kind = planting_room(kind);
    Byte *world = plant_world();
    if (!room_kind || !world || !world[0x46a8] || !crop[0x1e8] ||
        READ(uint64_t, crop, 0x98) != UINT64_MAX) return false;
    const float x = READ(float, crop, 0x48);
    const float y = READ(float, crop, 0x4c);
    if (!plant_center(x, READ(int32_t, world, 0x60)) || !plant_center(y, READ(int32_t, world, 0x64))) return false;
    int32_t index;
    const Byte *tile = ground_tile(world, (int32_t)x, (int32_t)y, &index);
    const Byte *room = valid_room(tile, room_kind);
    if (!room) return false;

    const ReplantIntent intent = {READ(uint64_t, room, 0x30), READ(uint64_t, crop, 0x38),
                                  (int32_t)x, (int32_t)y, kind, 0};
    if (replant_pending_is_cancelled(world, intent.x, intent.y, intent.old_plant_handle)) {
        crop[0x276] = 1;
        return true;
    }
    if (!replant_pending_record(world, intent.x, intent.y, intent.room_handle, kind, intent.old_plant_handle)) return false;
    crop[0x276] = 1; /* The durable record owns the request after native cleanup or failed purchasing. */
#ifdef ENABLE_SPRINKLER_SEED
    if (crop[0x6c] && crop[0x260] && IsMachineHarvestActive(world, intent.old_plant_handle)) return true;
#endif
    if (replant_pending_retry(world, &intent) != REPLANT_RETAIN) {
        replant_pending_cancel(world, intent.x, intent.y);
    }
    return true;
}

void RecordCropDamage(Byte *crop) {
    NativeCropDamageCleanup(crop);
    if (!crop[0x6c] && crop[0x70] && !crop[0x276] && READ(float, crop, 0x68) >= 1.0f) {
        capture_loss(crop);
    }
}

void RecordCropHarvest(Byte *crop) {
    const uint32_t room_kind = planting_room(READ(uint32_t, crop, 0x40));
    if ((room_kind == 0x2d || room_kind == 0x2f) && crop[0x6c] && crop[0x260] && capture_loss(crop)) return;
    NativeContinuousPlanting(crop);
}

uint8_t CancelReplantConstruction(void *controller, Byte *command) {
    const int32_t type = READ(int32_t, command, 0);
    const int32_t x = READ(int32_t, command, 8);
    const int32_t y = READ(int32_t, command, 0x0c);
    const int32_t width = READ(int32_t, command, 0x14);
    const int32_t height = READ(int32_t, command, 0x18);
    Byte *world = plant_world();
    const uint8_t result = NativeCancelConstruction(controller, command);
    if (world && world == plant_world() && type == -10 && width > 0 && height > 0) {
        replant_pending_cancel_area(world, x, y, width, height);
    }
    return result;
}

void QueuePlantingUnlessCancelled(Byte *crop, uint32_t species) {
    Byte *world = plant_world();
    if (world && replant_pending_owns_old(world, READ(uint64_t, crop, 0x38))) return;
    if (world && planting_room(species) == 0x2e) {
        const float x = READ(float, crop, 0x48);
        const float y = READ(float, crop, 0x4c);
        if (plant_center(x, READ(int32_t, world, 0x60)) && plant_center(y, READ(int32_t, world, 0x64))) {
            const ReplantIntent intent = {.x = (int32_t)x, .y = (int32_t)y, .species = species};
            PlantFootprint box;
            if (planting_footprint(world, &intent, &box)) queue_native_planting(species, &box);
        }
        return;
    }
    NativeQueuePlanting((const StockPlantPosition *)crop, species);
}
