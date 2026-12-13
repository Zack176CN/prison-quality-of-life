/* Present the single-player cheats in the native game viewport. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "../cheat_area/batch.h"
#include "../cheat_personnel/people.h"

typedef uint8_t Byte;
typedef struct {
    union { char inline_text[16]; const char *long_text; } value;
    uint64_t length, capacity;
} NativeName;
typedef struct {
    const uint32_t *characters;
    uint64_t reserved, length, capacity;
} WideText;
typedef struct { int32_t x, y, width, height; } Rect;
typedef struct { uint32_t english[56], chinese[24]; } Caption;
typedef void (*DrawQuad)(void *, float, float, float, float, const uint32_t *, const uint32_t *,
                         const uint32_t *, const uint32_t *);
typedef void (*FlushFont)(void *);

typedef struct {
    const Byte *world, *map_tool;
    uint64_t needs[2];
    uint32_t pressed, page, action, option, variant, quantity, field, scope;
    uint32_t saved_hours[2], saved_lock[2], last_need_group, security;
    uint32_t outcome, result_action, result, units, skipped, pending_scope;
    bool open, left, pending_pick, release_confirm;
    uint64_t inmate;
} CheatPanelStateValue;

_Static_assert(sizeof(CheatPanelStateValue) == 128, "writable panel state size");

typedef struct {
    uint32_t option, quantity;
    uint8_t variant, scope, security;
    uint8_t flags;
} ActionDraft;

typedef struct {
    const Byte *tiles;
    double clock;
    uint64_t inmate;
    ActionDraft drafts[27];
    uint32_t area_epoch;
    uint8_t category_action[4];
    bool inline_preview, awaiting_selection, restore_selected, category_menu;
    uint8_t previous_scope, needs_tab;
} PanelSession;

_Static_assert(sizeof(PanelSession) == 368, "writable panel session size");

extern Byte *const Game;
extern const Byte *const Input;
extern const Byte *const Viewport;
extern void *const Font;
extern void *const WindowManager;
extern const NativeName GameLanguage;
extern CheatPanelStateValue CheatPanelState;
extern PanelSession CheatPanelSession;
extern const uint32_t CheatAvailable;
extern const Byte KeysPressed[256];
extern int32_t RunCheat(const CheatRequest *request);
extern int32_t RunExtendedCheat(const CheatRequest *request);
extern int32_t CheatFarmDiagnostics(const CheatRequest *, uint32_t, uint32_t *);
extern int32_t CheatPowerActive(uint32_t id, uint32_t kind);
extern int32_t CheatEconomyActive(uint32_t id, uint32_t kind);
extern int32_t CheatPeopleNeedActive(uint32_t group, uint32_t freeze);
extern int32_t CheatProtectionActive(uint32_t group);
extern uint64_t CheatCourseTypeMask(void);
extern uint64_t (*const PanelTickCount)(void);
extern void ReadExtendedStockHover(Byte *cursor, const float *point);
extern const Byte CheatTransformerVtable[];
extern void WaitForExtendedUpdate(Byte *game);
extern const char *CheatEventName(uint32_t index);
extern uint32_t CheatDrawContraband(const Byte *map_tool);
extern int32_t CheatLogisticsChoice(uint32_t id, int32_t prior, int32_t direction, uint32_t *caption, uint32_t capacity);
extern void NativeCourseCaption(WideText *out, int32_t type);
extern void FreeCourseCaption(WideText *unused, const uint32_t *characters, uint64_t capacity);
extern uint32_t CheatInmateCaption(uint64_t handle, uint32_t *text, uint32_t capacity);
extern int32_t FindNativeWindowId(void *manager, const NativeName *name);
extern int32_t NativeBlockingOverlayId(void);
extern void DrawNativeLabel(const WideText *text, float x, float y, const uint32_t *ink,
                            float size, const WideText *measured);
extern float MeasureNativeLabel(void *font, const WideText *text, float size);
extern const void *ResolveNativeTypeface(void *font, const NativeName *name);
extern bool CheatPanelAddFunds(int32_t amount);
extern uint32_t CheatAreaState(void);
extern uint32_t CheatAreaCount(void);
extern void CheatAreaCancel(void);
extern void CheatAreaDraw(void);
extern bool CheatAreaScopeAvailable(uint32_t action, uint32_t scope);
extern uint32_t CheatAreaUnits(void);
extern uint32_t CheatAreaSkipped(void);
extern uint32_t CheatAreaResultUnits(void);
extern uint32_t CheatAreaResultSkipped(void);
extern bool CheatAreaChanged(void);
extern uint64_t CheatAreaTarget(void);
extern bool CheatAreaStartSelection(const CheatRequest *request, uint32_t scope);
extern bool CheatAreaHasSelection(uint32_t id, uint32_t scope);
extern bool CheatAreaSelectionBounds(uint32_t id, uint32_t scope, int32_t bounds[4]);
extern uint32_t CheatAreaSelectionOutcome(void);
extern uint32_t CheatAreaSessionEpoch(void);
extern int32_t CheatAreaPreviewSaved(const CheatRequest *request, uint32_t scope);
extern int32_t CheatAreaApplySaved(const CheatRequest *request, uint32_t scope);

enum { Idle, Armed, Dragging, Preview };
enum { NoHit, Blocked, TogglePanel, ClosePanel, AddTen, SubtractTen, CancelArea };
enum { NoOutcome, Processed, Enabled, Disabled, Nothing, Invalid, Cancelled, FundsAdded,
       ReviewSelection, SelectionBusy, EntryReset, EntryResetFailed, FundsRemoved };
enum { PointScope = 1, RectangleScope, WholeScope };
enum { EntryWidth = 86, EntryHeight = 35,
       NarrowViewport = 1500, RaisedDock = 116, ToolbarDock = 55 };

static const NativeName codex_name = {{.inline_text = "Codex"}, 5, 15};
static const NativeName mod_notification = {{.inline_text = "ModNotification"}, 15, 15};
static const Caption entry_label = {U"Cheats", U"作弊"};
static const Caption close_label = {U"Close", U"关闭"};
static const Caption apply_label = {U"Apply", U"应用"};
static const Caption cancel_label = {U"Cancel", U"取消"};
static const Caption drag_hint = {U"Drag on the map   Esc to cancel", U"拖动地图查看预览，Esc 取消"};
static const Caption point_hint = {U"Click a map tile   Esc to cancel", U"点击地图上的目标，Esc 取消"};
static const Caption changed_hint = {U"Targets changed. Check the preview again.", U"目标已变化，请重新确认"};
static const Caption nothing_hint = {U"No eligible targets", U"选区内没有可处理的目标"};
static const Caption failed_hint = {U"Conditions not met", U"当前条件不满足"};

static uint32_t suite_hit(Rect entry, int32_t x, int32_t y);
static void suite_activate(uint32_t hit);
static void draw_suite(Rect entry);
static bool suite_keys(void);
static void context_refresh(void);
static void receipt_result(void);
static bool owns_cancel_gesture(bool down,bool selecting);
static bool repeated_submission(uint32_t hit);
static float cached_width(const WideText *text,float size);
static void context_track(void *map_tool);
static void reset_entry_transients(void);
static void interrupt_panel_click(bool left);
static void personnel_blur(uint32_t hit);
static void reset_suite(void);
static void close_selector(void);
static void finish_map_selection(uint32_t outcome);
static bool contains(Rect rect, int32_t x, int32_t y);
static bool extended_selecting(void);
static void close_extended_selection(void);
static bool route_extended_map(const Byte *tool, uint32_t map_valid, bool down, bool was_down);
static void refresh_extended_inmate(void);

#define READ(type, base, offset) (*(type const *)((base) + (offset)))

#include "dock.inc"
#include "appearance.inc"

static const Byte *current_world(void) { return Game ? READ(Byte *, Game, 0x198) : NULL; }

static bool chinese(void) {
    const char *language = GameLanguage.capacity < 16 ? GameLanguage.value.inline_text : GameLanguage.value.long_text;
    if (!language || GameLanguage.length < 7) return false;
    const char *suffix = language + GameLanguage.length - 7;
    return suffix[0] == 'c' && suffix[1] == 'h' && suffix[2] == 'i' &&
           suffix[3] == 'n' && suffix[4] == 'e' && suffix[5] == 's' && suffix[6] == 'e';
}

static const uint32_t *caption(const Caption *value) { return chinese() ? value->chinese : value->english; }

static void synchronize(const Byte *world) {
    const Byte *tiles = world && !Game[0xe4f] ? READ(const Byte *, world, 0x48e8) : NULL;
    if (!tiles || READ(int32_t, world, 0x60) <= 0 || READ(int32_t, world, 0x64) <= 0) {
        world = NULL;
        tiles = NULL;
    }
    const double now = world ? READ(double, world, 0x80) : 0.0;
    const uint32_t epoch = CheatAreaSessionEpoch();
    if (CheatPanelState.world != world || CheatPanelSession.tiles != tiles ||
        CheatPanelSession.area_epoch != epoch || !(now >= CheatPanelSession.clock)) {
        CheatPanelState = (CheatPanelStateValue){0};
        CheatPanelState.world = world;
        CheatPanelSession.tiles = tiles;
        CheatPanelSession.area_epoch = epoch;
        CheatPanelState.left = Input && Input[0x14a];
        cancel_dock_capture(CheatPanelState.left);
        close_selector();
        reset_suite();
    }
    CheatPanelSession.clock = now;
}

static bool can_show(const Byte *world) {
    return world && CheatPanelState.world == world && Game && !Game[0xe4f] && Font && Input && Viewport && WindowManager &&
           READ(int32_t, Viewport, 0x20) >= 400 && READ(int32_t, Viewport, 0x24) >= 420 &&
           FindNativeWindowId(WindowManager, &codex_name) == -1 &&
           FindNativeWindowId(WindowManager, &mod_notification) == -1 && NativeBlockingOverlayId() == -1;
}

static Rect entry_box(void) {
    return draggable_cheat_entry();
}

static Rect status_box(Rect entry) {
    const int32_t width = READ(int32_t, Viewport, 0x20) >= 520 ? 452 : 376;
    return place_cheat_dock_panel(entry, width, 103);
}

static Rect close_button(Rect panel) { return (Rect){panel.x + panel.width - 58, panel.y + 7, 48, 24}; }
static Rect status_button(Rect panel, int index) {
    const int32_t width = (panel.width - 32) / 2;
    return (Rect){panel.x + 12 + index * (width + 8), panel.y + 67, width, 26};
}

static bool contains(Rect rect, int32_t x, int32_t y) {
    return x >= rect.x && y >= rect.y && x - rect.x < rect.width && y - rect.y < rect.height;
}

static bool read_cheat_balance(CheatBalance *out) {
    const CheatRequest request = {
        .id = CheatFunds, .mode = CheatRead, .kind = FundsRead, .target = (uintptr_t)out,
    };
    return RunExtendedCheat(&request) == 1;
}

static bool funds_shortcut_available(bool withdraw) {
    CheatBalance balance;
    if (!read_cheat_balance(&balance) || balance.mode == BalanceLocked) return false;
    const float next = balance.current + (withdraw ? -10000.0f : 10000.0f);
    return cheat_valid_balance_change(balance, next);
}

static uint32_t hit_target(uint32_t mode, int32_t x, int32_t y) {
    const Rect entry = entry_box();
    if (mode != Idle) {
        const Rect dialog = status_box(entry);
        if (!contains(dialog, x, y)) return NoHit;
        if (contains(status_button(dialog, 1), x, y)) return CancelArea;
        return Blocked;
    }
    return CheatPanelState.open ? suite_hit(entry, x, y) : NoHit;
}

static void activate(uint32_t hit) {
    if (hit == TogglePanel || hit == ClosePanel) {
        CheatPanelState.open = hit == TogglePanel && !CheatPanelState.open;
        if (!CheatPanelState.open) { close_selector(); reset_entry_transients(); }
        else context_refresh();
    } else if (hit == AddTen || hit == SubtractTen) {
        const int32_t amount = hit == AddTen ? 10000 : -10000;
        CheatPanelState.result_action = 0;
        if (!funds_shortcut_available(hit==SubtractTen)) { CheatPanelState.outcome=Invalid;receipt_result();return; }
        CheatPanelState.result = 10000;
        CheatPanelState.outcome = CheatPanelAddFunds(amount) ? (hit == AddTen ? FundsAdded : FundsRemoved) : Invalid;
        CheatPanelState.units = CheatPanelState.skipped = 0;
        receipt_result();
    } else if (hit == CancelArea) {
        CheatPanelState.result_action = CheatPanelState.action;
        CheatAreaCancel();
        if (CheatPanelSession.awaiting_selection) finish_map_selection(4);
        else CheatPanelState.open = true;
    } else if (hit >= 32) {
        suite_activate(hit);
    }
}

bool CheatPanelInput(void *map_tool, uint32_t map_valid) {
    const Byte *world = current_world();
    synchronize(world);
    CheatPanelState.map_tool = map_tool;
    if (Input && !Input[0x148]) {
        close_extended_selection();
        interrupt_panel_click(Input[0x14a]!=0);
        return CheatDock.held!=DockIdle && cancel_dock_capture(CheatPanelState.left);
    }
    if (!can_show(world)) {
        close_selector();
        close_extended_selection();
        interrupt_panel_click(Input && Input[0x14a]);
        return cancel_dock_capture(CheatPanelState.left);
    }
    const uint32_t mode = CheatAreaState();
    const bool left = Input[0x14a] != 0;
    const bool was_left = CheatPanelState.left;
    const bool other_button = Input[0x14c] || Input[0x152];
    const bool map_drag = mode == Dragging || other_button;
    const int32_t x = READ(int32_t, Input, 0x154), y = READ(int32_t, Input, 0x158);
    const uint32_t dock = route_cheat_dock(left && !was_left && !map_drag, left, x, y);
    if (dock != DockIgnore) {
        CheatPanelState.left = left;
        CheatPanelState.pressed = NoHit;
        if (dock == DockClick) {
            if (extended_selecting()) close_extended_selection();
            else activate(mode == Idle ? TogglePanel : CancelArea);
        }
        return true;
    }
    const bool cancel_owned=owns_cancel_gesture(other_button,other_button && (extended_selecting() || mode!=Idle));
    if (other_button) {
        if (mode != Idle) activate(CancelArea);
        close_extended_selection();
        CheatPanelState.left = left;
        CheatPanelState.pressed = NoHit;
        return cancel_owned;
    }
    if (route_extended_map(map_tool, map_valid, left, was_left)) {
        CheatPanelState.left = left;
        CheatPanelState.pressed = NoHit;
        return true;
    }
    if (CheatPanelSession.awaiting_selection) {
        const uint32_t outcome = CheatAreaSelectionOutcome();
        if (outcome) finish_map_selection(outcome);
    }
    if (mode != Idle && KeysPressed[0x1b]) { activate(CancelArea); return true; }
    if (mode == Idle && CheatPanelState.open && suite_keys()) {
        /* Keyboard navigation may replace an action underneath a held mouse. */
        CheatPanelState.left=left;
        CheatPanelState.pressed=NoHit;
        return true;
    }
    CheatPanelState.left = left;
    if (map_drag) return false;
    if (!left && !was_left) return false;
    const uint32_t hit = hit_target(mode, x, y);
    if (left) {
        if (!was_left && !hit && map_valid && mode == Idle) context_track(map_tool);
        if (!was_left) CheatPanelState.pressed = hit;
        return CheatPanelState.pressed != NoHit;
    }
    const uint32_t pressed = CheatPanelState.pressed;
    CheatPanelState.pressed = NoHit;
    if (pressed && pressed == hit && !repeated_submission(hit)) activate(hit);
    return pressed != NoHit;
}

static void quad(Rect box, uint32_t color) {
    if (box.width <= 0 || box.height <= 0) return;
    color = appearance_paint(color);
    DrawQuad draw = (DrawQuad)(*(const uintptr_t *const *)Font)[0xa8 / 8];
    draw(Font, (float)box.x, (float)box.y, (float)box.width, (float)box.height, &color, &color, &color, &color);
}

static uint32_t text_length(const uint32_t *characters) {
    uint32_t length = 0;
    while (characters[length]) ++length;
    return length;
}

static float text_width(const uint32_t *characters, uint32_t length, float size) {
    if (!length) return 0.0f;
    const WideText text = {characters, 0, length, length < 4 ? 4 : length};
    return cached_width(&text,size);
}

static const void *panel_typeface(void) {
    const Byte *font = Font;
    const void *face = ResolveNativeTypeface(Font, (const NativeName *)(font + 0x28));
    return face ? face : ResolveNativeTypeface(Font, (const NativeName *)(font + 0x08));
}

static void label(const uint32_t *characters, float x, float y, uint32_t ink, float size) {
    ink = appearance_paint(ink);
    const uint32_t length = text_length(characters);
    const WideText text = {characters, 0, length, length < 4 ? 4 : length};
    DrawNativeLabel(&text, x, y, &ink, size, &text);
}

static void button(Rect box, const Caption *text, bool enabled) {
    const bool hovered = enabled && contains(box, READ(int32_t, Input, 0x154), READ(int32_t, Input, 0x158));
    quad(box, 0xff53606a);
    box = (Rect){box.x + 1, box.y + 1, box.width - 2, box.height - 2};
    quad(box, hovered ? 0xff4c5d6a : enabled ? 0xff303a42 : 0xff252b30);
    label(caption(text), box.x + box.width / 2, box.y + (box.height - 14) / 2,
          enabled ? 0xfff4f7f9 : 0xffbfccd3, 14.0f);
}

static void copy_text(uint32_t **out, const uint32_t *text) {
    while (*text) *(*out)++ = *text++;
}

static void copy_count(uint32_t **out, uint32_t count) {
    uint32_t digits[10];
    size_t length = 0;
    do {
        digits[length++] = '0' + count % 10;
        count /= 10;
    } while (count);
    while (length) *(*out)++ = digits[--length];
}

#include "suite.inc"

static void draw_status(Rect status, uint32_t mode) {
    const uint32_t count = mode == Preview ? CheatAreaCount() : 0;
    frame_surface(status);
    const uint32_t id = CheatPanelState.action;
    uint32_t title[90], *out = title;
    const Caption *head = CheatPanelState.pending_pick ? &pick_inmate :
                          id && id <= COUNT(actions) ? &actions[id - 1].title : &entry_label;
    copy_text(&out, caption(head));
    copy_text(&out, U"  ·  ");
    const uint32_t scope = CheatPanelState.pending_scope ? CheatPanelState.pending_scope : RectangleScope;
    copy_text(&out, caption(&scope_labels[scope - 1]));
    *out = 0;
    fit_label((Rect){status.x + 8, status.y + 3, status.width - 16, 25}, title, Ink, 16, false);
    const uint32_t *message = caption(CheatPanelState.pending_scope == PointScope ? &point_hint : &drag_hint);
    uint32_t totals[90];
    if (mode == Preview) {
        if (CheatAreaChanged()) message = caption(&changed_hint);
        else if (!count) message = caption(&nothing_hint);
        else {
            result_summary(totals, id, true, count, CheatAreaUnits(), CheatAreaSkipped());
            message = totals;
        }
    }
    if (id == 17 && mode == Preview) {
        const uint64_t handle = CheatAreaTarget();
        uint32_t detail[96];
        const int32_t category = inmate_preview(detail, COUNT(detail), handle, NULL);
        if (category >= 0) {
            fit_label((Rect){status.x + 8, status.y + 27, status.width - 16, 19}, detail, AccentInk, 13, false);
        }
    }
    fit_label((Rect){status.x + 8, status.y + 46, status.width - 16, 18}, message, MutedInk, 13, false);
    fit_label(status_button(status, 0), chinese() ? U"返回面板后应用" : U"Apply in the panel", AccentInk, 13, false);
    button(status_button(status, 1), &cancel_label, true);
}

extern void BindCheatSettings(void);
void DrawCheatPanel(void) {
    BindCheatSettings();
    const Byte *world = current_world();
    synchronize(world);
    if (can_show(world)) {
        read_appearance();
        if (CheatCatalogState) CheatCatalogState->tooltip.title[0] = 0;
        const uint32_t mode = CheatAreaState();
        const Rect entry = entry_box();
        CheatDrawContraband(CheatPanelState.map_tool);
        CheatAreaDraw();
        if (mode != Idle) draw_status(status_box(entry), mode);
        else if (extended_selecting()) draw_extended_selection(status_box(entry));
        else if (CheatPanelState.open) {
            refresh_on_resume();
            begin_widths();
            draw_map_context();
            draw_suite(entry);
            Interaction *state=interactions(false);
            if(state)state->measuring=false;
        }
        if(mode==Idle && !extended_selecting())draw_receipt(entry);
        draw_text_tooltip();
        button(entry, mode == Idle && !extended_selecting() ? &entry_label : &cancel_label, true);
    }
    /* Preserve the original final draw pass after the optional overlay. */
    FlushFont flush = (FlushFont)(*(const uintptr_t *const *)Font)[0x50 / 8];
    flush(Font);
}
