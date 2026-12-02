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
} SeedStock;

typedef void (*MarkInstalled)(Byte *plant);

extern Byte *const Game;
extern const Byte *const ObjectDefinitions;
extern const int32_t ObjectDefinitionCount;
extern void NativeWateringArea(Byte *sprinkler, StockVector *tiles);
extern void NativeCollectObjects(Byte *world, const uint64_t *room, StockVector *objects, uint32_t kind);
extern Byte *NativeFindRoom(Byte *world, int32_t x, int32_t y);
extern Byte *NativeResolveSeedObject(Byte *world, const uint64_t *handle);
extern int32_t NativeFindSeedMaterialJob(Byte *jobs, Byte *object);
extern void NativePlaceSeedPlant(Byte *construction, uint64_t *handle, int32_t x, int32_t y,
                                const float *orientation, uint32_t kind, bool sound);
extern void NativeFinishSeedPlant(Byte *plant);
extern void NativeRemoveSeedObject(Byte *world, const uint64_t *handle);
extern void NativeChangeSeedStack(Byte *stack, int32_t change);
extern void NativeCancelSeedJob(Byte *jobs, int32_t job);
extern void NativeFreeSeedVector(void *storage);
extern const Byte NativeSprinklerSeedingOpcode;
extern const Byte NativeSprinklerCadenceOpcode;
extern int ReadSeedSprinklerInterval(void);
extern const Byte *FindNearbySprinkler(const Byte *world, int32_t x, int32_t y);

enum { Stack = 2, Shed = 0x179, MaximumShedSlots = 34 };
#define READ(type, object, offset) (*(type const *)((object) + (offset)))

static Byte *matching_stack(Byte *world, const ReplantIntent *plot, SeedStock source) {
    Byte *shed = NativeResolveSeedObject(world, &source.shed);
    if (!shed || READ(uint32_t, shed, 0x40) != Shed || !shed[0x1e8] || shed[0x6c] || shed[0x70] ||
        READ(uint32_t, shed, 0xa8)) return NULL;
    const float x = READ(float, shed, 0x48), y = READ(float, shed, 0x4c);
    if (!(x >= 0 && y >= 0 && x < (float)READ(int32_t, world, 0x60) &&
          y < (float)READ(int32_t, world, 0x64))) return NULL;
    const Byte *room = NativeFindRoom(world, (int32_t)x, (int32_t)y);
    if (!room || room[0xc2] || READ(uint64_t, room, 0x30) != plot->room_handle) return NULL;
    Byte *stack = NativeResolveSeedObject(world, &source.stack);
    if (!stack || stack[0x6c] || stack[0x70] || READ(uint32_t, stack, 0x40) != Stack ||
        READ(uint64_t, stack, 0x98) != source.shed || READ(uint32_t, stack, 0x238) != plot->species ||
        READ(int32_t, stack, 0x23c) <= 0 || NativeFindSeedMaterialJob(world + 0xe8, stack) != -1) return NULL;
    return stack;
}

static bool find_seed(Byte *world, const ReplantIntent *plot, uint64_t assigned_material, SeedStock *result) {
    if (!ObjectDefinitions || ObjectDefinitionCount <= Shed) return false;
    const int32_t max_slots = READ(int32_t, ObjectDefinitions, Shed * 0x198 + 0x7c);
    if (max_slots <= 0 || max_slots > MaximumShedSlots) return false;
    StockVector objects = {0};
    NativeCollectObjects(world, &plot->room_handle, &objects, Shed);
    const uint64_t *handles = objects.items;
    bool found = false;
    if (handles && objects.count > 0 && objects.count <= objects.capacity) {
        for (int32_t i = 0; i < objects.count && !found; ++i) {
            const Byte *shed = NativeResolveSeedObject(world, &handles[i]);
            if (!shed || READ(uint32_t, shed, 0x40) != Shed) continue;
            for (int32_t slot = 0; slot < max_slots; ++slot) {
                const SeedStock source = { handles[i], READ(uint64_t, shed, 0xd8 + slot * 8) };
                if (source.stack == UINT64_MAX || source.stack == assigned_material ||
                    !matching_stack(world, plot, source)) continue;
                *result = source;
                found = true;
                break;
            }
        }
    }
    if (objects.items) NativeFreeSeedVector(objects.items);
    return found;
}

int ShouldDeferSeedPlot(Byte *world, const ReplantIntent *plot) {
    if (NativeSprinklerSeedingOpcode != 0xf8 || !world || !world[0x46a8]) return 0;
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
    SeedStock source;
    if (!find_seed(world, plot, site.assigned_material, &source)) return 0;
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

static bool matches_new_plant(const Byte *object, const ReplantIntent *plot) {
    if (!object || READ(uint32_t, object, 0x40) != plot->species || object[0x6c] || object[0x70]) return false;
    const float x = READ(float, object, 0x48), y = READ(float, object, 0x4c);
    return x >= (float)plot->x && x < (float)plot->x + 1.0f &&
           y >= (float)plot->y && y < (float)plot->y + 1.0f;
}

static Byte *plant_seed(Byte *world, int32_t x, int32_t y, uint64_t harvested) {
    ReplantIntent plot;
    if (!read_seed_plan(world, x, y, &plot) ||
        (harvested != UINT64_MAX && plot.old_plant_handle != harvested)) return NULL;
    SprinklerSeedSite site;
    if (!replant_pending_seed_site(world, &plot, &site, UINT64_MAX)) return NULL;
    if (plot.old_plant_handle == UINT64_MAX && site.planting_job < 0) return NULL;
    SeedStock source;
    /* Keep the farmer's selected stack available to its other jobs and in-flight delivery. */
    if (!find_seed(world, &plot, site.assigned_material, &source)) return NULL;

    const float orientation[2] = {0.0f, 1.0f};
    uint64_t created = UINT64_MAX;
    NativePlaceSeedPlant(world + 0xe4, &created, site.x, site.y, orientation, plot.species, false);
    Byte *plant = NativeResolveSeedObject(world, &created);
    if (!plant) return NULL;

    SprinklerSeedSite current_site;
    ReplantIntent current_plot;
    Byte *stack = matching_stack(world, &plot, source);
    const MarkInstalled *vtable = READ(const MarkInstalled *, plant, 0);
    /* Native creation may already have registered this handle as an installed resident. */
    if (!matches_new_plant(plant, &plot) || !vtable || !vtable[0xb0 / 8] || !stack ||
        !read_seed_plan(world, x, y, &current_plot) || !same_plot(&plot, &current_plot) ||
        !replant_pending_seed_site(world, &plot, &current_site, created) || current_site.planting_job != site.planting_job ||
        current_site.assigned_material != site.assigned_material) {
        NativeRemoveSeedObject(world, &created);
        return NULL;
    }

    vtable[0xb0 / 8](plant);
    NativeFinishSeedPlant(plant);
    plant = NativeResolveSeedObject(world, &created);
    if (!matches_new_plant(plant, &plot) || !plant[0x1e8]) {
        if (plant) NativeRemoveSeedObject(world, &created);
        return NULL;
    }
    NativeChangeSeedStack(stack, -1);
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
