#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../cheat_area/batch.h"

typedef unsigned char Byte;
typedef int32_t (*FindShedSlot)(Byte *, uint32_t, uint32_t, uint32_t, uint32_t, int32_t);
typedef void (*DeviceUpdate)(Byte *, float);
typedef struct { const Byte **items; int32_t capacity, count; } Jobs;
typedef struct {
    union { char text[16]; const char *long_text; } value;
    uint64_t size, capacity;
} NativeString;
typedef struct {
    union { uint32_t text[4]; const uint32_t *long_text; } value;
    uint64_t size, capacity;
} WideText;

typedef struct { int32_t left, top, right, bottom; } Rectangle;
enum { ProtectedRegionCount = 16 };
typedef struct {
    const Byte *world;
    const Byte *grid;
    double enabled_at;
    Rectangle regions[ProtectedRegionCount];
    uint32_t count;
} ProtectionState;
_Static_assert(sizeof(ProtectionState) == 288, "protection state layout");

enum {
    ObtainItem = 8, RefillShed = 9, RunFarmDevice = 10, PreventWither = 11, ClearOutbound = 12, HireStaff = 15,
    Box = 1, Stack = 2, Deliveries = 0x0c, GarbageRoom = 0x0d, Exports = 0x1e,
    Garbage = 0xa1, Shed = 0x179, Recycling = 0x19c,
    Sprinkler = 0x18b, BasicCollector = 0x1a3, AdvancedCollector = 0x1a4,
    Harvester = 0x1ab, Scythe = 0x1ac,
    DefinitionLength = 0x198, MaximumShedSlots = 34,
    MaximumOrder = 5000, MaximumCrates = 512,
};

extern Byte *const Game;
extern const Byte *const ObjectDefinitions;
extern const int32_t ObjectDefinitionCount;
extern void WaitForPrisonUpdate(Byte *game);
extern Byte *FindRoomAtTile(Byte *world, int32_t x, int32_t y);
extern Byte *ResolveObject(Byte *world, const uint64_t *handle);
extern Byte *SpawnSupplyCrate(void *context, float x, float y, uint32_t kind, int32_t units);
extern void RemoveSupplyCrate(Byte *world, const uint64_t *handle);
extern bool PutShedStack(Byte *shed, const uint64_t *cargo, int32_t slot);
extern bool CanSprinklerWater(Byte *world, const Byte *device);
extern bool NativeCollectorFull(const Byte *device, uint32_t kind);
extern bool NativeRoomAllowsMachine(const Byte *room, uint32_t kind);
extern Byte *FindNativeRoom(Byte *world, const uint64_t *handle);
extern const Jobs *IndexObjectJobs(const Byte *index, uint32_t uid);
extern bool NativeCollectible(const Byte *object);
extern int32_t NativeExportPrice(const Byte *object);
extern void NoteExportedProduce(Byte *statistics, const Byte *object);
extern void AssignNativeText(NativeString *string, const char *text, size_t length);
extern void FreeString(NativeString *string);
extern const void *const LanguageLibrary;
extern const WideText *NativeTranslate(void *unused, const NativeString *key);
extern void AddTransaction(Byte *ledger, int32_t amount, const NativeString *name);
extern const char ExportTransactionName[];
extern const Byte NativeShedCapacityHook[];
extern const uint32_t ShedFertilizerCapacity, ShedFruitSeedCapacity, ShedCropSeedCapacity;
extern Byte *CheatForcedSprinkler;
extern ProtectionState CheatCropProtection;

#define GET(type, object, offset) (*(type const *)((object) + (offset)))
#define WRITE(type, object, offset) (*(type *)((object) + (offset)))

static Byte *current_world(void) {
    Byte *const game = Game;
    if (!game || game[0xe4f]) return NULL;
    Byte *const world = GET(Byte *, game, 0x198);
    if (game[0x3b80]) WaitForPrisonUpdate(game);
    if (game != Game || game[0xe4f] || world != GET(Byte *, game, 0x198) ||
        !world || !GET(const Byte *, world, 0x48e8)) return NULL;
    const int32_t width = GET(int32_t, world, 0x60), height = GET(int32_t, world, 0x64);
    return width > 0 && width <= 4096 && height > 0 && height <= 4096 ? world : NULL;
}

static const Byte *definition(uint32_t kind) {
    return ObjectDefinitions && ObjectDefinitionCount > 0 && kind < (uint32_t)ObjectDefinitionCount ?
           ObjectDefinitions + (size_t)kind * DefinitionLength : NULL;
}

static bool valid_handle(uint64_t handle) {
    return (uint32_t)handle != UINT32_MAX && (uint32_t)(handle >> 32) != UINT32_MAX;
}

static bool same_object(const Byte *object, uint64_t handle) {
    return object && GET(uint64_t, object, 0x38) == handle;
}

static bool usable(const Byte *object) {
    return object && !object[0x6c] && !object[0x70];
}

static bool actual_shed(const Byte *object) {
    return usable(object) && GET(uint32_t, object, 0x40) == Shed && object[0x1e8] &&
           GET(uint32_t, object, 0xa8) == 0 && valid_handle(GET(uint64_t, object, 0x38));
}

static bool same_tile(const Byte *world, int32_t x, int32_t y) {
    return x >= 0 && x < GET(int32_t, world, 0x60) && y >= 0 && y < GET(int32_t, world, 0x64);
}

static Rectangle bounds(const CheatRequest *request) {
    return (Rectangle){request->left, request->top, request->right, request->bottom};
}

static bool selected_area(const Byte *world, const CheatRequest *request) {
    return request->left <= request->right && request->top <= request->bottom &&
           same_tile(world, request->left, request->top) && same_tile(world, request->right, request->bottom);
}

static bool in_rectangle(const Byte *object, Rectangle region) {
    const float x = GET(float, object, 0x48), y = GET(float, object, 0x4c);
    return x >= (float)region.left && x < (float)(region.right + 1) &&
           y >= (float)region.top && y < (float)(region.bottom + 1);
}

static bool in_area(const Byte *object, const CheatRequest *request) {
    return in_rectangle(object, bounds(request));
}

static Byte *select_one(Byte *world, const CheatRequest *request, bool (*eligible)(const Byte *)) {
    if (valid_handle(request->target)) {
        Byte *object = ResolveObject(world, &request->target);
        return same_object(object, request->target) && eligible(object) ? object : NULL;
    }
    if (!selected_area(world, request)) return NULL;
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0 || count > 0x400000) return NULL;
    Byte *selected = NULL;
    for (int32_t slot = 0; slot < count; ++slot) {
        Byte *object = present[slot] ? objects[slot] : NULL;
        if (!object || GET(uint32_t, object, 0x3c) != (uint32_t)slot || !in_area(object, request) || !eligible(object))
            continue;
        if (selected) return NULL;
        selected = object;
    }
    return selected;
}

static bool delivery_tile(Byte *world, int32_t x, int32_t y) {
    Byte *const room = FindRoomAtTile(world, x, y);
    return room && !room[0xc2] && GET(uint32_t, room, 0x38) == Deliveries;
}

static bool find_deliveries(Byte *world, int32_t *x, int32_t *y) {
    if (same_tile(world, *x, *y) && delivery_tile(world, *x, *y)) return true;
    const int32_t width = GET(int32_t, world, 0x60), height = GET(int32_t, world, 0x64);
    for (*y = 0; *y < height; ++*y)
        for (*x = 0; *x < width; ++*x)
            if (delivery_tile(world, *x, *y)) return true;
    return false;
}

static bool crate_matches(const Byte *cargo, uint32_t kind, uint32_t units) {
    return usable(cargo) && GET(uint32_t, cargo, 0x40) == Stack && GET(uint32_t, cargo, 0x238) == kind &&
           GET(uint32_t, cargo, 0x23c) == units && valid_handle(GET(uint64_t, cargo, 0x38));
}

static int32_t delivery_stack_capacity(uint32_t kind, const Byte *product) {
    if (!product || kind <= Stack || kind == 0x13c) return 0;
    const int32_t capacity = GET(int32_t, product, 0x5c);
    /* Other single-unit types are spawned as world entities by the native factory. */
    if (capacity <= 0 || capacity > MaximumOrder || (capacity == 1 && (product[0x98] & 3) == 2)) return 0;
    return capacity;
}

static int32_t obtain_item(Byte *world, const CheatRequest *request) {
    const Byte *product = definition(request->kind);
    const int32_t capacity = delivery_stack_capacity(request->kind, product);
    const uint32_t amount = request->amount ? request->amount : request->mode == CheatPreview;
    if (!capacity || !amount || amount > MaximumOrder ||
        (amount + (uint32_t)capacity - 1) / (uint32_t)capacity > MaximumCrates) return -1;
    const bool stacked = (product[0x98] & 1) != 0 || capacity > 1;

    int32_t x = request->left, y = request->top;
    if (!find_deliveries(world, &x, &y)) return 0;
    if (request->mode == CheatPreview) return (int32_t)amount;
    uint32_t placed = 0;
    while (placed < amount) {
        const uint32_t remaining = amount - placed;
        const uint32_t units = remaining > (uint32_t)capacity ? (uint32_t)capacity : remaining;
        Byte *cargo = SpawnSupplyCrate(NULL, (float)x, (float)y, request->kind, (int32_t)units);
        const bool matches = stacked ? crate_matches(cargo, request->kind, units) :
            usable(cargo) && GET(uint32_t, cargo, 0x40) == Box && GET(uint32_t, cargo, 0x238) == request->kind &&
            valid_handle(GET(uint64_t, cargo, 0x38));
        if (!matches) {
            if (cargo && valid_handle(GET(uint64_t, cargo, 0x38)))
                RemoveSupplyCrate(world, (const uint64_t *)(cargo + 0x38));
            break;
        }
        placed += units;
    }
    return (int32_t)placed;
}

static bool crop_kind(uint32_t kind) {
    return kind - 0x175u <= 3 || kind - 0x17au <= 6 || kind - 0x19eu <= 4;
}

static bool shed_supply(uint32_t kind) {
    return kind == 0x174u || kind == 0x1aau || crop_kind(kind);
}

static bool available_in_picker(uint32_t action, uint32_t kind, const Byte *data) {
    if (!data) return false;
    if (action == ObtainItem) return delivery_stack_capacity(kind, data) > 0;
    if (action == RefillShed) return shed_supply(kind);
    /* Mirror the native hire tool choices accepted by the personnel cheat. */
    return action == HireStaff && (GET(uint32_t, data, 0x98) & 0x102) == 0x102 &&
           (kind - 0x68u <= 4 || kind - 0x6eu <= 1 || kind - 0x71u <= 2 || kind - 0x84u <= 6 || kind == 0x173);
}

static bool object_caption(uint32_t kind, const Byte *data, uint32_t *caption, uint32_t capacity) {
    const NativeString *name = (const NativeString *)data;
    const char *native = name->capacity < 16 ? name->value.text : name->value.long_text;
    if (!native || !name->size || name->size > 112 || name->size > name->capacity) return false;

    uint32_t length = 0;
    if (LanguageLibrary) {
        char buffer[128];
        const char prefix[] = "object_", suffix[] = "Seed";
        size_t key_length = sizeof(prefix) - 1;
        for (size_t i = 0; i < key_length; ++i) buffer[i] = prefix[i];
        for (size_t i = 0; i < name->size; ++i) buffer[key_length++] = native[i];
        if (crop_kind(kind))
            for (size_t i = 0; i < sizeof(suffix) - 1; ++i) buffer[key_length++] = suffix[i];
        buffer[key_length] = '\0';
        NativeString key = {.size = key_length, .capacity = 15};
        if (key_length >= 16) {
            key.value.long_text = buffer;
            key.capacity = key_length;
        } else {
            for (size_t i = 0; i < key_length; ++i) key.value.text[i] = buffer[i];
        }
        const WideText *translation = NativeTranslate(NULL, &key);
        if (translation && translation->size <= translation->capacity && translation->size <= 1024) {
            const uint32_t *text = translation->capacity < 4 ? translation->value.text : translation->value.long_text;
            if (text) {
                for (uint64_t i = 0; i < translation->size && length + 1 < capacity; ++i)
                    caption[length++] = text[i];
            }
        }
    }
    if (!length)
        for (uint64_t i = 0; i < name->size && length + 1 < capacity; ++i) caption[length++] = (unsigned char)native[i];
    caption[length] = 0;
    return true;
}

int32_t CheatLogisticsChoice(uint32_t action, int32_t previous, int32_t direction, uint32_t *caption, uint32_t capacity) {
    const int32_t count = ObjectDefinitionCount;
    if (!caption || capacity < 2 || capacity > 1024 || !ObjectDefinitions || count <= 0 || count > 4096 ||
        direction < -1 || direction > 1 || (action != ObtainItem && action != RefillShed && action != HireStaff)) return -1;
    caption[0] = 0;
    int32_t kind = previous;
    if (!direction) {
        const Byte *data = definition((uint32_t)kind);
        return available_in_picker(action, kind, data) && object_caption(kind, data, caption, capacity) ? kind : -1;
    }
    if (previous < 0 || previous >= count) kind = direction > 0 ? -1 : count;
    for (int32_t step = 0; step < count; ++step) {
        kind += direction;
        if (kind < 0) kind = count - 1;
        if (kind >= count) kind = 0;
        const Byte *data = definition((uint32_t)kind);
        if (available_in_picker(action, kind, data) && object_caption(kind, data, caption, capacity)) return kind;
    }
    return -1;
}

static uint32_t shed_quantity(Byte *world, const Byte *shed, uint32_t kind, uint32_t slots) {
    uint32_t total=0;
    const uint64_t *contents = (const uint64_t *)(shed + 0xd8);
    const uint64_t shed_id = GET(uint64_t, shed, 0x38);
    for (uint32_t i = 0; i < slots; ++i) {
        if (!valid_handle(contents[i])) continue;
        uint32_t prior = 0;
        while (prior < i && contents[prior] != contents[i]) ++prior;
        if (prior < i) continue;
        const Byte *cargo = ResolveObject(world, contents + i);
        if (!usable(cargo) || GET(uint64_t, cargo, 0x98) != shed_id) continue;
        const uint32_t type = GET(uint32_t, cargo, 0x40);
        const bool boxed = type == Box && !cargo[0x23d];
        const uint32_t product = type == Stack || boxed ? GET(uint32_t, cargo, 0x238) : type;
        if (product != kind) continue;
        const int32_t units = type == Stack ? GET(int32_t, cargo, 0x23c) : 1;
        if (units < 0 || (uint32_t)units>UINT32_MAX-total) return UINT32_MAX;
        total+=(uint32_t)units;
    }
    return total;
}

static uint32_t shed_limit(uint32_t kind) {
    if (NativeShedCapacityHook[0]==0xe9)
        return kind==0x174 || kind==0x1aa?ShedFertilizerCapacity:
            kind-0x17au<=3?ShedFruitSeedCapacity:ShedCropSeedCapacity;
    const Byte *data=definition(kind);
    return data?GET(uint32_t,data,0x5c):0;
}

static uint32_t stock_shed_space(Byte *world, const Byte *shed, uint32_t kind, uint32_t slots) {
    const uint32_t limit=shed_limit(kind),total=shed_quantity(world,shed,kind,slots);
    return limit<=MaximumOrder && limit>total?limit-total:0;
}

static uint32_t shed_capacity_for(Byte *world, Byte *shed, uint32_t kind, uint32_t requested, int32_t *slot) {
    const Byte *vtable = GET(const Byte *, shed, 0);
    const Byte *data = definition(Shed);
    const uint32_t slots = data ? GET(uint32_t, data, 0x7c) : 0;
    if (!vtable || !slots || slots > MaximumShedSlots) return 0;
    FindShedSlot find = GET(FindShedSlot, vtable, 0x70);
    if (!find) return 0;
    uint32_t fits = 0, limit = requested;
    // The configurable capacity patch already checks whole-shed stock inside find.
    // In the stock implementation the native check is per slot, so cap the aggregate here.
    if (NativeShedCapacityHook[0] != 0xe9) {
        const uint32_t space = stock_shed_space(world, shed, kind, slots);
        if (space < limit) limit = space;
    }
    while (fits < limit) {
        const uint32_t candidate = fits + (limit - fits + 1) / 2;
        const int32_t available = find(shed, kind, 0, candidate, 0, -1);
        if (available >= 0 && (uint32_t)available < slots) {
            fits = candidate;
            *slot = available;
        } else {
            limit = candidate - 1;
        }
    }
    return fits;
}

static int32_t refill_selected_shed(Byte *world, const CheatRequest *request, Byte *shed) {
    const uint32_t amount = request->amount ? request->amount : request->mode == CheatPreview;
    if (!shed_supply(request->kind) || !definition(request->kind) || !amount || amount > MaximumOrder) return -1;

    int32_t slot = -1;
    const uint32_t fits = shed_capacity_for(world, shed, request->kind, amount, &slot);
    if (!fits || request->mode == CheatPreview) return (int32_t)fits;

    const uint64_t shed_id = GET(uint64_t, shed, 0x38);
    const float x = GET(float, shed, 0x48), y = GET(float, shed, 0x4c);
    if (!(x >= 0.0f && x < (float)GET(int32_t, world, 0x60) && y >= 0.0f && y < (float)GET(int32_t, world, 0x64))) return 0;
    Byte *cargo = SpawnSupplyCrate(NULL, (float)(int32_t)x, (float)(int32_t)y, request->kind, (int32_t)fits);
    if (!cargo) return 0;
    const uint64_t id = GET(uint64_t, cargo, 0x38);
    if (!valid_handle(id)) return 0;
    shed = ResolveObject(world, &shed_id);
    if (crate_matches(cargo, request->kind, fits) && same_object(shed, shed_id) && actual_shed(shed)) {
        const Byte *vtable = GET(const Byte *, shed, 0);
        FindShedSlot find = vtable ? GET(FindShedSlot, vtable, 0x70) : NULL;
        if (find && find(shed, request->kind, GET(uint32_t, cargo, 0x44), fits, (uint32_t)slot, slot) == slot &&
            PutShedStack(shed, &id, slot)) return (int32_t)fits;
    }
    RemoveSupplyCrate(world, &id);
    return 0;
}

static int32_t refill_shed(Byte *world, const CheatRequest *request) {
    Byte *shed = select_one(world, request, actual_shed);
    return shed ? refill_selected_shed(world, request, shed) : 0;
}

static bool farm_device(const Byte *device) {
    if (!usable(device) || !device[0x1e8] || GET(uint32_t, device, 0xa8) ||
        !valid_handle(GET(uint64_t, device, 0x38)) || !(GET(float, device, 0x68) <= 0.9f)) return false;
    const uint32_t kind = GET(uint32_t, device, 0x40);
    return kind == Sprinkler || kind == Harvester || kind == Scythe || kind == BasicCollector || kind == AdvancedCollector;
}

/* A collector entry covers both native collector models. The same predicate is
   used before preview and execution so the confirmation cannot broaden a target. */
static bool device_filter(uint32_t filter, uint32_t kind) {
    return !filter || kind == filter || (filter == BasicCollector && kind == AdvancedCollector);
}

static bool valid_device_filter(uint32_t filter) {
    return !filter || filter == Sprinkler || filter == Harvester || filter == Scythe ||
        filter == BasicCollector || filter == AdvancedCollector;
}

static bool ready_device(Byte *world, const Byte *device, uint32_t kind, int32_t x, int32_t y) {
    if (kind == Sprinkler) return !device[0x250] && CanSprinklerWater(world, device);
    if (!device[0x239]) return false;
    if (kind == Harvester) {
        if (!(GET(float, device, 0x264) < 0.0f)) return false;
        const Byte *route_a = FindNativeRoom(world, (const uint64_t *)(device + 0x270));
        const Byte *route_b = FindNativeRoom(world, (const uint64_t *)(device + 0x278));
        return route_a && route_b && NativeRoomAllowsMachine(route_a, kind) && NativeRoomAllowsMachine(route_b, kind);
    }
    if (kind == Scythe) {
        const Byte *room = FindRoomAtTile(world, x, y);
        return room && NativeRoomAllowsMachine(room, kind) && GET(float, device, 0x25c) < 0.0f;
    }
    /* Native +258 is a pickup-cycle flag and is also 1 after a completed
       cycle or power loss. The animation clock alone denotes an active cycle. */
    return GET(float, device, 0x254) < 0.0f && !NativeCollectorFull(device, 0);
}

/* Read-only reason counts, captured alongside a fresh preview rather than per draw.
   For shed previews hours is a zero-based inspection cursor. Return matched,
   total stock, per-kind capacity, full count, clamped cursor, xy, local stock,
   usable quantity. The cursor never narrows the actual refill operation.
   counts: matched, ready, busy, no-power/off, water-conditions, full,
   route-conditions, invalid/unbuilt. Each matched target has one reason. */
int32_t CheatFarmDiagnostics(const CheatRequest *request, uint32_t scope, uint32_t *counts) {
    if (!counts) return -1;
    for (uint32_t n=0;n<8;++n) counts[n]=0;
    if (!request || request->mode!=CheatPreview) return -1;
    Byte *world=current_world();
    if(!world)return -1;
    if(request->id==ObtainItem) {
        int32_t x=-1,y=-1;
        const int32_t units=delivery_stack_capacity(request->kind,definition(request->kind));
        if(units<=0 || !request->amount || request->amount>MaximumOrder)return -1;
        counts[3]=(request->amount+units-1)/units;
        if(!find_deliveries(world,&x,&y))return 0;
        counts[0]=1; counts[1]=(uint32_t)x;counts[2]=(uint32_t)y;
        return 1;
    }
    const bool shed=request->id==RefillShed;
    if (scope<CheatPoint || scope>CheatWholeMap || !selected_area(world,request)) return -1;
    if (shed) {
        if (!shed_supply(request->kind) || !definition(request->kind) || !definition(Shed))return -1;
        counts[2]=shed_limit(request->kind);
        if(counts[2]>MaximumOrder)return -1;
    } else if (request->id!=RunFarmDevice || !valid_device_filter(request->kind)) return -1;
    Byte *const *objects=GET(Byte *const *,world,0x44b8);
    const Byte *present=GET(const Byte *,world,0x44c0);
    const int32_t limit=GET(int32_t,world,0x44b4);
    if (!objects || !present || limit<0 || limit>0x400000) return -1;
    Byte *inspected=NULL;
    for(int32_t i=0;i<limit;++i) {
        const Byte *p=present[i]?objects[i]:NULL;if(!p || GET(uint32_t,p,0x3c)!=(uint32_t)i)continue;
        const uint32_t kind=GET(uint32_t,p,0x40);
        if(shed) {
            if (kind!=Shed || !actual_shed(p))continue;
            const uint64_t id=GET(uint64_t,p,0x38);
            if(!CheatValidTarget(id) || !CheatPlacedWithin(request,scope,id,p))continue;
            const uint32_t slots=GET(uint32_t,definition(Shed),0x7c);
            if(!slots || slots>MaximumShedSlots)return -1;
            const uint32_t stored=shed_quantity(world,p,request->kind,slots);
            if(stored==UINT32_MAX || stored>UINT32_MAX-counts[1])return -1;
            if(counts[0]<=request->hours) {
                inspected=objects[i];counts[4]=counts[0];counts[6]=stored;
            }
            ++counts[0];counts[1]+=stored;
            if(counts[2] && stored>=counts[2])++counts[3];
            if(scope==CheatPoint)break;
            continue;
        }
        if(kind!=Sprinkler && kind!=Harvester && kind!=Scythe && kind!=BasicCollector && kind!=AdvancedCollector)continue;
        if(!device_filter(request->kind,kind))continue;
        const uint64_t handle=GET(uint64_t,p,0x38);if(!CheatValidTarget(handle))continue;
        const bool built=farm_device(p);
        const float x=GET(float,p,0x48),y=GET(float,p,0x4c);
        if(!(built?CheatPlacedWithin(request,scope,handle,p):CheatObjectWithin(request,scope,handle,x,y)))continue;
        ++counts[0];uint32_t reason=1;
        if(!built || !(x>=0 && y>=0 && x<(float)GET(int32_t,world,0x60) && y<(float)GET(int32_t,world,0x64)))reason=7;
        else if(kind==Sprinkler) {
            if(p[0x250])reason=2;else if(!CanSprinklerWater(world,p))reason=4;
        } else if(!p[0x239])reason=3;
        else if(kind==Harvester || kind==Scythe) {
            if(GET(float,p,kind==Harvester?0x264:0x25c)>=0)reason=2;
            else if(!ready_device(world,p,kind,(int32_t)x,(int32_t)y))reason=6;
        } else if(GET(float,p,0x254)>=0)reason=2;
        else if(NativeCollectorFull(p,0))reason=5;
        ++counts[reason];if(scope==CheatPoint)break;
    }
    if(inspected) {
        const float x=GET(float,inspected,0x48),y=GET(float,inspected,0x4c);
        counts[5]=x>=0 && y>=0 && x<65535 && y<65535 &&
            x<GET(int32_t,world,0x60) && y<GET(int32_t,world,0x64) ? ((uint32_t)x<<16)|(uint32_t)y : UINT32_MAX;
        if(counts[2]>counts[6] && request->amount && request->amount<=MaximumOrder) {
            const uint32_t space=counts[2]-counts[6];
            int32_t slot=-1;
            counts[7]=shed_capacity_for(world,inspected,request->kind,
                request->amount<space?request->amount:space,&slot);
        }
    }
    return (int32_t)counts[0];
}

static int32_t run_selected_device(Byte *world, const CheatRequest *request, Byte *device) {
    const uint32_t kind = GET(uint32_t, device, 0x40);
    if (!device_filter(request->kind, kind)) return 0;
    const float x = GET(float, device, 0x48), y = GET(float, device, 0x4c);
    if (!(x >= 0.0f && x < (float)GET(int32_t, world, 0x60) && y >= 0.0f && y < (float)GET(int32_t, world, 0x64)) ||
        !ready_device(world, device, kind, (int32_t)x, (int32_t)y)) return 0;
    const Byte *vtable = GET(const Byte *, device, 0);
    DeviceUpdate update = vtable ? GET(DeviceUpdate, vtable, 0x18) : NULL;
    if (!update) return 0;
    if (request->mode == CheatPreview) return 1;

    if (kind == Sprinkler) {
        CheatForcedSprinkler = device;
        update(device, 0.0f);
        CheatForcedSprinkler = NULL;
        return device[0x250] != 0;
    }

    const uint32_t start = kind == Harvester ? 0x260 : kind == Scythe ? 0x258 : 0x250;
    const uint32_t animation = kind == Harvester ? 0x264 : kind == Scythe ? 0x25c : 0x254;
    const float previous = GET(float, device, start);
    const double now = GET(double, world, 0x80);
    if (!(now >= 0.0 && now <= 1.0e9)) return 0;
    /* Advance only the selected device's cooldown. Native update still checks its
       power and route, then uses the real clock to start its usual cycle. */
    WRITE(float, device, start) = (float)(now - 1500.0);
    update(device, 0.0f);
    if (GET(float, device, animation) >= 0.0f) return 1;
    WRITE(float, device, start) = previous;
    return 0;
}

static int32_t run_farm_device(Byte *world, const CheatRequest *request) {
    if (!valid_device_filter(request->kind)) return -1;
    Byte *device = select_one(world, request, farm_device);
    return device ? run_selected_device(world, request, device) : 0;
}

static bool relevant_protection(const Byte *world) {
    return CheatCropProtection.count && CheatCropProtection.world == world &&
           CheatCropProtection.grid == GET(const Byte *, world, 0x48e8) &&
           GET(double, world, 0x80) >= CheatCropProtection.enabled_at;
}

bool CheatCropWitherProtected(const Byte *plant) {
    if (!CheatCropProtection.count || !Game || !plant) return false;
    const Byte *world = GET(const Byte *, Game, 0x198);
    if (!world || !relevant_protection(world) || !crop_kind(GET(uint32_t, plant, 0x40))) return false;
    for (uint32_t i = 0; i < CheatCropProtection.count; ++i)
        if (in_rectangle(plant, CheatCropProtection.regions[i])) return true;
    return false;
}

static bool equal_area(Rectangle first, Rectangle second) {
    return first.left == second.left && first.top == second.top && first.right == second.right &&
           first.bottom == second.bottom;
}

static int32_t count_plants(Byte *world, const CheatRequest *request, CheatBatchResult *result) {
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0 || count > 0x400000) return 0;
    int32_t matches = 0;
    for (int32_t i = 0; i < count; ++i) {
        const Byte *plant = present[i] ? objects[i] : NULL;
        if (usable(plant) && plant[0x1e8] && crop_kind(GET(uint32_t, plant, 0x40)) && in_area(plant, request)) {
            if (result) CheatBatchRecord(result, GET(uint64_t, plant, 0x38), 0);
            ++matches;
        }
    }
    return matches;
}

static int32_t protect_region(Byte *world, const CheatRequest *request) {
    if (request->left == -1 && request->top == -1 && request->right == -1 && request->bottom == -1) {
        const uint32_t count = relevant_protection(world) ? CheatCropProtection.count : 0;
        if (request->mode == CheatRead) return (int32_t)count;
        if (request->mode != CheatDisable) return -1;
        if (count) CheatCropProtection.count = 0;
        return (int32_t)count;
    }
    if (!selected_area(world, request)) return -1;
    if (request->mode == CheatPreview) return count_plants(world, request, NULL);
    const Rectangle area = bounds(request);
    const uint32_t count = relevant_protection(world) ? CheatCropProtection.count : 0;
    uint32_t match = count;
    for (uint32_t index = 0; index < count; ++index) {
        if (!equal_area(CheatCropProtection.regions[index], area)) continue;
        match = index;
        break;
    }
    if (request->mode == CheatRead) return match < count;
    /* Applying a protection twice must never revoke it. */
    if (request->mode == CheatDisable) {
        if (match < count) {
            CheatCropProtection.regions[match] = CheatCropProtection.regions[count - 1];
            CheatCropProtection.count = count - 1;
            return 1;
        }
        return 0;
    }
    if (request->mode != CheatApply && request->mode != CheatEnable) return -1;
    if (match < count) return 1;
    if (count >= ProtectedRegionCount) return -1;
    CheatCropProtection.world = world;
    CheatCropProtection.grid = GET(const Byte *, world, 0x48e8);
    CheatCropProtection.enabled_at = GET(double, world, 0x80);
    CheatCropProtection.regions[count] = area;
    CheatCropProtection.count = count + 1;
    return 1;
}

static bool claimed_outbound_job(const Byte *world, uint64_t handle) {
    const Jobs *jobs = IndexObjectJobs(world + 0x1d8, (uint32_t)handle);
    if (!jobs || !jobs->items) return false;
    for (int32_t i = 0; i < jobs->count && i < jobs->capacity; ++i) {
        const Byte *job = jobs->items[i];
        if (!job || GET(uint64_t, job, 0xc0) != handle) continue;
        const uint32_t kind = GET(uint32_t, job, 0x20);
        if ((kind != 3 && kind != 5) || job[0x58] || GET(uint32_t, job, 0x5c) ||
            GET(uint64_t, job, 0x78) != UINT64_MAX || GET(uint64_t, job, 0x80) != UINT64_MAX) return true;
    }
    return false;
}

static bool sellable(const Byte *object, uint32_t kind, uint32_t product, const Byte *data) {
    /* Recycling has a dedicated payout and stays with the ordinary collection route. */
    return kind != Recycling && product != Recycling &&
           ((product - 0x22cu <= 1) || (GET(uint32_t, data, 0x98) & (1u << 11)) ||
            ((product == 0x53 || product == 0x55) && NativeCollectible(object)));
}

static int32_t clear_outbound(Byte *world, const CheatRequest *request, uint32_t scope, CheatBatchResult *result) {
    if (!selected_area(world, request) ||
        (request->kind && request->kind != GarbageRoom && request->kind != Exports)) return -1;
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0 || count > 0x400000) return 0;

    int32_t matches = 0, proceeds = 0;
    for (int32_t slot = 0; slot < count; ++slot) {
        Byte *object = present[slot] ? objects[slot] : NULL;
        if (!usable(object) ||
            GET(uint64_t, object, 0x98) != UINT64_MAX || GET(uint32_t, object, 0x3c) != (uint32_t)slot) continue;
        const uint64_t handle = GET(uint64_t, object, 0x38);
        if (!valid_handle(handle) || !CheatObjectWithin(request, scope, handle,
                GET(float, object, 0x48), GET(float, object, 0x4c))) continue;

        const uint32_t kind = GET(uint32_t, object, 0x40);
        // The native Installed byte is also set on ordinary ground cargo.
        // Keep constructed fixtures excluded while allowing boxed goods and trash.
        if (object[0x1e8] && kind != Box && kind != Stack && kind != Garbage) continue;
        const uint32_t product = (kind == Box || kind == Stack) ? GET(uint32_t, object, 0x238) : kind;
        const Byte *data = definition(product);
        if (!data) continue;

        const int32_t x = (int32_t)GET(float, object, 0x48), y = (int32_t)GET(float, object, 0x4c);
        const Byte *room = FindRoomAtTile(world, x, y);
        if (!room || room[0xc2]) continue;
        const uint32_t room_kind = GET(uint32_t, room, 0x38);
        if (request->kind && room_kind != request->kind) continue;
        const bool export = room_kind == Exports && sellable(object, kind, product, data);
        if (!export && (room_kind != GarbageRoom || product != Garbage)) continue;
        if (claimed_outbound_job(world, handle)) {
            if (result) ++result->skipped;
            continue;
        }

        const int32_t price = export ? NativeExportPrice(object) : 0;
        if (price < 0 || INT32_MAX - proceeds < price) {
            if (result) ++result->skipped;
            continue;
        }
        proceeds += price;
        if (request->mode == CheatApply) {
            if (export && NativeCollectible(object)) NoteExportedProduce(world + 0xc88, object);
            RemoveSupplyCrate(world, &handle);
        }
        if (result) CheatBatchRecord(result, handle, (uint32_t)price);
        ++matches;
        if (scope == CheatPoint) break;
    }

    if (request->mode == CheatApply && proceeds) {
        NativeString description = {.capacity = 15};
        AssignNativeText(&description, ExportTransactionName, sizeof("finance_cost_exports") - 1);
        AddTransaction(world + 0x7c0, proceeds, &description);
        FreeString(&description);
        WRITE(float, world, 0x83c) += (float)proceeds;
    }
    return matches;
}

#include "farm_rules.inc"
#include "cleaning.inc"
#include "harvest_storage.inc"
#include "map_rules.inc"
#include "territory.inc"

int32_t CheatLogistics(const CheatRequest *request) {
    if (request && request->id == 65) return set_natural_ground(request);
    if (request && request->id == 66) return remove_surface_obstacles(request);
    if (request && request->id == 67) return set_map_regions(request, TreeRegions);
    if (request && request->id == 113) return clear_ground_waste(request);
    if (request && request->id == 114) return set_map_regions(request, FloorRegions);
    if (request && request->id == StoreProduce) return set_map_regions(request, HarvestRegions);
    if (request && request->id == 133) return gang_territory(request);
    if (request && request->id == 134) return gang_strength(request);
    if (request && request->id >= 58) return CheatFarmRule(request);
    if (!request || (request->id != PreventWither && request->mode != CheatApply && request->mode != CheatPreview)) return -1;
    Byte *world = current_world();
    if (!world) return -1;
    switch (request->id) {
        case ObtainItem: return obtain_item(world, request);
        case RefillShed: return refill_shed(world, request);
        case RunFarmDevice: return run_farm_device(world, request);
        case PreventWither: return protect_region(world, request);
        case ClearOutbound: return clear_outbound(world, request, 0, NULL);
        default: return -1;
    }
}

bool CheatBatchLogistics(const CheatRequest *request, uint32_t scope, CheatBatchResult *result) {
    if (!request || !result) return false;
    Byte *world = current_world();
    if (!world || !selected_area(world, request)) return false;
    if (request->id == PreventWither) {
        if (request->mode != CheatPreview && protect_region(world, request) <= 0) return false;
        if (request->mode == CheatPreview && relevant_protection(world) && CheatCropProtection.count >= ProtectedRegionCount) {
            const Rectangle selection = bounds(request);
            bool already_protected = false;
            for (uint32_t i = 0; i < CheatCropProtection.count; ++i) {
                if (equal_area(CheatCropProtection.regions[i], selection)) already_protected = true;
            }
            if (!already_protected) return false;
        }
        count_plants(world, request, result);
        return true;
    }
    if (request->mode > CheatPreview) return false;
    if (request->id == ClearOutbound) return clear_outbound(world, request, scope, result) >= 0;

    const bool refill = request->id == RefillShed;
    if (!refill && (request->id != RunFarmDevice || !valid_device_filter(request->kind))) return false;
    if (refill && (!shed_supply(request->kind) || !definition(request->kind) || request->amount > MaximumOrder ||
                   (!request->amount && request->mode != CheatPreview))) return false;
    const int32_t count = GET(int32_t, world, 0x44b4);
    if (count < 0 || count > 0x400000) return false;
    for (int32_t slot = 0; slot < count; ++slot) {
        // Refilling or starting a machine can allocate objects. Reacquire the slot arrays.
        Byte *const *objects = GET(Byte **, world, 0x44b8);
        const Byte *present = GET(const Byte *, world, 0x44c0);
        if (!objects || !present || slot >= GET(int32_t, world, 0x44b4)) break;
        Byte *object = present[slot] ? objects[slot] : NULL;
        if (!object || GET(uint32_t, object, 0x3c) != (uint32_t)slot) continue;
        const uint64_t handle = GET(uint64_t, object, 0x38);
        if (!CheatValidTarget(handle)) continue;
        const uint32_t kind = GET(uint32_t, object, 0x40);
        if (refill ? kind != Shed : kind != Sprinkler && kind != Harvester && kind != Scythe &&
                kind != BasicCollector && kind != AdvancedCollector) continue;
        if (!refill && !device_filter(request->kind, kind)) continue;
        const bool eligible = refill ? actual_shed(object) : farm_device(object);
        if (!(eligible ? CheatPlacedWithin(request, scope, handle, object) :
                CheatObjectWithin(request, scope, handle, GET(float, object, 0x48), GET(float, object, 0x4c)))) continue;
        const int32_t changed = !eligible ? 0 : refill ? refill_selected_shed(world, request, object) :
            run_selected_device(world, request, object);
        if (changed > 0) CheatBatchRecord(result, handle, refill ? (uint32_t)changed : 0);
        else ++result->skipped;
        if (scope == CheatPoint) break;
    }
    return true;
}

#include "../cheat_persistence/persistence.h"
/* Fixed-width field keys avoid formatting/runtime dependencies in the payload. */
static void setting_key(char *key, char domain, unsigned row, unsigned field) {
    key[0]='Q'; key[1]=domain; key[2]=(char)('A'+row/26);
    key[3]=(char)('A'+row%26); key[4]=(char)('A'+field); key[5]=0;
}
static void save_field(void *root, char domain, unsigned row, unsigned field, int32_t value) {
    char key[6]; setting_key(key,domain,row,field); QolSaveInt(root,key,value);
}
static int32_t load_field(void *root, char domain, unsigned row, unsigned field, int32_t fallback) {
    char key[6]; setting_key(key,domain,row,field); return QolLoadInt(root,key,fallback);
}

/* Keep published keys for the original 32 slots. Every larger index has its
   own short ASCII save-property name, including indices beyond 26*26. */
static void region_key(char key[13], char domain, unsigned row, unsigned field) {
    if (row < 32) { setting_key(key,domain,row,field); return; }
    key[0]='Q'; key[1]=domain; key[2]='R';
    for (unsigned i=0;i<8;++i) {
        unsigned digit=(row >> ((7-i)*4)) & 15;
        key[3+i]=(char)(digit<10 ? '0'+digit : 'A'+digit-10);
    }
    key[11]=(char)('A'+field); key[12]=0;
}
static void save_regions(void *root,char domain,const char *key,const MapRegions *areas) {
    unsigned count=areas ? areas->count : 0;
    QolSaveInt(root,key,count);
    for(unsigned i=0;i<count;++i) {
        Rectangle r=areas->regions[i];
        const int32_t values[]={r.left,r.top,r.right,r.bottom};
        for (unsigned f=0;f<4;++f) {
            char name[13]; region_key(name,domain,i,f); QolSaveInt(root,name,values[f]);
        }
    }
}

static void load_regions(void *root,char domain,unsigned count,MapRegions *areas) {
    areas->count=0;
    if(count>MaximumMapTiles) return;
    for(unsigned i=0;i<count;++i) {
        int32_t values[4];
        for (unsigned f=0;f<4;++f) {
            char name[13]; region_key(name,domain,i,f); values[f]=QolLoadInt(root,name,-1);
        }
        /* Writers emit dense rows. A stale/malformed count must not reserve
           memory or perform millions of lookups for rows that do not exist. */
        if (values[0]==-1 && values[1]==-1 && values[2]==-1 && values[3]==-1) break;
        Rectangle r={values[0],values[1],values[2],values[3]};
        if (r.left>=0 && r.top>=0 && r.left<=r.right && r.top<=r.bottom &&
            r.right<4096 && r.bottom<4096 && !append_clean(areas,r)) {
            areas->count=0;
            return;
        }
    }
}

void SaveLogisticsSettings(Byte *world, void *root) {
    const ProtectionState *s=&CheatCropProtection;
    uint32_t count=world && s->world==world && (s->enabled_at<0 || relevant_protection(world)) ? s->count : 0;
    QolSaveInt(root,"QLogistics",1); QolSaveInt(root,"QWitherCount",count);
    const CleanRules *clean=CheatCleanRules;
    const bool saved=clean && clean->world==world && (!clean->grid || clean_active(world));
    save_regions(root,'H',"QFloorCount",saved ? &clean->sources[FloorRegions] : NULL);
    save_regions(root,'Y',"QTreeCount",saved ? &clean->sources[TreeRegions] : NULL);
    save_regions(root,'V',"QHarvestCount",saved ? &clean->sources[HarvestRegions] : NULL);
    const FarmRules *farm = &CheatFarmSettings;
    if (world && farm->world == world && (!farm->grid || active_farm(world))) {
        QolSaveInt(root,"QRegrowGarden",(farm->regrow & 1) != 0);
        QolSaveInt(root,"QRegrowField",(farm->regrow & 2) != 0);
        QolSaveInt(root, "QFarmFruit", (farm->options & FruitFlag) != 0);
        QolSaveInt(root, "QFarmPowerMask", (farm->options & AllPowerModels) / FirstPowerModel);
        QolSaveInt(root, "QFarmPower", (farm->options & AllPowerModels) == AllPowerModels);
        QolSaveInt(root,"QSprinkImmediate",(farm->options & SprinklerNoCooldown)!=0);
        QolSaveInt(root,"QRailImmediate",(farm->options & RailNoCooldown)!=0);
        QolSaveInt(root,"QRailRange",((farm->options & RailRangeMask) >> RailRangeShift) + 1);
        QolSaveInt(root, "QFarmWater", (farm->options & WaterFlag) != 0);
        QolSaveInt(root,"QFarmDryGarden",(farm->options & DryVegetables)!=0);
        QolSaveInt(root,"QFarmDryField",(farm->options & DryFieldCrops)!=0);
        QolSaveInt(root, "QGangTerritory", (farm->options & TerritoryBan) != 0);
        for (unsigned i=0; i<3; ++i) {
            save_field(root,'G',i,0,100+CheatGangStrength[i]);
            save_field(root,'G',i,1,(farm->options & (FirstColourBan << i)) != 0);
        }
        for (unsigned k = 0; k < 4; ++k) save_field(root, 'A', k, 0, farm->range[k]);
        for (unsigned k = 0; k < 3; ++k) save_field(root, 'A', k, 1, farm->immediate[k]);
    }
    for(unsigned i=0;i<count;++i) {
        Rectangle r=s->regions[i];
        save_field(root,'L',i,0,r.left);save_field(root,'L',i,1,r.top);
        save_field(root,'L',i,2,r.right);save_field(root,'L',i,3,r.bottom);
    }
}
void LoadLogisticsSettings(Byte *world, void *root) {
    ProtectionState *s=&CheatCropProtection;
    s->world=world; s->grid=NULL; s->enabled_at=-1; s->count=0;
    CheatForcedSprinkler=NULL;
    reset_farm(world, NULL);
    CheatRegionFlags=0;
    if(CheatCleanRules) {
        for (unsigned i=0;i<RegionTypes;++i) CheatCleanRules->sources[i].count=0;
        CheatCleanRules->world=world;CheatCleanRules->grid=NULL;
    }
    if(QolLoadInt(root,"QLogistics",0)!=1) return;
    const uint32_t clean_count=QolLoadInt(root,"QFloorCount",0);
    const uint32_t tree_count=QolLoadInt(root,"QTreeCount",0);
    const int32_t harvest_count=QolLoadInt(root,"QHarvestCount",-1);
    const bool legacy_store=harvest_count==-1 && QolLoadInt(root,"QFarmStore",0)==1;
    if((clean_count && clean_count<=MaximumMapTiles) || (tree_count && tree_count<=MaximumMapTiles) ||
       (harvest_count>0 && harvest_count<=MaximumMapTiles) || legacy_store) {
        if(region_state()) {
            CheatCleanRules->world=world;CheatCleanRules->grid=NULL;
            load_regions(root,'H',clean_count,&CheatCleanRules->sources[FloorRegions]);
            load_regions(root,'Y',tree_count,&CheatCleanRules->sources[TreeRegions]);
            MapRegions *harvest=&CheatCleanRules->sources[HarvestRegions];
            load_regions(root,'V',(unsigned)harvest_count,harvest);
            if (legacy_store && reserve_regions(harvest,1)) {
                harvest->regions[0]=(Rectangle){0,0,4095,4095};
                harvest->count=1;
            }
        }
    }
    FarmRules *farm = &CheatFarmSettings;
    const int earlier_regrowth = QolLoadInt(root,"QFarmRegrow",0) == 1;
    if (QolLoadInt(root,"QRegrowGarden",earlier_regrowth) == 1) farm->regrow |= 1;
    if (QolLoadInt(root,"QRegrowField",earlier_regrowth) == 1) farm->regrow |= 2;
    if (QolLoadInt(root, "QFarmFruit", 0) == 1) farm->options |= FruitFlag;
    const uint32_t power = QolLoadInt(root, "QFarmPowerMask", QolLoadInt(root, "QFarmPower", 0) == 1 ? 15 : 0);
    if (power <= 15) farm->options |= power * FirstPowerModel;
    if (QolLoadInt(root,"QSprinkImmediate",0)==1) farm->options |= SprinklerNoCooldown;
    if (QolLoadInt(root,"QRailImmediate",0)==1) farm->options |= RailNoCooldown;
    const uint32_t rail_range=QolLoadInt(root,"QRailRange",1);
    if (rail_range>=1 && rail_range<=10) farm->options |= (rail_range-1) << RailRangeShift;
    if (QolLoadInt(root, "QFarmWater", 0) == 1) farm->options |= WaterFlag;
    if (QolLoadInt(root,"QFarmDryGarden",0) == 1) farm->options |= DryVegetables;
    if (QolLoadInt(root,"QFarmDryField",0) == 1) farm->options |= DryFieldCrops;
    if (QolLoadInt(root, "QGangTerritory", 0) == 1) farm->options |= TerritoryBan;
    for (unsigned i=0; i<3; ++i) {
        const uint32_t value = load_field(root,'G',i,0,100);
        if (value <= 200) CheatGangStrength[i] = (int8_t)((int)value - 100);
        if (load_field(root,'G',i,1,0) == 1) farm->options |= FirstColourBan << i;
    }
    for (unsigned k = 0; k < 4; ++k) {
        const uint32_t range = load_field(root, 'A', k, 0, CheatRateUnit);
        if (cheat_valid_rate(range)) farm->range[k] = range;
    }
    for (unsigned k = 0; k < 3; ++k) farm->immediate[k] = load_field(root, 'A', k, 1, 0) == 1;
    uint32_t count=QolLoadInt(root,"QWitherCount",0);
    if(count>ProtectedRegionCount) return;
    for(unsigned i=0;i<count;++i) {
        Rectangle r={load_field(root,'L',i,0,-1),load_field(root,'L',i,1,-1),
            load_field(root,'L',i,2,-1),load_field(root,'L',i,3,-1)};
        if(r.left>=0 && r.top>=0 && r.right>=r.left && r.bottom>=r.top &&
            r.right<4096 && r.bottom<4096) s->regions[s->count++]=r;
    }
}

/* Called after the native loading barrier, never while an old grid is in use. */
void BindLogisticsSettings(Byte *world) {
    ProtectionState *s=&CheatCropProtection;
    if(!world || s->world!=world || s->enabled_at>=0) return;
    const Byte *grid=GET(const Byte *,world,0x48e8);
    double now=GET(double,world,0x80);
    if(!grid || !(now>=0.0)) return;
    s->grid=grid; s->enabled_at=now;
    if (CheatCleanRules && CheatCleanRules->world==world && !CheatCleanRules->grid) {
        CheatCleanRules->grid=grid;
        MapRegions *harvest=&CheatCleanRules->sources[HarvestRegions];
        const Rectangle map={0,0,GET(int32_t,world,0x60)-1,GET(int32_t,world,0x64)-1};
        unsigned kept=0;
        for (unsigned i=0;i<harvest->count;++i) {
            Rectangle hit;
            if (clean_intersection(harvest->regions[i],map,&hit)) harvest->regions[kept++]=hit;
        }
        harvest->count=kept;
        CheatRegionFlags=region_flags(CheatCleanRules);
    }
    if (CheatFarmSettings.world == world && !CheatFarmSettings.grid) {
        CheatFarmSettings.grid = grid;
        bind_scythe_radius();
    }
}
