/* Restock native shed slots on the simulation thread. Saved shipments from
 * earlier versions still use the native delivery ledger until they arrive. */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "../farm_automation_interval/cadence.h"

enum {
    Compost = 0x174, Premium = 0x1aa, Shed = 0x179,
    CompostMode = 1, PremiumMode = 2, Garden = 0x2d, Orchard = 0x2e, Farm = 0x2f, FlowerGarden = 0x31,
    Storage = 0x0b, Deliveries = 0x0c, InstallObjectJob = 2, StoreInObjectJob = 5,
    MaxOrders = 256, MaxBuyAmount = 2000, ManualAmount = 100, MaxSeedBuyAmount = 100,
    FirstCrop = 0x175, FirstFlower = 0x19e, LastFlower = 0x1a2, ShedSlotLimit = 34, MaxShedStock = 5000,
    EncodedOrderLength = 57, EncodedCadenceLength = 21,
    MaxManualReserve = 100, InitialManualFertilizer = 100, InitialManualSeeds = 10,
    MaxShedLoans = 1024, EncodedLoanLength = 81, MaxShedSettings = 512, EncodedShedSettingLength = 33,
    LedgerCheckInterval = 15, InitialBuyInterval = 120,
    InitialSeedMinutes = 2 * FarmMinutesPerHour,
};

typedef unsigned char Byte;
typedef struct {
    uint64_t shed;
    uint64_t cargo; /* Invalid until a specific truck crate exists. */
    uint32_t kind;
    uint32_t ahead; /* Units ahead in this product's native pending ledger. */
    uint32_t units;
} Order;

typedef struct {
    uint64_t shed;
    uint64_t worker;
    uint64_t unit;
    int32_t job;
    uint32_t kind;
    int32_t x;
    int32_t y;
} ShedLoan;

typedef struct {
    uint64_t shed;
    int32_t fertilizer;
    int32_t seeds;
} ShedSetting;

typedef struct {
    Byte *world;
    Order *orders;
    double nextLedgerCheck;
    uint32_t count;
    uint32_t buyAmount;
    uint32_t buyInterval;
    uint32_t farmAutomationMinutes;
    double nextBuyCheck;
    double nextSeedCheck;
    uint32_t seedBuyAmount;
    uint32_t seedBuyMinutes;
    ShedLoan *loans;
    uint32_t loanCount;
    uint32_t manualFertilizer;
    uint32_t manualSeed;
    double nextLoanCheck;
    ShedSetting *shedSettings;
    uint32_t shedSettingCount;
} OrderState;

typedef struct {
    uint64_t *items;
    int32_t capacity;
    int32_t count;
} ObjectList;

typedef struct {
    Byte **items;
    int32_t capacity;
    int32_t count;
} MaterialJobs;

typedef union { double minutes; uint64_t bits; } ScheduleTime;

typedef struct {
    union { char inlineText[16]; const char *heapText; } data;
    uint64_t length;
    uint64_t capacity;
} NativeString;

extern Byte *Game;
extern Byte *ObjectDefinitions;
extern int32_t ObjectDefinitionCount;
extern const Byte ShedAdmissionInstruction;
extern const Byte FarmPurchaseHookOpcode;
extern const Byte FarmAutomationHookOpcode;
extern const Byte FarmSeedHookOpcode;
extern const Byte SprinklerFertilizeOpcode;
extern OrderState FertilizerOrders;
extern void *AllocateNative(size_t size);
extern Byte *ResolveObject(Byte *world, const uint64_t *handle);
extern Byte *FindRoomAtTile(Byte *world, int32_t x, int32_t y);
extern void CollectRoomObjects(Byte *world, const uint64_t *room, ObjectList *out, int32_t kind);
extern void FreeObjectList(void *items);
extern const MaterialJobs *IndexFarmMaterialJobs(const Byte *index, uint32_t cargoUid);
extern void RefreshFarmJob(Byte *queue, Byte *job);
extern void LookupFarmJobNode(const Byte *index, const Byte **node, const int32_t *job);
extern void DropReturnedSupply(Byte *worker, bool keepLoose);
extern const Byte *FindShedSlotJob(const Byte *queue, const uint64_t *shed, int32_t type, int32_t slot);
extern _Bool PutShedStack(Byte *shed, const uint64_t *cargo, int32_t slot);
extern uint64_t ReadPendingSeedKinds(const void *world, uint64_t room);
extern uint64_t ReadQueuedSeedKinds(const void *world, uint64_t room);
extern void StoreInShedJob(Byte *queue, int32_t x, int32_t y, const uint64_t *shed,
                           int32_t slot, const uint64_t *cargo, uint8_t flag);
extern Byte *InsertSaveProperty(void *root, const NativeString *name);
extern const Byte *FindSaveProperty(void *root, const NativeString *name);
extern void AssignNativeText(NativeString *str, const char *text, uint64_t length);
extern Byte *SpawnSupplyCrate(void *context, float x, float y, uint32_t kind, int32_t units);
extern void RemoveSupplyCrate(Byte *world, const uint64_t *handle);
extern const char ObjectKeyPrefix;
extern void MakeTransactionKey(NativeString *out, const char *prefix, const Byte *definition);
extern void AddTransaction(Byte *finance, int32_t amount, const NativeString *key);
extern void FreeString(NativeString *text);

#define FIELD(type, object, offset) (*(type *)((object) + (offset)))
#define NoHandle UINT64_MAX

_Static_assert(sizeof(OrderState) == 112, "writable state layout changed");

static Byte *CurrentWorld(void) {
    return Game ? FIELD(Byte *, Game, 0x198) : NULL;
}

static uint32_t Kind(const Byte *object) { return FIELD(const uint32_t, object, 0x40); }
static uint64_t Handle(const Byte *object) { return FIELD(const uint64_t, object, 0x38); }
static int ValidHandle(uint64_t handle) {
    return (uint32_t)handle != UINT32_MAX && (uint32_t)(handle >> 32) != UINT32_MAX;
}

static int FertilizerKind(uint32_t kind) { return kind == Compost || kind == Premium; }

static uint32_t SeedRoom(uint32_t kind) {
    if (kind - FirstCrop <= 3) return Garden;
    if (kind - 0x17a <= 3) return Orchard;
    if (kind - 0x17e <= 2) return Farm;
    if (kind - FirstFlower <= LastFlower - FirstFlower) return FlowerGarden;
    return 0;
}

static uint32_t OrderLimit(uint32_t kind) {
    return FertilizerKind(kind) ? MaxBuyAmount : SeedRoom(kind) ? MaxSeedBuyAmount : 0;
}

static int InstalledShed(const Byte *shed) {
    return shed && Kind(shed) == Shed && !shed[0x6c] && !shed[0x70] &&
           FIELD(const uint32_t, shed, 0xa8) == 0 && ValidHandle(Handle(shed));
}

static int32_t Tile(const Byte *object, size_t offset) { return (int32_t)FIELD(const float, object, offset); }

static const Byte *FarmRoomAt(Byte *world, const Byte *shed) {
    const Byte *room = FindRoomAtTile(world, Tile(shed, 0x48), Tile(shed, 0x4c));
    if (!room || room[0xc2]) return NULL;
    const uint32_t kind = FIELD(const uint32_t, room, 0x38);
    return kind == Farm || kind == Garden || kind == Orchard || kind == FlowerGarden ? room : NULL;
}

static void ResetState(OrderState *state, Byte *world) {
    state->world = world;
    state->count = 0;
    state->buyAmount = 0;
    state->buyInterval = InitialBuyInterval;
    state->farmAutomationMinutes = 0;
    state->nextLedgerCheck = 0;
    state->nextBuyCheck = 0;
    state->nextSeedCheck = 0;
    state->seedBuyAmount = 0;
    state->seedBuyMinutes = InitialSeedMinutes;
    state->loanCount = 0;
    state->manualFertilizer = InitialManualFertilizer;
    state->manualSeed = InitialManualSeeds;
    state->nextLoanCheck = 0;
    state->shedSettingCount = 0;
}

static OrderState *StateFor(Byte *world) {
    if (FertilizerOrders.world != world) ResetState(&FertilizerOrders, world);
    return &FertilizerOrders;
}

static int EnsureOrderStorage(OrderState *state) {
    if (!state->orders) state->orders = AllocateNative(MaxOrders * sizeof(Order));
    return state->orders != NULL;
}

static const Byte *BoundStoreJob(const Byte *world, const Order *order, int *usedForInstallation) {
    const MaterialJobs *jobs = IndexFarmMaterialJobs(world + 0x1d8, (uint32_t)order->cargo);
    if (!jobs || !jobs->items) return NULL;
    for (int32_t i = 0; i < jobs->count && i < jobs->capacity; ++i) {
        const Byte *job = jobs->items[i];
        if (!job || FIELD(const uint64_t, job, 0xc0) != order->cargo) continue;
        const uint32_t type = FIELD(const uint32_t, job, 0x20);
        if (type == StoreInObjectJob && FIELD(const uint64_t, job, 0x70) == order->shed) return job;
        if (type == InstallObjectJob && usedForInstallation) *usedForInstallation = 1;
    }
    return NULL;
}

static int ShipmentSettled(Byte *world, Order *order, const Byte *cargo) {
    if (!cargo || Kind(cargo) != 2 || FIELD(const uint32_t, cargo, 0x238) != order->kind) return 1;
    const int32_t units = FIELD(const int32_t, cargo, 0x23c);
    if (units <= 0) return 1;
    const uint64_t carrier = FIELD(const uint64_t, cargo, 0x98);
    if (carrier == order->shed) return 1;
    if (ValidHandle(carrier)) {
        const Byte *owner = ResolveObject(world, &carrier);
        if (owner && Kind(owner) == Shed) return 1;
    } else {
        const Byte *room = FindRoomAtTile(world, Tile(cargo, 0x48), Tile(cargo, 0x4c));
        const uint32_t roomKind = room ? FIELD(const uint32_t, room, 0x38) : 0;
        if (roomKind != Storage && roomKind != Deliveries) {
            int usedForInstallation = 0;
            if (!BoundStoreJob(world, order, &usedForInstallation) &&
                (usedForInstallation || (uint32_t)units < order->units)) return 1;
        }
    }
    if ((uint32_t)units < order->units) order->units = (uint32_t)units;
    return 0;
}

static void PruneArrivedOrders(OrderState *state) {
    uint32_t retained = 0;
    const int32_t *pending = FIELD(const int32_t *, state->world, 0x600);
    for (uint32_t i = 0; i < state->count; ++i) {
        Order *order = &state->orders[i];
        if (ValidHandle(order->cargo)) {
            Byte *cargo = ResolveObject(state->world, &order->cargo);
            if (ShipmentSettled(state->world, order, cargo)) continue;
        } else if (pending && OrderLimit(order->kind) && pending[order->kind] == 0) {
            /* A saved destination without a crate or a native pending shipment cannot arrive. */
            continue;
        }
        if (i != retained) state->orders[retained] = *order;
        ++retained;
    }
    state->count = retained;
}

uint32_t ReadAutoFertilizerThreshold(Byte *world) {
    return world && world == CurrentWorld() ? StateFor(world)->buyAmount : 0;
}

_Bool FarmPurchasePolicyEnabled(void) { return FarmPurchaseHookOpcode == 0x90; }
_Bool FarmAutomationPolicyEnabled(void) { return FarmAutomationHookOpcode == 0xf8; }
_Bool FarmSeedPolicyEnabled(void) { return FarmSeedHookOpcode == 0xf8; }

uint32_t ReadAutoSeedPurchaseAmount(const void *world) {
    const Byte *current = CurrentWorld();
    return world && world == current ? StateFor((Byte *)current)->seedBuyAmount : 0;
}

void SetAutoSeedPurchaseAmount(Byte *world, uint32_t amount) {
    if (!world || world != CurrentWorld()) return;
    OrderState *state = StateFor(world);
    if (!state->seedBuyAmount) state->nextSeedCheck = 0;
    state->seedBuyAmount = amount <= MaxSeedBuyAmount ? amount : MaxSeedBuyAmount;
}

uint32_t ReadAutoSeedPurchaseInterval(Byte *world) {
    return world && world == CurrentWorld() ? StateFor(world)->seedBuyMinutes : InitialSeedMinutes;
}

void SetAutoSeedPurchaseInterval(Byte *world, uint32_t minutes) {
    if (!world || world != CurrentWorld() || !ValidFarmInterval(minutes)) return;
    OrderState *state = StateFor(world);
    if (state->nextSeedCheck > 0) {
        const double next = state->nextSeedCheck - state->seedBuyMinutes + minutes;
        state->nextSeedCheck = next > 0 ? next : 0;
    }
    state->seedBuyMinutes = minutes;
}

int32_t ReadFarmAutomationInterval(void) {
    Byte *world = CurrentWorld();
    return world ? (int32_t)StateFor(world)->farmAutomationMinutes : 0;
}

void SetFarmAutomationInterval(int32_t minutes) {
    Byte *world = CurrentWorld();
    if (world && (minutes == 0 || ValidFarmInterval((uint32_t)minutes)))
        StateFor(world)->farmAutomationMinutes = (uint32_t)minutes;
}

void SetAutoFertilizerThreshold(Byte *world, uint32_t amount) {
    if (!world || world != CurrentWorld()) return;
    OrderState *state = StateFor(world);
    state->buyAmount = amount <= MaxBuyAmount ? amount : MaxBuyAmount;
}

static int ValidBuyInterval(uint32_t minutes) {
    switch (minutes) {
        case 30: case 60: case 120: case 240: case 480: case 720: case 1440: case 2880: case 4320:
        case 7200: case 10080: return 1;
        default: return 0;
    }
}

uint32_t ReadAutoFertilizerInterval(Byte *world) {
    return world && world == CurrentWorld() ? StateFor(world)->buyInterval : InitialBuyInterval;
}

void SetAutoFertilizerInterval(Byte *world, uint32_t minutes) {
    if (!world || world != CurrentWorld() || !ValidBuyInterval(minutes)) return;
    OrderState *state = StateFor(world);
    if (state->nextBuyCheck > 0) {
        /* Adjust from the previous check, so changing a preference does not restart the wait. */
        state->nextBuyCheck += (double)minutes - state->buyInterval;
    }
    state->buyInterval = minutes;
}

static const Byte *Definition(uint32_t kind) {
    return ObjectDefinitions && ObjectDefinitionCount > 0 && kind < (uint32_t)ObjectDefinitionCount
           ? ObjectDefinitions + kind * 0x198 : NULL;
}

static uint32_t CrateLimit(uint32_t kind) {
    const Byte *definition = Definition(kind);
    const int32_t units = definition ? FIELD(const int32_t, definition, 0x5c) : 0;
    return units > 0 ? (uint32_t)units : 0;
}

static int32_t FindShedSlot(Byte *shed, uint32_t kind, uint32_t subtype, uint32_t units);

static uint32_t SupplyCargoUnits(const Byte *cargo, uint32_t kind) {
    if (!cargo || cargo[0x6c] || cargo[0x70]) return 0;
    if (Kind(cargo) == kind) return 1;
    if (Kind(cargo) == 1 && !cargo[0x23d] && FIELD(const uint32_t, cargo, 0x238) == kind) return 1;
    if (Kind(cargo) != 2 || FIELD(const uint32_t, cargo, 0x238) != kind) return 0;
    const int32_t units = FIELD(const int32_t, cargo, 0x23c);
    return units > 0 ? (uint32_t)units : 0;
}

#include "manual_shed.inc"

static uint32_t IncomingShedSupply(Byte *world, const Byte *shed, uint32_t kind, uint64_t excluded) {
    const Byte *definition = Definition(Shed);
    const uint32_t slots = definition ? FIELD(const uint32_t, definition, 0x7c) : 0;
    if (!slots || slots > ShedSlotLimit) return 0;
    const uint64_t shedHandle = Handle(shed);
    uint32_t units = 0;
    uint64_t seen[ShedSlotLimit];
    uint32_t count = 0;
    for (uint32_t slot = 0; slot < slots; ++slot) {
        const Byte *job = FindShedSlotJob(world + 0xe8, &shedHandle, StoreInObjectJob, (int32_t)slot);
        if (!job || FIELD(const uint64_t, job, 0x70) != shedHandle) continue;
        const uint64_t cargoHandle = FIELD(const uint64_t, job, 0xc0);
        if (cargoHandle == excluded || !ValidHandle(cargoHandle)) continue;
        uint32_t index = 0;
        while (index < count && seen[index] != cargoHandle) ++index;
        if (index < count) continue;
        seen[count++] = cargoHandle;
        const Byte *cargo = ResolveObject(world, &cargoHandle);
        if (!cargo || FIELD(const uint64_t, cargo, 0x98) == shedHandle) continue;
        const uint32_t quantity = SupplyCargoUnits(cargo, kind);
        if (quantity > MaxShedStock - units) return MaxShedStock + 1;
        units += quantity;
    }
    return units;
}

static uint32_t PackedFertilizerUnits(Byte *world, const Order *order, const Byte *cargo, uint32_t quantity) {
    if (!FertilizerKind(order->kind) || quantity >= order->units || ShedAdmissionInstruction != 0xe9)
        return quantity;

    /* The head owns only its remaining paid units. Native supply subtracts the returned crate size. */
    const int32_t *pending = FIELD(const int32_t *, world, 0x600);
    if (!pending || pending[order->kind] < (int32_t)order->units) return quantity;
    Byte *shed = ResolveObject(world, &order->shed);
    if (!InstalledShed(shed)) return quantity;
    const uint32_t reserved = IncomingShedSupply(world, shed, order->kind, Handle(cargo));
    if (FindShedSlot(shed, order->kind, FIELD(const uint32_t, cargo, 0x44), order->units + reserved) < 0)
        return quantity;

    return order->units;
}

uint32_t CapAndTagFertilizer(uint32_t kind, Byte *cargo, uint32_t quantity, const Byte *ledger) {
    if (!OrderLimit(kind) || !quantity || !cargo || Kind(cargo) != 2 || !ValidHandle(Handle(cargo)))
        return quantity;
    Byte *world = CurrentWorld();
    if (!world || ledger != world + 0x600) return quantity;
    OrderState *state = StateFor(world);
    Order *head = NULL;
    for (uint32_t i = 0; i < state->count; ++i) {
        Order *order = &state->orders[i];
        if (order->kind == kind && !ValidHandle(order->cargo)) { head = order; break; }
    }
    if (!head) return quantity;
    if (head->ahead) {
        if (quantity > head->ahead) quantity = head->ahead;
    } else {
        quantity = PackedFertilizerUnits(world, head, cargo, quantity);
        if (quantity > head->units) quantity = head->units;
        if (quantity == head->units) {
            head->cargo = Handle(cargo);
        } else if (state->count < MaxOrders) {
            /* Allow for native definitions with smaller physical packs. */
            Order *part = &state->orders[state->count++];
            part->shed = head->shed;
            part->cargo = Handle(cargo);
            part->kind = kind;
            part->ahead = 0;
            part->units = quantity;
            head->units -= quantity;
        }
    }
    for (uint32_t i = 0; i < state->count; ++i) {
        Order *order = &state->orders[i];
        if (order->kind == kind && !ValidHandle(order->cargo))
            order->ahead = order->ahead > quantity ? order->ahead - quantity : 0;
    }
    return quantity;
}

static const Order *FindCargoOrder(const Byte *cargo) {
    if (!cargo || Kind(cargo) != 2) return NULL;
    const uint32_t kind = FIELD(const uint32_t, cargo, 0x238);
    if (!OrderLimit(kind)) return NULL;
    const uint64_t handle = Handle(cargo);
    OrderState *state = &FertilizerOrders;
    if (!ValidHandle(handle) || state->world != CurrentWorld()) return NULL;
    for (uint32_t i = 0; i < state->count; ++i) {
        const Order *order = &state->orders[i];
        if (order->cargo == handle && order->kind == kind) return order;
    }
    return NULL;
}

int AllowFarmCargoStorage(const uint64_t *shedHandle, const uint64_t *cargoHandle) {
    Byte *world = CurrentWorld();
    const OrderState *state = &FertilizerOrders;
    if (!world || state->world != world || !state->count || !shedHandle || !cargoHandle ||
        !ValidHandle(*shedHandle) || !ValidHandle(*cargoHandle)) return 1;

    const Byte *cargo = ResolveObject(world, cargoHandle);
    if (!cargo) return 1;
    const uint32_t type = Kind(cargo);
    const uint32_t kind = type == 2 || (type == 1 && !cargo[0x23d]) ? FIELD(const uint32_t, cargo, 0x238) : type;
    if (!FertilizerKind(kind)) return 1;
    const Order *binding = FindCargoOrder(cargo);
    if (binding) return binding->shed == *shedHandle;
    if (ShedAdmissionInstruction != 0xe9) return 1;

    uint32_t protectedUnits = 0;
    int paidOutstanding = 0;
    for (uint32_t i = 0; i < state->count; ++i) {
        const Order *order = &state->orders[i];
        if (order->shed != *shedHandle || order->kind != kind) continue;
        uint32_t units = order->units;
        if (ValidHandle(order->cargo)) {
            const Byte *shipment = ResolveObject(world, &order->cargo);
            if (!shipment || FIELD(const uint64_t, shipment, 0x98) == *shedHandle) continue;
            units = SupplyCargoUnits(shipment, kind);
        }
        if (!units) continue;
        paidOutstanding = 1;
        if (!ValidHandle(order->cargo) || !BoundStoreJob(world, order, NULL)) {
            if (units > MaxShedStock - protectedUnits) return 0;
            protectedUnits += units;
        }
    }
    if (!paidOutstanding) return 1;

    Byte *shed = ResolveObject(world, shedHandle);
    const uint32_t quantity = SupplyCargoUnits(cargo, kind);
    if (!InstalledShed(shed) || !quantity) return 1;
    const uint32_t incoming = IncomingShedSupply(world, shed, kind, *cargoHandle);
    const uint64_t projected = (uint64_t)quantity + incoming + protectedUnits;
    return projected <= MaxShedStock &&
           FindShedSlot(shed, kind, FIELD(const uint32_t, cargo, 0x44), (uint32_t)projected) >= 0;
}

static int IdleFarmInstallation(const Byte *job, uint32_t kind) {
    return FIELD(const uint32_t, job, 0x20) == InstallObjectJob &&
           FIELD(const uint32_t, job, 0x4c) == kind && !job[0x58] && !FIELD(const uint32_t, job, 0x5c) &&
           FIELD(const uint64_t, job, 0x70) == NoHandle && FIELD(const uint64_t, job, 0x78) == NoHandle &&
           FIELD(const uint64_t, job, 0x80) == NoHandle && FIELD(const uint64_t, job, 0xb8) == NoHandle;
}

static int OnlyIdleFarmInstallations(const Byte *world, const Order *order) {
    const MaterialJobs *jobs = IndexFarmMaterialJobs(world + 0x1d8, (uint32_t)order->cargo);
    if (!jobs || !jobs->items || jobs->count > jobs->capacity) return 0;
    int hasPlanting = 0;
    for (int32_t i = 0; i < jobs->count; ++i) {
        const Byte *job = jobs->items[i];
        if (!job || FIELD(const uint64_t, job, 0xc0) != order->cargo) continue;
        if (!IdleFarmInstallation(job, order->kind)) return 0;
        hasPlanting = 1;
    }
    return hasPlanting;
}

int HasBoundFertilizer(const Byte *cargo) {
    const Order *order = FindCargoOrder(cargo);
    if (!order) return 0;
    /* Native planting can stage this seed without changing the paid destination. */
    return !SeedRoom(order->kind) || !OnlyIdleFarmInstallations(CurrentWorld(), order);
}

int BoundFarmDeliveryMatches(const Byte *cargo, const uint64_t *shed) {
    const Order *order = FindCargoOrder(cargo);
    return order && order->shed == *shed;
}

static int32_t FindShedSlotInRange(Byte *shed, uint32_t kind, uint32_t subtype, uint32_t units,
                                   uint32_t first, int32_t last) {
    typedef int32_t (*FindSlot)(Byte *, uint32_t, uint32_t, uint32_t, uint32_t, int32_t);
    FindSlot findSlot = FIELD(FindSlot, FIELD(Byte *, shed, 0), 0x70);
    return findSlot(shed, kind, subtype, units, first, last);
}

static int32_t FindShedSlot(Byte *shed, uint32_t kind, uint32_t subtype, uint32_t units) {
    return FindShedSlotInRange(shed, kind, subtype, units, 0, -1);
}

void RouteBoundFertilizer(Byte *world, const Byte *cargo) {
    const Order *order = FindCargoOrder(cargo);
    if (!order || !world || world != CurrentWorld()) return;
    Byte *shed = ResolveObject(world, &order->shed);
    if (!InstalledShed(shed)) return;
    const uint32_t units = FIELD(const uint32_t, cargo, 0x23c);
    const uint32_t kind = FIELD(const uint32_t, cargo, 0x238);
    if (!units || kind != order->kind) return;
    const Byte *room = FarmRoomAt(world, shed);
    if (!room) return;
    const uint32_t roomKind = FIELD(const uint32_t, room, 0x38);
    if (SeedRoom(kind) ? SeedRoom(kind) != roomKind : roomKind == FlowerGarden) return;
    int32_t slot = FindShedSlot(shed, kind, FIELD(const uint32_t, cargo, 0x44), units);
    if (slot < 0) return;
    StoreInShedJob(world + 0xe8, Tile(shed, 0x48), Tile(shed, 0x4c),
                   (const uint64_t *)(shed + 0x38), slot, (const uint64_t *)(cargo + 0x38), 0);
}

static uint32_t AffordableUnits(Byte *world, const Byte *definition, uint32_t units) {
    const int64_t price = definition ? -(int64_t)FIELD(const int32_t, definition, 0x68) : 0;
    if (price <= 0 || price > INT32_MAX) return 0;
    const uint32_t transactionLimit = (uint32_t)(INT32_MAX / price);
    if (units > transactionLimit) units = transactionLimit;
    if (world[0x4616]) return units;
    const double cash = FIELD(float, world, 0x7f0);
    if (!(cash >= (double)price)) return 0;
    return cash >= (double)price * units ? units : (uint32_t)(cash / (double)price);
}

/* The native crate factory registers an ordinary living object. Native store
 * handles attaching/merging it and persistence. Only a successful store is billed. */
_Bool BuyDirectForShed(Byte *world, uint32_t kind, Byte *shed, uint32_t units, int32_t slot) {
    const Byte *definition = Definition(kind);
    if (!units || units > OrderLimit(kind) || AffordableUnits(world, definition, units) != units)
        return 0;
    Byte *cargo = SpawnSupplyCrate(NULL, (float)Tile(shed, 0x48), (float)Tile(shed, 0x4c), kind, (int32_t)units);
    if (!cargo) return 0;
    const uint64_t handle = Handle(cargo);
    if (!ValidHandle(handle)) return 0;
    if (Kind(cargo) != 2 || FIELD(const uint32_t, cargo, 0x238) != kind ||
        FIELD(const uint32_t, cargo, 0x23c) != units ||
        FindShedSlotInRange(shed, kind, FIELD(const uint32_t, cargo, 0x44), units, (uint32_t)slot, slot) != slot ||
        !PutShedStack(shed, &handle, slot)) {
        RemoveSupplyCrate(world, &handle);
        return 0;
    }
    NativeString key;
    MakeTransactionKey(&key, &ObjectKeyPrefix, definition);
    const int32_t debit = FIELD(const int32_t, definition, 0x68) * (int32_t)units;
    AddTransaction(world + 0x7c0, debit, &key);
    FreeString(&key);
    return 1;
}

static uint64_t PlantedSeedKinds(Byte *world, const Byte *room) {
    const uint64_t *roomHandle = (const uint64_t *)(room + 0x30);
    uint64_t kinds = 0;
    ObjectList objects = {0};
    CollectRoomObjects(world, roomHandle, &objects, -1);
    const uint32_t roomKind = FIELD(const uint32_t, room, 0x38);
    for (int32_t i = 0; objects.items && i < objects.count && i < objects.capacity; ++i) {
        const Byte *crop = ResolveObject(world, &objects.items[i]);
        if (!crop || !crop[0x1e8] || ValidHandle(FIELD(const uint64_t, crop, 0x98))) continue;
        const uint32_t kind = Kind(crop);
        if (SeedRoom(kind) == roomKind && FindRoomAtTile(world, Tile(crop, 0x48), Tile(crop, 0x4c)) == room)
            kinds |= UINT64_C(1) << (kind - FirstCrop);
    }
    if (objects.items) FreeObjectList(objects.items);
    return kinds;
}

static uint64_t StockedSeedKinds(Byte *world, const Byte *shed, uint32_t slots) {
    uint64_t kinds = 0;
    for (uint32_t slot = 0; slot < slots; ++slot) {
        const Byte *stock = ResolveObject(world, (const uint64_t *)(shed + 0xd8 + slot * 8));
        if (!stock || stock[0x6c] || stock[0x70] || Kind(stock) != 2 ||
            FIELD(const uint64_t, stock, 0x98) != Handle(shed) ||
            FIELD(const int32_t, stock, 0x23c) <= 0) continue;
        const uint32_t kind = FIELD(const uint32_t, stock, 0x238);
        if (SeedRoom(kind)) kinds |= UINT64_C(1) << (kind - FirstCrop);
    }
    return kinds;
}

static uint64_t UnstockedQueuedSeeds(Byte *world, const Byte *room, const Byte *shed, uint32_t slots) {
    const uint64_t *roomHandle = (const uint64_t *)(room + 0x30);
    uint64_t missing = ReadQueuedSeedKinds(world, *roomHandle);
    if (!missing) return 0;
    const int32_t *nativePending = FIELD(const int32_t *, world, 0x600);
    if (!nativePending) return 0;
    missing &= ~StockedSeedKinds(world, shed, slots);
    for (uint64_t active = missing; active; active &= active - 1) {
        const uint32_t bit = (uint32_t)__builtin_ctzll(active);
        const uint32_t kind = FirstCrop + bit;
        if (!SeedRoom(kind) || nativePending[kind] > 0) missing &= ~(UINT64_C(1) << bit);
    }
    if (!missing) return 0;

    ObjectList nearby = {0};
    CollectRoomObjects(world, roomHandle, &nearby, Shed);
    for (int32_t i = 0; missing && nearby.items && i < nearby.count && i < nearby.capacity; ++i) {
        const Byte *other = ResolveObject(world, &nearby.items[i]);
        if (other != shed && InstalledShed(other) && FarmRoomAt(world, other) == room)
            missing &= ~StockedSeedKinds(world, other, slots);
    }
    if (nearby.items) FreeObjectList(nearby.items);
    return missing;
}

static Byte *IdleShedStock(Byte *world, const Byte *shed, uint32_t slot) {
    const uint64_t *shedHandle = (const uint64_t *)(shed + 0x38);
    const uint64_t *handle = (const uint64_t *)(shed + 0xd8 + slot * 8);
    Byte *stack = ResolveObject(world, handle);
    if (!stack || stack[0x6c] || stack[0x70] || Kind(stack) != 2 ||
        FIELD(const uint64_t, stack, 0x98) != *shedHandle ||
        !OrderLimit(FIELD(const uint32_t, stack, 0x238))) return NULL;
    const int32_t units = FIELD(const int32_t, stack, 0x23c);
    if (units <= 0 || units > MaxShedStock || FindShedSlotJob(world + 0xe8, shedHandle, StoreInObjectJob, (int32_t)slot))
        return NULL;
    const MaterialJobs *source = IndexFarmMaterialJobs(world + 0x1d8, (uint32_t)*handle);
    const MaterialJobs *target = IndexFarmMaterialJobs(world + 0x220, (uint32_t)*handle);
    return (source && source->count) || (target && target->count) ? NULL : stack;
}

static int ConsolidateShedStock(Byte *world, Byte *shed, uint32_t slots, uint32_t needed) {
    uint32_t freed = 0;
    for (uint32_t target = 0; target < slots; ++target) {
        Byte *stock = IdleShedStock(world, shed, target);
        if (!stock) continue;
        for (uint32_t source = target + 1; source < slots; ++source) {
            Byte *donor = IdleShedStock(world, shed, source);
            if (!donor || donor == stock || FIELD(uint32_t, stock, 0x238) != FIELD(uint32_t, donor, 0x238) ||
                FIELD(uint32_t, stock, 0x44) != FIELD(uint32_t, donor, 0x44)) continue;
            uint64_t *sourceSlot = (uint64_t *)(shed + 0xd8 + source * 8);
            const uint64_t handle = *sourceSlot;
            /* Let native intake enforce the current capacity on the resulting total. */
            *sourceSlot = NoHandle;
            if (!PutShedStack(shed, &handle, (int32_t)target)) *sourceSlot = handle;
            else if (++freed == needed) return 1;
        }
    }
    return freed != 0;
}

static uint32_t ReceivableReserved(Byte *shed, uint32_t slots, uint64_t reservations,
                                   uint32_t kind, uint32_t limit, uint32_t *selected) {
    if (!limit) return 0;
    if (!reservations) {
        uint32_t accepted = 0;
        while (accepted < limit) {
            const uint32_t units = accepted + (limit - accepted + 1) / 2;
            const int32_t slot = FindShedSlot(shed, kind, 0, units);
            if (slot >= 0) {
                accepted = units;
                *selected = (uint32_t)slot;
            } else limit = units - 1;
        }
        return accepted;
    }
    uint32_t best = 0;
    for (uint32_t slot = 0; slot < slots && best < limit; ++slot) {
        if ((reservations & (UINT64_C(1) << slot)) ||
            FindShedSlotInRange(shed, kind, 0, best + 1, slot, (int32_t)slot) != (int32_t)slot) continue;
        uint32_t ceiling = limit;
        ++best;
        while (best < ceiling) {
            const uint32_t units = best + (ceiling - best + 1) / 2;
            if (FindShedSlotInRange(shed, kind, 0, units, slot, (int32_t)slot) == (int32_t)slot) best = units;
            else ceiling = units - 1;
        }
        *selected = slot;
    }
    return best;
}

static uint64_t ReserveOutstanding(OrderState *state, Byte *shed, uint32_t slots, uint64_t *reservations) {
    const uint64_t shedHandle = Handle(shed);
    uint64_t unsettledKinds = 0;
    int needsEmptySpace = 0;
    for (uint32_t i = 0; i < state->count; ++i) {
        const Order *order = &state->orders[i];
        if (order->shed != shedHandle) continue;
        unsettledKinds |= UINT64_C(1) << (order->kind - Compost);
        if (ValidHandle(order->cargo) && BoundStoreJob(state->world, order, NULL)) continue;
        uint32_t slot;
        if (ReceivableReserved(shed, slots, *reservations, order->kind, order->units, &slot) == order->units)
            *reservations |= UINT64_C(1) << slot;
        else needsEmptySpace = 1;
    }
    if (!needsEmptySpace) return unsettledKinds;
    for (uint32_t slot = 0; slot < slots; ++slot) {
        const uint64_t occupant = FIELD(const uint64_t, shed, 0xd8 + slot * 8);
        if (!ValidHandle(occupant) || !ResolveObject(state->world, &occupant)) *reservations |= UINT64_C(1) << slot;
    }
    return unsettledKinds;
}

static void RestockKind(OrderState *state, Byte *shed, uint32_t slots, uint64_t reservations,
                        uint32_t kind, uint32_t wanted) {
    const int expanded = ShedAdmissionInstruction == 0xe9;
    if (SeedRoom(kind) || !expanded) {
        const uint32_t crate = CrateLimit(kind);
        if (wanted > crate) wanted = crate;
    }
    const uint32_t limit = AffordableUnits(state->world, Definition(kind), wanted);
    if (!limit) return;
    uint32_t slot = 0;
    uint32_t units = ReceivableReserved(shed, slots, reservations, kind, limit, &slot);
    if (!units && !reservations && FertilizerKind(kind) && expanded &&
        ConsolidateShedStock(state->world, shed, slots, 1))
        units = ReceivableReserved(shed, slots, reservations, kind, limit, &slot);
    const uint32_t checkedOut = state->loanCount ? LoanedShedUnits(state, Handle(shed), kind) : 0;
    if (units && (expanded || checkedOut)) {
        /* Existing native intake jobs own space even when they use a different slot. */
        const uint32_t incoming = IncomingShedSupply(state->world, shed, kind, NoHandle) + checkedOut;
        if (incoming && FindShedSlot(shed, kind, 0, units + incoming) < 0) {
            uint32_t available = 0;
            while (available < units) {
                const uint32_t candidate = available + (units - available + 1) / 2;
                if (FindShedSlot(shed, kind, 0, candidate + incoming) >= 0) available = candidate;
                else units = candidate - 1;
            }
            units = available;
        }
    }
    if (units) BuyDirectForShed(state->world, kind, shed, units, (int32_t)slot);
}

static void PurchaseSeedKinds(OrderState *state, Byte *shed, uint32_t slots, uint32_t roomKind,
                              uint64_t kinds, uint64_t reservations) {
    for (uint64_t active = kinds; active; active &= active - 1) {
        const uint32_t kind = FirstCrop + (uint32_t)__builtin_ctzll(active);
        if (SeedRoom(kind) != roomKind) continue;
        RestockKind(state, shed, slots, reservations, kind, state->seedBuyAmount);
    }
}

static void BuySeedsForShed(OrderState *state, Byte *shed, const Byte *room, uint32_t slots) {
    const uint32_t roomKind = FIELD(const uint32_t, room, 0x38);
    const uint64_t pending = ReadPendingSeedKinds(state->world, FIELD(const uint64_t, room, 0x30)) |
                             UnstockedQueuedSeeds(state->world, room, shed, slots);
    const uint64_t missing = pending ? pending & ~StockedSeedKinds(state->world, shed, slots) : 0;
    if (missing && ShedAdmissionInstruction == 0xe9) {
        uint32_t needed = 0;
        for (uint64_t active = missing; active; active &= active - 1) {
            const uint32_t kind = FirstCrop + (uint32_t)__builtin_ctzll(active);
            if (SeedRoom(kind) == roomKind && FindShedSlot(shed, kind, 0, 1) < 0) ++needed;
        }
        if (needed) ConsolidateShedStock(state->world, shed, slots, needed);
    }

    uint64_t reservations = 0;
    const uint64_t unsettledKinds = ReserveOutstanding(state, shed, slots, &reservations) >> (FirstCrop - Compost);
    PurchaseSeedKinds(state, shed, slots, roomKind, missing & ~unsettledKinds, reservations);
    PurchaseSeedKinds(state, shed, slots, roomKind, pending & ~(missing | unsettledKinds), reservations);
    const uint64_t existing = PlantedSeedKinds(state->world, room) & ~(pending | unsettledKinds);
    PurchaseSeedKinds(state, shed, slots, roomKind, existing, reservations);
}

static void ResumePaidFertilizer(Byte *world, Byte *shed, uint32_t slots, const Order *order) {
    if (!ValidHandle(order->cargo) || BoundStoreJob(world, order, NULL)) return;
    const Byte *cargo = ResolveObject(world, &order->cargo);
    if (!cargo || cargo[0x6c] || cargo[0x6e] || cargo[0x70] || FIELD(const uint32_t, cargo, 0xa8) ||
        ValidHandle(FIELD(const uint64_t, cargo, 0x98))) return;
    const Byte *source = FindRoomAtTile(world, Tile(cargo, 0x48), Tile(cargo, 0x4c));
    if (!source || source[0xc2]) return;
    const uint32_t sourceKind = FIELD(const uint32_t, source, 0x38);
    if (sourceKind != Storage && sourceKind != Deliveries) return;

    const uint32_t subtype = FIELD(const uint32_t, cargo, 0x44);
    int32_t slot = FindShedSlot(shed, order->kind, subtype, order->units);
    if (slot < 0 && ConsolidateShedStock(world, shed, slots, 1))
        slot = FindShedSlot(shed, order->kind, subtype, order->units);
    if (slot < 0 || !OnlyIdleFarmInstallations(world, order)) return;

    /* Recover a stored crate claimed by idle field work without cancelling that work. */
    RouteBoundFertilizer(world, cargo);
    if (!BoundStoreJob(world, order, NULL)) return;
    for (;;) {
        const MaterialJobs *jobs = IndexFarmMaterialJobs(world + 0x1d8, (uint32_t)order->cargo);
        if (!jobs || !jobs->items || jobs->count > jobs->capacity) return;
        Byte *job = NULL;
        for (int32_t i = jobs->count; i-- > 0;) {
            Byte *candidate = jobs->items[i];
            if (candidate && FIELD(const uint64_t, candidate, 0xc0) == order->cargo &&
                IdleFarmInstallation(candidate, order->kind)) {
                job = candidate;
                break;
            }
        }
        if (!job) return;
        FIELD(uint64_t, job, 0xc0) = NoHandle;
        RefreshFarmJob(world + 0xe8, job);
    }
}

static void BuyFertilizerForShed(OrderState *state, Byte *shed, uint32_t kind, uint32_t slots) {
    uint64_t reservations = 0;
    const uint64_t unsettledKinds = ReserveOutstanding(state, shed, slots, &reservations);
    if (!(unsettledKinds & (UINT64_C(1) << (kind - Compost))))
        RestockKind(state, shed, slots, reservations, kind, state->buyAmount);
}

void CheckAutomaticFertilizer(Byte *ledger) {
    Byte *world = CurrentWorld();
    if (!world || ledger != world + 0x600) return;
    OrderState *state = StateFor(world);
    const double now = FIELD(double, world, 0x80);
    if (!(now >= 0 && now < 0x1p52)) return;
    if (state->loanCount && (state->nextLoanCheck <= now || state->nextLoanCheck > now + 1.0)) {
        state->nextLoanCheck = now + 1.0;
        ReturnDetachedShedLoans(state);
    }
    const uint32_t mode = FIELD(uint32_t, world, 0x46b4);
    const int buyEnabled = FarmPurchasePolicyEnabled() && state->buyAmount && (mode == CompostMode || mode == PremiumMode);
    const int seedEnabled = FarmSeedPolicyEnabled() && state->seedBuyAmount;
    if (!state->count && !buyEnabled && !seedEnabled) return;
    /* A clock reset should neither stall future checks nor trigger an extra purchase. */
    if (state->nextBuyCheck - now > state->buyInterval + 1.0) state->nextBuyCheck = now + state->buyInterval;
    const uint32_t seedInterval = state->seedBuyMinutes;
    if (state->nextSeedCheck - now > seedInterval + 1.0) state->nextSeedCheck = now + seedInterval;
    const int buyDue = buyEnabled && now >= state->nextBuyCheck;
    const int seedDue = seedEnabled && now >= state->nextSeedCheck;
    const int legacyDue = state->count && (now >= state->nextLedgerCheck ||
                                           state->nextLedgerCheck - now > LedgerCheckInterval);
    if ((!buyDue && !seedDue && !legacyDue) || ObjectDefinitionCount <= Shed || !ObjectDefinitions) return;
    const uint32_t slots = FIELD(uint32_t, ObjectDefinitions, Shed * 0x198 + 0x7c);
    if (!slots || slots > ShedSlotLimit) return;
    if (legacyDue || ((buyDue || seedDue) && state->count)) {
        state->nextLedgerCheck = now + LedgerCheckInterval;
        PruneArrivedOrders(state);
        if (ShedAdmissionInstruction == 0xe9) {
            for (uint32_t i = 0; i < state->count; ++i) {
                const Order *order = &state->orders[i];
                if (!FertilizerKind(order->kind) || !ValidHandle(order->cargo)) continue;
                Byte *shed = ResolveObject(world, &order->shed);
                if (InstalledShed(shed) && FarmRoomAt(world, shed))
                    ResumePaidFertilizer(world, shed, slots, order);
            }
        }
    }
    if (!buyDue && !seedDue) return;
    if (buyDue) state->nextBuyCheck = now + state->buyInterval;
    if (seedDue) state->nextSeedCheck = now + seedInterval;
    const uint32_t kind = mode == CompostMode ? Compost : Premium;
    const int32_t count = FIELD(int32_t, world, 0x44b4);
    for (int32_t i = 0; i < count; ++i) {
        /* Registering a crate may grow the native object arrays. */
        Byte **objects = FIELD(Byte **, world, 0x44b8);
        const Byte *occupied = FIELD(const Byte *, world, 0x44c0);
        Byte *shed = occupied[i] ? objects[i] : NULL;
        if (!InstalledShed(shed)) continue;
        const Byte *room = FarmRoomAt(world, shed);
        if (!room) continue;
        if (buyDue && FIELD(const uint32_t, room, 0x38) != FlowerGarden) BuyFertilizerForShed(state, shed, kind, slots);
        if (seedDue && shed[0x1e8]) BuySeedsForShed(state, shed, room, slots);
    }
}

static void OrderKey(NativeString *name, uint32_t index) {
    *name = (NativeString){.data.inlineText = "QoLFertOrder000", .length = 15, .capacity = 15};
    name->data.inlineText[12] += (char)(index / 100);
    name->data.inlineText[13] += (char)(index / 10 % 10);
    name->data.inlineText[14] += (char)(index % 10);
}

static void Hex(char *out, uint64_t value, unsigned digits) {
    for (unsigned i = digits; i; --i) {
        const unsigned nibble = value & 15;
        out[i - 1] = nibble < 10 ? (char)('0' + nibble) : (char)('a' + nibble - 10);
        value >>= 4;
    }
}

static int ReadHex(const char *in, uint64_t *result, unsigned digits) {
    uint64_t value = 0;
    for (unsigned i = 0; i < digits; ++i) {
        const char digit = in[i];
        if (digit >= '0' && digit <= '9') value = value * 16 + (unsigned)(digit - '0');
        else if (digit >= 'a' && digit <= 'f') value = value * 16 + (unsigned)(digit - 'a' + 10);
        else return 0;
    }
    *result = value;
    return 1;
}

static const NativeString OldPolicyKey = {.data.inlineText = "QoLFertPolicy", .length = 13, .capacity = 15};
static const NativeString AmountKey = {.data.inlineText = "QoLFertBuyUnits", .length = 15, .capacity = 15};
static const NativeString CadenceKey = {.data.inlineText = "QoLFertCadence", .length = 14, .capacity = 15};
static const NativeString AutomationKey = {.data.inlineText = "QoLFarmAutoHrs", .length = 14, .capacity = 15};
static const NativeString AutomationMinutesKey = {.data.inlineText = "QoLFarmAutoMin", .length = 14, .capacity = 15};
static const NativeString SeedAmountKey = {.data.inlineText = "QoLSeedBuyUnits", .length = 15, .capacity = 15};
static const NativeString SeedCadenceKey = {.data.inlineText = "QoLSeedCadence", .length = 14, .capacity = 15};
static const NativeString ManualFertilizerKey = {.data.inlineText = "QoLManualFert", .length = 13, .capacity = 15};
static const NativeString ManualSeedKey = {.data.inlineText = "QoLManualSeed", .length = 13, .capacity = 15};

static void IndexedShedKey(NativeString *name, bool setting, uint32_t index) {
    *name = setting ? (NativeString){.data.inlineText = "QoLShedCfg0000", .length = 14, .capacity = 15}
                    : (NativeString){.data.inlineText = "QoLShedLoan0000", .length = 15, .capacity = 15};
    for (uint32_t i = (uint32_t)name->length, n = 0; n < 4; ++n, index /= 10)
        name->data.inlineText[--i] += (char)(index % 10);
}

static void SaveManualReserve(void *root, const NativeString *key, uint32_t units) {
    Byte *property = InsertSaveProperty(root, key);
    if (!property) return;
    FIELD(uint32_t, property, 0x20) = 1;
    FIELD(uint32_t, property, 0x24) = units;
}

static uint32_t LoadManualReserve(void *root, const NativeString *key, uint32_t fallback) {
    const Byte *value = FindSaveProperty(root, key);
    if (!value || FIELD(const uint32_t, value, 0x20) != 1) return fallback;
    const uint32_t units = FIELD(const uint32_t, value, 0x24);
    return units <= MaxManualReserve ? units : fallback;
}

static void SaveShedSettings(const OrderState *state, void *root) {
    uint32_t index = 0;
    for (uint32_t i = 0; i < state->shedSettingCount; ++i) {
        const ShedSetting *settings = &state->shedSettings[i];
        if (!InstalledShed(ResolveObject(state->world, &settings->shed))) continue;
        NativeString key;
        IndexedShedKey(&key, true, index++);
        Byte *property = InsertSaveProperty(root, &key);
        if (!property) return;
        char encoded[EncodedShedSettingLength];
        encoded[0] = 'A';
        Hex(encoded + 1, settings->shed, 16);
        Hex(encoded + 17, (uint32_t)settings->fertilizer, 8);
        Hex(encoded + 25, (uint32_t)settings->seeds, 8);
        FIELD(uint32_t, property, 0x20) = 4;
        AssignNativeText((NativeString *)(property + 0x30), encoded, sizeof(encoded));
    }
}

static void LoadShedSettings(OrderState *state, void *root) {
    for (uint32_t i = 0; i < MaxShedSettings; ++i) {
        NativeString key;
        IndexedShedKey(&key, true, i);
        const Byte *property = FindSaveProperty(root, &key);
        if (!property) break;
        if (FIELD(const uint32_t, property, 0x20) != 4) continue;
        const NativeString *value = (const NativeString *)(property + 0x30);
        if (value->length != EncodedShedSettingLength || value->capacity < value->length || !value->data.heapText) continue;
        const char *encoded = value->data.heapText;
        uint64_t shed, fertilizer, seeds;
        if (encoded[0] != 'A' || !ReadHex(encoded + 1, &shed, 16) || !ReadHex(encoded + 17, &fertilizer, 8) ||
            !ReadHex(encoded + 25, &seeds, 8) || !ValidHandle(shed) ||
            (fertilizer != UINT32_MAX && fertilizer > MaxManualReserve) ||
            (seeds != UINT32_MAX && seeds > MaxManualReserve) || FindShedSetting(state, shed)) continue;
        if (!EnsureShedSettingStorage(state)) return;
        state->shedSettings[state->shedSettingCount++] = (ShedSetting){shed, (int32_t)fertilizer, (int32_t)seeds};
    }
}

static void SaveShedLoans(const OrderState *state, void *root) {
    if (FarmPurchasePolicyEnabled() || state->manualFertilizer != InitialManualFertilizer)
        SaveManualReserve(root, &ManualFertilizerKey, state->manualFertilizer);
    if (FarmSeedPolicyEnabled() || state->manualSeed != InitialManualSeeds)
        SaveManualReserve(root, &ManualSeedKey, state->manualSeed);
    for (uint32_t i = 0; i < state->loanCount; ++i) {
        NativeString key;
        IndexedShedKey(&key, false, i);
        Byte *property = InsertSaveProperty(root, &key);
        if (!property) return;
        const ShedLoan *loan = &state->loans[i];
        char encoded[EncodedLoanLength];
        encoded[0] = 'A';
        Hex(encoded + 1, loan->shed, 16);
        Hex(encoded + 17, loan->worker, 16);
        Hex(encoded + 33, loan->unit, 16);
        Hex(encoded + 49, (uint32_t)loan->job, 8);
        Hex(encoded + 57, loan->kind, 8);
        Hex(encoded + 65, (uint32_t)loan->x, 8);
        Hex(encoded + 73, (uint32_t)loan->y, 8);
        FIELD(uint32_t, property, 0x20) = 4;
        AssignNativeText((NativeString *)(property + 0x30), encoded, sizeof(encoded));
    }
}

static void LoadShedLoans(OrderState *state, void *root) {
    state->manualFertilizer = LoadManualReserve(root, &ManualFertilizerKey, InitialManualFertilizer);
    state->manualSeed = LoadManualReserve(root, &ManualSeedKey, InitialManualSeeds);
    for (uint32_t i = 0; i < MaxShedLoans; ++i) {
        NativeString key;
        IndexedShedKey(&key, false, i);
        const Byte *property = FindSaveProperty(root, &key);
        if (!property) break;
        if (FIELD(const uint32_t, property, 0x20) != 4) continue;
        const NativeString *value = (const NativeString *)(property + 0x30);
        if (value->length != EncodedLoanLength || value->capacity < value->length || !value->data.heapText) continue;
        const char *encoded = value->data.heapText;
        uint64_t shed, worker, unit, job, kind, x, y;
        if (encoded[0] != 'A' || !ReadHex(encoded + 1, &shed, 16) || !ReadHex(encoded + 17, &worker, 16) ||
            !ReadHex(encoded + 33, &unit, 16) || !ReadHex(encoded + 49, &job, 8) ||
            !ReadHex(encoded + 57, &kind, 8) || !ReadHex(encoded + 65, &x, 8) || !ReadHex(encoded + 73, &y, 8) ||
            !ValidHandle(shed) || !ValidHandle(worker) || x > INT32_MAX || y > INT32_MAX ||
            !ValidHandle(unit) || job > INT32_MAX || !OrderLimit((uint32_t)kind) || LoanIndex(state, unit) >= 0) continue;
        if (!EnsureShedLoanStorage(state)) return;
        state->loans[state->loanCount++] = (ShedLoan){shed, worker, unit, (int32_t)job, (uint32_t)kind,
                                                     (int32_t)x, (int32_t)y};
    }
}

static void SaveCadence(void *root, const NativeString *key, uint32_t interval, double nextCheck) {
    if (interval == InitialBuyInterval && !nextCheck) return;
    Byte *property = InsertSaveProperty(root, key);
    if (!property) return;
    char encoded[EncodedCadenceLength];
    const ScheduleTime due = {.minutes = nextCheck};
    encoded[0] = 'A';
    Hex(encoded + 1, interval, 4);
    Hex(encoded + 5, due.bits, 16);
    FIELD(uint32_t, property, 0x20) = 4;
    AssignNativeText((NativeString *)(property + 0x30), encoded, sizeof(encoded));
}

static uint32_t LoadCadence(void *root, const NativeString *key, double *nextCheck) {
    const Byte *property = FindSaveProperty(root, key);
    if (!property || FIELD(const uint32_t, property, 0x20) != 4) return 0;
    const NativeString *value = (const NativeString *)(property + 0x30);
    if (value->length != EncodedCadenceLength || value->capacity < value->length || !value->data.heapText) return 0;
    const char *encoded = value->data.heapText;
    uint64_t minutes;
    ScheduleTime due;
    if (encoded[0] != 'A' || !ReadHex(encoded + 1, &minutes, 4) ||
        !ReadHex(encoded + 5, &due.bits, 16) || !(due.minutes >= 0 && due.minutes <= 0x1p52)) return 0;
    *nextCheck = due.minutes;
    return (uint32_t)minutes;
}

void SaveFertilizerOrders(Byte *world, void *root) {
    if (!root || !world || world != CurrentWorld()) return;
    OrderState *state = StateFor(world);
    SaveShedLoans(state, root);
    SaveShedSettings(state, root);
    if (state->farmAutomationMinutes || FarmAutomationPolicyEnabled()) {
        const uint32_t minutes = state->farmAutomationMinutes;
        /* Keep the whole-hour key readable by older patch versions. */
        Byte *automation = InsertSaveProperty(root, &AutomationKey);
        if (automation) {
            FIELD(uint32_t, automation, 0x20) = 1;
            FIELD(uint32_t, automation, 0x24) = minutes / FarmMinutesPerHour;
        }
        automation = InsertSaveProperty(root, &AutomationMinutesKey);
        if (automation) {
            FIELD(uint32_t, automation, 0x20) = 1;
            FIELD(uint32_t, automation, 0x24) = minutes;
        }
    }
    const int fertilizerActive = FarmPurchasePolicyEnabled();
    const int seedActive = FarmSeedPolicyEnabled();
    if (fertilizerActive || seedActive) PruneArrivedOrders(state);
    if (seedActive || state->seedBuyAmount || state->seedBuyMinutes != InitialSeedMinutes || state->nextSeedCheck) {
        SaveCadence(root, &SeedCadenceKey, state->seedBuyMinutes, state->nextSeedCheck);
        Byte *seedAmount = InsertSaveProperty(root, &SeedAmountKey);
        if (seedAmount) {
            FIELD(uint32_t, seedAmount, 0x20) = 1;
            FIELD(uint32_t, seedAmount, 0x24) = state->seedBuyAmount;
        }
    }
    if (fertilizerActive || state->buyAmount || state->buyInterval != InitialBuyInterval || state->nextBuyCheck) {
        SaveCadence(root, &CadenceKey, state->buyInterval, state->nextBuyCheck);
        Byte *amount = InsertSaveProperty(root, &AmountKey);
        if (amount) {
            FIELD(uint32_t, amount, 0x20) = 1;
            FIELD(uint32_t, amount, 0x24) = state->buyAmount;
        }
    }
    for (uint32_t i = 0; i < state->count; ++i) {
        const Order *order = &state->orders[i];
        NativeString key;
        char encoded[EncodedOrderLength];
        OrderKey(&key, i);
        Byte *property = InsertSaveProperty(root, &key);
        if (!property) return;
        encoded[0] = 'A';
        Hex(encoded + 1, order->shed, 16);
        Hex(encoded + 17, order->cargo, 16);
        Hex(encoded + 33, order->kind, 8);
        Hex(encoded + 41, order->ahead, 8);
        Hex(encoded + 49, order->units, 8);
        FIELD(uint32_t, property, 0x20) = 4;
        AssignNativeText((NativeString *)(property + 0x30), encoded, sizeof(encoded));
    }
}

void LoadFertilizerOrders(Byte *world, void *root) {
    OrderState *state = &FertilizerOrders;
    ResetState(state, world);
    if (!world || !root) return;
    LoadShedLoans(state, root);
    LoadShedSettings(state, root);
    const Byte *automation = FindSaveProperty(root, &AutomationKey);
    if (automation && FIELD(const uint32_t, automation, 0x20) == 1) {
        const uint32_t hours = FIELD(const uint32_t, automation, 0x24);
        if (hours <= MaximumFarmInterval / FarmMinutesPerHour)
            state->farmAutomationMinutes = hours * FarmMinutesPerHour;
    }
    automation = FindSaveProperty(root, &AutomationMinutesKey);
    if (automation && FIELD(const uint32_t, automation, 0x20) == 1) {
        const uint32_t minutes = FIELD(const uint32_t, automation, 0x24);
        if (minutes == 0 || ValidFarmInterval(minutes))
            state->farmAutomationMinutes = minutes;
    }
    double due;
    uint32_t interval = LoadCadence(root, &CadenceKey, &due);
    if (ValidBuyInterval(interval)) {
        state->buyInterval = interval;
        state->nextBuyCheck = due;
    }
    interval = LoadCadence(root, &SeedCadenceKey, &due);
    if (ValidFarmInterval(interval)) {
        state->seedBuyMinutes = interval;
        state->nextSeedCheck = due;
    }
    const Byte *seedAmount = FindSaveProperty(root, &SeedAmountKey);
    if (seedAmount && FIELD(const uint32_t, seedAmount, 0x20) == 1) {
        const uint32_t amount = FIELD(const uint32_t, seedAmount, 0x24);
        if (amount <= MaxSeedBuyAmount) state->seedBuyAmount = amount;
    }
    const Byte *property = FindSaveProperty(root, &AmountKey);
    if (property && FIELD(const uint32_t, property, 0x20) == 1) {
        const uint32_t amount = FIELD(const uint32_t, property, 0x24);
        if (amount <= MaxBuyAmount) state->buyAmount = amount;
    } else {
        property = FindSaveProperty(root, &OldPolicyKey);
        if (property && FIELD(const uint32_t, property, 0x20) == 1) {
            const uint32_t threshold = FIELD(const uint32_t, property, 0x24);
            if (threshold <= MaxBuyAmount) state->buyAmount = threshold < ManualAmount ? threshold : ManualAmount;
        }
    }
    for (uint32_t i = 0; i < MaxOrders; ++i) {
        NativeString key;
        OrderKey(&key, i);
        property = FindSaveProperty(root, &key);
        if (!property) break;
        if (FIELD(const uint32_t, property, 0x20) != 4) continue;
        const NativeString *value = (const NativeString *)(property + 0x30);
        if (value->length != EncodedOrderLength || value->capacity < value->length || !value->data.heapText) continue;
        const char *encoded = value->data.heapText;
        uint64_t shed, cargo, kind, ahead, units;
        if (encoded[0] != 'A' || !ReadHex(encoded + 1, &shed, 16) || !ReadHex(encoded + 17, &cargo, 16) ||
            !ReadHex(encoded + 33, &kind, 8) || !ReadHex(encoded + 41, &ahead, 8) ||
            !ReadHex(encoded + 49, &units, 8) || !ValidHandle(shed) ||
            (cargo != NoHandle && !ValidHandle(cargo)) ||
            ahead > INT32_MAX || !units || units > OrderLimit((uint32_t)kind)) continue;
        if (!EnsureOrderStorage(state)) return;
        Order *order = &state->orders[state->count++];
        order->shed = shed;
        order->cargo = cargo;
        order->kind = (uint32_t)kind;
        order->ahead = (uint32_t)ahead;
        order->units = (uint32_t)units;
    }
}
