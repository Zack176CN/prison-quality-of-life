#include <stdbool.h>
#include <stdint.h>
#include "batch.h"

typedef uint8_t Byte;

enum {
    Idle = 0, Armed = 1, Dragging = 2, Preview = 3,
    MatureCrops = 26, HighlightLimit = 96,
    LegacySelection = 0, SelectOnly = 1,
    Stored = 1, Canceled = 4,
    NoSelection = -1, NeedsReview = -2, Busy = -3,
    RectangleActions = 13, AreaActions = 16,
};

typedef struct { int32_t x, y; } Tile;
typedef struct { int32_t left, top, right, bottom; } Rectangle;
typedef struct {
    Byte *world;
    const Byte *tile_map;
    const Byte *map_tool;
    double clock;
    CheatBatchResult preview, result;
    uint64_t selected_target;
    uint32_t scope, phase, highlighted;
    bool left_held, changed, target_locked;
    uint8_t selection;
    Tile start, end, highlights[HighlightLimit];
    CheatRequest request;
} AreaState;

_Static_assert(sizeof(AreaState) == 936, "writable area-state size");

typedef struct {
    Rectangle bounds;
    uint64_t target;
} SavedSelection;

typedef struct { Tile tile; uint64_t target; } SavedPoint;

typedef struct {
    const Byte *tiles;
    double clock;
    SavedPoint point[AreaActions];
    Rectangle rectangle[RectangleActions];
    uint8_t scope[AreaActions];
    uint16_t valid_points;
    uint16_t valid_rectangles;
    bool preview_valid;
    CheatRequest request;
    CheatBatchResult preview;
    uint32_t preview_scope, outcome, epoch;
    bool changed;
} AreaMemory;

_Static_assert(sizeof(AreaMemory) == 592, "writable area-memory size");

// The first eight slots also own rectangles. Points use all eleven slots.
static const uint8_t action_slots[58] = {
    [1] = 1, [2] = 2, [9] = 3, [10] = 4, [11] = 5, [12] = 6, [22] = 7, [MatureCrops] = 8,
    [17] = 9, [13] = 10, [14] = 11, [19] = 12, [48] = 13, [15] = 16,
};

static uint32_t action_slot(uint32_t id) {
    const uint32_t index = id < 58 ? action_slots[id] : 0;
    return index ? index - 1 : AreaActions;
}

extern AreaState CheatArea;
extern AreaMemory CheatAreaMemory;
extern Byte *CheatAreaSessionWorld;
extern Byte *const Game;
extern Byte *const GameInput;
extern Byte *const Viewport;
extern Byte *const Font;
extern const Byte KeysPressed[256];
extern bool CheatPanelInput(void *map_tool, uint32_t map_valid);
extern bool NativeBlocksMapInput(const void *modal);
extern void ReadStockHover(Byte *cursor, const float *point);
extern void WaitForPrisonUpdate(Byte *game);
extern void UpdateCropStage(Byte *crop);
extern Byte *ResolveObject(Byte *world, const uint64_t *handle);
extern bool CanRepair(int32_t kind);
extern bool IsDoorKind(uint32_t kind);
extern void CheatBatchPeople(const CheatRequest *request, uint32_t scope, CheatBatchResult *result);
extern uint64_t CheatPickPerson(const CheatRequest *request);
extern int32_t CheatCommitPeopleSelection(const CheatRequest *request,uint32_t scope);
extern const int32_t ObjectDefinitionCount;
extern int32_t RunCheat(const CheatRequest *request);
extern uint64_t CheatPickInmate(const CheatRequest *request);
extern bool CheatBatchConstruction(const CheatRequest *request, uint32_t scope, CheatBatchResult *result);
extern bool CheatBatchLogistics(const CheatRequest *request, uint32_t scope, CheatBatchResult *result);
extern bool CheatBatchEnvironment(const CheatRequest *request, uint32_t scope, CheatBatchResult *result);

#define GET(type, object, offset) (*(type const *)((object) + (offset)))
#define SET(type, object, offset) (*(type *)((object) + (offset)))

static Byte *current_world(void) {
    return Game ? GET(Byte *, Game, 0x198) : 0;
}

void CheatAreaCancel(void) {
    if (CheatArea.phase != Idle && CheatArea.selection != LegacySelection) CheatAreaMemory.outcome = Canceled;
    CheatArea.phase = Idle;
    CheatArea.map_tool = 0;
    CheatArea.preview = (CheatBatchResult){0};
    CheatArea.selected_target = UINT64_MAX;
    CheatArea.highlighted = 0;
    CheatArea.changed = false;
    CheatArea.target_locked = false;
    CheatArea.selection = LegacySelection;
}

static Byte *session_world(void) {
    Byte *world = current_world();
    if (!world || Game[0xe4f]) return 0;
    const Byte *tiles = GET(const Byte *, world, 0x48e8);
    const double clock = GET(double, world, 0x80);
    if (!tiles || GET(int32_t, world, 0x60) <= 0 || GET(int32_t, world, 0x64) <= 0) return 0;
    if (CheatAreaSessionWorld != world || CheatAreaMemory.tiles != tiles || !(clock >= CheatAreaMemory.clock)) {
        CheatAreaCancel();
        CheatArea.result = (CheatBatchResult){0};
        CheatAreaMemory.outcome = 0;
        CheatAreaMemory.preview_valid = false;
        CheatAreaMemory.changed = false;
        ++CheatAreaMemory.epoch;
        for (uint32_t slot = 0; slot < AreaActions; ++slot) CheatAreaMemory.scope[slot] = 0;
        CheatAreaMemory.valid_points = 0;
        CheatAreaMemory.valid_rectangles = 0;
        CheatAreaSessionWorld = world;
        CheatAreaMemory.tiles = tiles;
    }
    CheatAreaMemory.clock = clock;
    return world;
}

uint32_t CheatAreaSessionEpoch(void) {
    session_world();
    return CheatAreaMemory.epoch;
}

static bool active_world(void) {
    if (CheatArea.phase == Idle) return false;
    Byte *world = session_world();
    if (!world || CheatArea.phase == Idle || world != CheatArea.world || GET(const Byte *, world, 0x48e8) != CheatArea.tile_map ||
        !(GET(double, world, 0x80) >= CheatArea.clock) || Game[0xe4f]) {
        CheatAreaCancel();
        return false;
    }
    CheatArea.clock = GET(double, world, 0x80);
    return true;
}

static bool ready_for_scan(void) {
    if (!active_world()) return false;
    // Native map input precedes the frame's stock wait for object update jobs.
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    return active_world();
}

static bool game_blocks_map(const Byte *world) {
    const void *modal = GET(const void *, Game, 0x190);
    return Game[0x8cd] || (modal && NativeBlocksMapInput(modal)) || world[0x4210] || world[0x46e2];
}

uint32_t CheatAreaState(void) {
    return active_world() ? CheatArea.phase : Idle;
}

uint32_t CheatAreaCount(void) {
    if (active_world()) return CheatArea.preview.targets;
    return session_world() && CheatAreaMemory.preview_valid ? CheatAreaMemory.preview.targets : 0;
}

uint32_t CheatAreaUnits(void) {
    if (active_world()) return CheatArea.preview.units;
    return session_world() && CheatAreaMemory.preview_valid ? CheatAreaMemory.preview.units : 0;
}
uint32_t CheatAreaSkipped(void) {
    if (active_world()) return CheatArea.preview.skipped;
    return session_world() && CheatAreaMemory.preview_valid ? CheatAreaMemory.preview.skipped : 0;
}
uint32_t CheatAreaResultTargets(void) { return CheatArea.result.targets; }
uint32_t CheatAreaResultUnits(void) { return CheatArea.result.units; }
uint32_t CheatAreaResultSkipped(void) { return CheatArea.result.skipped; }
bool CheatAreaChanged(void) {
    if (active_world()) return CheatArea.changed;
    return session_world() && CheatAreaMemory.preview_valid && CheatAreaMemory.changed;
}
uint64_t CheatAreaTarget(void) {
    if (active_world()) return CheatArea.selected_target;
    return session_world() && CheatAreaMemory.preview_valid ? CheatAreaMemory.request.target : UINT64_MAX;
}

bool CheatAreaScopeAvailable(uint32_t id, uint32_t scope) {
    const uint32_t slot = action_slot(id);
    if (scope == CheatPoint) return slot < AreaActions;
    return (scope == CheatRectangle || scope == CheatWholeMap) && slot < RectangleActions;
}

static bool arm_area(void) {
    Byte *world = session_world();
    if (!world || !GameInput || !GameInput[0x148] || game_blocks_map(world)) return false;
    const Byte *tiles = GET(const Byte *, world, 0x48e8);
    if (!tiles || GET(int32_t, world, 0x60) <= 0 || GET(int32_t, world, 0x64) <= 0) return false;
    CheatAreaCancel();
    CheatArea.world = world;
    CheatArea.tile_map = tiles;
    CheatArea.clock = GET(double, world, 0x80);
    CheatArea.phase = Armed;
    CheatArea.left_held = GameInput[0x14a] != 0;
    return true;
}

static Rectangle rectangle(void) {
    Tile start = CheatArea.start, end = CheatArea.end;
    Rectangle result;
    if (start.x < end.x) { result.left = start.x; result.right = end.x; }
    else { result.left = end.x; result.right = start.x; }
    if (start.y < end.y) { result.top = start.y; result.bottom = end.y; }
    else { result.top = end.y; result.bottom = start.y; }
    return result;
}

static float crop_target(const Byte *crop) {
    uint32_t kind = GET(uint32_t, crop, 0x40);
    if ((kind - 0x175u > 3 && kind - 0x17au > 6) || crop[0x1e8] != 1 || crop[0x6c] || crop[0x70] ||
        crop[0x275] || GET(uint32_t, crop, 0x270) >= 4) return 0.0f;
    const float *plant = GET(const float *, crop, 0x268);
    if (!plant) return 0.0f;
    const float target = plant[0] + plant[1], growth = GET(float, crop, 0x244);
    return target > 0.0f && target < 1.0e8f && growth >= 0.0f && growth < target ? target : 0.0f;
}

static void visit_request(Byte *world, CheatRequest request, uint32_t scope, bool highlight,
                          bool pick_inmate, CheatBatchResult *result) {
    const bool apply = request.mode == CheatApply;
    *result = (CheatBatchResult){.signature = UINT64_C(14695981039346656037)};
    if (highlight) CheatArea.highlighted = 0;
    if (request.flags & UINT32_C(0x80000000)) { CheatBatchPeople(&request, scope, result); return; }
    if (request.id != MatureCrops) {
        if (request.id <= 2) { CheatBatchConstruction(&request, scope, result); return; }
        if (request.id >= 9 && request.id <= 12) { CheatBatchLogistics(&request, scope, result); return; }
        if (request.id == 22) { CheatBatchEnvironment(&request, scope, result); return; }
        if (request.id == 17) {
            CheatRequest lookup = request;
            lookup.mode = CheatRead;
            if (pick_inmate && (!CheatValidTarget(request.target) || RunCheat(&lookup) < 0))
                request.target = CheatPickInmate(&request);
            if (highlight) CheatArea.selected_target = request.target;
            if (!CheatValidTarget(request.target)) return;
        }
        const int32_t affected = RunCheat(&request);
        if (affected > 0) {
            CheatBatchRecord(result, request.target, 0);
            result->targets = (uint32_t)affected;
            if (request.id == 17 && !apply) {
                request.mode = CheatRead;
                request.amount = 0;
                const uint32_t category = (uint32_t)RunCheat(&request);
                request.amount = 1;
                const uint32_t remaining = (uint32_t)RunCheat(&request);
                result->signature ^= ((uint64_t)category << 32) | remaining;
            }
        }
        return;
    }
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0) return;
    for (int32_t slot = 0; slot < count; ++slot) {
        Byte *object = present[slot] ? objects[slot] : 0;
        if (!object || GET(uint32_t, object, 0x3c) != (uint32_t)slot || GET(uint32_t, object, 0x38) == UINT32_MAX) continue;
        const float x = GET(float, object, 0x48), y = GET(float, object, 0x4c);
        const uint64_t handle = GET(uint64_t, object, 0x38);
        if (!(x >= 0.0f && x < (float)GET(int32_t, world, 0x60) &&
              y >= 0.0f && y < (float)GET(int32_t, world, 0x64))) continue;
        if (!CheatObjectWithin(&request, scope, handle, x, y)) continue;
        const float target = crop_target(object);
        if (target <= 0.0f) continue;
        CheatBatchRecord(result, handle, 0);
        if (apply) {
            SET(float, object, 0x244) = target;
            UpdateCropStage(object);
        } else if (highlight && CheatArea.highlighted < HighlightLimit) {
            CheatArea.highlights[CheatArea.highlighted++] = (Tile){(int32_t)x, (int32_t)y};
        }
        if (scope == CheatPoint) break;
    }
}

static void set_bounds(CheatRequest *request, Rectangle bounds) {
    request->left = bounds.left;
    request->top = bounds.top;
    request->right = bounds.right;
    request->bottom = bounds.bottom;
}

static void visit_plots(bool apply, CheatBatchResult *result) {
    CheatRequest request = CheatArea.request;
    request.mode = apply ? CheatApply : CheatPreview;
    set_bounds(&request, rectangle());
    visit_request(CheatArea.world, request, CheatArea.scope, !apply, !CheatArea.target_locked, result);
}

static bool same_preview(CheatBatchResult a, CheatBatchResult b) {
    return a.signature == b.signature && a.targets == b.targets && a.units == b.units && a.skipped == b.skipped;
}

uint32_t CheatAreaConfirm(void) {
    if (CheatArea.selection != LegacySelection || CheatArea.phase != Preview || !ready_for_scan()) return 0;
    CheatBatchResult latest;
    visit_plots(false, &latest);
    if (!same_preview(latest, CheatArea.preview)) {
        CheatArea.preview = latest;
        CheatArea.changed = true;
        return 0;
    }
    if (!latest.targets) return 0;
    visit_plots(true, &CheatArea.result);
    CheatAreaCancel();
    return CheatArea.result.targets;
}

bool CheatAreaStartScope(const CheatRequest *request, uint32_t scope) {
    if (!request || !CheatAreaScopeAvailable(request->id, scope) || !arm_area()) return false;
    CheatArea.scope = scope;
    CheatArea.request = *request;
    CheatArea.request.target = UINT64_MAX;
    CheatArea.result = (CheatBatchResult){0};
    if (scope != CheatWholeMap) return true;
    if (!ready_for_scan()) return false;
    CheatArea.start = (Tile){0, 0};
    CheatArea.end = (Tile){GET(int32_t, CheatArea.world, 0x60) - 1, GET(int32_t, CheatArea.world, 0x64) - 1};
    visit_plots(false, &CheatArea.preview);
    CheatArea.phase = Preview;
    return true;
}

bool CheatAreaStartSelection(const CheatRequest *request, uint32_t scope) {
    if (!request || scope == CheatWholeMap || !CheatAreaScopeAvailable(request->id, scope) ||
        CheatAreaState() != Idle || !arm_area()) return false;
    CheatArea.request = *request;
    CheatArea.request.target = UINT64_MAX;
    CheatArea.scope = scope;
    CheatArea.selection = SelectOnly;
    CheatAreaMemory.outcome = 0;
    return true;
}

uint32_t CheatAreaSavedScope(uint32_t id) {
    const uint32_t slot = action_slot(id);
    return slot < AreaActions && session_world() ? CheatAreaMemory.scope[slot] : 0;
}

void CheatAreaRememberScope(uint32_t id, uint32_t scope) {
    if (CheatAreaScopeAvailable(id, scope) && session_world()) CheatAreaMemory.scope[action_slot(id)] = (uint8_t)scope;
}

static bool saved_selection(const Byte *world, uint32_t id, uint32_t scope, SavedSelection *selected) {
    if (!world || !CheatAreaScopeAvailable(id, scope)) return false;
    if (scope == CheatWholeMap) {
        *selected = (SavedSelection){
            .bounds = {0, 0, GET(int32_t, world, 0x60) - 1, GET(int32_t, world, 0x64) - 1},
            .target = UINT64_MAX,
        };
        return true;
    }
    const uint32_t slot = action_slot(id), bit = 1u << slot;
    if (scope == CheatPoint) {
        if (!(CheatAreaMemory.valid_points & bit)) return false;
        const SavedPoint point = CheatAreaMemory.point[slot];
        *selected = (SavedSelection){{point.tile.x, point.tile.y, point.tile.x, point.tile.y}, point.target};
    } else {
        if (!(CheatAreaMemory.valid_rectangles & bit)) return false;
        *selected = (SavedSelection){CheatAreaMemory.rectangle[slot], UINT64_MAX};
    }
    return true;
}

bool CheatAreaHasSelection(uint32_t id, uint32_t scope) {
    SavedSelection selected;
    return saved_selection(session_world(), id, scope, &selected);
}

bool CheatAreaSelectionBounds(uint32_t id, uint32_t scope, int32_t bounds[4]) {
    SavedSelection selected;
    if (!bounds || !saved_selection(session_world(), id, scope, &selected)) return false;
    bounds[0] = selected.bounds.left;
    bounds[1] = selected.bounds.top;
    bounds[2] = selected.bounds.right;
    bounds[3] = selected.bounds.bottom;
    return true;
}

bool CheatAreaExportSelection(uint32_t id, CheatSelectionSnapshot *snapshot) {
    const uint32_t slot = action_slot(id), bit = 1u << slot;
    if (!snapshot || !session_world() || slot >= AreaActions) return false;
    *snapshot = (CheatSelectionSnapshot){.target = UINT64_MAX};
    if (CheatAreaMemory.valid_points & bit) {
        snapshot->point[0] = CheatAreaMemory.point[slot].tile.x;
        snapshot->point[1] = CheatAreaMemory.point[slot].tile.y;
        snapshot->target = CheatAreaMemory.point[slot].target;
        snapshot->valid |= 1;
    }
    if (slot < RectangleActions && (CheatAreaMemory.valid_rectangles & bit)) {
        const Rectangle bounds = CheatAreaMemory.rectangle[slot];
        snapshot->rectangle[0] = bounds.left; snapshot->rectangle[1] = bounds.top;
        snapshot->rectangle[2] = bounds.right; snapshot->rectangle[3] = bounds.bottom;
        snapshot->valid |= 2;
    }
    return true;
}
bool CheatAreaImportSelection(uint32_t id, const CheatSelectionSnapshot *snapshot) {
    const uint32_t slot = action_slot(id), bit = 1u << slot;
    if (!snapshot || !session_world() || slot >= AreaActions || CheatArea.phase != Idle) return false;
    CheatAreaMemory.valid_points &= (uint16_t)~bit;
    if (snapshot->valid & 1) {
        CheatAreaMemory.point[slot] = (SavedPoint){{snapshot->point[0], snapshot->point[1]}, snapshot->target};
        CheatAreaMemory.valid_points |= (uint16_t)bit;
    }
    if (slot < RectangleActions) {
        CheatAreaMemory.valid_rectangles &= (uint16_t)~bit;
        if (snapshot->valid & 2) {
            CheatAreaMemory.rectangle[slot] = (Rectangle){snapshot->rectangle[0], snapshot->rectangle[1], snapshot->rectangle[2], snapshot->rectangle[3]};
            CheatAreaMemory.valid_rectangles |= (uint16_t)bit;
        }
    }
    CheatAreaMemory.preview_valid = false;
    return true;
}

uint32_t CheatAreaSelectionOutcome(void) {
    if (!session_world()) return 0;
    const uint32_t outcome = CheatAreaMemory.outcome;
    CheatAreaMemory.outcome = 0;
    return outcome;
}

static void cache_preview(CheatRequest request, uint32_t scope, CheatBatchResult result, bool changed) {
    CheatAreaMemory.request = request;
    CheatAreaMemory.preview = result;
    CheatAreaMemory.preview_scope = scope;
    CheatAreaMemory.preview_valid = true;
    CheatAreaMemory.changed = changed;
}

static bool same_request(const CheatRequest *a, const CheatRequest *b) {
    return a->id == b->id && a->kind == b->kind && a->amount == b->amount && a->hours == b->hours &&
        a->flags == b->flags && a->target == b->target && a->left == b->left && a->top == b->top &&
        a->right == b->right && a->bottom == b->bottom;
}

static int32_t use_saved(const CheatRequest *requested, uint32_t scope, bool apply) {
    if (Game && Game[0xe4f]) return Busy;
    Byte *world = session_world();
    SavedSelection selected;
    if (!requested || !saved_selection(world, requested->id, scope, &selected)) {
        if (!CheatArea.phase) CheatAreaMemory.preview_valid = false;
        return NoSelection;
    }
    if (CheatArea.phase != Idle || !GameInput || !GameInput[0x148] || game_blocks_map(world)) return Busy;
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    if (world != session_world() || game_blocks_map(world) || !saved_selection(world, requested->id, scope, &selected))
        return Busy;
    CheatRequest request = *requested;
    request.mode = CheatPreview;
    request.target = selected.target;
    set_bounds(&request, selected.bounds);
    CheatBatchResult latest;
    visit_request(world, request, scope, false, false, &latest);
    const bool same = CheatAreaMemory.preview_valid && CheatAreaMemory.preview_scope == scope &&
        same_request(&CheatAreaMemory.request, &request) && same_preview(CheatAreaMemory.preview, latest);
    const bool changed = apply ? !same : (same && CheatAreaMemory.changed);
    cache_preview(request, scope, latest, changed);
    if (!apply) return (int32_t)latest.targets;
    if (changed) return NeedsReview;
    CheatArea.result = (CheatBatchResult){0};
    CheatBatchResult actual = {0};
    if (latest.targets) {
        request.mode = CheatApply;
        visit_request(world, request, scope, false, false, &actual);
        if (world == session_world()) {
            CheatArea.result = actual;
            request.mode = CheatPreview;
            visit_request(world, request, scope, false, false, &latest);
            cache_preview(request, scope, latest, false);
        }
    }
    return (int32_t)actual.targets;
}

int32_t CheatAreaPreviewSaved(const CheatRequest *request, uint32_t scope) { return use_saved(request, scope, false); }
int32_t CheatAreaApplySaved(const CheatRequest *request, uint32_t scope) { return use_saved(request, scope, true); }

void CheatAreaStartRequest(const CheatRequest *request) {
    if (request) CheatAreaStartScope(request,
        CheatAreaScopeAvailable(request->id, CheatRectangle) ? CheatRectangle : CheatPoint);
}

void CheatPanelStartArea(uint32_t action) {
    if (action == 3 || action == MatureCrops) {
        const CheatRequest request = {.id = MatureCrops, .target = UINT64_MAX};
        CheatAreaStartScope(&request, CheatRectangle);
    }
}

static bool map_tile(const Byte *map_tool, Tile *tile) {
    Byte *world = CheatArea.world;
    const float x = GET(float, map_tool, 0x30), y = GET(float, map_tool, 0x34);
    if (!(x >= 0.0f && x < (float)GET(int32_t, world, 0x60) &&
          y >= 0.0f && y < (float)GET(int32_t, world, 0x64))) return false;
    *tile = (Tile){(int32_t)x, (int32_t)y};
    return true;
}

static uint64_t object_under_pointer(const Byte *map_tool) {
    // Use the stock spatial hit test at this event's coordinates. The live
    // cursor can still hold the preceding frame's object when the mouse moves.
    _Alignas(16) Byte cursor[0xc8];
    SET(uint32_t, cursor, 0x04) = 0;
    SET(uint32_t, cursor, 0x70) = 0;
    SET(uint64_t, cursor, 0xb0) = UINT64_MAX;
    ReadStockHover(cursor, (const float *)(map_tool + 0x30));
    return GET(uint64_t, cursor, 0xb0);
}

static bool installed_target(uint32_t id, const Byte *object) {
    if (!object || object[0x1e8] != 1 || object[0x6c] || object[0x70]) return false;
    const uint32_t kind = GET(uint32_t, object, 0x40);
    switch (id) {
        case 2: return ObjectDefinitionCount > 0 && kind > 0 && kind < (uint32_t)ObjectDefinitionCount && CanRepair((int32_t)kind);
        case 9: return kind == 0x179;
        case 10: return kind == 0x18b || kind == 0x1ab || kind == 0x1ac || kind == 0x1a3 || kind == 0x1a4;
        case 22: return IsDoorKind(kind);
        case MatureCrops: return kind - 0x175u <= 3 || kind - 0x17au <= 6;
        default: return false;
    }
}

static bool requires_object(uint32_t id) {
    return id == 2 || id == 9 || id == 10 || id == 17 || id == 22 || id == MatureCrops;
}

static uint64_t point_target(const Byte *map_tool) {
    CheatRequest request = CheatArea.request;
    if(request.flags&UINT32_C(0x80000000)){
        request.target=object_under_pointer(map_tool);set_bounds(&request,rectangle());
        return CheatPickPerson(&request);
    }
    if (!requires_object(request.id)) return UINT64_MAX;
    Byte *world = CheatArea.world;
    request.target = object_under_pointer(map_tool);
    if (request.id == 17) {
        request.mode = CheatRead;
        request.amount = 0;
        if (CheatValidTarget(request.target) && RunCheat(&request) >= 0) return request.target;
        set_bounds(&request, rectangle());
        return CheatPickInmate(&request);
    }
    if (CheatValidTarget(request.target) && installed_target(request.id, ResolveObject(world, &request.target)))
        return request.target;

    // A character standing over a fixture can win the stock hover test.
    // Match the clicked cell against the same rotated footprint as rectangle selection.
    set_bounds(&request, rectangle());
    request.target = UINT64_MAX;
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0 || count > 0x400000) return UINT64_MAX;
    for (int32_t slot = 0; slot < count; ++slot) {
        const Byte *object = present[slot] ? objects[slot] : 0;
        if (!installed_target(request.id, object) || GET(uint32_t, object, 0x3c) != (uint32_t)slot) continue;
        const uint64_t handle = GET(uint64_t, object, 0x38);
        if (CheatValidTarget(handle) && CheatPlacedWithin(&request, CheatPoint, handle, object)) return handle;
    }
    return UINT64_MAX;
}

static void finish_selection(void) {
    if (!ready_for_scan()) return;
    CheatRequest request = CheatArea.request;
    const uint32_t scope = CheatArea.scope;
    if((request.flags&UINT32_C(0x80000000))&&scope==CheatPoint&&!CheatValidTarget(request.target)){
        CheatAreaCancel();return;
    }
    if (scope == CheatPoint && requires_object(request.id) && !CheatValidTarget(request.target)) {
        CheatAreaCancel();
        return;
    }
    const Rectangle bounds = rectangle();
    set_bounds(&request, bounds);
    request.mode = CheatPreview;
    CheatBatchResult latest;
    visit_request(CheatArea.world, request, scope, false, false, &latest);
    if (scope == CheatPoint && requires_object(request.id)) {
        const Byte *object = 0;
        if (request.id != 17) object = ResolveObject(CheatArea.world, &request.target);
        if (request.id == 17 ? latest.targets == 0 : !installed_target(request.id, object)) {
            CheatAreaCancel();
            return;
        }
    }
    if((request.flags&UINT32_C(0x80000000))&&CheatCommitPeopleSelection(&request,scope)<0){
        CheatAreaCancel();CheatAreaMemory.outcome=5;return;
    }
    const uint32_t slot = action_slot(request.id);
    if (scope == CheatPoint) {
        CheatAreaMemory.point[slot] = (SavedPoint){CheatArea.start, request.target};
        CheatAreaMemory.valid_points |= (uint16_t)(1u << slot);
    } else {
        CheatAreaMemory.rectangle[slot] = bounds;
        CheatAreaMemory.valid_rectangles |= (uint16_t)(1u << slot);
    }
    CheatAreaMemory.scope[slot] = (uint8_t)scope;
    cache_preview(request, scope, latest, false);
    CheatAreaCancel();
    CheatAreaMemory.outcome = Stored;
}

bool CheatAreaFrame(Byte *map_tool, uint32_t map_valid) {
    if (!GameInput) return false;
    if (!GameInput[0x148]) {
        const bool owned = CheatPanelInput(map_tool, map_valid);
        CheatAreaCancel();
        return owned;
    }
    // An overlay may already own the left gesture. Otherwise right/middle
    // clicks belong to the native tool even during rectangle selection.
    if (GameInput[0x14c] || GameInput[0x152]) {
        if (CheatPanelInput(map_tool, map_valid)) return true;
        if (CheatArea.selection != LegacySelection) CheatAreaCancel();
        return false;
    }
    if (CheatPanelInput(map_tool, map_valid)) {
        if (CheatArea.selection != LegacySelection && CheatArea.phase >= Dragging && !GameInput[0x14a])
            CheatAreaCancel();
        return true;
    }
    if (!active_world()) return false;
    if (game_blocks_map(CheatArea.world)) {
        CheatAreaCancel();
        return false;
    }
    if (KeysPressed[0x1b]) {
        CheatAreaCancel();
        return true;
    }
    if (KeysPressed[0x0d] && CheatArea.phase == Preview && CheatArea.selection == LegacySelection) {
        CheatAreaConfirm();
        return true;
    }
    if (!map_tool) return false;
    CheatArea.map_tool = map_tool;
    const bool left = GameInput[0x14a] != 0;
    const bool start = left && !CheatArea.left_held;
    CheatArea.left_held = left;
    Tile tile;
    const bool is_map = map_valid && map_tile(map_tool, &tile);
    if (CheatArea.selection != LegacySelection && CheatArea.phase == Preview) {
        if (!left) {
            if (is_map && !GET(uint32_t, map_tool, 0x84)) finish_selection();
            else CheatAreaCancel();
        }
        return true;
    }
    if (CheatArea.phase != Dragging) {
        if (!start || !is_map || GET(uint32_t, map_tool, 0x84)) return false;
        if (!ready_for_scan()) return true;
        CheatArea.start = CheatArea.end = tile;
        CheatArea.phase = CheatArea.scope == CheatPoint ? Preview : Dragging;
        CheatArea.changed = false;
        CheatArea.target_locked = false;
        if (CheatArea.selection != LegacySelection) {
            if (CheatArea.scope == CheatPoint) {
                CheatArea.request.target = point_target(map_tool);
                CheatArea.selected_target = CheatArea.request.target;
                CheatArea.target_locked = true;
            }
            visit_plots(false, &CheatArea.preview);
            return true;
        }
        if (CheatArea.scope == CheatPoint && CheatArea.request.id != 1 && CheatArea.request.id != 6 &&
            CheatArea.request.id != 11 && CheatArea.request.id != 15)
            CheatArea.request.target = object_under_pointer(map_tool);
        visit_plots(false, &CheatArea.preview);
        if (CheatArea.scope == CheatPoint && !CheatArea.preview.targets && CheatArea.request.target != UINT64_MAX) {
            CheatArea.request.target = UINT64_MAX;
            visit_plots(false, &CheatArea.preview);
        }
        if (CheatArea.request.id == 17 && CheatArea.preview.targets && CheatValidTarget(CheatArea.selected_target)) {
            CheatArea.request.target = CheatArea.selected_target;
            CheatArea.target_locked = true;
        }
        return true;
    }
    if (is_map && (tile.x != CheatArea.end.x || tile.y != CheatArea.end.y)) {
        if (!ready_for_scan()) return true;
        CheatArea.end = tile;
        visit_plots(false, &CheatArea.preview);
    }
    if (!left) {
        if (CheatArea.selection == LegacySelection) CheatArea.phase = Preview;
        else if (is_map && !GET(uint32_t, map_tool, 0x84)) finish_selection();
        else CheatAreaCancel();
    }
    return true;
}

static void fill(float x, float y, float w, float h, uint32_t color) {
    typedef void (*Draw)(void *, float, float, float, float,
                         const uint32_t *, const uint32_t *, const uint32_t *, const uint32_t *);
    void **vt = GET(void **, Font, 0);
    ((Draw)vt[0xa8 / sizeof(void *)])(Font, x, y, w, h, &color, &color, &color, &color);
}

static float clip(float value, float limit) {
    return value < 0.0f ? 0.0f : (value > limit ? limit : value);
}

void CheatAreaDraw(void) {
    if (!active_world() || CheatArea.phase < Dragging || !CheatArea.map_tool || !Viewport || !Font) return;
    const Byte *map_tool = CheatArea.map_tool;
    const float scale = GET(float, map_tool, 0x2c);
    const float width = (float)GET(int32_t, Viewport, 0x20), height = (float)GET(int32_t, Viewport, 0x24);
    const float cx = GET(float, map_tool, 0x24), cy = GET(float, map_tool, 0x28);
    if (!(scale > 0.0f && scale < 100.0f && width > 0.0f && height > 0.0f && cx == cx && cy == cy)) return;
    const float origin_x = width * 0.5f - cx / scale, origin_y = height * 0.5f - cy / scale;
    const Rectangle area = rectangle();
    const float x0 = clip(origin_x + (float)area.left / scale, width);
    const float y0 = clip(origin_y + (float)area.top / scale, height);
    const float x1 = clip(origin_x + (float)(area.right + 1) / scale, width);
    const float y1 = clip(origin_y + (float)(area.bottom + 1) / scale, height);
    if (!(x1 - x0 >= 2.0f && y1 - y0 >= 2.0f)) return;
    fill(x0, y0, x1 - x0, y1 - y0, 0x3da5d943);
    fill(x0, y0, x1 - x0, 2.0f, 0xffa5d943);
    fill(x0, y1 - 2.0f, x1 - x0, 2.0f, 0xffa5d943);
    fill(x0, y0, 2.0f, y1 - y0, 0xffa5d943);
    fill(x1 - 2.0f, y0, 2.0f, y1 - y0, 0xffa5d943);
    const float tile_size = 1.0f / scale;
    if (tile_size < 5.0f) return;
    const float size = tile_size < 16.0f ? 3.0f : 5.0f;
    for (uint32_t i = 0; i < CheatArea.highlighted; ++i) {
        const float x = origin_x + ((float)CheatArea.highlights[i].x + 0.5f) / scale - size * 0.5f;
        const float y = origin_y + ((float)CheatArea.highlights[i].y + 0.5f) / scale - size * 0.5f;
        if (x >= 0.0f && x + size <= width && y >= 0.0f && y + size <= height)
            fill(x, y, size, size, 0xffdded87);
    }
}

