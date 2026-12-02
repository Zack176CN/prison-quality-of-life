/* Native farming work may withdraw one unit from a shed, with its destination recorded. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t Byte;

enum {
    InstallObject = 2, DeliveryItem = 1, Stack = 2, Shed = 0x179, Compost = 0x174, Premium = 0x1aa,
    Workman = 0x68, Gardener = 0x172, Farmer = 0x173, MaximumSlots = 34,
    NativePickup = 0, CheckedOut = 1, RetryPickup = 2,
};

extern Byte *Game;
extern const Byte *ObjectDefinitions;
extern int32_t ObjectDefinitionCount;
extern Byte *ResolveShedWorkObject(Byte *world, const uint64_t *handle);
extern uint64_t *SplitShedWorkUnit(Byte *source, uint64_t *result);
extern void CarryShedWorkUnit(Byte *worker, const uint64_t *handle, bool split);
extern void DropShedWorkUnit(Byte *worker, bool keepLoose);
extern bool StoreShedWorkUnit(Byte *shed, const uint64_t *handle, int32_t slot);
extern void RemoveShedWorkObject(Byte *world, const uint64_t *handle);
extern bool NativeShedJobHasMaterial(const Byte *job);

extern bool ShedManualPolicyActive(uint32_t kind);
extern bool MayUseShedLoan(Byte *world, const Byte *worker, const Byte *job, uint64_t unit);
extern bool ShedCheckoutAllowed(Byte *world, const Byte *worker, const Byte *job, const Byte *shed, uint32_t kind);
extern bool RegisterShedCheckout(Byte *world, const Byte *worker, const Byte *job, const Byte *shed,
                                 uint64_t source, uint64_t unit, uint32_t kind);
extern void CompleteShedCheckout(Byte *world, uint64_t unit);
extern bool BeginShedLoanCancellation(Byte *world, int32_t job, uint64_t unit);

#define GET(type, address, offset) (*(type *)((address) + (offset)))

static Byte *current_world(void) {
    return Game ? GET(Byte *, Game, 0x198) : NULL;
}

static bool valid_handle(uint64_t handle) {
    return (uint32_t)handle != UINT32_MAX && (uint32_t)(handle >> 32) != UINT32_MAX;
}

static uint32_t object_kind(const Byte *object) { return GET(const uint32_t, object, 0x40); }

static uint64_t object_handle(const Byte *object) { return GET(const uint64_t, object, 0x38); }

static bool seed_kind(uint32_t kind) {
    return kind - 0x175u <= 3 || kind - 0x17au <= 6 || kind - 0x19eu <= 4;
}

static bool fertilizer_kind(uint32_t kind) { return kind == Compost || kind == Premium; }

static uint32_t supply_kind(const Byte *source) {
    const uint32_t type = object_kind(source);
    if (type == Stack) return GET(const int32_t, source, 0x23c) > 0 ? GET(const uint32_t, source, 0x238) : 0;
    if (type == DeliveryItem) return source[0x23d] ? 0 : GET(const uint32_t, source, 0x238);
    return type;
}

static int32_t shed_slots(void) {
    if (!ObjectDefinitions || ObjectDefinitionCount <= Shed) return 0;
    const int32_t count = GET(const int32_t, ObjectDefinitions, Shed * 0x198 + 0x7c);
    return count > 0 && count <= MaximumSlots ? count : 0;
}

static Byte *stock_shed(Byte *world, const Byte *source) {
    const uint64_t owner = GET(const uint64_t, source, 0x98);
    if (!valid_handle(owner)) return NULL;
    Byte *shed = ResolveShedWorkObject(world, &owner);
    if (!shed || object_kind(shed) != Shed || !shed[0x1e8] || shed[0x6c] || shed[0x70] ||
        GET(const uint32_t, shed, 0xa8)) return NULL;
    const uint64_t source_handle = object_handle(source);
    const int32_t slots = shed_slots();
    for (int32_t slot = 0; slot < slots; ++slot) {
        if (GET(const uint64_t, shed, 0xd8 + slot * 8) == source_handle) return shed;
    }
    return NULL;
}

static bool is_farm_install(const Byte *job, const Byte *worker, uint32_t kind) {
    const uint32_t role = object_kind(worker);
    return GET(const uint32_t, job, 0x20) == InstallObject && GET(const uint32_t, job, 0x4c) == kind &&
           (role == Workman || role == Gardener || role == Farmer);
}

bool AllowShedWorkMaterial(Byte *world, const Byte *job, const Byte *source) {
    const uint32_t kind = supply_kind(source);
    if (!seed_kind(kind) && !fertilizer_kind(kind)) return true;
    const uint64_t handle = object_handle(source);
    if (!MayUseShedLoan(world, NULL, NULL, handle)) return false;
    if (!ShedManualPolicyActive(kind)) return true;
    const Byte *shed = stock_shed(world, source);
    if (!shed) return true;
    return GET(const uint32_t, job, 0x20) == InstallObject && GET(const uint32_t, job, 0x4c) == kind &&
           ShedCheckoutAllowed(world, NULL, job, shed, kind);
}

bool ShedWorkMaterialReady(Byte *job) {
    if (!NativeShedJobHasMaterial(job)) return false;
    if (job[0x58] || GET(const uint32_t, job, 0x5c) ||
        valid_handle(GET(const uint64_t, job, 0x78)) || valid_handle(GET(const uint64_t, job, 0x80))) return true;
    const uint64_t handle = GET(const uint64_t, job, 0xc0);
    if (!valid_handle(handle)) return true;
    Byte *world = current_world();
    const Byte *source = world ? ResolveShedWorkObject(world, &handle) : NULL;
    if (!source || AllowShedWorkMaterial(world, job, source)) return true;
    /* The two upkeep callers immediately run the stock selector and refresh its indexes. */
    GET(uint64_t, job, 0xc0) = UINT64_MAX;
    return false;
}

bool AllowShedWorkSource(Byte *world, const Byte *job, const Byte *worker, const Byte *source) {
    if (!source) return true;
    const uint32_t kind = supply_kind(source);
    if (!seed_kind(kind) && !fertilizer_kind(kind)) return true;
    if (!MayUseShedLoan(world, worker, job, object_handle(source))) return false;
    if (!ShedManualPolicyActive(kind)) return true;

    const Byte *shed = stock_shed(world, source);
    return !shed || (is_farm_install(job, worker, kind) && ShedCheckoutAllowed(world, worker, job, shed, kind));
}

static void return_unit(Byte *world, Byte *worker, Byte *shed, uint64_t unit, uint32_t kind) {
    if (GET(const uint64_t, worker, 0x318) == unit) DropShedWorkUnit(worker, true);
    const Byte *object = ResolveShedWorkObject(world, &unit);
    if (!object || object[0x6c] || object[0x70] || valid_handle(GET(const uint64_t, object, 0x98))) return;
    typedef int32_t (*FindSlot)(Byte *, uint32_t, uint32_t, uint32_t, uint32_t, int32_t);
    const FindSlot find_slot = GET(FindSlot, GET(Byte *, shed, 0), 0x70);
    const int32_t slot = find_slot(shed, kind, GET(const uint32_t, object, 0x44), 1, 0, -1);
    if (slot >= 0) StoreShedWorkUnit(shed, &unit, slot);
}

int TryShedWorkPickup(Byte *worker, const Byte *job, Byte *source) {
    const uint32_t kind = supply_kind(source);
    if (!seed_kind(kind) && !fertilizer_kind(kind)) return NativePickup;
    Byte *world = current_world();
    if (!world) return NativePickup;
    const uint64_t source_handle = object_handle(source);
    if (!MayUseShedLoan(world, worker, job, source_handle)) return RetryPickup;
    if (!ShedManualPolicyActive(kind)) return NativePickup;
    Byte *shed = stock_shed(world, source);
    if (!shed) return NativePickup;
    if (!is_farm_install(job, worker, kind) || source[0x6c] || source[0x70] ||
        valid_handle(GET(const uint64_t, worker, 0x318)) || !ShedCheckoutAllowed(world, worker, job, shed, kind))
        return RetryPickup;

    const bool split = object_kind(source) == Stack;
    uint64_t unit = source_handle;
    if (split) {
        unit = UINT64_MAX;
        SplitShedWorkUnit(source, &unit);
        if (!valid_handle(unit)) return RetryPickup;
    }
    CarryShedWorkUnit(worker, &unit, split);
    const Byte *carried = ResolveShedWorkObject(world, &unit);
    if (carried && GET(const uint64_t, worker, 0x318) == unit &&
        GET(const uint64_t, carried, 0x98) == object_handle(worker) &&
        RegisterShedCheckout(world, worker, job, shed, source_handle, unit, kind)) return CheckedOut;

    return_unit(world, worker, shed, unit, kind);
    return RetryPickup;
}

bool HasShedWorkLoan(const Byte *job) {
    if (GET(const uint32_t, job, 0x20) != InstallObject) return false;
    const uint32_t kind = GET(const uint32_t, job, 0x4c);
    if (!seed_kind(kind) && !fertilizer_kind(kind)) return false;
    Byte *world = current_world();
    const uint64_t unit = GET(const uint64_t, job, 0xc0);
    return world && valid_handle(unit) && !MayUseShedLoan(world, NULL, NULL, unit);
}

bool PreserveShedWorkCancellation(const Byte *job, const Byte *material) {
    const uint64_t unit = object_handle(material);
    return unit == GET(const uint64_t, job, 0xc0) && HasShedWorkLoan(job) &&
           BeginShedLoanCancellation(current_world(), GET(const int32_t, job, 0x18), unit);
}

static bool linked_fertilizer(Byte *world, const Byte *job, uint64_t dose) {
    const int32_t x = GET(const int32_t, job, 0x24), y = GET(const int32_t, job, 0x28);
    const int32_t width = GET(const int32_t, world, 0x60), height = GET(const int32_t, world, 0x64);
    const Byte *cells = GET(const Byte *, world, 0x48e8);
    if (!cells || x < 0 || y < 0 || x >= width || y >= height) return false;
    const Byte *cell = cells + ((uint64_t)y * width + x) * 0xe0;
    const uint64_t *handles = GET(const uint64_t *, cell, 0x60);
    const Byte *live = GET(const Byte *, cell, 0x68);
    const int32_t count = GET(const int32_t, cell, 0x5c);
    if (!handles || !live) return false;
    for (int32_t i = 0; i < count; ++i) {
        if (!live[i]) continue;
        const Byte *crop = ResolveShedWorkObject(world, &handles[i]);
        if (crop && seed_kind(object_kind(crop)) && crop[0x1e8] && !crop[0x6c] &&
            GET(const uint64_t, crop, 0x248) == dose) return true;
    }
    return false;
}

bool ConfirmShedWorkInstall(const Byte *job, const Byte *installed) {
    if (!HasShedWorkLoan(job)) return true;
    Byte *world = current_world();
    const uint32_t kind = GET(const uint32_t, job, 0x4c);
    const uint64_t handle = object_handle(installed);
    if (object_kind(installed) != kind || !installed[0x1e8] || installed[0x6c] ||
        (fertilizer_kind(kind) && !linked_fertilizer(world, job, handle))) {
        RemoveShedWorkObject(world, &handle);
        return false;
    }
    CompleteShedCheckout(world, GET(const uint64_t, job, 0xc0));
    return true;
}
