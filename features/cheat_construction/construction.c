#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../cheat_area/batch.h"

enum { CompleteConstruction = 1, RepairFacilities, FreeNewConstruction, IgnoreUtilities, IgnoreRoomSize,
       ExpandLand, CompleteResearch };
enum { ChangeMaterialJob = 1, InstallObjectJob = 2, RepairJob = 8 };
enum { West = 1, East, North, South };

typedef struct {
    uint8_t reserved_00[0x18];
    int32_t id;
    uint8_t reserved_1c[4];
    int32_t type, x, y;
    uint8_t reserved_2c[0x20];
    int32_t object;
    uint8_t reserved_50[8];
    uint8_t instant;
    uint8_t reserved_59[0x0b];
    float retry_at;
    int32_t failure;
    uint8_t reserved_6c[0x54];
    uint64_t assigned_input;
} Job;

typedef struct {
    uint8_t reserved_00[0x48];
    Job **jobs;
    int32_t capacity, count, next_id;
} WorkQueue;

typedef struct {
    uint8_t reserved_00[0x44];
    int32_t prerequisite;
    uint8_t reserved_48[0x10];
    int32_t duration;
    uint8_t reserved_5c[0x10];
    uint8_t desired;
    uint8_t reserved_6d[3];
    float progress;
    int32_t entitlement;
    float started;
    uint32_t reserved_7c;
} Research;

typedef struct {
    uint8_t *world;
    uint8_t free_construction;
    uint8_t ignore_utilities;
    uint8_t ignore_room_size;
    uint8_t no_materials;
    uint8_t remote_jobs;
    uint8_t wall_refund; /* zero off, 1..101 represents 0..100 percent */
    const uint8_t *room_world;
} ConstructionSettings;

_Static_assert(offsetof(ConstructionSettings, room_world) == 0x10, "Native gate state layout");

_Static_assert(offsetof(Job, object) == 0x4c && offsetof(Job, instant) == 0x58, "Job layout");
_Static_assert(offsetof(Job, retry_at)==0x64 && offsetof(Job, assigned_input)==0xc0,"Material reservation layout");
_Static_assert(offsetof(WorkQueue, count) == 0x54, "Work queue layout");
_Static_assert(sizeof(Research) == 0x80 && offsetof(Research, progress) == 0x70, "Research layout");

extern uint8_t *Game;
extern const uint8_t *GameEntitlements;
extern const uint8_t *ObjectDefinitions;
extern int32_t ObjectDefinitionCount;
extern const uint8_t *TileMaterialDefinitions;
extern int32_t TileMaterialCount;
extern const float NativeNoWorkTarget[2];
extern void CancelWorkerRoute(uint8_t *worker);
extern bool IsConstructedWall(int32_t material);
typedef struct {
    union { char text[16]; char *pointer; } storage;
    size_t length, capacity;
} ConstructionLedgerKey;
extern ConstructionLedgerKey *MaterialLedgerKey(ConstructionLedgerKey *key, const char *prefix, const uint8_t *definition);
extern void ReleaseLedgerText(ConstructionLedgerKey *key, char *text, size_t capacity);
extern void BookConstructionAmount(void *ledger, int32_t amount, const ConstructionLedgerKey *key);
extern Research *ResearchTable;
extern int32_t ResearchCount;
extern ConstructionSettings CheatConstructionSettings;
extern void WaitForPrisonUpdate(uint8_t *game);
extern bool IsObjectMenuItem(const uint8_t *definition, int32_t kind);
extern bool IsDoorMenuItem(const uint8_t *definition, int32_t kind);
extern bool IsUtilityBuildItem(int32_t kind);
extern void UpdateWorkIndex(WorkQueue *queue, Job *job);
extern int32_t NativeRequiredMaterial(void *unused, const Job *job);
extern void CompleteWork(WorkQueue *queue, int32_t job_id);
extern bool CanRepair(int32_t kind);
extern Job *FindObjectJob(WorkQueue *queue, const uint64_t *handle, int32_t type);
extern void AddRepairJob(WorkQueue *queue, const uint64_t *handle);
extern void AdvanceResearch(void *unused, int32_t id, float elapsed);
extern bool ResearchHasContent(int32_t content, bool owned);
extern void *CopyConstructionPlan(void *destination, const void *preview);
extern void ResizeLand(uint8_t *game, int32_t x, int32_t y, int32_t dx, int32_t dy,
                       bool land_special, bool charge);

static uint8_t *active_world(void)
{
    if (!Game || !*(uint8_t **)(Game + 0xf78)) return NULL;
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    return *(uint8_t **)(Game + 0x198);
}

static bool is_construction_plan(const uint8_t *plan)
{
    int32_t command = *(const int32_t *)plan;
    if (command == 5) {
        uint32_t kind = *(const uint32_t *)(plan + 4);
        // Plants and fertilizer use the same command as constructing furniture.
        return kind - 0x174u > 0x0c && kind - 0x19eu > 4 && kind != 0x1aa;
    }
    return command == 3 || command == 11 || command == 18 || command == 25;
}

void *CopyCheatConstructionPlan(uint8_t *destination, const uint8_t *preview)
{
    void *result = CopyConstructionPlan(destination, preview);
    if (!Game || CheatConstructionSettings.world != *(uint8_t **)(Game + 0x198) ||
        !CheatConstructionSettings.free_construction || !is_construction_plan(destination)) return result;
    int32_t cost = *(int32_t *)(destination + 0x2c);
    if (cost < 0) *(int32_t *)(destination + 0x2c) = 0;
    return result;
}

static int32_t change_setting(uint8_t *world, uint8_t *setting, uint32_t mode)
{
    if (mode == CheatRead || mode == CheatPreview) {
        return CheatConstructionSettings.world == world && *setting;
    }
    if (mode != CheatEnable && mode != CheatDisable) return -1;
    if (CheatConstructionSettings.world != world) {
        CheatConstructionSettings.free_construction = 0;
        CheatConstructionSettings.ignore_utilities = 0;
        CheatConstructionSettings.ignore_room_size = 0;
        CheatConstructionSettings.no_materials = 0;
        CheatConstructionSettings.remote_jobs = 0;
        CheatConstructionSettings.wall_refund = 0;
        CheatConstructionSettings.world = world;
    }
    *setting = mode == CheatEnable;
    if (setting == &CheatConstructionSettings.ignore_room_size) {
        CheatConstructionSettings.room_world = *setting ? GameEntitlements : NULL;
    }
    return *setting;
}

static bool name_is(const uint8_t *definition,const char *key,uint32_t length) {
    const uint64_t size=*(const uint64_t *)(definition+0x10),capacity=*(const uint64_t *)(definition+0x18);
    if (size!=length || size>capacity) return false;
    const char *name=capacity<16 ? (const char *)definition : *(const char *const *)definition;
    if (!name) return false;
    for (uint32_t i=0;i<length;++i) if (name[i]!=key[i]) return false;
    return true;
}

static bool waive_material(const Job *job,int32_t stock) {
    if (!CheatConstructionSettings.no_materials || !Game || Game[0xe4f] ||
        CheatConstructionSettings.world!=*(uint8_t **)(Game+0x198) || !job ||
        job->type!=ChangeMaterialJob || job->assigned_input!=UINT64_MAX || stock<=0 ||
        stock>=ObjectDefinitionCount || !ObjectDefinitions) return false;
    const uint8_t *definition=ObjectDefinitions+(size_t)stock*0x198;
    const int32_t terrain=*(const int32_t *)((const uint8_t *)job+0x50);
    if (terrain>0 && terrain<TileMaterialCount && TileMaterialDefinitions &&
        *(const int32_t *)(TileMaterialDefinitions+(size_t)terrain*0x248+0x58)==stock &&
        (*(const uint64_t *)(definition+0x98)&UINT64_C(1))) {
        /* The native Material property also covers raw supplies introduced by
           content packs. Only the supply for this actual ground/wall job qualifies. */
        return true;
    }
    return name_is(definition,"Brick",5) || name_is(definition,"Concrete",8) ||
           name_is(definition,"Steel",5) || name_is(definition,"GrassTurf",9);
}

int32_t CheatRequiredMaterial(void *context,const Job *job) {
    const int32_t stock=NativeRequiredMaterial(context,job);
    return waive_material(job,stock) ? 0 : stock;
}

int32_t CheatReportedMaterial(void *context,const Job *job) {
    const int32_t stock=NativeRequiredMaterial(context,job);
    /* The native work allocator accepts zero. Its two tooltip callers use -1
       as the no-inventory-message sentinel and otherwise index the stock array. */
    return waive_material(job,stock) ? -1 : stock;
}

static int32_t change_material_requirement(uint8_t *world,const CheatRequest *r) {
    if (r->kind) return -1;
    if (r->mode==CheatRead)
        return CheatConstructionSettings.world==world && CheatConstructionSettings.no_materials;
    if (r->mode!=CheatDisable && ((r->mode!=CheatApply && r->mode!=CheatEnable) || r->amount>1)) return -1;
    const bool enable=r->mode!=CheatDisable && r->amount;
    const bool previous=CheatConstructionSettings.world==world && CheatConstructionSettings.no_materials;
    change_setting(world,&CheatConstructionSettings.no_materials,enable ? CheatEnable : CheatDisable);
    if (enable && !previous) {
        WorkQueue *queue=(WorkQueue *)(world+0xe8);
        for (int32_t i=0;queue->jobs && i<queue->count;++i) {
            Job *job=queue->jobs[i];
            if (job && job->type==ChangeMaterialJob && job->failure==1 && job->retry_at>=0 &&
                waive_material(job,NativeRequiredMaterial(NULL,job))) {
                /* Same invalidation used when a missing material actually arrives. */
                job->retry_at=-1.0f;
                UpdateWorkIndex(queue,job);
            }
        }
    }
    return 1;
}

/* Request kind0 is the legacy combined switch. Kinds1/2 independently
   bypass electricity/water requirements while native world settings stay intact. */
static int32_t change_utilities(uint8_t *world, uint32_t kind, uint32_t mode)
{
    if (kind > 2) return -1;
    const uint8_t mask = kind == 0 ? 3u : kind == 1 ? 1u : 2u;
    if (mode == CheatRead || mode == CheatPreview)
        return CheatConstructionSettings.world == world &&
            (CheatConstructionSettings.ignore_utilities & mask) == mask;
    if (mode != CheatEnable && mode != CheatDisable) return -1;
    if (CheatConstructionSettings.world != world)
        change_setting(world, &CheatConstructionSettings.ignore_utilities, CheatDisable);
    if (mode == CheatEnable) CheatConstructionSettings.ignore_utilities |= mask;
    else CheatConstructionSettings.ignore_utilities &= (uint8_t)~mask;
    return (CheatConstructionSettings.ignore_utilities & mask) == mask;
}

static bool is_building_job(const Job *job)
{
    if (job->type == ChangeMaterialJob) return true;
    if (job->type != InstallObjectJob || job->object <= 0 || job->object >= ObjectDefinitionCount ||
        !ObjectDefinitions) return false;
    const uint8_t *definition = ObjectDefinitions + (size_t)job->object * 0x198;
    // Planting and applying fertilizer are also native InstallObject jobs. The same
    // object, door, and utility categories used by the build tools exclude those jobs.
    if (IsObjectMenuItem(definition, job->object) || IsDoorMenuItem(definition, job->object)) return true;
    uint64_t categories = *(const uint64_t *)(definition + 0x98);
    return *(const float *)(definition + 0x4c) >= 0.0f && (categories & UINT64_C(0x1000040010)) &&
        ((categories & UINT64_C(0x10)) || IsUtilityBuildItem(job->object));
}

static uint8_t remote_kind(const Job *job)
{
    if (job->type == ChangeMaterialJob) {
        const int32_t tile = *(const int32_t *)((const uint8_t *)job + 0x50);
        if (tile == 2 || tile == 3) return 2; /* Demolish / DemolishWalls */
        if (tile == 1) return 1; /* Foundation construction */
        if (tile <= 7 || tile == 60 || tile >= TileMaterialCount || !TileMaterialDefinitions) return 0;
        const uint8_t *definition = TileMaterialDefinitions + (size_t)tile * 0x248;
        /* Ordinary player-built surfaces have a positive construction time.
           The base game and mods also have terrain/overlay entries with no work order. */
        return *(const float *)(definition + 0x44) > 0.0f ? 1 : 0;
    }
    if (job->type == 6) return 2; /* Native DismantleObject, independently scheduled. */
    return job->type == InstallObjectJob && is_building_job(job) ? 4 : 0;
}

bool CheatRemoteConstruction(uint8_t *worker, const Job *job)
{
    if (!CheatConstructionSettings.remote_jobs || !worker || !job || !Game || Game[0xe4f] ||
        CheatConstructionSettings.world != *(uint8_t **)(Game + 0x198) ||
        *(const int32_t *)(worker + 0x40) != 0x68 ||
        *(const int32_t *)(worker + 0x320) != job->id) return false;
    if (!(CheatConstructionSettings.remote_jobs & remote_kind(job))) return false;
    CancelWorkerRoute(worker);
    *(float *)(worker + 0x2ec) = NativeNoWorkTarget[0];
    *(float *)(worker + 0x2f0) = NativeNoWorkTarget[1];
    return true;
}

static int32_t change_remote(uint8_t *world, const CheatRequest *request)
{
    if (request->kind >= 3) return -1;
    const uint8_t mask = (uint8_t)(1u << request->kind);
    if (request->mode == CheatRead)
        return CheatConstructionSettings.world == world && (CheatConstructionSettings.remote_jobs & mask) != 0;
    if (request->mode != CheatDisable &&
        ((request->mode != CheatApply && request->mode != CheatEnable) || request->amount > 1)) return -1;
    if (CheatConstructionSettings.world != world)
        change_setting(world, &CheatConstructionSettings.no_materials, CheatDisable);
    if (request->mode != CheatDisable && request->amount) CheatConstructionSettings.remote_jobs |= mask;
    else CheatConstructionSettings.remote_jobs &= (uint8_t)~mask;
    return 1;
}

static int32_t change_wall_refund(uint8_t *world, const CheatRequest *r)
{
    if (r->kind) return -1;
    if (r->mode == CheatRead)
        return CheatConstructionSettings.world == world ? (int32_t)CheatConstructionSettings.wall_refund - 1 : -1;
    if (r->mode != CheatDisable && ((r->mode != CheatApply && r->mode != CheatEnable) || r->amount > 100)) return -1;
    if (CheatConstructionSettings.world != world)
        change_setting(world, &CheatConstructionSettings.no_materials, CheatDisable);
    CheatConstructionSettings.wall_refund = r->mode == CheatDisable ? 0 : (uint8_t)(r->amount + 1);
    return 1;
}

static bool installed_floor(int32_t material)
{
    /* Native registered types for manufactured paving, finished floors,
       marked tiles and carpets. ConcreteFloor is also the base left by the
       engine when an indoor wall is demolished, so it has no separate quote. */
    return material==10 || material==31 || (material>=33 && material<=45) ||
           material==76 || (material>=78 && material<=80) || material==86 ||
           material==87 || material==90 || material==99 || material==100 ||
           material==116 || material==117 || material==125 || material==128 ||
           material==129 || (material>=132 && material<=135) || material==137 || material==138;
}

void CheatRefundDemolishedWall(const Job *job, const uint8_t *tile, int32_t previous)
{
    const int32_t rate = (int32_t)CheatConstructionSettings.wall_refund - 1;
    if (rate <= 0 || !Game || Game[0xe4f] || !job || !tile || job->type != ChangeMaterialJob ||
        !CheatConstructionSettings.world || CheatConstructionSettings.world != *(uint8_t **)(Game + 0x198)) return;
    const int32_t target = *(const int32_t *)((const uint8_t *)job + 0x50);
    if (target != 2 && target != 3) return;
    const int32_t current = *(const int32_t *)(tile + 0x18);
    if (previous == current || previous <= 0 || previous >= TileMaterialCount || current < 0 ||
        current >= TileMaterialCount || !TileMaterialDefinitions || IsConstructedWall(current)) return;
    /* The native bulldozer replaces the old surface with Dirt (8). Selling
       flooring, selling an item, and dismantling equipment have separate paths. */
    if (!IsConstructedWall(previous) && (target!=2 || current!=8 || !installed_floor(previous))) return;
    const uint8_t *definition = TileMaterialDefinitions + (size_t)previous * 0x248;
    const int32_t product = *(const int32_t *)(definition + 0x58);
    const int32_t direct = *(const int32_t *)(definition + 0x5c);
    if (direct > 0 || product < 0 || product >= ObjectDefinitionCount || !ObjectDefinitions) return;
    const int32_t supply = product ? *(const int32_t *)(ObjectDefinitions + (size_t)product * 0x198 + 0x68) : 0;
    if (supply > 0) return;
    /* A saved tile records its material, but not whether its brick was bought
       or taken from storage. Value it at the current native replacement quote. */
    const int64_t amount = (-(int64_t)direct - supply) * rate / 100;
    if (amount <= 0) return;
    ConstructionLedgerKey key;
    MaterialLedgerKey(&key, "material_", definition);
    BookConstructionAmount(CheatConstructionSettings.world + 0x7c0,
                           amount > INT32_MAX ? INT32_MAX : (int32_t)amount, &key);
    if (key.capacity >= sizeof(key.storage.text)) ReleaseLedgerText(&key, key.storage.pointer, key.capacity + 1);
}

static int32_t finish_construction(WorkQueue *queue, const CheatRequest *request, bool apply,
                                   uint32_t scope, CheatBatchResult *result)
{
    if (request->left > request->right || request->top > request->bottom) return -1;
    int32_t affected = 0;
    // Native completion erases jobs. Walk forward in the established queue order and
    // re-read the vector after each erasure. Newly generated jobs are outside this request.
    int32_t initial_next_id = queue->next_id;
    for (int32_t i = 0; queue->jobs && i < queue->count;) {
        Job *job = queue->jobs[i];
        if (!job || job->id >= initial_next_id || job->x < request->left || job->x > request->right ||
            job->y < request->top || job->y > request->bottom || !is_building_job(job)) {
            ++i;
            continue;
        }
        const int32_t id = job->id;
        const uint64_t identity = ((uint64_t)(uint32_t)job->type << 32) | (uint32_t)id;
        if (apply) {
            job->instant = 1;
            UpdateWorkIndex(queue, job);
            CompleteWork(queue, id);
            // The stock finish path removes by ID. Defend against a job that could
            // not be completed while keeping the rest of the request usable.
            if (i < queue->count && queue->jobs[i] == job) {
                if (result) ++result->skipped;
                ++i;
                continue;
            }
        } else {
            ++i;
        }
        if (result) CheatBatchRecord(result, identity, 0);
        ++affected;
        if (scope == CheatPoint) break;
    }
    return affected;
}

static int32_t repair_facilities(uint8_t *world, WorkQueue *queue, bool apply,
                                 const CheatRequest *request, uint32_t scope, CheatBatchResult *result)
{
    int32_t slot_count = *(int32_t *)(world + 0x44b4);
    int32_t affected = 0;
    for (int32_t slot = 0; slot < slot_count; ++slot) {
        uint8_t **objects = *(uint8_t ***)(world + 0x44b8);
        const uint8_t *present = *(const uint8_t **)(world + 0x44c0);
        if (!objects || !present || !present[slot]) continue;
        uint8_t *object = objects[slot];
        if (!object || *(uint32_t *)(object + 0x3c) != (uint32_t)slot ||
            *(uint32_t *)(object + 0x38) == UINT32_MAX || object[0x1e8] != 1 || object[0x6c] || object[0x70] ||
            *(const uint64_t *)(object + 0x98) != UINT64_MAX || !(*(float *)(object + 0x68) > 0.0f)) continue;
        int32_t kind = *(int32_t *)(object + 0x40);
        if (kind <= 0 || kind >= ObjectDefinitionCount || !CanRepair(kind)) continue;
        uint64_t handle = *(uint64_t *)(object + 0x38);
        if (request && !CheatPlacedWithin(request, scope, handle, object)) continue;
        if (apply) {
            Job *repair = FindObjectJob(queue, &handle, RepairJob);
            if (!repair) {
                int32_t next_id = queue->next_id;
                AddRepairJob(queue, &handle);
                if (queue->next_id == next_id || queue->count <= 0) {
                    if (result) ++result->skipped;
                    continue;
                }
                repair = queue->jobs[queue->count - 1];
                if (!repair || repair->id != next_id || repair->type != RepairJob) {
                    if (result) ++result->skipped;
                    continue;
                }
            }
            CompleteWork(queue, repair->id);
            if (*(float *)(object + 0x68) > 0.0f) {
                if (result) ++result->skipped;
                continue;
            }
        }
        if (result) CheatBatchRecord(result, handle, 0);
        ++affected;
        if (scope == CheatPoint) break;
    }
    return affected;
}

static void research_resized(uint8_t *before, uint8_t *after);

static int32_t expand_land(uint8_t *world, const CheatRequest *request, bool apply)
{
    int32_t width = *(int32_t *)(world + 0x60), height = *(int32_t *)(world + 0x64);
    int32_t horizontal_parcel = *(int32_t *)(world + 0x70) / 2;
    int32_t vertical_parcel = *(int32_t *)(world + 0x74) / 2;
    if (width < 2 || height < 2 || horizontal_parcel <= 0 || vertical_parcel <= 0) return -1;
    const uint32_t side = request->kind;
    if (side < West || side > South) return -1;
    // Land purchase is a native local-server operation. Never forward this request
    // to a remote client through the stock purchase RPC.
    uint8_t *server = *(uint8_t **)(Game + 0xf78);
    void **vtable = server ? *(void ***)server : NULL;
    if (!vtable || !((bool (*)(void *))vtable[7])(server)) return -1;
    if (!apply) return 1;

    int32_t left = side == East ? width : 0;
    int32_t top = side == South ? height : 0;
    int32_t dx = side == West ? -horizontal_parcel : side == East ? horizontal_parcel : width;
    int32_t dy = side == North ? -vertical_parcel : side == South ? vertical_parcel : height;
    // The stock free-resize path treats island and floating-prison scenery
    // differently from ordinary terrain. Carry its scenario argument forward.
    bool water_scenery = GameEntitlements && (GameEntitlements[0x4603] || GameEntitlements[0x4604]);
    ConstructionSettings settings = CheatConstructionSettings;
    ResizeLand(Game, left, top, dx, dy, water_scenery, false);
    uint8_t *resized = *(uint8_t **)(Game + 0x198);
    if (!resized || (*(int32_t *)(resized + 0x60) == width && *(int32_t *)(resized + 0x64) == height)) return 0;
    research_resized(world, resized);
    if (settings.world == world) {
        settings.world = resized;
        settings.room_world = settings.ignore_room_size ? GameEntitlements : NULL;
        CheatConstructionSettings = settings;
    }
    return 1;
}

/* Mirror the native Bureaucracy visibility gates, independently of Desired. */
typedef struct { uint8_t *world; const void *grid; uint32_t enabled; } ResearchSettings;
extern ResearchSettings CheatResearchSettings;
static void research_resized(uint8_t *before, uint8_t *after) {
    if(CheatResearchSettings.world != before) return;
    CheatResearchSettings.world=after;CheatResearchSettings.grid=*(const void **)(after+0x48e8);
}
extern bool ResearchCompleteChain(void *, int32_t, bool);
#include "../cheat_persistence/persistence.h"
static bool research_waiver(uint8_t *world) {
    if (!world || CheatResearchSettings.world != world || CheatResearchSettings.enabled != 1) return false;
    const void *grid = *(const void **)(world + 0x48e8);
    if (!grid) return false;
    /* World properties load before the tile grid reaches its final allocation.
       Bind its identity only when research is first used in the loaded prison. */
    if (!CheatResearchSettings.grid) CheatResearchSettings.grid = grid;
    return CheatResearchSettings.grid == grid;
}
/* Keep the legacy key while adding the independent construction settings. */
void SaveResearchSettings(uint8_t *world, void *root) {
    const bool research_active = world && CheatResearchSettings.world == world &&
        CheatResearchSettings.enabled == 1 && (!CheatResearchSettings.grid ||
            CheatResearchSettings.grid == *(const void **)(world + 0x48e8));
    QolSaveInt(root, "QoLResearchOpen", research_active);
    const bool active = world && CheatConstructionSettings.world == world;
    QolSaveInt(root, "QoLBuildFree", active && CheatConstructionSettings.free_construction);
    QolSaveInt(root, "QoLUtilities", active ? CheatConstructionSettings.ignore_utilities & 3 : 0);
    QolSaveInt(root, "QoLRoomSize", active && CheatConstructionSettings.ignore_room_size);
    QolSaveInt(root, "QoLNoBuildStock", active && CheatConstructionSettings.no_materials);
    QolSaveInt(root, "QoLRemoteJobs", active ? CheatConstructionSettings.remote_jobs : 0);
    QolSaveInt(root, "QoLWallRefund", active ? CheatConstructionSettings.wall_refund : 0);
}
void LoadResearchSettings(uint8_t *world, void *root) {
    CheatConstructionSettings = (ConstructionSettings){0};
    CheatConstructionSettings.world = world;
    CheatResearchSettings = (ResearchSettings){0};
    CheatResearchSettings.world = world;
    if (!world || !root) return;
    CheatConstructionSettings.free_construction = QolLoadInt(root, "QoLBuildFree", 0) == 1;
    int32_t utilities = QolLoadInt(root, "QoLUtilities", 0);
    CheatConstructionSettings.ignore_utilities = utilities >= 0 && utilities <= 3 ? (uint8_t)utilities : 0;
    CheatConstructionSettings.ignore_room_size = QolLoadInt(root, "QoLRoomSize", 0) == 1;
    CheatConstructionSettings.no_materials = QolLoadInt(root, "QoLNoBuildStock", 0) == 1;
    const int32_t remote = QolLoadInt(root, "QoLRemoteJobs", 0);
    CheatConstructionSettings.remote_jobs = remote >= 0 && remote <= 7 ? (uint8_t)remote : 0;
    const int32_t refund = QolLoadInt(root, "QoLWallRefund", 0);
    CheatConstructionSettings.wall_refund = refund >= 0 && refund <= 101 ? (uint8_t)refund : 0;
    CheatConstructionSettings.room_world = CheatConstructionSettings.ignore_room_size ? GameEntitlements : NULL;
    CheatResearchSettings.enabled = QolLoadInt(root, "QoLResearchOpen", 0) == 1;
}
/* Installed only at native research-menu and research-progression call sites.
   Other gameplay completion/entitlement consumers keep the original routine. */
bool CheatResearchPrerequisite(void *unused, int32_t id, bool self) {
    uint8_t *world = Game ? *(uint8_t **)(Game+0x198) : NULL;
    return research_waiver(world) || ResearchCompleteChain(unused,id,self);
}

static bool research_available(uint8_t *world, int32_t id)
{
    if (!ResearchTable || id <= 0 || id >= ResearchCount) return false;
    const Research *r = &ResearchTable[id];
    if (r->entitlement >= 0 && !ResearchHasContent(r->entitlement, true)) return false;
    const uint8_t *mode = *(const uint8_t **)(Game + 0x190);
    if (id == 17 && mode && !mode[0x98]) return false;
    const int32_t security = *(const int32_t *)(world + 0x4644);
    if (id == 41 && (security < 2 || security > 4)) return false;
    return r->duration > 0;
}

static bool research_prerequisite_ready(int32_t id)
{
    for (int32_t depth = 0; depth < ResearchCount; ++depth) {
        const int32_t parent = ResearchTable[id].prerequisite;
        if (parent <= 0) return true;
        if (parent >= ResearchCount || parent == id || ResearchTable[parent].progress < 1.0f) return false;
        id = parent;
    }
    return false;
}

int32_t CheatResearchName(uint32_t id, uint32_t *out, uint32_t capacity)
{
    if (!out || !capacity || !ResearchTable || id >= (uint32_t)ResearchCount) return -1;
    const uint8_t *raw = (const uint8_t *)&ResearchTable[id];
    const uint32_t *label = *(const uint32_t **)(raw + 0x20);
    const uint64_t length = *(const uint64_t *)(raw + 0x30);
    const uint64_t allocated = *(const uint64_t *)(raw + 0x38);
    if (allocated < 4) label = (const uint32_t *)(raw + 0x20);
    uint32_t count = 0;
    if (length && length < 1024 && label) {
        while (count + 1 < capacity && count < length) { out[count] = label[count]; ++count; }
    } else {
        const char *name = *(const char **)raw;
        const uint64_t size = *(const uint64_t *)(raw + 0x10);
        if (*(const uint64_t *)(raw + 0x18) < 16) name = (const char *)raw;
        if (name && size < 1024) while (count + 1 < capacity && count < size) {
            out[count] = (uint8_t)name[count]; ++count;
        }
    }
    out[count] = 0;
    return (int32_t)count;
}

static int32_t research_query(uint8_t *world, const CheatRequest *request)
{
    if (request->flags == 3) {
        const int32_t id = (int32_t)request->kind;
        if (!research_available(world, id)) return 0;
        const Research *r = &ResearchTable[id];
        return (research_waiver(world) ? 16 : 0) | 1 | (r->desired && r->progress < 1.0f ? 2 : 0) |
            (!research_prerequisite_ready(id) ? 4 : 0) | (r->progress >= 1.0f ? 8 : 0);
    }
    /* Count an entire list without repeating the Nth-item walk every frame.
       The confirmation fingerprint includes the actual IDs and prerequisites,
       not just the number of visible rows. */
    const bool summary = request->flags >= 7;
    const uint32_t filter = summary ? request->kind : request->flags;
    if (filter < 4 || filter > 6) return -1;
    uint32_t nth = request->amount, total = 0, blocked = 0, stamp = 2166136261u;
    for (int32_t id = 1; id < ResearchCount; ++id) {
        if (!research_available(world, id) || ResearchTable[id].progress >= 1.0f) continue;
        const Research *r = &ResearchTable[id];
        if (filter == 4 && !r->desired) continue;
        const bool impeded = !research_prerequisite_ready(id);
        if (filter == 5 && !impeded) continue;
        if (!summary) { if (!nth--) return id; continue; }
        ++total;
        if (impeded) ++blocked;
        stamp = (stamp ^ (((uint32_t)id << 1) | (uint32_t)impeded)) * 16777619u;
    }
    if (request->flags == 7) return (int32_t)total;
    if (request->flags == 8) return (int32_t)blocked;
    if (request->flags == 9) return (int32_t)((stamp ^ (uint32_t)research_waiver(world)) & INT32_MAX);
    return -1;
}

static bool queued_research(const Research *research)
{
    return research->desired && research->progress >= 0.0f && research->progress < 1.0f &&
        research->duration > 0;
}

static int32_t finish_research(uint8_t *world, bool apply, bool all)
{
    if (!ResearchTable || ResearchCount <= 1) return 0;
    int32_t finished = 0;
    if (!apply) {
        for (int32_t id = 1; id < ResearchCount; ++id) {
            if (research_available(world, id) && (all ? ResearchTable[id].progress < 1.0f : queued_research(&ResearchTable[id]))) ++finished;
        }
        return finished;
    }
    float *rate = (float *)(world + 0x8c);
    float original_rate = *rate;
    if (!(original_rate >= 0.0f) || original_rate > 1000000.0f) return -1;
    // The vanilla completion routine clears Desired, recalculates unlock state and
    // runs the usual notification. Resolve prerequisites in normal order when they
    // are also queued and never add an unrequested prerequisite to the queue.
    int32_t completed_this_pass;
    do {
        completed_this_pass = 0;
        for (int32_t id = 1; id < ResearchCount; ++id) {
            Research *research = &ResearchTable[id];
            if (!research_available(world, id) || (all ? research->progress >= 1.0f : !queued_research(research))) continue;
            if (!research_prerequisite_ready(id) && (all || !research_waiver(world))) continue;
            if (original_rate == 0.0f) *rate = 1.0f;
            AdvanceResearch(NULL, id, (float)research->duration * 2.0f / *rate);
            if (original_rate == 0.0f) *rate = original_rate;
            if (research->progress >= 1.0f) ++completed_this_pass;
        }
        finished += completed_this_pass;
    } while (completed_this_pass != 0);
    return finished;
}

int32_t CheatConstruction(const CheatRequest *request)
{
    if (!request) return -1;
    if (request->id==58 && request->mode==6) return request->kind==0;
    if (request->id==59 && request->mode==6) return request->kind<3;
    if (request->id==60 && request->mode==6) return request->kind==0;
    uint8_t *world = active_world();
    if (!world) return -1;
    if (request->id==58) return change_material_requirement(world,request);
    if (request->id==59) return change_remote(world,request);
    if (request->id==60) return change_wall_refund(world,request);
    if (request->id == FreeNewConstruction)
        return change_setting(world, &CheatConstructionSettings.free_construction, request->mode);
    if (request->id == IgnoreUtilities)
        return change_utilities(world, request->kind, request->mode);
    if (request->id == IgnoreRoomSize)
        return change_setting(world, &CheatConstructionSettings.ignore_room_size, request->mode);
    if (request->id == CompleteResearch && request->flags == 2) {
        if (request->mode == CheatRead || request->mode == CheatPreview) return research_waiver(world);
        if (request->mode != CheatEnable && request->mode != CheatDisable) return -1;
        CheatResearchSettings.world=world; CheatResearchSettings.grid=*(const void **)(world+0x48e8);
        CheatResearchSettings.enabled=request->mode==CheatEnable; return (int32_t)CheatResearchSettings.enabled;
    }
    if (request->id == CompleteResearch && request->mode == CheatRead && request->flags >= 3 && request->flags <= 9)
        return research_query(world, request);
    if (request->mode != CheatApply && request->mode != CheatPreview) return -1;
    bool apply = request->mode == CheatApply;
    WorkQueue *queue = (WorkQueue *)(world + 0xe8);
    switch (request->id) {
    case CompleteConstruction: return finish_construction(queue, request, apply, 0, NULL);
    case RepairFacilities: return repair_facilities(world, queue, apply, NULL, 0, NULL);
    case ExpandLand: return expand_land(world, request, apply);
    case CompleteResearch: return request->flags <= 1 ? finish_research(world, apply, request->flags == 1) : -1;
    default: return -1;
    }
}

bool CheatBatchConstruction(const CheatRequest *request, uint32_t scope, CheatBatchResult *result)
{
    if (!request || !result || request->mode > CheatPreview) return false;
    uint8_t *world = active_world();
    if (!world) return false;
    WorkQueue *queue = (WorkQueue *)(world + 0xe8);
    const bool apply = request->mode == CheatApply;
    if (request->id == CompleteConstruction) return finish_construction(queue, request, apply, scope, result) >= 0;
    if (request->id != RepairFacilities) return false;
    return repair_facilities(world, queue, apply, request, scope, result) >= 0;
}
