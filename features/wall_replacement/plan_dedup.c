#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { WallCommand = 3, ChangeMaterialJob = 1 };
enum { DispatchWall = 0, DropDuplicateWall = 1, DeferDuplicateWall = 2 };
enum { MaterialDefSize = 0x248, ObjectDefSize = 0x198 };

typedef struct {
    int32_t x;
    int32_t y;
    uint32_t flags;
} ValidTile;

typedef struct {
    int32_t type;
    int32_t material;
    int32_t x;
    int32_t y;
    uint8_t unused_10[4];
    int32_t width;
    int32_t height;
    uint8_t unused_1c[0x28 - 0x1c];
    int32_t status;
    int32_t cost;
    uint8_t unused_30[0x58 - 0x30];
    int32_t dispatched;
    uint8_t unused_5c[0xc8 - 0x5c];
    const ValidTile *cells;
    uint32_t capacity;
    int32_t cell_count;
} ConstructionPlan;

typedef struct {
    uint8_t unused[0x288];
    const ConstructionPlan *const *plans;
    uint32_t capacity;
    int32_t plan_count;
} Construction;

typedef struct {
    uint8_t unused[0x50];
    int32_t material;
} MaterialJob;

_Static_assert(sizeof(ValidTile) == 0x0c, "Native validated tile stride");
_Static_assert(offsetof(ConstructionPlan, cost) == 0x2c, "Native signed quote");
_Static_assert(offsetof(ConstructionPlan, dispatched) == 0x58, "Native material dispatch count");
_Static_assert(offsetof(ConstructionPlan, cells) == 0xc8, "Native validated tile vector");
_Static_assert(offsetof(ConstructionPlan, cell_count) == 0xd4, "Native validated tile count");
_Static_assert(offsetof(Construction, plan_count) == 0x294, "Native construction plan count");

extern const uint8_t *Game;
extern const uint8_t *MaterialDefTable;
extern int32_t MaterialDefCount;
extern const uint8_t *ObjectDefTable;
extern int32_t ObjectDefCount;
extern bool IsWallMaterial(int32_t material);
extern const MaterialJob *FindMaterialJob(const void *queue, int32_t x, int32_t y,
                                          int32_t type, int32_t material, bool exact);

static bool CoversTile(const ConstructionPlan *plan, int32_t x, int32_t y)
{
    if (!plan->cells || plan->cell_count <= 0 || plan->width <= 0 || plan->height <= 0 ||
        (uint32_t)x - (uint32_t)plan->x >= (uint32_t)plan->width ||
        (uint32_t)y - (uint32_t)plan->y >= (uint32_t)plan->height) {
        return false;
    }

    for (int32_t index = 0; index < plan->cell_count; ++index) {
        if (plan->cells[index].x == x && plan->cells[index].y == y) {
            return true;
        }
    }
    return false;
}

static const ConstructionPlan *LatestWallAt(const Construction *construction,
                                             const ConstructionPlan *current,
                                             int32_t x, int32_t y, bool earlier_only)
{
    const ConstructionPlan *const *plans = construction->plans;
    int32_t count = construction->plan_count;
    if (!plans || count <= 0) {
        return NULL;
    }
    if (earlier_only) {
        // Native acceptance appends. Retain the later plan's tile until its predecessor
        // actually dispatches, so cancelling the predecessor can hand over the tile.
        while (count > 0 && plans[count - 1] != current) {
            --count;
        }
        if (count <= 1) {
            return NULL;
        }
        --count;
    }
    while (count > 0) {
        const ConstructionPlan *plan = plans[--count];
        if (plan && plan != current && plan->type == WallCommand &&
            plan->status >= 1 && plan->status <= 3 && CoversTile(plan, x, y) &&
            (plan->material == current->material || IsWallMaterial(plan->material))) {
            return plan;
        }
    }
    return NULL;
}

bool DuplicateWallSubmission(const Construction *construction, const ConstructionPlan *current,
                             int32_t x, int32_t y)
{
    // This hook runs inside the stock wall validator, after the bounds check.
    if (current->type != WallCommand) {
        return false;
    }
    const ConstructionPlan *previous = LatestWallAt(construction, current, x, y, false);
    return previous && previous->material == current->material;
}

int WallDispatchDisposition(const Construction *construction, const ConstructionPlan *current,
                            int32_t x, int32_t y)
{
    if (current->type != WallCommand || !IsWallMaterial(current->material)) {
        return DispatchWall;
    }
    const ConstructionPlan *previous = LatestWallAt(construction, current, x, y, true);
    if (previous) {
        return previous->material == current->material ? DeferDuplicateWall : DispatchWall;
    }

    const uint8_t *world = Game ? *(const uint8_t *const *)(Game + 0x198) : NULL;
    if (!world) {
        return DispatchWall;
    }
    int32_t width = *(const int32_t *)(world + 0x60);
    int32_t height = *(const int32_t *)(world + 0x64);
    if (x < 0 || y < 0 || x >= width || y >= height) {
        return DispatchWall;
    }

    // The native queue owns an already dispatched cell. Its first matrix entry
    // for this exact tile is also the record stock material dispatch updates.
    const MaterialJob *job = FindMaterialJob(world + 0xe8, x, y, ChangeMaterialJob, -1, true);
    if (job) {
        return job->material == current->material ? DropDuplicateWall : DispatchWall;
    }

    const uint8_t *tiles = *(const uint8_t *const *)(world + 0x48e8);
    if (tiles) {
        size_t index = (size_t)y * (size_t)width + (size_t)x;
        int32_t built = *(const int32_t *)(tiles + index * 0xe0 + 0x18);
        if (built == current->material) {
            return DropDuplicateWall;
        }
    }
    return DispatchWall;
}

bool AdjustWallCost(ConstructionPlan *plan, bool removing_duplicate)
{
    const int32_t material = plan->material;
    if (plan->type != WallCommand || plan->cost > 0 || material < 0 || material >= MaterialDefCount ||
        material == 3 || material == 5 || material == 6 || material == 0x3a ||
        !MaterialDefTable || !IsWallMaterial(material) || plan->dispatched < 0 ||
        (removing_duplicate ? plan->cell_count <= 0 : plan->cell_count != 0)) {
        return false;
    }

    const int64_t count = (int64_t)plan->dispatched + plan->cell_count;
    if (count > INT32_MAX) {
        return false;
    }

    const uint8_t *definition = MaterialDefTable + (size_t)material * MaterialDefSize;
    int32_t product = *(const int32_t *)(definition + 0x58);
    const int64_t base_price = *(const int32_t *)(definition + 0x5c);
    if (!ObjectDefTable || ObjectDefCount <= 0) {
        return false;
    }
    if (product < 0 || product >= ObjectDefCount) {
        product = 0;  // The native wall validator uses the first definition on fallback.
    }
    const int64_t product_price = *(const int32_t *)(ObjectDefTable + (size_t)product * ObjectDefSize + 0x68);
    if (base_price > 0 || product_price > 0) {
        return false;
    }

    int64_t revised = count * (base_price + product_price);
    if (removing_duplicate) {
        // The saved quote already includes the original stock allowance. Give
        // back the purchase price while the total still includes paid products.
        int64_t product_charge = (int64_t)plan->cost - count * base_price;
        if (product_charge < count * product_price) {
            product_charge = count * product_price;
        }
        product_charge -= product_price;
        if (product_charge > 0) {
            product_charge = 0;
        }
        revised = (count - 1) * base_price + product_charge;
    }
    if (revised > plan->cost) {
        plan->cost = (int32_t)revised;
    }
    // At settlement a fully redundant legacy plan can complete without a zero-dollar entry.
    return plan->cost == 0;
}
