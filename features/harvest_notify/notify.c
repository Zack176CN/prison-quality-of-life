/* Keep the native start and completion methods; only notify for the two machines. */
#include <stdbool.h>
#include <stdint.h>

typedef uint8_t Byte;

typedef struct {
    int32_t x;
    int32_t y;
    uint32_t species;
} HarvestedPlot;

extern Byte *const Game;
extern void NativeStartCropHarvest(Byte *crop, uint32_t source);
extern void NativeCompleteCropHarvest(Byte *crop);
extern void BeginHarvestedPlot(Byte *world, uint64_t old_handle);
extern int IsMachineHarvestActive(Byte *world, uint64_t old_handle);
extern void FinishHarvestedPlot(Byte *world, uint64_t old_handle, int32_t x, int32_t y,
                                 uint32_t species, int harvested);

#define READ(type, object, offset) (*(type const *)((object) + (offset)))

static Byte *current_world(void) {
    return Game ? READ(Byte *, Game, 0x198) : 0;
}

static bool harvest_plot(const Byte *world, const Byte *crop, HarvestedPlot *plot) {
    const uint32_t species = READ(uint32_t, crop, 0x40);
    if ((species - 0x175u > 3 && species - 0x17au > 6) || !crop[0x1e8] || crop[0x6c] || crop[0x70] ||
        READ(uint64_t, crop, 0x98) != UINT64_MAX) return false;
    const float x = READ(float, crop, 0x48), y = READ(float, crop, 0x4c);
    if (!(x >= 0 && y >= 0 && x < (float)READ(int32_t, world, 0x60) &&
          y < (float)READ(int32_t, world, 0x64))) return false;
    *plot = (HarvestedPlot){(int32_t)x, (int32_t)y, species};
    return true;
}

void StartMachineHarvest(Byte *crop, uint32_t source) {
    Byte *world = current_world();
    const uint64_t old_handle = READ(uint64_t, crop, 0x38);
    HarvestedPlot plot;
    const bool tracked = world && (uint32_t)old_handle != UINT32_MAX && (old_handle >> 32) <= INT32_MAX &&
                         harvest_plot(world, crop, &plot);
    if (tracked) BeginHarvestedPlot(world, old_handle);
    NativeStartCropHarvest(crop, source);
    if (tracked && READ(int32_t, crop, 0x278) <= 0)
        FinishHarvestedPlot(world, old_handle, plot.x, plot.y, plot.species, 0);
}

void CompleteAndNotifyHarvest(Byte *crop) {
    Byte *world = current_world();
    const uint64_t old_handle = READ(uint64_t, crop, 0x38);
    const bool tracked = world && IsMachineHarvestActive(world, old_handle);
    HarvestedPlot plot = {0};
    const bool harvested = tracked && harvest_plot(world, crop, &plot);
    /* This native call is reached after the crop's harvest countdown expires. */
    NativeCompleteCropHarvest(crop);
    if (tracked) FinishHarvestedPlot(world, old_handle, plot.x, plot.y, plot.species, harvested);
}
