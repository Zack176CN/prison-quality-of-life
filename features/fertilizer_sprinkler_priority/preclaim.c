/* Reserve one dose per job until the next viable native sprinkler pulse. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../farm_automation_interval/cadence.h"

typedef uint8_t Byte;

enum {
    FirstCycleMinutes = 2,
    InstallObject = 2, Workman = 0x68, Farmer = 0x173, Compost = 0x174, Premium = 0x1aa,
    BucketWays = 4, TileBuckets = 1024, StockBuckets = 256,
    Open = 0, Reserved = 1, Released = 2,
};

typedef struct {
    uint64_t stock;
    uint32_t tile;
    uint32_t kind;
    int32_t job;
    int32_t due;
    int32_t release_until;
    uint32_t status;
} TileReservation;

typedef struct {
    uint64_t handle;
    int32_t due;
    int32_t count;
} StockReservation;

typedef struct {
    Byte *world;
    int32_t minute;
    int32_t period;
    TileReservation tiles[TileBuckets][BucketWays];
    StockReservation stocks[StockBuckets][BucketWays];
} ReservationState;

extern ReservationState *SprinklerReservations;
extern void *AllocateSprinklerReservations(size_t size);
extern void FreeSprinklerReservations(void *allocation);
extern Byte *Game;
extern const Byte FarmPriorityWaterOpcode;
extern const Byte FarmAutomationHookOpcode;
extern const Byte NativeSprinklerSeedingOpcode;
extern const Byte NativeSprinklerFertilizerOpcode;
extern int32_t ReadFarmAutomationInterval(void);
extern bool NativeCanDispatchFertilizer(void *queue, const Byte *job, const Byte *worker);
extern int32_t FindEquivalentFertilizerPlan(Byte *world, int32_t x, int32_t y, bool includeFresh);
extern Byte *FindWateredCrop(Byte *world, Byte *tile, int32_t x, int32_t y, bool requireWater);
extern const Byte *FindRoomAtTile(Byte *world, int32_t x, int32_t y);
extern bool GrowthStageAllowsFertilizing(const Byte *crop);
extern const Byte *ResolveObject(Byte *world, const void *handle);
extern const Byte *FindNearbySprinklerForPulse(Byte *world, int32_t x, int32_t y, bool requireUnstarted);
extern bool GetFertilizerDispatchStock(Byte *world, const Byte *job, uint64_t *stock, int32_t *quantity);
extern bool GetSeedDispatchStock(Byte *world, const Byte *job, uint64_t *stock, int32_t *quantity);

#define FIELD(type, ptr, offset) (*(type const *)((ptr) + (offset)))

static int32_t sprinkler_period(void) {
    const int32_t custom = FarmAutomationHookOpcode == 0xf8 ? ReadFarmAutomationInterval() : 0;
    return ValidFarmInterval((uint32_t)custom) ? custom : StockSprinklerInterval;
}

void ResetSprinklerReservations(void) {
    ReservationState *state = SprinklerReservations;
    SprinklerReservations = NULL;
    if (state) FreeSprinklerReservations(state);
}

static ReservationState *state_for(Byte *world, bool create) {
    if (!world) return NULL;
    const double clock = FIELD(double, world, 0x80);
    if (!(clock >= 0 && clock < INT32_MAX - 2 * MaximumFarmInterval)) return NULL;
    const int32_t minute = (int32_t)clock;
    const int32_t period = sprinkler_period();
    ReservationState *state = SprinklerReservations;
    if (state && (state->world != world || minute < state->minute || state->period != period)) {
        ResetSprinklerReservations();
        state = NULL;
    }
    if (!state && create) {
        state = AllocateSprinklerReservations(sizeof(*state));
        if (!state) return NULL;
        for (unsigned bucket = 0; bucket < TileBuckets; ++bucket) {
            for (unsigned slot = 0; slot < BucketWays; ++slot) state->tiles[bucket][slot].status = Open;
        }
        for (unsigned bucket = 0; bucket < StockBuckets; ++bucket) {
            for (unsigned slot = 0; slot < BucketWays; ++slot) state->stocks[bucket][slot].count = 0;
        }
        state->world = world;
        state->period = period;
        SprinklerReservations = state;
    }
    if (state) state->minute = minute;
    return state;
}

static bool tile_id(Byte *world, int32_t x, int32_t y, uint32_t *tile) {
    const int32_t width = FIELD(int32_t, world, 0x60), height = FIELD(int32_t, world, 0x64);
    if (x < 0 || y < 0 || x >= width || y >= height) return false;
    const uint64_t index = (uint64_t)y * (uint32_t)width + (uint32_t)x;
    if (index > UINT32_MAX) return false;
    *tile = (uint32_t)index;
    return true;
}

static unsigned hash(uint32_t key) {
    key ^= key >> 16;
    key *= UINT32_C(0x7feb352d);
    return key ^ (key >> 15);
}

static TileReservation *tile_slot(ReservationState *state, uint32_t tile, uint32_t kind, bool create) {
    TileReservation *ways = state->tiles[hash(tile ^ (kind << 17)) & (TileBuckets - 1)];
    TileReservation *open = NULL;
    for (unsigned i = 0; i < BucketWays; ++i) {
        TileReservation *entry = &ways[i];
        if (entry->status && entry->tile == tile && entry->kind == kind) return entry;
        if (!open && (!entry->status || entry->release_until < state->minute)) open = entry;
    }
    return create ? open : NULL;
}

static StockReservation *stock_slot(ReservationState *state, uint64_t handle, int32_t due, bool create) {
    StockReservation *ways = state->stocks[hash((uint32_t)handle ^ (uint32_t)(handle >> 32)) & (StockBuckets - 1)];
    StockReservation *open = NULL;
    for (unsigned i = 0; i < BucketWays; ++i) {
        StockReservation *entry = &ways[i];
        if (entry->count > 0 && entry->due >= state->minute - 1) {
            if (entry->handle == handle && (!create || entry->due == due)) return entry;
        } else if (!open) {
            open = entry;
        }
    }
    if (create && open) {
        open->handle = handle;
        open->due = due;
        open->count = 0;
    }
    return create ? open : NULL;
}

static void release(ReservationState *state, TileReservation *tile) {
    if (tile->status != Reserved) return;
    StockReservation *stock = stock_slot(state, tile->stock, tile->due, false);
    if (stock && stock->due == tile->due) --stock->count;
    tile->status = Released;
}

static void release_job(Byte *world, const Byte *job, uint32_t kind) {
    if (!SprinklerReservations) return;
    const int32_t x = FIELD(int32_t, job, 0x24), y = FIELD(int32_t, job, 0x28);
    uint32_t id;
    ReservationState *state = state_for(world, false);
    TileReservation *tile = state && tile_id(world, x, y, &id) ? tile_slot(state, id, kind, false) : NULL;
    if (tile && tile->job == FIELD(int32_t, job, 0x18)) release(state, tile);
}

void ReleaseSprinklerJob(void *queue, const Byte *job) {
    if (!SprinklerReservations || !Game || FIELD(uint32_t, job, 0x20) != InstallObject) return;
    Byte *world = FIELD(Byte *, Game, 0x198);
    if (world && (Byte *)queue == world + 0xe8) release_job(world, job, FIELD(uint32_t, job, 0x4c));
}

uint64_t ReservedSprinklerStock(Byte *world, int32_t x, int32_t y, uint32_t kind) {
    uint32_t id;
    ReservationState *state = state_for(world, false);
    TileReservation *tile = state && tile_id(world, x, y, &id) ? tile_slot(state, id, kind, false) : NULL;
    return tile && tile->status == Reserved && tile->due >= state->minute - 1 ? tile->stock : 0;
}

bool SprinklerStockAvailable(Byte *world, uint64_t handle, int32_t x, int32_t y,
                             uint32_t kind, int32_t quantity) {
    if (quantity <= 0) return false;
    ReservationState *state = state_for(world, false);
    if (!state) return true;
    const StockReservation *stock = stock_slot(state, handle, 0, false);
    if (!stock) return true;
    uint32_t id;
    const TileReservation *tile = tile_id(world, x, y, &id) ? tile_slot(state, id, kind, false) : NULL;
    const bool owns_unit = tile && tile->status == Reserved && tile->due == stock->due && tile->stock == handle;
    return owns_unit || quantity > stock->count;
}

void FinishSprinklerReservation(Byte *world, int32_t x, int32_t y, uint32_t kind) {
    uint32_t id;
    ReservationState *state = state_for(world, false);
    TileReservation *tile = state && tile_id(world, x, y, &id) ? tile_slot(state, id, kind, false) : NULL;
    if (tile) release(state, tile);
}

static bool ready_fertilizer_plot(Byte *world, const Byte *job, uint32_t tile, int32_t x, int32_t y,
                                  int32_t wait) {
    Byte *tiles = FIELD(Byte *, world, 0x48e8);
    if (!tiles) return false;
    const Byte *crop = FindWateredCrop(world, tiles + (uint64_t)tile * 0xe0, x, y, false);
    if (!crop || ResolveObject(world, crop + 0x248)) return false;
    const Byte *room = FindRoomAtTile(world, x, y);
    const Byte *plant = FIELD(Byte *, crop, 0x268);
    if (!room || room[0xc2] || !plant || FIELD(uint32_t, room, 0x38) != FIELD(uint32_t, plant, 0x28) ||
        !GrowthStageAllowsFertilizing(crop)) return false;
    if (wait > 0 && !(FIELD(float, plant, 0) - FIELD(float, crop, 0x244) > 2.0f * (float)(wait + 1))) return false;
    return FindEquivalentFertilizerPlan(world, x, y, true) == FIELD(int32_t, job, 0x18);
}

static bool hold_for_sprinkler(Byte *world, const Byte *job, uint32_t kind, bool fertilizer) {
    const int32_t x = FIELD(int32_t, job, 0x24), y = FIELD(int32_t, job, 0x28);
    uint32_t id;
    if (!tile_id(world, x, y, &id)) return false;
    ReservationState *state = state_for(world, true);
    if (!state) return false;
    const int32_t phase = SprinklerPhase(state->minute, state->period);
    const bool opening = phase < FirstCycleMinutes;
    const int32_t due = opening ? state->minute - phase : state->minute + state->period - phase;
    TileReservation *tile = tile_slot(state, id, kind, true);
    if (!tile) return false;
    const int32_t job_id = FIELD(int32_t, job, 0x18);
    const bool same_job = tile->status && tile->tile == id && tile->kind == kind && tile->job == job_id;
    if (!same_job) {
        release(state, tile);
        tile->status = Open;
    } else if (tile->status == Released && tile->release_until >= state->minute) {
        return false;
    } else if (tile->status == Reserved && tile->due != due) {
        release(state, tile);  // Give native work a full cycle after a missed pulse.
        return false;
    }

    const Byte *sprinkler = FindNearbySprinklerForPulse(world, x, y, opening);
    uint64_t handle = 0;
    int32_t quantity = 0;
    const bool has_stock = sprinkler && (fertilizer
        ? ready_fertilizer_plot(world, job, id, x, y, due - state->minute) &&
          GetFertilizerDispatchStock(world, job, &handle, &quantity)
        : GetSeedDispatchStock(world, job, &handle, &quantity));
    if (!has_stock || !handle || handle == UINT64_MAX ||
        !SprinklerStockAvailable(world, handle, x, y, kind, quantity)) {
        release(state, tile);
        return false;
    }
    if (tile->status == Reserved && tile->stock == handle) {
        const StockReservation *stock = stock_slot(state, handle, due, false);
        if (stock && stock->due == due && stock->count <= quantity) return true;
        release(state, tile);
        return false;
    }
    release(state, tile);
    StockReservation *stock = stock_slot(state, handle, due, true);
    if (!stock) return false;
    ++stock->count;
    *tile = (TileReservation){handle, id, kind, job_id, due, due + state->period, Reserved};
    return true;
}

bool CheckSprinklerDispatch(void *queue, const Byte *job, const Byte *worker) {
    const bool native = NativeCanDispatchFertilizer(queue, job, worker);
    if (!Game || FIELD(uint32_t, job, 0x20) != InstallObject) return native;
    const uint32_t kind = FIELD(uint32_t, job, 0x4c);
    const bool fertilizer = kind == Compost || kind == Premium;
    if (!fertilizer && kind - 0x175u > 3 && kind - 0x17au > 6 && kind - 0x19eu > 4) return native;
    Byte *world = FIELD(Byte *, Game, 0x198);
    if (!world || (Byte *)queue != world + 0xe8) return native;

    const bool enabled = fertilizer ? NativeSprinklerFertilizerOpcode == 0xe9 &&
        FIELD(uint32_t, world, 0x46b4) == (kind == Compost ? 1u : 2u) : NativeSprinklerSeedingOpcode == 0xf8;
    if (FarmPriorityWaterOpcode != 0xe9 || !enabled || FIELD(uint16_t, job, 0x40) ||
        job[0x43] || job[0x58] || FIELD(uint32_t, job, 0x5c) ||
        FIELD(uint64_t, job, 0x78) != UINT64_MAX || FIELD(uint64_t, job, 0x80) != UINT64_MAX) {
        release_job(world, job, kind);
        return native;
    }
    if (!native) return false;
    const uint32_t worker_kind = FIELD(uint32_t, worker, 0x40);
    if (worker_kind != Workman && worker_kind != Farmer) return true;
    return !hold_for_sprinkler(world, job, kind, fertilizer);
}
