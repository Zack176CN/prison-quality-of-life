/* Run one local sprinkler pass after a completed native machine harvest. */
#include <stddef.h>
#include <stdint.h>

#define ENABLE_SPRINKLER_SEED
#include "../plant_replant/pending.h"

typedef uint8_t Byte;
typedef struct {
    uint64_t stamp;
    uint64_t old_fertilizer;
    int32_t x, y;
    uint32_t next;
    uint8_t waits;
} HarvestedPlot;

typedef struct {
    Byte *world;
    HarvestedPlot *plots;
    size_t capacity;
    uint32_t first, last;
} HarvestSprinklerState;

_Static_assert(sizeof(HarvestSprinklerState) == 32, "native writable state layout");

extern HarvestSprinklerState HarvestSprinklers;
extern void *AllocateHarvestSprinklers(size_t bytes);
extern void FreeHarvestSprinklers(void *memory);
extern const Byte *ResolveHarvestObject(const Byte *world, const uint64_t *handle);
extern const Byte *FindReadySprinkler(const Byte *world, int32_t x, int32_t y);
extern Byte *SeedHarvestedPlot(Byte *world, int32_t x, int32_t y, uint64_t old_handle);
extern void NativeWaterCrop(Byte *crop);
extern void FertilizeTile(Byte *world, const Byte *sprinkler, int32_t x, int32_t y);
extern const Byte NativeSprinklerFertilizerOpcode;

#define READ(type, object, offset) (*(type const *)((object) + (offset)))
enum { CleanupAttempts = 4, SpraysPerUpdate = 32 };

void ResetHarvestedPlots(void *world) {
    HarvestSprinklerState *state = &HarvestSprinklers;
    if (state->world != world) return;
    if (state->plots) FreeHarvestSprinklers(state->plots);
    *state = (HarvestSprinklerState){0};
}

void BeginHarvestedPlot(Byte *world, uint64_t old_handle) {
    if (!world[0x46a8]) return;
    HarvestSprinklerState *state = &HarvestSprinklers;
    if (state->world != world) {
        ResetHarvestedPlots(state->world);
        state->world = world;
    }
    const int32_t count = READ(int32_t, world, 0x44b4);
    const size_t slot = old_handle >> 32;
    if (count <= 0 || slot >= (size_t)count) return;
    if (slot >= state->capacity) {
        size_t capacity = (size_t)count;
        if (capacity < state->capacity * 2) capacity = state->capacity * 2;
        HarvestedPlot *plots = AllocateHarvestSprinklers(capacity * sizeof(*plots));
        if (!plots) return;
        size_t index = 0;
        for (; index < state->capacity; ++index) plots[index] = state->plots[index];
        for (; index < capacity; ++index) plots[index] = (HarvestedPlot){0};
        if (state->plots) FreeHarvestSprinklers(state->plots);
        state->plots = plots;
        state->capacity = capacity;
    }
    if (state->plots[slot].waits) return;
    state->plots[slot].stamp = old_handle + 1;
}

int IsMachineHarvestActive(const Byte *world, uint64_t old_handle) {
    const HarvestSprinklerState *state = &HarvestSprinklers;
    const size_t slot = old_handle >> 32;
    return world == state->world && slot < state->capacity && state->plots[slot].stamp == old_handle + 1;
}

int IsMachineHarvestPending(const Byte *world, uint64_t old_handle) {
    return IsMachineHarvestActive(world, old_handle) && HarvestSprinklers.plots[old_handle >> 32].waits;
}

static void append(HarvestSprinklerState *state, uint32_t index) {
    state->plots[index - 1].next = 0;
    if (state->last) state->plots[state->last - 1].next = index;
    else state->first = index;
    state->last = index;
}

void FinishHarvestedPlot(Byte *world, uint64_t old_handle, int32_t x, int32_t y,
                        uint32_t species, int harvested) {
    if (!IsMachineHarvestActive(world, old_handle)) return;
    HarvestSprinklerState *state = &HarvestSprinklers;
    const uint32_t index = (uint32_t)(old_handle >> 32) + 1;
    HarvestedPlot *entry = &state->plots[index - 1];
    if (entry->waits) return;
    ReplantIntent plot;
    const Byte *old = harvested ? ResolveHarvestObject(world, &old_handle) : NULL;
    if (!harvested || !replant_pending_peek(world, x, y, &plot) ||
        plot.old_plant_handle != old_handle || plot.species != species ||
        (old && (!old[0x6c] || !old[0x260]))) {
        entry->stamp = 0;
        return;
    }
    entry->x = x;
    entry->y = y;
    entry->old_fertilizer = old ? READ(uint64_t, old, 0x248) : UINT64_MAX;
    entry->waits = CleanupAttempts;
    append(state, index);
}

static void spray_plot(Byte *world, const ReplantIntent *plot) {
    const Byte *sprinkler = FindReadySprinkler(world, plot->x, plot->y);
    Byte *plant = sprinkler && sprinkler[0x1e8]
        ? SeedHarvestedPlot(world, plot->x, plot->y, plot->old_plant_handle) : NULL;
    if (plant) {
        NativeWaterCrop(plant);
        if (NativeSprinklerFertilizerOpcode == 0xe9) FertilizeTile(world, sprinkler, plot->x, plot->y);
    }
    /* Keep the normal replant fallback if the machine could not do the work. */
    if (replant_pending_retry(world, plot) != REPLANT_RETAIN) replant_pending_cancel(world, plot->x, plot->y);
}

void RunPostHarvestSprinklers(Byte *world) {
    HarvestSprinklerState *state = &HarvestSprinklers;
    if (state->world != world || !state->first) return;
    const uint32_t last = state->last;
    for (unsigned count = 0; count < SpraysPerUpdate && state->first; ++count) {
        const uint32_t index = state->first;
        HarvestedPlot *entry = &state->plots[index - 1];
        state->first = entry->next;
        if (!state->first) state->last = 0;
        const uint64_t old_handle = entry->stamp - 1;
        ReplantIntent plot;
        if (replant_pending_peek(world, entry->x, entry->y, &plot) && plot.old_plant_handle == old_handle) {
            const Byte *old = ResolveHarvestObject(world, &old_handle);
            const Byte *fertilizer = NativeSprinklerFertilizerOpcode == 0xe9
                ? ResolveHarvestObject(world, &entry->old_fertilizer) : NULL;
            /* Stock finishes retiring the old crop and its dose in the object update. */
            if ((old && old[0x1e8]) || (fertilizer && fertilizer[0x1e8])) {
                if (--entry->waits) append(state, index);
                else entry->stamp = 0;
            } else {
                *entry = (HarvestedPlot){0};
                spray_plot(world, &plot);
            }
        } else {
            *entry = (HarvestedPlot){0};
        }
        if (index == last) break;
    }
}
