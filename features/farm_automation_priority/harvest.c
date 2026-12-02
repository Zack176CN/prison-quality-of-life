#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../farm_automation_interval/cadence.h"

typedef uint8_t Byte;
typedef struct {
    uint64_t handle;
    uint64_t device;
    double deadline;
    uint32_t minute;
} HarvestWait;

typedef struct {
    const Byte *world;
    const Byte *crop;
    uint64_t device;
    double due;
    bool exactDevice;
} HarvestProbe;

typedef struct {
    const Byte *world;
    HarvestWait *waits;
    HarvestProbe *probe;
    double lastTime;
    uint64_t *mobileDevices;
    uint32_t capacity;
    uint32_t mobileCapacity;
    uint32_t mobileCount;
    uint32_t mobileMinute;
} HarvestWaitState;

_Static_assert(sizeof(HarvestWaitState) == 56, "native writable state allocation");

extern HarvestWaitState HarvestWaits;
extern Byte *const Game;
extern const float WorkingDamageLimit;
extern const Byte *const ObjectDefinitions;
extern const int32_t ObjectDefinitionCount;
extern const Byte WorldObjectType;
extern const Byte HarvesterInterfaceType;
extern const uint8_t FarmAutomationHookOpcode;
extern int32_t ReadFarmAutomationInterval(void);
extern void *AllocateHarvestState(size_t size);
extern void FreeHarvestState(void *pointer);
extern void NativeUpdateCropStage(Byte *crop);
extern bool NativeFindCoveringHarvester(const Byte *crop);
extern Byte *NativeFindRoom(const Byte *world, const uint64_t *handle);
extern Byte *NativeFindRoomAt(const Byte *world, int32_t x, int32_t y);
extern bool NativeRoomAllowsMachine(const Byte *room, uint32_t kind);
extern const Byte *NativeFindWorldObject(const Byte *world, const uint64_t *handle);
extern const Byte *NativeGetObjectShape(const Byte *shapeGroup, uint32_t shape);
extern const void *NativeDynamicCast(const Byte *object, int32_t displacement, const Byte *from, const Byte *to, int32_t reference);
extern Byte *NativeFindCropJobs(void *index, uint32_t cropId);
extern int32_t NativeEnqueueHarvest(void *jobs, const uint64_t *handle);
extern void NativeHarvestCrop(Byte *crop, uint32_t source);

#define READ(type, base, offset) (*(type const *)((base) + (offset)))

enum {
    FirstVegetable = 0x175,
    LastVegetable = 0x178,
    FirstFruitTree = 0x17a,
    FirstFarmCrop = 0x17e,
    LastFarmCrop = 0x180,
    Harvester = 0x1ab,
    Scythe = 0x1ac,
    HarvestCropJob = 0x18,
    Mature = 4,
};

static Byte *current_world(void) {
    return Game ? READ(Byte *, Game, 0x198) : NULL;
}

static bool harvestable(const Byte *crop) {
    const uint32_t kind = READ(uint32_t, crop, 0x40);
    const float *plant = READ(float *, crop, 0x268);
    return ((kind >= FirstVegetable && kind <= LastVegetable) ||
            (kind >= FirstFruitTree && kind <= LastFarmCrop)) && !READ(Byte, crop, 0x275) &&
           READ(Byte, crop, 0x1e8) == 1 && !READ(Byte, crop, 0x6c) && !READ(Byte, crop, 0x70) &&
           plant && READ(float, crop, 0x244) >= plant[0] + plant[1];
}

static uint64_t handle_of(const Byte *object) {
    return READ(uint64_t, object, 0x38);
}

static bool has_harvest_job(Byte *world, const Byte *crop) {
    const uint64_t handle = handle_of(crop);
    const Byte *jobs = NativeFindCropJobs(world + 0x1d8, (uint32_t)handle);
    if (!jobs) return false;
    Byte *const *entries = READ(Byte **, jobs, 0);
    const int32_t count = READ(int32_t, jobs, 0x0c);
    for (int32_t i = 0; i < count; ++i) {
        const Byte *job = entries[i];
        if (job && READ(uint32_t, job, 0x20) == HarvestCropJob && READ(uint64_t, job, 0xc0) == handle)
            return true;
    }
    return false;
}

static HarvestWait *wait_for(const Byte *world, const Byte *crop, double now) {
    HarvestWaitState *state = &HarvestWaits;
    if (state->world != world || now < state->lastTime) {
        if (state->waits) FreeHarvestState(state->waits);
        state->waits = NULL;
        state->capacity = 0;
        state->mobileMinute = UINT32_MAX;
        state->world = world;
    }
    state->lastTime = now;
    const uint64_t handle = handle_of(crop);
    const uint32_t slot = (uint32_t)(handle >> 32);
    if ((uint32_t)handle == UINT32_MAX || slot >= (uint32_t)READ(int32_t, world, 0x44b4)) return NULL;
    if (slot >= state->capacity) {
        uint32_t capacity = state->capacity ? state->capacity : 64;
        while (capacity <= slot && capacity <= UINT32_MAX / 2) capacity *= 2;
        if (capacity <= slot) return NULL;
        HarvestWait *waits = AllocateHarvestState(sizeof(*waits) * capacity);
        if (!waits) return NULL;
        for (uint32_t i = 0; i < state->capacity; ++i) waits[i] = state->waits[i];
        for (uint32_t i = state->capacity; i < capacity; ++i) waits[i] = (HarvestWait){.device = UINT64_MAX};
        if (state->waits) FreeHarvestState(state->waits);
        state->waits = waits;
        state->capacity = capacity;
    }
    HarvestWait *wait = &state->waits[slot];
    if (wait->handle != handle) {
        *wait = (HarvestWait){.handle = handle, .device = UINT64_MAX, .minute = UINT32_MAX};
    }
    return wait;
}

static bool has_required_rooms(const Byte *world, const Byte *device, uint32_t kind) {
    const Byte *room;
    if (kind == Harvester) {
        room = NativeFindRoom(world, (const uint64_t *)(device + 0x278));
        if (!room || !NativeRoomAllowsMachine(room, kind)) return false;
        room = NativeFindRoom(world, (const uint64_t *)(device + 0x270));
    } else {
        room = NativeFindRoomAt(world, (int32_t)READ(float, device, 0x48), (int32_t)READ(float, device, 0x4c));
    }
    return room && NativeRoomAllowsMachine(room, kind);
}

bool CheckHarvestMachine(const Byte *device) {
    HarvestProbe *probe = HarvestWaits.probe;
    if (!probe) return true;
    const uint32_t kind = READ(uint32_t, device, 0x40);
    const uint64_t handle = handle_of(device);
    if ((probe->exactDevice && handle != probe->device) ||
        (kind != Harvester && kind != Scythe) || !READ(Byte, device, 0x1e8) || !READ(Byte, device, 0x239) ||
        READ(Byte, device, 0x6c) || READ(Byte, device, 0x70) || READ(uint32_t, device, 0xa8) ||
        !(READ(float, device, 0x68) <= WorkingDamageLimit)) return false;

    const bool scythe = kind == Scythe;
    const uint32_t cropKind = READ(uint32_t, probe->crop, 0x40);
    if ((scythe && cropKind >= FirstFruitTree && cropKind < FirstFarmCrop) ||
        !has_required_rooms(probe->world, device, kind)) return false;

    const double now = READ(double, probe->world, 0x80);
    const float elapsedAnimation = READ(float, device, scythe ? 0x25c : 0x264);
    bool active = elapsedAnimation >= 0;
    if (scythe) {
        active = active && !READ(Byte, device, 0x260);
    } else if (active) {
        const float dx = READ(float, probe->crop, 0x48) - READ(float, device, 0x48);
        const float dy = READ(float, probe->crop, 0x4c) - READ(float, device, 0x4c);
        active = !READ(Byte, device, 0x284) &&
                 dx * READ(float, device, 0x54) + dy * READ(float, device, 0x58) >= -0.5f;
    }
    const double last = READ(float, device, scythe ? 0x258 : 0x260);
    if (last > now || !(last >= -3.5e38)) return false;
    const int32_t minutes = FarmAutomationHookOpcode == 0xf8 ? ReadFarmAutomationInterval() : 0;
    const double start = last + (ValidFarmInterval((uint32_t)minutes) ? minutes : 360);
    probe->device = handle;
    probe->due = active || start < now ? now : start;
    return true;
}

static void refresh_mobile_devices(const Byte *world, uint32_t minute) {
    HarvestWaitState *state = &HarvestWaits;
    if (state->mobileMinute == minute) return;
    state->mobileMinute = minute;
    state->mobileCount = 0;
    const int32_t slots = READ(int32_t, world, 0x44b4);
    Byte *const *objects = READ(Byte **, world, 0x44b8);
    const Byte *active = READ(Byte *, world, 0x44c0);
    for (int32_t slot = 0; active && objects && slot < slots; ++slot) {
        const Byte *device = active[slot] ? objects[slot] : NULL;
        if (!device || READ(uint32_t, device, 0x40) != Harvester) continue;
        if (state->mobileCount == state->mobileCapacity) {
            if (state->mobileCapacity > UINT32_MAX / 2) return;
            const uint32_t capacity = state->mobileCapacity ? state->mobileCapacity * 2 : 8;
            uint64_t *devices = AllocateHarvestState(capacity * sizeof(*devices));
            if (!devices) return;
            for (uint32_t i = 0; i < state->mobileCount; ++i) devices[i] = state->mobileDevices[i];
            if (state->mobileDevices) FreeHarvestState(state->mobileDevices);
            state->mobileDevices = devices;
            state->mobileCapacity = capacity;
        }
        state->mobileDevices[state->mobileCount++] = handle_of(device);
    }
}

static bool mobile_covers(const Byte *device, uint64_t room, const Byte *crop, float x, float y) {
    if (!device || READ(uint32_t, device, 0x40) != Harvester ||
        (READ(uint64_t, device, 0x270) != room && READ(uint64_t, device, 0x278) != room) ||
        !CheckHarvestMachine(device)) return false;

    const uint32_t kind = READ(uint32_t, crop, 0x40);
    if (!ObjectDefinitions || kind >= (uint32_t)ObjectDefinitionCount) return false;
    const Byte *definition = ObjectDefinitions + kind * 0x198;
    float width = READ(int32_t, definition, 0x40), height = READ(int32_t, definition, 0x44);
    if (width != height) {
        const int32_t group = READ(int32_t, definition, 0x130);
        const Byte *groupDefinitions = group < 0 ? Game + 0x730 : READ(Byte **, Game, 0x7b0)[group];
        const Byte *shape = NativeGetObjectShape(groupDefinitions, READ(uint32_t, definition, 0xa4));
        const uint32_t orientation = READ(uint32_t, shape, 0x30);
        const float rotation = READ(float, crop, 0x54);
        if (orientation <= 0xb && (0xe87u & (1u << orientation)) &&
            (rotation > WorkingDamageLimit || rotation < -WorkingDamageLimit)) {
            const float priorWidth = width;
            width = height;
            height = priorWidth;
        }
    }
    typedef bool (*Coverage)(const void *, float, float, float, float);
    const void *mover = NativeDynamicCast(device, 0, &WorldObjectType, &HarvesterInterfaceType, 0);
    return mover && (**(Coverage *const *)mover)(mover, x - width * 0.5f, y - height * 0.5f, width, height);
}

static bool find_mobile_cover(const Byte *world, const Byte *crop, HarvestProbe *probe) {
    const float x = READ(float, crop, 0x48), y = READ(float, crop, 0x4c);
    const Byte *room = NativeFindRoomAt(world, (int32_t)x, (int32_t)y);
    if (!room) return false;
    const uint64_t roomHandle = READ(uint64_t, room, 0x30);
    if (probe->exactDevice) {
        return mobile_covers(NativeFindWorldObject(world, &probe->device), roomHandle, crop, x, y);
    }
    refresh_mobile_devices(world, (uint32_t)READ(double, world, 0x80));
    for (uint32_t i = 0; i < HarvestWaits.mobileCount; ++i) {
        const Byte *device = NativeFindWorldObject(world, &HarvestWaits.mobileDevices[i]);
        if (mobile_covers(device, roomHandle, crop, x, y)) return true;
    }
    return false;
}

static bool find_cover(const Byte *world, const Byte *crop, HarvestProbe *probe) {
    probe->world = world;
    probe->crop = crop;
    HarvestProbe *previous = HarvestWaits.probe;
    HarvestWaits.probe = probe;
    // Moving harvesters can be absent from the room's stationary object index.
    const bool covered = NativeFindCoveringHarvester(crop) || find_mobile_cover(world, crop, probe);
    HarvestWaits.probe = previous;
    return covered;
}

static bool reserve_cycle(const Byte *world, const Byte *crop, HarvestWait *wait, double now) {
    HarvestProbe probe = {0};
    if (!find_cover(world, crop, &probe)) return false;
    wait->device = probe.device;
    // The native scythe cuts in its first minute; a harvester moves up to ten tiles before returning.
    wait->deadline = probe.due + 8.0;
    wait->minute = (uint32_t)now;
    return true;
}

bool ReserveCropHarvest(const Byte *crop) {
    Byte *world = current_world();
    if (!world || !harvestable(crop)) return false;
    const double now = READ(double, world, 0x80);
    if (!(now >= 0 && now <= UINT32_MAX)) return false;
    HarvestWait *wait = wait_for(world, crop, now);
    if (!wait) return false;
    if (!has_harvest_job(world, crop) && reserve_cycle(world, crop, wait, now)) return true;
    wait->deadline = -1;
    wait->device = UINT64_MAX;
    return false;
}

void UpdateCropHarvest(Byte *crop) {
    const bool alreadyMature = READ(uint32_t, crop, 0x270) == Mature;
    NativeUpdateCropStage(crop);
    if (!alreadyMature || READ(uint32_t, crop, 0x270) != Mature || !harvestable(crop)) return;
    Byte *world = current_world();
    if (!world) return;
    const double now = READ(double, world, 0x80);
    if (!(now >= 0 && now <= UINT32_MAX)) return;
    HarvestWait *wait = wait_for(world, crop, now);
    if (!wait || wait->deadline < 0 || wait->minute == (uint32_t)now) return;
    wait->minute = (uint32_t)now;
    if (has_harvest_job(world, crop)) {
        wait->deadline = -1;
        wait->device = UINT64_MAX;
        return;
    }
    if (wait->device == UINT64_MAX) {
        // A mature crop loaded without a job may wait for an available machine.
        // Only an existing reservation can trigger a manual fallback.
        if (!reserve_cycle(world, crop, wait, now)) wait->deadline = -1;
        return;
    }
    HarvestProbe current = {.device = wait->device, .exactDevice = true};
    if (now < wait->deadline && find_cover(world, crop, &current) && current.due < wait->deadline) return;
    wait->deadline = -1;
    wait->device = UINT64_MAX;
    const uint64_t handle = handle_of(crop);
    NativeEnqueueHarvest(world + 0xe8, &handle);
}

void HarvestWithoutManualJob(Byte *crop, uint32_t source) {
    Byte *world = current_world();
    if (world && !has_harvest_job(world, crop)) NativeHarvestCrop(crop, source);
}
