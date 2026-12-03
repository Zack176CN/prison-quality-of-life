/* Share the regular sprinkler cycle and the persistent, exact-species plot record. */
#include <stdbool.h>
#include <stdint.h>

#define ENABLE_SPRINKLER_SEED
#include "../plant_replant/pending.h"
#include "../farm_automation_interval/cadence.h"

typedef uint8_t Byte;

typedef struct {
    int32_t x, y, dimension;
} WetTile;

typedef struct {
    void *items;
    int32_t capacity;
    int32_t count;
} StockVector;

typedef struct {
    uint64_t shed;
    uint64_t stack;
    Byte *object;
    int32_t quantity;
} ShedSupply;

typedef struct {
    uint64_t room;
    uint64_t worker_material;
    int32_t x, y;
    uint32_t kind;
    int32_t job;
} SupplyPlot;

typedef void (*MarkInstalled)(Byte *plant);

extern Byte *const Game;
extern const Byte *const ObjectDefinitions;
extern const int32_t ObjectDefinitionCount;
extern void NativeWateringArea(Byte *sprinkler, StockVector *tiles);
extern void NativeCollectObjects(Byte *world, const uint64_t *room, StockVector *objects, uint32_t kind);
extern Byte *NativeFindRoom(Byte *world, int32_t x, int32_t y);
extern Byte *NativeResolveSeedObject(Byte *world, const uint64_t *handle);
extern int32_t NativeFindSeedMaterialJob(Byte *jobs, Byte *object);
extern const StockVector *NativeSeedMaterialJobs(const Byte *index, uint32_t id);
extern void NativePlaceSeedPlant(Byte *construction, uint64_t *handle, int32_t x, int32_t y,
                                const float *orientation, uint32_t kind, bool sound);
extern void NativeFinishSeedPlant(Byte *plant);
extern void NativeRemoveSeedObject(Byte *world, const uint64_t *handle);
extern void NativeChangeSeedStack(Byte *stack, int32_t change);
extern void NativeCancelSeedJob(Byte *jobs, int32_t job);
extern void NativeFreeSeedVector(void *storage);
extern const Byte NativeSprinklerSeedingOpcode;
extern const Byte NativeSprinklerCadenceOpcode;
extern const Byte NativeSprinklerPriorityOpcode;
extern int ReadSeedSprinklerInterval(void);
extern const Byte *FindNearbySprinkler(const Byte *world, int32_t x, int32_t y);
extern uint32_t ShedAutomationUnits(Byte *world, const Byte *shed, const Byte *cargo, uint32_t kind);
extern bool ShedManualPolicyActive(uint32_t kind);
extern bool SprinklerStockAvailable(Byte *world, uint64_t handle, int32_t x, int32_t y,
                                    uint32_t kind, int32_t quantity);
extern uint64_t ReservedSprinklerStock(Byte *world, int32_t x, int32_t y, uint32_t kind);
extern void FinishSprinklerReservation(Byte *world, int32_t x, int32_t y, uint32_t kind);

enum {
    Stack = 2, InstallObject = 2, Workman = 0x68, Gardener = 0x172, Farmer = 0x173,
    Shed = 0x179, Compost = 0x174, Premium = 0x1aa, MaximumShedSlots = 34,
};
#define READ(type, object, offset) (*(type const *)((object) + (offset)))

static bool is_fertilizer(uint32_t kind) {
    return kind == Compost || kind == Premium;
}

static const Byte *resolve_shed(Byte *world, const uint64_t *room_handle, uint64_t shed_handle) {
    const Byte *shed = NativeResolveSeedObject(world, &shed_handle);
    if (!shed || READ(uint64_t, shed, 0x38) != shed_handle || READ(uint32_t, shed, 0x40) != Shed ||
        !shed[0x1e8] || shed[0x6c] || shed[0x70] ||
        READ(uint32_t, shed, 0xa8)) return NULL;
    const float x = READ(float, shed, 0x48), y = READ(float, shed, 0x4c);
    if (!(x >= 0 && y >= 0 && x < (float)READ(int32_t, world, 0x60) &&
          y < (float)READ(int32_t, world, 0x64))) return NULL;
    const Byte *room = NativeFindRoom(world, (int32_t)x, (int32_t)y);
    return room && !room[0xc2] && (!room_handle || READ(uint64_t, room, 0x30) == *room_handle) ? shed : NULL;
}

static bool idle_install_job(const Byte *job, uint32_t kind) {
    return READ(uint32_t, job, 0x20) == InstallObject && READ(uint32_t, job, 0x4c) == kind &&
           !READ(uint16_t, job, 0x40) && !job[0x43] && !job[0x58] && !READ(uint32_t, job, 0x5c) &&
           READ(uint64_t, job, 0x70) == UINT64_MAX && READ(uint64_t, job, 0x78) == UINT64_MAX &&
           READ(uint64_t, job, 0x80) == UINT64_MAX && READ(uint64_t, job, 0xb8) == UINT64_MAX;
}

static bool awaiting_shed_unit(Byte *world, const Byte *job, uint32_t kind) {
    if (READ(uint32_t, job, 0x20) != InstallObject || READ(uint32_t, job, 0x4c) != kind ||
        READ(uint64_t, job, 0x70) != UINT64_MAX || READ(uint64_t, job, 0xb8) != UINT64_MAX) return false;
    const uint64_t worker = READ(uint64_t, job, 0x78), carrier = READ(uint64_t, job, 0x80);
    if ((uint32_t)worker == UINT32_MAX || (uint32_t)(worker >> 32) == UINT32_MAX ||
        (carrier != UINT64_MAX && carrier != worker)) return false;
    const Byte *actor = NativeResolveSeedObject(world, &worker);
    if (!actor || READ(uint64_t, actor, 0x38) != worker || actor[0x6c] || actor[0x70] ||
        READ(uint64_t, actor, 0x318) != UINT64_MAX) return false;
    const uint32_t role = READ(uint32_t, actor, 0x40);
    return role == Workman || role == Gardener || role == Farmer;
}

static int32_t shed_binding_claims(Byte *world, const SupplyPlot *plot, uint64_t handle) {
    if (NativeSprinklerPriorityOpcode != 0xe9) return -1;
    const bool own_binding = handle == plot->worker_material;
    const bool per_unit = ShedManualPolicyActive(plot->kind);
    if ((own_binding && plot->job < 0) || (!own_binding && !per_unit)) return -1;
    const StockVector *bucket = NativeSeedMaterialJobs(world + 0x1d8, (uint32_t)handle);
    if (!bucket || !bucket->items || bucket->count <= 0 || bucket->count > bucket->capacity) return -1;
    const Byte *const *jobs = bucket->items;
    bool found = false, found_target = false;
    int32_t claims = 0;
    for (int32_t i = 0; i < bucket->count; ++i) {
        const Byte *job = jobs[i];
        if (!job || READ(uint64_t, job, 0xc0) != handle) continue;
        found = true;
        const int32_t id = READ(int32_t, job, 0x18);
        const int32_t x = READ(int32_t, job, 0x24), y = READ(int32_t, job, 0x28);
        const bool idle = idle_install_job(job, plot->kind);
        if (id == plot->job) {
            if (!own_binding || !idle || x != plot->x || y != plot->y) return -1;
            found_target = true;
            continue;
        }
        if (id < 0 || x < 0 || y < 0 || x >= READ(int32_t, world, 0x60) ||
            y >= READ(int32_t, world, 0x64) || (per_unit && x == plot->x && y == plot->y)) return -1;
        const Byte *room = NativeFindRoom(world, x, y);
        if (!room || room[0xc2] || (!per_unit && READ(uint64_t, room, 0x30) != plot->room)) return -1;
        if (idle) continue;
        if (!per_unit || !awaiting_shed_unit(world, job, plot->kind)) return -1;
        /* An assigned worker can take one unit at pickup, even though the job
           currently references the entire stack. Account for that pending unit. */
        ++claims;
    }
    return found && (!own_binding || found_target) ? claims : -1;
}

static bool available_supply(Byte *world, const Byte *shed, const SupplyPlot *plot, ShedSupply *source) {
    if (source->stack == UINT64_MAX) return false;
    Byte *supply = NativeResolveSeedObject(world, &source->stack);
    if (!supply || supply[0x6c] || supply[0x70] || READ(uint64_t, supply, 0x98) != source->shed) return false;
    const uint32_t object_kind = READ(uint32_t, supply, 0x40);
    int32_t quantity = 1;
    if (object_kind == Stack) {
        if (READ(uint32_t, supply, 0x238) != plot->kind) return false;
        quantity = READ(int32_t, supply, 0x23c);
    } else if (!is_fertilizer(plot->kind) || object_kind != plot->kind) {
        return false;
    }
    if (quantity <= 0) return false;
    if (source->stack == plot->worker_material || NativeFindSeedMaterialJob(world + 0xe8, supply) != -1) {
        if (object_kind != Stack) return false;
        const int32_t claims = shed_binding_claims(world, plot, source->stack);
        if (claims < 0 || claims >= quantity) return false;
        quantity -= claims;
    }
    const uint32_t machine_units = ShedAutomationUnits(world, shed, supply, plot->kind);
    if (machine_units < (uint32_t)quantity) quantity = (int32_t)machine_units;
    if (!quantity || !SprinklerStockAvailable(world, source->stack, plot->x, plot->y, plot->kind, quantity)) return false;
    source->object = supply;
    source->quantity = quantity;
    return true;
}

static int32_t shed_slot_count(void) {
    if (!ObjectDefinitions || ObjectDefinitionCount <= Shed) return 0;
    const int32_t count = READ(int32_t, ObjectDefinitions, Shed * 0x198 + 0x7c);
    return count > 0 && count <= MaximumShedSlots ? count : 0;
}

static const Byte *stocked_shed(Byte *world, const uint64_t *room, const ShedSupply *source, int32_t max_slots) {
    const Byte *shed = resolve_shed(world, room, source->shed);
    if (!shed) return NULL;
    for (int32_t slot = 0; slot < max_slots; ++slot) {
        if (READ(uint64_t, shed, 0xd8 + slot * 8) == source->stack) return shed;
    }
    return NULL;
}

static bool refresh_supply(Byte *world, const SupplyPlot *plot, ShedSupply *source, int32_t max_slots) {
    const Byte *shed = stocked_shed(world, &plot->room, source, max_slots);
    return shed && available_supply(world, shed, plot, source);
}

static bool make_supply_plot(Byte *world, int32_t x, int32_t y, uint32_t kind,
                             const Byte *job, SupplyPlot *plot) {
    if (!world || x < 0 || y < 0 || x >= READ(int32_t, world, 0x60) || y >= READ(int32_t, world, 0x64)) return false;
    const Byte *room = NativeFindRoom(world, x, y);
    if (!room || room[0xc2]) return false;
    *plot = (SupplyPlot){READ(uint64_t, room, 0x30), job ? READ(uint64_t, job, 0xc0) : UINT64_MAX,
                         x, y, kind, job ? READ(int32_t, job, 0x18) : -1};
    return true;
}

bool CanUseIdleShedBinding(Byte *world, const Byte *job) {
    if (!job || NativeSprinklerPriorityOpcode != 0xe9) return false;
    const uint32_t kind = READ(uint32_t, job, 0x4c);
    SupplyPlot plot;
    if (READ(int32_t, job, 0x18) < 0 || !idle_install_job(job, kind) ||
        !make_supply_plot(world, READ(int32_t, job, 0x24), READ(int32_t, job, 0x28), kind, job, &plot) ||
        plot.worker_material == UINT64_MAX) return false;
    const Byte *object = NativeResolveSeedObject(world, &plot.worker_material);
    if (!object || READ(uint64_t, object, 0x38) != plot.worker_material ||
        object[0x6c] || object[0x70] || READ(uint32_t, object, 0x40) != Stack ||
        READ(uint32_t, object, 0x238) != kind || READ(int32_t, object, 0x23c) <= 0) return false;
    const ShedSupply source = {.shed = READ(uint64_t, object, 0x98), .stack = plot.worker_material};
    const int32_t max_slots = shed_slot_count();
    if (!stocked_shed(world, &plot.room, &source, max_slots)) {
        /* The native worker's advisory stack may be in another shed. Only
           FindPriorityFertilizerStock can select stock to spend, in this room. */
        return ShedManualPolicyActive(kind) && stocked_shed(world, NULL, &source, max_slots);
    }
    const int32_t claims = shed_binding_claims(world, &plot, source.stack);
    return claims >= 0 && claims < READ(int32_t, object, 0x23c);
}

static bool prefer_reserved_supply(Byte *world, const SupplyPlot *plot, int32_t max_slots, ShedSupply *result) {
    const uint64_t preferred = ReservedSprinklerStock(world, plot->x, plot->y, plot->kind);
    if (!preferred || preferred == UINT64_MAX) return false;
    const Byte *object = NativeResolveSeedObject(world, &preferred);
    if (!object) return false;
    ShedSupply source = {.shed = READ(uint64_t, object, 0x98), .stack = preferred};
    if (!refresh_supply(world, plot, &source, max_slots)) return false;
    *result = source;
    return true;
}

static bool find_supply(Byte *world, const SupplyPlot *plot, ShedSupply *result) {
    const int32_t max_slots = shed_slot_count();
    if (!max_slots) return false;
    if (prefer_reserved_supply(world, plot, max_slots, result)) return true;
    StockVector objects = {0};
    NativeCollectObjects(world, &plot->room, &objects, Shed);
    const uint64_t *handles = objects.items;
    bool found = false;
    if (handles && objects.count > 0 && objects.count <= objects.capacity) {
        for (int32_t i = 0; i < objects.count && !found; ++i) {
            const Byte *shed = resolve_shed(world, &plot->room, handles[i]);
            if (!shed) continue;
            for (int32_t slot = 0; slot < max_slots; ++slot) {
                ShedSupply source = {.shed = handles[i], .stack = READ(uint64_t, shed, 0xd8 + slot * 8)};
                if (!available_supply(world, shed, plot, &source)) continue;
                *result = source;
                found = true;
                break;
            }
        }
    }
    if (objects.items) NativeFreeSeedVector(objects.items);
    return found;
}

static SupplyPlot seed_supply(const ReplantIntent *plot, const SprinklerSeedSite *site) {
    return (SupplyPlot){plot->room_handle, site->assigned_material, site->x, site->y, plot->species,
                        site->planting_job};
}

bool GetFertilizerDispatchStock(Byte *world, const Byte *job, uint64_t *stock, int32_t *quantity) {
    if (!job) return false;
    const uint32_t kind = READ(uint32_t, job, 0x4c);
    SupplyPlot plot;
    ShedSupply source;
    if (!is_fertilizer(kind) || !idle_install_job(job, kind) ||
        !make_supply_plot(world, READ(int32_t, job, 0x24), READ(int32_t, job, 0x28), kind, job, &plot) ||
        !find_supply(world, &plot, &source)) return false;
    *stock = source.stack;
    *quantity = source.quantity;
    return true;
}

static const Byte *find_install_job(Byte *world, int32_t x, int32_t y, uint32_t kind, int32_t id) {
    const StockVector *const *tiles = READ(const StockVector *const *, world, 0x1a0);
    if (!tiles) return NULL;
    const StockVector *bucket = tiles[(size_t)y * READ(int32_t, world, 0x60) + x];
    if (!bucket || !bucket->items || bucket->count <= 0 || bucket->count > bucket->capacity) return NULL;
    const Byte *const *jobs = bucket->items;
    for (int32_t i = 0; i < bucket->count; ++i) {
        const Byte *job = jobs[i];
        if (job && READ(int32_t, job, 0x18) == id && READ(int32_t, job, 0x24) == x &&
            READ(int32_t, job, 0x28) == y && idle_install_job(job, kind)) return job;
    }
    return NULL;
}

Byte *FindPriorityFertilizerStock(Byte *world, const Byte *sprinkler, uint32_t kind, const Byte *crop,
                                int32_t job_id) {
    const Byte *target = crop ? crop : sprinkler;
    if (!world || !target || !is_fertilizer(kind)) return NULL;
    const float fx = READ(float, target, 0x48), fy = READ(float, target, 0x4c);
    if (!(fx >= 0 && fy >= 0 && fx < (float)READ(int32_t, world, 0x60) &&
          fy < (float)READ(int32_t, world, 0x64))) return NULL;
    const int32_t x = (int32_t)fx, y = (int32_t)fy;
    const Byte *job = job_id < 0 ? NULL : find_install_job(world, x, y, kind, job_id);
    if (job_id >= 0 && !job) return NULL;
    SupplyPlot plot;
    ShedSupply source;
    return make_supply_plot(world, x, y, kind, job, &plot) && find_supply(world, &plot, &source)
        ? source.object : NULL;
}

int ShouldDeferSeedPlot(Byte *world, const ReplantIntent *plot) {
    if (NativeSprinklerSeedingOpcode != 0xf8 || !world || !world[0x46a8]) return 0;
    // Shared priority budgets native queued jobs, including new pending intents.
    if (NativeSprinklerPriorityOpcode == 0xe9) return 0;
    const double now = READ(double, world, 0x80);
    if (!(now >= 0 && now < (UINT32_MAX >> REPLANT_SEED_TIME_SHIFT) - 1440)) return 0;
    const int minutes = NativeSprinklerCadenceOpcode == 0xf8 ? ReadSeedSprinklerInterval() : 0;
    const int period = ValidFarmInterval((uint32_t)minutes) ? minutes : StockSprinklerInterval;
    const int minute = (int)now;
    const int phase = SprinklerPhase(minute, period);
    /* Allow the sprinkler's update to run during the opening minutes of its cycle. */
    if (phase >= 2 && phase < SprinklerActiveMinutes(period)) return 0;
    const uint32_t due = (uint32_t)(phase < 2 ? minute - phase : minute + period - phase);
    if ((plot->reserved & REPLANT_SEED_WAIT) && due != (plot->reserved >> REPLANT_SEED_TIME_SHIFT)) return 0;

    const Byte *sprinkler = FindNearbySprinkler(world, plot->x, plot->y);
    if (!sprinkler || !sprinkler[0x1e8] || (phase < 2 && sprinkler[0x250])) return 0;
    SprinklerSeedSite site;
    if (!replant_pending_seed_site(world, plot, &site, UINT64_MAX) || site.planting_job >= 0) return 0;
    ShedSupply source;
    const SupplyPlot supply = seed_supply(plot, &site);
    if (!find_supply(world, &supply, &source)) return 0;
    return replant_pending_wait_for_seed(world, plot, due);
}

static bool same_plot(const ReplantIntent *first, const ReplantIntent *second) {
    return first->old_plant_handle == second->old_plant_handle && first->room_handle == second->room_handle &&
           first->species == second->species;
}

static bool read_seed_plan(Byte *world, int32_t x, int32_t y, ReplantIntent *plot) {
    if (world[0x46a8] && replant_pending_peek(world, x, y, plot)) return true;
    return replant_native_seed_plan(world, x, y, plot) != 0;
}

bool GetSeedDispatchStock(Byte *world, const Byte *job, uint64_t *stock, int32_t *quantity) {
    if (NativeSprinklerSeedingOpcode != 0xf8 || !world || !job ||
        !idle_install_job(job, READ(uint32_t, job, 0x4c))) return false;
    const int32_t x = READ(int32_t, job, 0x24), y = READ(int32_t, job, 0x28);
    const int32_t job_id = READ(int32_t, job, 0x18);
    ReplantIntent plot;
    SprinklerSeedSite site;
    if (job_id < 0 || !read_seed_plan(world, x, y, &plot) ||
        plot.species != READ(uint32_t, job, 0x4c) ||
        !replant_pending_seed_site(world, &plot, &site, UINT64_MAX) ||
        site.planting_job != job_id || site.x != x || site.y != y) return false;
    ShedSupply source;
    const SupplyPlot supply = seed_supply(&plot, &site);
    if (!find_supply(world, &supply, &source)) return false;
    *stock = source.stack;
    *quantity = source.quantity;
    return true;
}

static bool matches_new_plant(const Byte *object, const ReplantIntent *plot) {
    if (!object || READ(uint32_t, object, 0x40) != plot->species || object[0x6c] || object[0x70]) return false;
    const float x = READ(float, object, 0x48), y = READ(float, object, 0x4c);
    return x >= (float)plot->x && x < (float)plot->x + 1.0f &&
           y >= (float)plot->y && y < (float)plot->y + 1.0f;
}

static bool can_serve_seed_job(Byte *world, const ReplantIntent *plot, const SprinklerSeedSite *site) {
    return NativeSprinklerPriorityOpcode != 0xe9 || site->planting_job < 0 ||
           find_install_job(world, site->x, site->y, plot->species, site->planting_job);
}

static Byte *plant_seed(Byte *world, int32_t x, int32_t y, uint64_t harvested) {
    ReplantIntent plot;
    if (!read_seed_plan(world, x, y, &plot) ||
        (harvested != UINT64_MAX && plot.old_plant_handle != harvested)) return NULL;
    SprinklerSeedSite site;
    if (!replant_pending_seed_site(world, &plot, &site, UINT64_MAX) ||
        !can_serve_seed_job(world, &plot, &site)) return NULL;
    if (plot.old_plant_handle == UINT64_MAX && site.planting_job < 0) return NULL;
    ShedSupply source;
    const SupplyPlot supply = seed_supply(&plot, &site);
    /* Keep the farmer's selected stack available to its other jobs and in-flight delivery. */
    if (!find_supply(world, &supply, &source)) return NULL;

    const float orientation[2] = {0.0f, 1.0f};
    uint64_t created = UINT64_MAX;
    NativePlaceSeedPlant(world + 0xe4, &created, site.x, site.y, orientation, plot.species, false);
    Byte *plant = NativeResolveSeedObject(world, &created);
    if (!plant) return NULL;

    SprinklerSeedSite current_site;
    ReplantIntent current_plot;
    const MarkInstalled *vtable = READ(const MarkInstalled *, plant, 0);
    /* Native creation may already have registered this handle as an installed resident. */
    if (!matches_new_plant(plant, &plot) || !vtable || !vtable[0xb0 / 8] ||
        !refresh_supply(world, &supply, &source, shed_slot_count()) ||
        !read_seed_plan(world, x, y, &current_plot) || !same_plot(&plot, &current_plot) ||
        !replant_pending_seed_site(world, &plot, &current_site, created) || current_site.planting_job != site.planting_job ||
        current_site.assigned_material != site.assigned_material || !can_serve_seed_job(world, &plot, &current_site)) {
        NativeRemoveSeedObject(world, &created);
        return NULL;
    }

    vtable[0xb0 / 8](plant);
    NativeFinishSeedPlant(plant);
    plant = NativeResolveSeedObject(world, &created);
    if (!matches_new_plant(plant, &plot) || !plant[0x1e8] ||
        !refresh_supply(world, &supply, &source, shed_slot_count())) {
        if (plant) NativeRemoveSeedObject(world, &created);
        return NULL;
    }
    NativeChangeSeedStack(source.object, -1);
    FinishSprinklerReservation(world, site.x, site.y, plot.species);
    if (site.planting_job >= 0) NativeCancelSeedJob(world + 0xe8, site.planting_job);
    /* The original ledger confirms this installed plant before retiring its intent. */
    return plant;
}

Byte *SeedHarvestedPlot(Byte *world, int32_t x, int32_t y, uint64_t harvested) {
    return plant_seed(world, x, y, harvested);
}

void SeedSprinklerArea(Byte *sprinkler) {
    Byte *world = Game ? READ(Byte *, Game, 0x198) : NULL;
    if (!world) return;
    StockVector area = {0};
    NativeWateringArea(sprinkler, &area);
    const WetTile *tiles = area.items;
    if (tiles && area.count > 0 && area.count <= area.capacity) {
        for (int32_t i = 0; i < area.count; ++i) plant_seed(world, tiles[i].x, tiles[i].y, UINT64_MAX);
    }
    if (area.items) NativeFreeSeedVector(area.items);
}
