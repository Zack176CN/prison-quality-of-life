#include <stdbool.h>
#include <stdint.h>

typedef uint8_t Byte;

enum {
    InfiniteSeeds, InfiniteCompost, InfinitePremium, InfiniteIngredients, InfiniteBuildingMaterials,
    SupplyBox = 1, StockStack = 2, RawIngredient = 0x53, Construct = 1, InstallObject = 2,
    Workman = 0x68, Gardener = 0x172, Farmer = 0x173,
};

extern bool EconomyInfiniteStock(uint32_t group);
extern void ReleaseConsumedStock(Byte *object);
extern void ReleaseWorkerStock(Byte *worker, bool keep);
extern Byte *const Game;
extern Byte *FindMaterialObject(Byte *world, const uint64_t *handle);
extern const Byte *StockMaterialDefinition(uint32_t kind);

#define READ(type, ptr, offset) (*(type const *)((ptr) + (offset)))
#define WRITE(type, ptr, offset) (*(type *)((ptr) + (offset)))

static bool usable(const Byte *object) {
    if (!object || object[0x6c] || object[0x70]) return false;
    return READ(uint32_t, object, 0x40) != StockStack || READ(int32_t, object, 0x23c) > 0;
}

static void leave_work_input(Byte *job, Byte *material) {
    const uint64_t carrier = READ(uint64_t, material, 0x98);
    const bool carried_by_worker = carrier != UINT64_MAX &&
        (carrier == READ(uint64_t, job, 0x78) || carrier == READ(uint64_t, job, 0x80));
    Byte *world = carried_by_worker && Game ? READ(Byte *, Game, 0x198) : 0;
    Byte *worker = world ? FindMaterialObject(world, &carrier) : 0;
    const uint32_t role = worker ? READ(uint32_t, worker, 0x40) : 0;
    if ((role == Workman || role == Gardener || role == Farmer) &&
        READ(uint64_t, worker, 0x318) == READ(uint64_t, material, 0x38)) {
        ReleaseWorkerStock(worker, true);
    } else if (READ(uint32_t, material, 0x40) != StockStack || carried_by_worker) {
        ReleaseConsumedStock(material);
    }
    WRITE(uint64_t, job, 0xc0) = UINT64_MAX;
}

bool MaterialsCookInput(Byte *ingredient) {
    const uint32_t type = READ(uint32_t, ingredient, 0x40);
    if (EconomyInfiniteStock(InfiniteIngredients) && usable(ingredient) &&
        (type == RawIngredient || (type == StockStack && READ(uint32_t, ingredient, 0x238) == RawIngredient))) {
        ReleaseConsumedStock(ingredient);
    } else {
        ingredient[0x6c] = 1;
    }
    return true;
}

bool MaterialsConstructInput(Byte *job, Byte *material) {
    if (READ(uint32_t, job, 0x20) != Construct || !EconomyInfiniteStock(InfiniteBuildingMaterials) ||
        !usable(material) || READ(uint64_t, material, 0x38) != READ(uint64_t, job, 0xc0)) return false;

    // Already finished laying the material. Leave the original stack intact instead
    // of splitting a single unit, unlink the carrier, and finish the native job.
    leave_work_input(job, material);
    return true;
}

static bool seed_or_flower(uint32_t kind) {
    return kind - 0x175u <= 3 || kind - 0x17au <= 6 || kind - 0x19eu <= 4;
}

static uint32_t supply_kind(const Byte *object) {
    const uint32_t kind = READ(uint32_t, object, 0x40);
    if (kind == StockStack || (kind == SupplyBox && !object[0x23d])) return READ(uint32_t, object, 0x238);
    return kind;
}

static bool infinite_farm_kind(uint32_t kind) {
    if (kind == 0x174) return EconomyInfiniteStock(InfiniteCompost);
    if (kind == 0x1aa) return EconomyInfiniteStock(InfinitePremium);
    return seed_or_flower(kind) && EconomyInfiniteStock(InfiniteSeeds);
}

bool MaterialsKeepShedInput(Byte *world, uint64_t input) {
    const Byte *source = FindMaterialObject(world, &input);
    // The successful install just used this token without destroying it. Keep
    // its existing loan so the regular return worker puts it in its own shed.
    return usable(source) && infinite_farm_kind(supply_kind(source));
}

static bool bonded_fertilizer(Byte *world, const Byte *job, uint64_t dose) {
    const int32_t x = READ(int32_t, job, 0x24), y = READ(int32_t, job, 0x28);
    const int32_t width = READ(int32_t, world, 0x60), height = READ(int32_t, world, 0x64);
    const Byte *cells = READ(const Byte *, world, 0x48e8);
    if (!cells || x < 0 || y < 0 || x >= width || y >= height) return false;
    const Byte *cell = cells + ((uint64_t)y * (uint32_t)width + (uint32_t)x) * 0xe0;
    const uint64_t *handles = READ(const uint64_t *, cell, 0x60);
    const Byte *live = READ(const Byte *, cell, 0x68);
    const int32_t count = READ(int32_t, cell, 0x5c);
    if (!handles || !live || count <= 0 || count > 1024) return false;
    for (int32_t i = 0; i < count; ++i) {
        const Byte *crop = live[i] ? FindMaterialObject(world, &handles[i]) : 0;
        if (crop && seed_or_flower(READ(uint32_t, crop, 0x40)) && crop[0x1e8] && !crop[0x6c] &&
            READ(uint64_t, crop, 0x248) == dose) return true;
    }
    return false;
}

const Byte *MaterialsFarmInstall(Byte *job, const Byte *installed) {
    const uint32_t kind = READ(uint32_t, installed, 0x40);
    const Byte *definition = StockMaterialDefinition(kind);
    if (READ(uint32_t, job, 0x20) != InstallObject || !installed[0x1e8] || installed[0x6c] ||
        kind != READ(uint32_t, job, 0x4c) || !Game || !infinite_farm_kind(kind)) return definition;

    Byte *world = READ(Byte *, Game, 0x198);
    const uint64_t input = READ(uint64_t, job, 0xc0), output = READ(uint64_t, installed, 0x38);
    if (!world || input == UINT64_MAX || input == output) return definition;
    Byte *source = FindMaterialObject(world, &input);
    if (!usable(source) || source == installed || supply_kind(source) != kind) return definition;
    if (!seed_or_flower(kind) && !bonded_fertilizer(world, job, output)) return definition;

    leave_work_input(job, source);
    return definition;
}
