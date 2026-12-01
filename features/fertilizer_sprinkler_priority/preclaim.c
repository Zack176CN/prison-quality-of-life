/* Keep an imminent same-policy automatic fertilizer plan available to a ready sprinkler. */
#include <stdbool.h>
#include <stdint.h>

typedef uint8_t Byte;

extern Byte *Game;
extern const Byte FarmPriorityWaterOpcode;
extern const Byte FarmAutomationHookOpcode;
extern int32_t ReadFarmAutomationInterval(void);
extern bool NativeCanDispatchFertilizer(void *queue, const Byte *job, const Byte *worker);
extern int32_t FindEquivalentFertilizerPlan(Byte *world, int32_t x, int32_t y, bool includeFresh);
extern Byte *FindWateredCrop(Byte *world, Byte *tile, int32_t x, int32_t y, bool requireWater);
extern const Byte *FindRoomAtTile(Byte *world, int32_t x, int32_t y);
extern bool GrowthStageAllowsFertilizing(const Byte *crop);
extern const Byte *ResolveObject(Byte *world, const void *handle);
extern const Byte *FindNearbySprinkler(Byte *world, int32_t x, int32_t y);
extern const Byte *FindShedStock(Byte *world, const Byte *sprinkler, uint32_t kind, const Byte *crop);

#define FIELD(type, ptr, offset) (*(type const *)((ptr) + (offset)))

enum {
    StockSprinklerInterval = 720, SprinklerAnchor = 360, MinutesPerHour = 60,
    BeforeCycleMinutes = 8, FirstCycleMinutes = 2,
    FertilizerInstall = 2, Workman = 0x68, Farmer = 0x173, Compost = 0x174, Premium = 0x1aa,
};

static bool waiting_for_pulse(Byte *world, const Byte *job, uint32_t kind) {
    const double now = FIELD(double, world, 0x80);
    if (!(now >= 0 && now < 2147483647.0)) return false;
    const int32_t hours = FarmAutomationHookOpcode == 0xf8 ? ReadFarmAutomationInterval() : 0;
    const int32_t interval = hours >= 2 && hours <= 24 ? hours * MinutesPerHour : StockSprinklerInterval;
    int32_t phase = ((int32_t)now - SprinklerAnchor) % interval;
    if (phase < 0) phase += interval;
    if (phase >= FirstCycleMinutes && phase < interval - BeforeCycleMinutes) return false;

    const int32_t x = FIELD(int32_t, job, 0x24), y = FIELD(int32_t, job, 0x28);
    const int32_t width = FIELD(int32_t, world, 0x60), height = FIELD(int32_t, world, 0x64);
    Byte *tiles = FIELD(Byte *, world, 0x48e8);
    if (!tiles || x < 0 || y < 0 || x >= width || y >= height) return false;
    Byte *tile = tiles + ((int64_t)y * width + x) * 0xe0;
    const Byte *crop = FindWateredCrop(world, tile, x, y, false);
    if (!crop || ResolveObject(world, crop + 0x248)) return false;
    const Byte *room = FindRoomAtTile(world, x, y);
    const Byte *plant = FIELD(Byte *, crop, 0x268);
    if (!room || room[0xc2] || !plant || FIELD(uint32_t, room, 0x38) != FIELD(uint32_t, plant, 0x28) ||
        !GrowthStageAllowsFertilizing(crop)) return false;
    if (phase >= interval - BeforeCycleMinutes &&
        !(FIELD(float, plant, 0) - FIELD(float, crop, 0x244) > 2.0f * (float)(interval - phase + 1))) return false;
    if (FindEquivalentFertilizerPlan(world, x, y, true) != FIELD(int32_t, job, 0x18)) return false;

    const Byte *sprinkler = FindNearbySprinkler(world, x, y);
    if (!sprinkler || (phase < FirstCycleMinutes && sprinkler[0x250])) return false;
    const Byte *stock = FindShedStock(world, sprinkler, kind, crop);
    if (!stock) return false;
    const uint32_t type = FIELD(uint32_t, stock, 0x40);
    return (type == 2 ? FIELD(uint32_t, stock, 0x238) : type) == kind;
}

bool CheckFertilizerDispatch(void *queue, const Byte *job, const Byte *worker) {
    if (!NativeCanDispatchFertilizer(queue, job, worker)) return false;
    if (FarmPriorityWaterOpcode != 0xe9 || !Game || FIELD(uint32_t, job, 0x20) != FertilizerInstall ||
        FIELD(uint16_t, job, 0x40) || job[0x43] || job[0x58] || FIELD(uint32_t, job, 0x5c)) return true;
    const uint32_t kind = FIELD(uint32_t, job, 0x4c), workerKind = FIELD(uint32_t, worker, 0x40);
    if ((kind != Compost && kind != Premium) || (workerKind != Workman && workerKind != Farmer)) return true;
    Byte *world = FIELD(Byte *, Game, 0x198);
    if (!world || (Byte *)queue != world + 0xe8) return true;
    const uint32_t policy = FIELD(uint32_t, world, 0x46b4);
    if (policy != (kind == Compost ? 1u : 2u)) return true;
    return !waiting_for_pulse(world, job, kind);
}
