/* Give a running collector its stock collection window before new farmer hauling. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t Byte;
typedef struct {
    uint64_t *items;
    int32_t capacity;
    int32_t count;
} Handles;
typedef struct {
    const Byte **items;
    int32_t capacity;
    int32_t count;
} Jobs;
typedef struct {
    uint64_t crop;
    uint64_t collector;
    double scheduled;
    float lastStart;
    uint32_t generation;
} CollectionAttempt;
enum { HistorySize = 1024 };
typedef struct {
    const Byte *world;
    double lastChecked;
    uint32_t generation;
    CollectionAttempt entries[HistorySize];
} AttemptHistory;

_Static_assert(sizeof(AttemptHistory) == 32792, "collector history size changed");

extern Byte *Game;
extern Byte *ResolveGatherObject(Byte *world, const uint64_t *handle);
extern const Byte *FindGatherRoom(Byte *world, int32_t x, int32_t y);
extern void CollectNearbyGatherers(Byte *world, int32_t x, int32_t y, float radius, Handles *items,
                                    int32_t type, bool duplicates);
extern void FreeGatherObjects(void *items);
extern const Jobs *IndexGatherJobs(const Byte *index, uint32_t uid);
extern void *AllocateGatherHistory(size_t size);
extern bool NativeCollectible(const Byte *crop);
extern bool NativeStoredGatherObject(const Byte *crop);
extern bool NativeGathererFull(const Byte *gatherer, uint32_t kind);
extern int32_t ReadCollectorPriorityInterval(void);
extern AttemptHistory *CollectorAttemptHistory;

#define GET(type, object, offset) (*(const type *)((object) + (offset)))

enum { Move = 3, Store = 5, Farmer = 0x173, Basic = 0x1a3, Advanced = 0x1a4 };

static bool UnclaimedHaul(const Byte *job) {
    const uint32_t kind = GET(uint32_t, job, 0x20);
    return (kind == Move || kind == Store) && !job[0x58] && !GET(uint32_t, job, 0x5c) &&
           GET(uint64_t, job, 0x78) == UINT64_MAX && GET(uint64_t, job, 0x80) == UINT64_MAX;
}

static bool ProtectedJob(const Byte *world, const Byte *crop) {
    const uint64_t handle = GET(uint64_t, crop, 0x38);
    const Jobs *jobs = IndexGatherJobs(world + 0x1d8, (uint32_t)handle);
    if (!jobs || !jobs->items) return false;
    for (int32_t i = 0; i < jobs->count && i < jobs->capacity; ++i) {
        const Byte *job = jobs->items[i];
        if (job && GET(uint64_t, job, 0xc0) == handle && !UnclaimedHaul(job)) return true;
    }
    return false;
}

bool CanGatherIdleCrop(const Byte *crop) {
    if (!NativeCollectible(crop)) return false;
    const Byte *world = Game ? GET(Byte *, Game, 0x198) : 0;
    return !world || !ProtectedJob(world, crop);
}

static bool WithinStockBox(int32_t x, int32_t y, const Byte *collector, float radius) {
    const float cx = (float)(int32_t)GET(float, collector, 0x48);
    const float cy = (float)(int32_t)GET(float, collector, 0x4c);
    return x >= (int32_t)(cx - radius) && x <= (int32_t)(cx + radius) &&
           y >= (int32_t)(cy - radius) && y <= (int32_t)(cy + radius);
}

static bool ReadyCollector(Byte *world, const Byte *candidate, const Byte *room,
                           const Byte *crop, int32_t x, int32_t y) {
    if (!candidate) return false;
    const uint32_t kind = GET(uint32_t, candidate, 0x40);
    if ((kind != Basic && kind != Advanced) || !candidate[0x1e8] || !candidate[0x239] ||
        candidate[0x6c] || candidate[0x70] || GET(float, candidate, 0x68) > 0.9f ||
        !WithinStockBox(x, y, candidate, kind == Basic ? 2.5f : 5.0f)) return false;
    return FindGatherRoom(world, (int32_t)GET(float, candidate, 0x48), (int32_t)GET(float, candidate, 0x4c)) == room &&
           !NativeGathererFull(candidate, GET(uint32_t, crop, 0x40));
}

static CollectionAttempt *HistoryAt(Byte *world, uint64_t crop, double now) {
    AttemptHistory *history = CollectorAttemptHistory;
    if (!history) {
        history = AllocateGatherHistory(sizeof(*history));
        if (!history) return 0;
        history->world = 0;
        history->lastChecked = 0;
        history->generation = 0;
        for (uint32_t i = 0; i < HistorySize; ++i) history->entries[i].generation = 0;
        CollectorAttemptHistory = history;
    }
    if (history->world != world || now + 1.0 < history->lastChecked) {
        history->world = world;
        ++history->generation;
    }
    history->lastChecked = now;
    const uint32_t hash = (uint32_t)crop * 0x9e3779b9U;
    const uint32_t index = (hash >> 22) ^ ((uint32_t)(crop >> 32) & (HistorySize - 1));
    CollectionAttempt *slot = &history->entries[index];
    if (slot->generation != history->generation || slot->crop == crop || !ResolveGatherObject(world, &slot->crop)) return slot;
    return 0;
}

static bool WaitingForFirstAttempt(const CollectionAttempt *attempt, const Byte *collector, double now) {
    if (now > attempt->scheduled + 7.0) return false;
    const float started = GET(float, collector, 0x250);
    const float cycle = GET(float, collector, 0x254);
    if (cycle >= 0.0f && cycle < 6.0f) return true;
    if (started > attempt->lastStart) return false;
    return now <= attempt->scheduled + 1.0;
}

bool DeferFarmerCropHaul(Byte *world, const Byte *job, const Byte *crop, const Byte *worker) {
    if (!world || !crop || GET(uint32_t, worker, 0x40) != Farmer || !UnclaimedHaul(job) ||
        GET(uint64_t, job, 0xc0) != GET(uint64_t, crop, 0x38) || crop[0x6c] || crop[0x6e] || crop[0x70] ||
        !NativeCollectible(crop) || NativeStoredGatherObject(crop) || ProtectedJob(world, crop)) return false;

    const float px = GET(float, crop, 0x48), py = GET(float, crop, 0x4c);
    const double now = GET(double, world, 0x80);
    if (!(px >= 0 && py >= 0 && px < (float)GET(int32_t, world, 0x60) && py < (float)GET(int32_t, world, 0x64) &&
          now >= 0 && now < 0x1p52)) return false;
    const int32_t x = (int32_t)px, y = (int32_t)py;
    const Byte *room = FindGatherRoom(world, x, y);
    if (!room || room[0xc2] || GET(uint32_t, room, 0x38) - 0x2d > 2) return false;

    const uint64_t cropId = GET(uint64_t, crop, 0x38);
    CollectionAttempt *attempt = HistoryAt(world, cropId, now);
    if (!attempt) return false;
    if (attempt->generation == CollectorAttemptHistory->generation && attempt->crop == cropId) {
        if (attempt->collector == UINT64_MAX) return false;
        const Byte *collector = ResolveGatherObject(world, &attempt->collector);
        if (ReadyCollector(world, collector, room, crop, x, y) && WaitingForFirstAttempt(attempt, collector, now)) return true;
        attempt->collector = UINT64_MAX;
        return false;
    }

    const int32_t hours = ReadCollectorPriorityInterval();
    const double interval = (hours >= 2 && hours <= 24 ? hours : 6) * 60.0;
    Handles nearby = {0};
    CollectNearbyGatherers(world, x, y, 5.0f, &nearby, -1, true);
    const Byte *selected = 0;
    double next = now + interval + 1.0;
    for (int32_t i = 0; nearby.items && i < nearby.count && i < nearby.capacity; ++i) {
        const Byte *candidate = ResolveGatherObject(world, &nearby.items[i]);
        if (!ReadyCollector(world, candidate, room, crop, x, y)) continue;
        const float cycle = GET(float, candidate, 0x254);
        const float started = GET(float, candidate, 0x250);
        if (!(started >= -1.0f && started <= now + 1.0)) continue;
        double due = cycle >= 0.0f && cycle < 6.0f ? now : started + interval;
        if (due < now) due = now;
        if (due < next) {
            selected = candidate;
            next = due;
        }
    }
    if (nearby.items) FreeGatherObjects(nearby.items);
    if (!selected) return false;
    *attempt = (CollectionAttempt){cropId, GET(uint64_t, selected, 0x38), next,
                                  GET(float, selected, 0x250), CollectorAttemptHistory->generation};
    return true;
}
