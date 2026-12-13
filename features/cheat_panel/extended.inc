/* Additional commands use the same viewport, category tabs and game input route. */

enum {
    ExtendedFirst = 27, ExtendedClassicLast = 57, ExtendedLast = 151, ExtendedPageRows = 7,
    ExtendedCapability = 6,
    ExtendedPrevious = 512, ExtendedNext, ExtendedApply, ExtendedRestore, ExtendedNumber,
    ExtendedCycle, ExtendedSelectRange, ExtendedPickInmate, ExtendedSelectReceiver,
    ExtendedExtraNumber, ExtendedVariant, ExtendedSourceList, ExtendedNumberUnit,
    GrantToggle = 525, GrantAll, GrantClear, GrantPrev = 528, GrantNext, SpeedHit = 530,
    BatchKindHit = 539, ExtendedActionHit = 544, ExtendedFieldHit = 576, ExtendedScopeHit = 584,
    SelectAllKinds=589, ClearAllKinds, ExtendedGroupHit = 592,
    ExtendedFundsHit = 600, ExtendedFundsAmount = ExtendedFundsHit + 5, ExtendedFundsFloor, ExtendedFundsStopFloor,
    EditFundsAmount = 1, EditFundsMinimum = 2, EditTyped = 4,
};
_Static_assert(ExtendedNumberUnit<GrantToggle && GrantNext<SpeedHit &&
               SpeedHit+9<=BatchKindHit && BatchKindHit+5<=ExtendedActionHit &&
               ExtendedFieldHit+8<=ExtendedScopeHit && ExtendedScopeHit+3<=SelectAllKinds &&
               ClearAllKinds<ExtendedGroupHit,"extended hit codes overlap");
enum { ExtSwitch, ExtRate, ExtPercent, ExtPower, ExtNoValue, ExtYears, ExtCash, ExtDays, ExtMinutes, ExtDegrees, ExtCount, ExtTempo };
enum { ExtArea = 1, ExtInmate = 2, ExtRestorable = 4 };

typedef struct { uint32_t en[35], zh[17]; } ExtendedText;
typedef struct { ExtendedText title; uint16_t first; uint8_t count, flags; } ExtendedAction;
typedef struct { ExtendedText title; uint8_t type; } ExtendedField;

enum {
    BalanceField, IncomeField, ProtectionField = IncomeField + 3,
    BuildRateField = ProtectionField + 4, GenerationField = BuildRateField + 3,
    GenerationMaxField = GenerationField + 5, DemandField = GenerationMaxField + 2,
    CapacitorField, BatteryCapacityField, ChargeField, OverloadField = ChargeField + 3,
    InterconnectField, SellPowerField, TransformerLimitField,
    TransformerGainField = TransformerLimitField + 3,
    TransformerFloorField, WirelessField = TransformerFloorField + 2,
    SupplyField, YieldField = SupplyField + 5, GrowthField = YieldField + 3,
    FertilizerField = GrowthField + 3, ImmunityField = FertilizerField + 2,
    MovementField = ImmunityField + 3, TraitField = MovementField + 4,
    GangField, SentenceField = GangField + 4, DangerField,
    ContrabandField = DangerField + 3, DiscoveryField = ContrabandField + 3,
    TunnelsField, CourseField,
#define SYSTEM(id, target, flags, count, en, zh)
#define OPTION(id, index, category, type, mode, en, zh) Field##id##_##index,
#include "systems.inc"
#undef SYSTEM
#undef OPTION
    SystemFieldCount
};

#define EXT_ACTION(en, zh, first, count, flags) {{U##en, U##zh}, first, count, flags}

static const ExtendedAction extended_actions[ExtendedLast - ExtendedFirst + 1] = {
    EXT_ACTION("Prison balance", "监狱余额", BalanceField, 1, 0),
    EXT_ACTION("Income multipliers", "收入倍数", IncomeField, 3, ExtRestorable),
    EXT_ACTION("Prevent building damage", "建筑免伤", ProtectionField, 4, ExtRestorable),
    EXT_ACTION("Work speeds", "施工与拆装速度", BuildRateField, 3, ExtRestorable),
    EXT_ACTION("Generator output", "发电量倍数", GenerationField, 5, ExtRestorable),
    EXT_ACTION("Maximum renewable output", "可再生能源恒满功率", GenerationMaxField, 2, ExtRestorable),
    EXT_ACTION("Power demand", "用电需求倍数", DemandField, 1, ExtArea | ExtRestorable),
    EXT_ACTION("Capacitor multiplier", "电容器倍数", CapacitorField, 1, ExtRestorable),
    EXT_ACTION("Battery capacity", "电池容量倍数", BatteryCapacityField, 1, ExtRestorable),
    EXT_ACTION("Battery charge", "电池电量", ChargeField, 3, ExtArea | ExtRestorable),
    EXT_ACTION("Ignore power overload", "忽略电网过载", OverloadField, 1, ExtRestorable),
    EXT_ACTION("Link power networks", "连通供电网络", InterconnectField, 1, ExtRestorable),
    EXT_ACTION("Electricity sale price", "售电价格倍数", SellPowerField, 1, ExtRestorable),
    EXT_ACTION("Transformer limit", "变压器传输上限", TransformerLimitField, 3, ExtArea | ExtRestorable),
    EXT_ACTION("Transformer output gain", "变压器增幅", TransformerGainField, 1, ExtArea | ExtRestorable),
    EXT_ACTION("Transformer minimum output", "变压器保底供电", TransformerFloorField, 2, ExtArea | ExtRestorable),
    EXT_ACTION("Wireless power transfer", "无线输电", WirelessField, 1, ExtArea | ExtRestorable),
    EXT_ACTION("Unlimited supplies", "无限物资", SupplyField, 5, ExtRestorable),
    EXT_ACTION("Crop yield", "作物产量倍数", YieldField, 3, ExtRestorable),
    EXT_ACTION("Crop and tree growth", "作物与树木生长速度", GrowthField, 3, ExtRestorable),
    EXT_ACTION("Keep fertilizer effect", "保持肥料效果", FertilizerField, 2, ExtArea | ExtRestorable),
    EXT_ACTION("Immunity and survival", "人员免伤与不死", ImmunityField, 3, ExtRestorable),
    EXT_ACTION("Movement speed", "人员移动速度", MovementField, 4, ExtRestorable),
    EXT_ACTION("Prisoner traits", "囚犯特质", TraitField, 1, ExtInmate),
    EXT_ACTION("Gang and rank", "帮派与等级", GangField, 4, ExtInmate),
    EXT_ACTION("Sentence and time served", "总刑期与已服刑期", SentenceField, 1, ExtInmate),
    EXT_ACTION("Prison danger level", "监狱危险度", DangerField, 3, ExtRestorable),
    EXT_ACTION("Contraband sources", "违禁品来源", ContrabandField, 3, ExtRestorable),
    EXT_ACTION("Guaranteed search discovery", "搜查必发现违禁品", DiscoveryField, 1, ExtRestorable),
    EXT_ACTION("Prevent escape tunnels", "禁止挖掘及延伸地道", TunnelsField, 1, ExtRestorable),
    EXT_ACTION("Always pass a course", "指定课程必通过", CourseField, 1, ExtRestorable),
#define SYSTEM(id, target, flags, count, en, zh) [id - ExtendedFirst] = EXT_ACTION(en, zh, Field##id##_0, count, flags),
#define OPTION(id, index, category, type, mode, en, zh)
#include "systems.inc"
#undef SYSTEM
#undef OPTION
};

#define EXT_FIELD(en, zh, type) {{U##en, U##zh}, type}

static const ExtendedField extended_fields[] = {
    EXT_FIELD("Prison balance", "监狱余额", ExtNoValue),
    EXT_FIELD("Daily grant", "每日补助", ExtRate),
    EXT_FIELD("Prisoner intake", "囚犯接收收入", ExtRate),
    EXT_FIELD("Cargo exports", "货物出口收入", ExtRate),
    EXT_FIELD("Walls", "墙壁", ExtSwitch),
    EXT_FIELD("Doors", "门", ExtSwitch),
    EXT_FIELD("Furniture", "家具", ExtSwitch),
    EXT_FIELD("Equipment", "设备", ExtSwitch),
    EXT_FIELD("Construction", "建造速度", ExtRate),
    EXT_FIELD("Dismantling", "拆除速度", ExtRate),
    EXT_FIELD("Installation", "安装速度", ExtRate),
    EXT_FIELD("Ordinary generator", "普通发电机", ExtRate),
    EXT_FIELD("Solar", "太阳能", ExtRate),
    EXT_FIELD("Wind", "风力", ExtRate),
    EXT_FIELD("Hybrid", "混合式发电", ExtRate),
    EXT_FIELD("Backup", "备用发电", ExtRate),
    EXT_FIELD("Solar always at maximum", "太阳能始终最高输出", ExtSwitch),
    EXT_FIELD("Wind always at maximum", "风能始终最高输出", ExtSwitch),
    EXT_FIELD("Demand multiplier", "用电需求倍数", ExtRate),
    EXT_FIELD("Capacitor multiplier", "电容器倍数", ExtRate),
    EXT_FIELD("Capacity multiplier", "容量倍数", ExtRate),
    EXT_FIELD("Set charge once", "设置电量一次", ExtPercent),
    EXT_FIELD("Lock charge", "锁定电量", ExtPercent),
    EXT_FIELD("Minimum charge", "最低电量", ExtPercent),
    EXT_FIELD("Ignore overload", "忽略过载", ExtSwitch),
    EXT_FIELD("Link power stations", "连通发电站", ExtSwitch),
    EXT_FIELD("Sale price multiplier", "售电价格倍数", ExtRate),
    EXT_FIELD("Original limit", "原版上限", ExtNoValue),
    EXT_FIELD("Custom limit", "自定义上限", ExtPower),
    EXT_FIELD("Unlimited", "不限传输量", ExtNoValue),
    EXT_FIELD("Output multiplier", "输出倍数", ExtRate),
    EXT_FIELD("Output floor", "最低输出", ExtPower),
    EXT_FIELD("Sustain when input is zero", "无输入时仍维持输出", ExtSwitch),
    EXT_FIELD("Transfer allocation", "传输配额", ExtPower),
    EXT_FIELD("Seeds", "种子", ExtSwitch),
    EXT_FIELD("Compost", "堆肥", ExtSwitch),
    EXT_FIELD("Premium fertilizer", "优质肥料", ExtSwitch),
    EXT_FIELD("Food", "食物", ExtSwitch),
    EXT_FIELD("Building materials", "建材", ExtSwitch),
    EXT_FIELD("Fields", "农田", ExtRate),
    EXT_FIELD("Allotments", "菜园", ExtRate),
    EXT_FIELD("Orchards", "果园", ExtRate),
    EXT_FIELD("Crops", "农作物", ExtRate),
    EXT_FIELD("Fruit trees", "果树", ExtRate),
    EXT_FIELD("Other trees", "普通树木", ExtRate),
    EXT_FIELD("Compost effect", "堆肥效果", ExtSwitch),
    EXT_FIELD("Premium fertilizer effect", "优质肥料效果", ExtSwitch),
    EXT_FIELD("All staff", "全体员工", ExtSwitch),
    EXT_FIELD("All prisoners", "全体囚犯", ExtSwitch),
    EXT_FIELD("Selected person", "所选人员", ExtSwitch),
    EXT_FIELD("Workers", "工人", ExtRate),
    EXT_FIELD("Farmers", "农民", ExtRate),
    EXT_FIELD("Guards", "警卫", ExtRate),
    EXT_FIELD("Prisoners", "囚犯", ExtRate),
    EXT_FIELD("Trait", "特质", ExtNoValue),
    EXT_FIELD("No gang", "退出帮派", ExtNoValue),
    EXT_FIELD("Red gang", "红帮", ExtNoValue),
    EXT_FIELD("Blue gang", "蓝帮", ExtNoValue),
    EXT_FIELD("Green gang", "绿帮", ExtNoValue),
    EXT_FIELD("Total sentence", "总判处刑期", ExtNoValue),
    EXT_FIELD("Custom danger", "自定危险度", ExtPercent),
    EXT_FIELD("Minimum danger", "最低危险度", ExtNoValue),
    EXT_FIELD("Maximum danger", "最高危险度", ExtNoValue),
    EXT_FIELD("From rooms", "房间生成", ExtSwitch),
    EXT_FIELD("From visits", "探访带入", ExtSwitch),
    EXT_FIELD("Thrown inside", "从外部投掷", ExtSwitch),
    EXT_FIELD("Guarantee discovery", "必发现藏匿违禁品", ExtSwitch),
    EXT_FIELD("Block digging and extension", "禁止挖掘和延伸", ExtSwitch),
    EXT_FIELD("Course type", "课程类型", ExtSwitch),
#define SYSTEM(id, target, flags, count, en, zh)
#define OPTION(id, index, category, type, mode, en, zh) [Field##id##_##index] = EXT_FIELD(en, zh, type),
#include "systems.inc"
#undef SYSTEM
#undef OPTION
};

_Static_assert(COUNT(extended_actions) == ExtendedLast - ExtendedFirst + 1, "extension catalog size");
_Static_assert(COUNT(extended_fields) == SystemFieldCount, "extension field layout");

typedef struct {
    uint32_t value[8], hours, choice;
    uint64_t sender, receiver;
    int32_t point[2], rectangle[4];
    uint64_t point_target;
    uint8_t field, variant, scope, values_set;
    bool has_point, has_rectangle, restore_selected;
} ExtendedDraft;

typedef struct { uint32_t magnitude; bool negative, entered; } FundsDraft;
#include "../cheat_people_rules/live_read.h"

typedef struct {
    ExtendedDraft drafts[COUNT(extended_actions)];
    FundsDraft funds[2], funds_backup;
    uint8_t page[4], action[4];
    uint8_t edit, previous_scope, awaiting;
    uint8_t term_mode, trait_operation, gang_choice, gang_rank;
    bool edit_served, edit_gang_rank;
    uint32_t term_amount, served_amount;
    uint64_t inmate;
    int32_t start[2], end[2];
    int32_t result, status[8], status_extra, matched;
    bool wrote, preview, dragging;
    /* UI state belongs to this prison session. Never save a pending transaction. */
    bool confirmed, result_restore, changed_targets, no_effect;
    CheatRequest candidate;
    int32_t expected_count;
    const Byte *confirm_world;
    uint64_t listed_signature;
    int32_t previous_value;
    float balance_before, balance_after;
    bool balance_readback;
    bool relative_day, clock_auto;
    uint32_t edit_backup;
    uint32_t group_edits[40];
    uint32_t transformer[2][5], power_valid;
    int32_t batch_count[5];
    uint32_t filter[48], filter_len, filter_lead, list_first, list_count, list_total;
    uint32_t list_entries[7], list_id, list_field;
    bool filter_focus, filter_consumed, list_has_selection;
    uint64_t selected_signature;
    uint64_t list_signatures[7];
    uint32_t list_marks, list_picked, list_positions[7];
    uint32_t list_names[7][88];
    int32_t sample_minute;
    int32_t ground_skip[4], meal_space, meal_delta, event_block, related_speed;
    int32_t grant_quotes[7];
    int64_t grant_estimate;
    float grant_delta;
    bool grant_delta_known;
    int32_t dining[3];
    PeopleSample people;
    bool people_valid, paid_valid;
    double paid;
    uint32_t qualification_seed;
    int32_t territory_total[3],territory_signature;
    uint32_t territory_page[8], territory_names[2][90];
} ExtendedState;

extern ExtendedState *CheatExtendedState;
extern void *CheatSearchAllocate(size_t bytes);
extern void CheatSearchFree(void *allocation);

static const uint8_t extension_order[] = {
    27, 28, 29, 30, 31, 32, 33, 34, 35, 37, 38, 39, 40,
    44, 45, 46, 47,
    48, 49, 57,
    53, 54, 55, 56,
};
static const uint8_t extension_boundaries[] = {0, 13, 17, 20, 24};

static const uint32_t *ext_text(const ExtendedText *text) { return chinese() ? text->zh : text->en; }

static const ExtendedAction *ext_action(uint32_t id) { return &extended_actions[id - ExtendedFirst]; }

static const ExtendedField *ext_field(uint32_t id, uint32_t kind) {
    return &extended_fields[ext_action(id)->first + kind];
}

static const uint32_t *extended_number_unit(uint32_t type) {
    switch (type) {
        case ExtRate: return chinese() ? U"倍" : U"×";
        case ExtPercent: return U"%";
        case ExtDays: return chinese() ? U"天" : U"days";
        case ExtMinutes: return chinese() ? U"分钟" : U"min";
        case ExtCash: return U"$";
        case ExtDegrees: return U"°C";
        case ExtTempo: return U"×";
        case ExtPower: return U"kW";
        case ExtYears: return chinese() ? U"年" : U"yr";
        default: return NULL;
    }
}

static uint32_t extended_number_hit(Rect base, const uint32_t *unit, int32_t x, int32_t y, uint32_t editor) {
    if (!contains(base, x, y)) return NoHit;
    return contains(numeric_field_rect(base, unit), x, y) ? editor : ExtendedNumberUnit;
}

static const uint32_t *extended_title(uint32_t id) { return ext_text(&ext_action(id)->title); }

static void extended_reset(void) {
    if (CheatExtendedState) CheatSearchFree(CheatExtendedState);
    CheatExtendedState = NULL;
}

static bool ensure_extended(void) {
    if (CheatExtendedState) return true;
    ExtendedState *state = CheatSearchAllocate(sizeof(*state));
    if (!state) return false;
    for (size_t i=0; i<sizeof(*state); ++i) ((Byte*)state)[i]=0;
    for (uint32_t i = 0; i < COUNT(state->drafts); ++i) {
        state->drafts[i].field = state->drafts[i].variant = state->drafts[i].scope = state->drafts[i].values_set = 0;
        state->drafts[i].hours = state->drafts[i].choice = 0;
        state->drafts[i].sender = state->drafts[i].receiver = UINT64_MAX;
        state->drafts[i].has_point = state->drafts[i].has_rectangle = state->drafts[i].restore_selected = false;
    }
    for (uint32_t i = 0; i < COUNT(state->page); ++i) state->page[i] = state->action[i] = 0;
    for (uint32_t i = 0; i < COUNT(state->funds); ++i) state->funds[i] = (FundsDraft){0};
    state->edit = state->previous_scope = state->awaiting = 0;
    state->term_mode = state->trait_operation = state->gang_choice = state->gang_rank = 0;
    state->term_amount = state->served_amount = 0;
    state->edit_served = state->edit_gang_rank = false;
    state->inmate = UINT64_MAX;
    state->wrote = state->preview = state->dragging = false;
    CheatExtendedState = state;
    return true;
}

static uint32_t extended_page(uint32_t category) { return CheatExtendedState ? CheatExtendedState->page[category] : 0; }

static uint32_t extended_last_page(uint32_t category) {
    return (extension_boundaries[category + 1] - extension_boundaries[category] + ExtendedPageRows - 1) / ExtendedPageRows;
}

static uint32_t extended_row_id(uint32_t category, uint32_t page, uint32_t row) {
    const uint32_t index = extension_boundaries[category] + (page - 1) * ExtendedPageRows + row;
    return index < extension_boundaries[category + 1] ? extension_order[index] : 0;
}

static uint32_t extended_current(void) {
    const uint32_t routed = catalog_current_action();
    if (routed == 17 || routed == 50 || routed == 51 || routed == 52) return 52;
    if (routed) return routed >= ExtendedFirst ? routed : 0;
    const uint32_t category = CheatPanelState.page;
    const uint32_t page = extended_page(category);
    if (page) return CheatExtendedState->action[category];
    if (CheatPanelState.action == 17 && CheatPanelState.inmate != UINT64_MAX && CheatExtendedState) return 52;
    return 0;
}

static ExtendedDraft *ext_draft(uint32_t id) { return &CheatExtendedState->drafts[id - ExtendedFirst]; }

static uint32_t extended_group(uint32_t id) {
    if (id == 36) return 35;
    if (id >= 41 && id <= 43) return 40;
    return id;
}

static uint32_t extended_group_count(uint32_t id) {
    if (catalog_current_action()) return 0;
    const uint32_t group = extended_group(id);
    return group == 35 ? 2 : group == 40 ? 4 : 0;
}

static ExtendedDraft *extended_range_draft(uint32_t id) {
    return ext_draft(catalog_current_action() ? id : extended_group(id));
}

static bool extended_scope_available(uint32_t id, uint32_t scope) {
    if (id > ExtendedClassicLast && (ext_action(id)->flags & ExtArea))
        return scope >= PointScope && scope <= WholeScope;
    if (id == 43 || id == 48) return scope == PointScope;
    if (id == 33 || id == 47) return scope == RectangleScope || scope == WholeScope;
    return (id == 36 || (id >= 40 && id <= 42)) && scope >= PointScope && scope <= WholeScope;
}

static uint32_t extended_scope(uint32_t id) {
    const ExtendedDraft *draft = extended_range_draft(id);
    /* Zero is deliberately unarmed, not a synonym for the whole prison. */
    return extended_scope_available(id,draft->scope)?draft->scope:0;
}

static uint32_t batch_kinds(uint32_t id,uint32_t field) {
    if(id==112 && field==5)return 5;
    if(id==95 && field==2)return 2;
    if(id==66 && field==1)return 4;
    return 0;
}

static uint32_t current_operating_day(void) {
    const Byte *world=current_world();
    if (!world) return 0;
    const double minutes=READ(double,world,0x80);
    return minutes>=0 && minutes<14400000.0 ? (uint32_t)(minutes/1440.0)+1 : 0;
}
static uint32_t desired_operating_day(uint32_t amount) {
    if (!CheatExtendedState->relative_day) return amount;
    const uint32_t day=current_operating_day();
    return day && day<9999 && amount<=9999-day ? day+amount : 0;
}
static void extended_clear_pending(void) {
    if (!CheatExtendedState) return;
    ExtendedState *s=CheatExtendedState;
    s->confirmed=s->changed_targets=s->no_effect=s->filter_focus=s->filter_consumed=false;
    s->confirm_world=NULL;
    s->edit=0;
}
static bool extended_cancel_confirmation(void) {
    if(!KeysPressed[0x1b] || !CheatExtendedState || !CheatExtendedState->confirmed) return false;
    extended_clear_pending();
    return true;
}
static bool extended_is_list(uint32_t id,uint32_t field) {return id==73 || (id==151 && field==1);}
static void list_reload(uint32_t id,bool reset);
static uint64_t list_signature(uint32_t id);
static void list_selector_draw(SuiteLayout layout,uint32_t id);
static uint32_t list_selector_hit(SuiteLayout layout,uint32_t id,int32_t x,int32_t y);
static bool list_activate(SuiteLayout layout,uint32_t hit);
static bool list_scroll(SuiteLayout layout,int32_t delta);
static bool list_selection_visible(uint32_t id);
static bool extended_bounds(int32_t bounds[4],uint64_t *target) {
    if(!CheatExtendedState || !CheatExtendedState->preview || CheatExtendedState->awaiting)return false;
    const uint32_t id=extended_current();
    if(id<ExtendedFirst || id>ExtendedLast || !(ext_action(id)->flags&ExtArea) || id==43)return false;
    const ExtendedDraft *d=extended_range_draft(id);
    if(d->scope==PointScope && d->has_point) {
        bounds[0]=bounds[2]=d->point[0]; bounds[1]=bounds[3]=d->point[1];
        *target=d->point_target;
        return true;
    }
    if(d->scope!=RectangleScope||!d->has_rectangle)return false;
    for(unsigned i=0;i<4;++i)bounds[i]=d->rectangle[i];
    *target=UINT64_MAX;
    return true;
}
static CheatRequest extended_request(uint32_t id, uint32_t mode, uint32_t field) {
    const ExtendedDraft *draft = ext_draft(id);
    uint32_t kind = field, flags = draft->variant, hours = 0;
    uint64_t target = UINT64_MAX;
    if (ext_action(id)->flags & ExtInmate) target = CheatPanelState.inmate;
    if (id == 43) {
        target = draft->sender;
        hours = (uint32_t)(draft->receiver >> 32);
        flags = (uint32_t)draft->receiver;
    }
    if (id == 48) {
        flags = (uint32_t)draft->variant + 1;
        if (field == 2) target = draft->sender;
    }
    if (id == 50 || id == 57) kind = draft->choice;
    if ((id==137 && field==1) || batch_kinds(id,field)) flags=draft->choice;
    if (id == 52) hours = draft->hours;
    const uint32_t amount = ext_field(id, field)->type == ExtSwitch ? (mode != CheatDisable) :
        draft->values_set & (1u << field) ? draft->value[field] : 0;
    CheatRequest request = {id, mode, kind, id==61?draft->choice:amount, -1, -1, -1, -1, target, hours, flags};
    if(id==146 && (mode==CheatApply || mode==CheatPreview))request.amount=desired_operating_day(amount);
    if (id != 43 && (ext_action(id)->flags & ExtArea)) {
        draft = extended_range_draft(id);
        const uint32_t scope = extended_scope(id);
        if (scope == PointScope && draft->has_point) {
            request.left = request.right = draft->point[0];
            request.top = request.bottom = draft->point[1];
            request.target = draft->point_target;
        } else if (scope == RectangleScope && draft->has_rectangle) {
            request.left = draft->rectangle[0];
            request.top = draft->rectangle[1];
            request.right = draft->rectangle[2];
            request.bottom = draft->rectangle[3];
        }
    }
    if (mode == ExtendedCapability && id == 57 && kind == UINT32_MAX) request.kind = 0;
    return request;
}

static bool extended_supported(uint32_t id, uint32_t field) {
    if (!CheatExtendedState) return false;
    const CheatRequest request = extended_request(id, ExtendedCapability, field);
    return RunExtendedCheat(&request) == 1;
}

static bool extended_available(uint32_t id) {
    for (uint32_t field = 0; field < ext_action(id)->count; ++field)
        if (extended_supported(id, field)) return true;
    return false;
}

static uint32_t ext_limit(uint32_t id, uint32_t type) {
    if (id == 52) return 10000;
    if (type == ExtRate) return CheatRateMax / CheatRateUnit;
    if (type == ExtDays) return 9999;
    if (type == ExtCash) return FundsAmountLimit;
    if (type == ExtYears) return 120;
    if (type == ExtCount) return id==63?15:id==122?100:10000;
    if (type == ExtMinutes) return 1440;
    if (type == ExtDegrees) return 50;
    if (type == ExtTempo) return 20;
    if (type == ExtPercent) return id==134?200:100;
    if (type == ExtPower) return 1000000;
    return 0;
}

static int32_t extended_read(uint32_t id, uint32_t field) {
    if (!extended_supported(id, field)) return -1;
    CheatRequest request = extended_request(id, CheatRead, field);
    if (id==61 && !request.amount) return 0;
    if (id!=61) request.amount = id == 53 ? 1 : 0;
    return RunExtendedCheat(&request);
}

/* Grant selection stores the stable native ID. A changed filter must not
   redirect a pending click to the next grant. */
extern const uint32_t *CheatRoomName(uint32_t kind);
extern const uint32_t *CheatGrantName(uint32_t row);
static int32_t grant_mark(uint32_t mode,uint32_t stable_id) {
    CheatRequest r=extended_request(73,mode,1);
    r.amount=stable_id;
    return RunExtendedCheat(&r);
}
static void select_grant(int direction) {
    ExtendedDraft *d=ext_draft(73);
    const int32_t count=extended_read(73,0);
    if (count<=0) { d->choice=0; d->value[0]=0; return; }
    uint32_t index=d->choice;
    if (!index || index>(uint32_t)count) index=1;
    else if (direction<0 && index>1) --index;
    else if (direction>0 && index<(uint32_t)count) ++index;
    CheatRequest r=extended_request(73,CheatRead,0);
    r.amount=index;
    int32_t row=RunExtendedCheat(&r);
    d->value[0]=row>0?(uint32_t)row:0;
    d->choice=index;
    d->values_set=1;
}

/* A selected instance must not silently become another event if the
   native list changes while the player is deciding. */
static int32_t event_lookup(uint32_t value, bool by_token) {
    CheatRequest r=extended_request(151,CheatRead,1);
    r.amount=value;
    r.flags=by_token;
    return RunExtendedCheat(&r);
}

static void select_live_event(int direction) {
    ExtendedDraft *d=ext_draft(151);
    int32_t n=event_lookup(0,false);
    if(n<=0){d->value[1]=0;d->choice=0;return;}
    uint32_t index=d->choice;
    if(!index || index>(uint32_t)n)index=1;
    else if(direction<0 && index>1)--index;
    else if(direction>0 && index<(uint32_t)n)++index;
    const int32_t token=event_lookup(index,false);
    d->choice=index;
    d->value[1]=token>0?(uint32_t)token:0;
    d->values_set|=2;
}

static void extended_init_field(uint32_t id, uint32_t field) {
    ExtendedDraft *draft = ext_draft(id);
    const uint8_t bit = (uint8_t)(1u << field);
    if (draft->values_set & bit) return;
    const uint32_t type = ext_field(id, field)->type;
    const int32_t stock = extended_read(id, field);
    uint32_t value = type == ExtRate || type == ExtPercent || type == ExtPower ? 100 : 0;
    if (id == 52 && stock >= 0) {
        value = ((uint32_t)stock + 99u) / 100u;
        CheatRequest request = extended_request(id, CheatRead, field);
        request.amount = 1;
        const int32_t served = RunExtendedCheat(&request);
        draft->hours = served > 0 ? (uint32_t)served / 100u : 0;
    } else if (stock >= 0 && type != ExtSwitch && type != ExtNoValue) value = (uint32_t)stock;
    if (id==73) { select_grant(0); return; }
    if (id==146 && (CheatExtendedState->relative_day || !value))
        value=CheatExtendedState->relative_day ? 1 : current_operating_day()+1;
    if (id==149 && !value) value=24;
    if (id==150 && !value) value=1;
    if(id==137 && field==1 && stock<=0) {
        const int32_t base=extended_read(137,0);
        value=base>0?(uint32_t)base:100;
    }
    if (id==91 && !value) value=10;
    if (id==122 && !value) value=20;
    draft->value[field] = value;
    draft->values_set |= bit;
}

#include "extended_samples.inc"
extern uint32_t CheatUpkeepModels(void);
extern int32_t CheatSupplySource(uint64_t handle);
extern int32_t CheatTransformerSnapshot(uint64_t handle,uint32_t values[5]);
static void draw_supply_info(SuiteLayout layout,uint32_t id,Rect first,Rect second,Rect third);
static bool draw_power_reading(Rect box,uint32_t id) {
    const ExtendedState *s=CheatExtendedState;
    if(id<40 || id>43 || !s->power_valid)return false;
    uint32_t line[96], *out=line;
    const uint32_t *p=s->transformer[0];
    if(id==43){
        for (unsigned i=0;i<2;++i) {
            if(i)copy_text(&out,U"   →   ");
            if(!(s->power_valid & (1u<<i))){copy_text(&out,U"—");continue;}
            copy_count(&out,s->transformer[i][3]);*out++=',';copy_count(&out,s->transformer[i][4]);
        }
    } else {
        copy_text(&out,chinese()?U"选取时  输入 ":U"Sample  In ");copy_count(&out,p[0]);
        copy_text(&out,chinese()?U"  输出 ":U"  Out ");copy_count(&out,p[1]);
        copy_text(&out,chinese()?U"  上限 ":U"  Cap ");copy_count(&out,p[2]);
        copy_text(&out,U" kW");
    }
    *out=0;fit_label(box,line,AccentInk,12,true);return true;
}
#include "territory_preview.inc"
static void refresh_extended(uint32_t id) {
    ExtendedState *state = CheatExtendedState;
    state->preview = false;
    state->matched = -1;
    ExtendedDraft *draft = ext_draft(id);
    for (uint32_t field = 0; field < ext_action(id)->count; ++field) state->status[field] = extended_read(id, field);
    state->status_extra = -1;
    state->power_valid=0;
    if(id==140)state->power_valid=CheatUpkeepModels()&511u;
    if(id==58)state->power_valid=read_cheat(3,0,0,0)>0;
    if(id==142 || id==33)state->power_valid=read_cheat(4,1,0,0)>0;
    if(id==33 || id==142) {
        const CheatRequest discount={141,CheatRead,0,0,-1,-1,-1,-1,UINT64_MAX,0,0};
        state->transformer[0][0]=(uint32_t)RunExtendedCheat(&discount);
    }
    if(id==43){
        if(CheatValidTarget(draft->sender) && CheatTransformerSnapshot(draft->sender,state->transformer[0])==1)state->power_valid|=1;
        if(CheatValidTarget(draft->receiver) && CheatTransformerSnapshot(draft->receiver,state->transformer[1])==1)state->power_valid|=2;
    }
    state->sample_minute = -1;
    if(id==149 || id==150)state->related_speed=extended_read(id==149?150:149,0);
    if(id==151){
        CheatRequest diagnostic=extended_request(151,CheatRead,0);
        diagnostic.amount=UINT32_MAX;
        state->event_block=RunExtendedCheat(&diagnostic);
    }
    state->people_valid=false;
    if(id==97)capture_people_sample(state,extended_request(id,CheatPreview,0));
    if (id == 51 || id == 52 || id == 53) {
        CheatRequest lookup = extended_request(id, CheatRead, draft->field);
        lookup.amount = id == 53 ? 0 : 1;
        state->status_extra = RunExtendedCheat(&lookup);
    }
    if(id==135 || (id==133 && (draft->field==1 || draft->field>=5)) || (id==151 && !draft->field)) {
        const CheatRequest check=extended_request(id,CheatPreview,draft->field);
        state->matched=RunExtendedCheat(&check);
        if(id==133)territory_capture(state,check);
        return;
    }
    if (!(ext_action(id)->flags & ExtArea) || id == 43 || !extended_supported(id, draft->field)) return;
    const uint32_t scope = extended_scope(id);
    const ExtendedDraft *range = extended_range_draft(id);
    state->preview = scope == WholeScope ||
        (scope == PointScope && range->has_point) || (scope == RectangleScope && range->has_rectangle);
    if (state->preview) {
        const CheatRequest request = extended_request(id, CheatPreview, draft->field);
        for(uint32_t i=0;i<batch_kinds(id,draft->field);i++) {
            CheatRequest part=request;
            part.flags=1u<<i;
            state->batch_count[i]=RunExtendedCheat(&part);
        }
        state->matched=RunExtendedCheat(&request);
        if(id==88 && state->matched>0) {
            CheatRequest link=request;
            link.mode=CheatRead;
            for(uint32_t i=0;i<3;++i) {
                link.amount=UINT32_MAX-i;
                state->dining[i]=!i || (int32_t)i<=state->dining[0]?RunExtendedCheat(&link):-1;
            }
        }
        if(id==65 || id==83){
            CheatRequest totals=request;
            totals.mode=CheatRead;
            totals.amount=UINT32_MAX;
            if(id==83)state->meal_space=RunExtendedCheat(&totals);
            else for(uint32_t j=0;j<4;++j){
                totals.amount=UINT32_MAX-j;
                state->ground_skip[j]=RunExtendedCheat(&totals);
            }
        }
        if((id==33 || id==142) && scope==PointScope && state->matched==1 && CheatValidTarget(request.target)) {
            const int32_t local=CheatSupplySource(request.target);
            if(local>=0)state->power_valid|=2u|(local?4u:0u);
        }
        if(id>=40 && id<=42 && scope==PointScope && state->matched==1 && CheatValidTarget(request.target) &&
           CheatTransformerSnapshot(request.target,state->transformer[0])==1) state->power_valid=1;
        if(id==80 || id==112) capture_scope_sample(state,request);
        if(id==90 || (id==103 && draft->field<3) || (id==96 && draft->field>=2) || (id==112 && draft->field==5))
            capture_people_sample(state,request);
        if (id==63 && state->matched>0) {
            CheatRequest limit = extended_request(id, CheatRead, draft->field);
            limit.amount=UINT32_MAX;
            const int32_t low=RunExtendedCheat(&limit);
            limit.amount=UINT32_MAX-1;
            const int32_t high=RunExtendedCheat(&limit);
            if(low>=0 && high>=low && high<=255) state->status_extra=(low<<8)|high;
        }
    }
}

static void enter_extended(uint32_t id) {
    ExtendedDraft *draft = ext_draft(id);
    if(id==112 && draft->field==5 && !draft->choice)
        draft->choice=CheatExtendedState->qualification_seed;
    CheatExtendedState->qualification_seed=id==112 && draft->field<5?(1u<<draft->field):0;
    extended_clear_pending();
    draft->restore_selected=false;
    CheatExtendedState->clock_auto=false;
    CheatExtendedState->edit = 0;
    CheatExtendedState->wrote = false;
    if (id == CheatFunds) return;
    if ((ext_action(id)->flags & ExtInmate) && CheatPanelState.inmate == UINT64_MAX)
        CheatPanelState.inmate = CheatPanelSession.inmate;
    if (id == 52 && CheatExtendedState->inmate != CheatPanelState.inmate) {
        CheatExtendedState->term_mode = CheatExtendedState->trait_operation = CheatExtendedState->gang_choice = 0;
        CheatExtendedState->edit_served = CheatExtendedState->edit_gang_rank = false;
        CheatExtendedState->term_amount = CheatExtendedState->served_amount = CheatExtendedState->gang_rank = 0;
        ext_draft(50)->choice = 0;
        ext_draft(52)->values_set = 0;
        CheatPanelState.security = 0;
        CheatExtendedState->inmate = CheatPanelState.inmate;
    }
    if (id == 50 && !draft->choice) draft->choice = 1;
    if (id == 57 && !draft->choice) draft->choice = UINT32_MAX;
    if (id==73) select_grant(0);
    if (id==151 && draft->field)select_live_event(0);
    if (extended_is_list(id,draft->field))list_reload(id,true);
    extended_init_field(id, draft->field);
    refresh_extended(id);
}

static void refresh_extended_inmate(void) {
    const uint32_t id = extended_current();
    if (id && (ext_action(id)->flags & ExtInmate)) enter_extended(id);
}

static Rect extended_nav(SuiteLayout layout) {
    const Rect reset = dock_reset_rect(layout);
    return (Rect){reset.x, reset.y - 27, reset.width, 23};
}

#include "extended_related.inc"

static int32_t extension_body_top(SuiteLayout layout,uint32_t id) {
    if(catalog_current_field(id)==UINT32_MAX)return 40;
    const int32_t pitch=layout.field_height<30?18:23;
    const uint32_t count=batch_kinds(id,catalog_current_field(id))?6:id==149?3:4;
    const int32_t left=button_row(layout).y-layout.detail.y-(int32_t)count*pitch-27;
    const int32_t nav=related_strip(id)?25:0;
    return (left>=66+nav?66:left>=40+nav?40:24)+nav;
}
static Rect extended_switch_row(SuiteLayout l,uint32_t id) {
    return (Rect){l.detail.x,l.detail.y+extension_body_top(l,id)-25,l.detail.width,23};
}
static Rect extended_fields_row(SuiteLayout layout, uint32_t id, uint32_t index) {
    const bool personal = (ext_action(id)->flags & ExtInmate) != 0;
    const bool compact = layout.field_height < 30;
    const int32_t pitch = compact ? (personal ? 17 : 18) : 23;
    Rect row = layout.detail;
    const uint32_t selected = catalog_current_field(id);
    if (selected != UINT32_MAX) index = index >= ext_action(id)->count ? index - ext_action(id)->count + 1 : 0;
    row.y += (personal ? (compact ? 63 : 70) : extended_group_count(id) ? 52 : extension_body_top(layout,id)) + (int32_t)index * pitch;
    row.height = pitch - 2;
    return row;
}

static Rect extended_input(SuiteLayout layout, uint32_t id, uint32_t row) {
    return extended_fields_row(layout, id, ext_action(id)->count + row);
}

static const Caption battery_tabs[] = {{U"Capacity", U"容量"}, {U"Charge", U"电量"}};
static const Caption transformer_tabs[] = {{U"Limit", U"传输上限"}, {U"Output", U"输出倍数"},
                                           {U"Minimum", U"保底供电"}, {U"Wireless", U"无线输电"}};
static const Caption short_transformer_tabs[] = {{U"Limit", U"上限"}, {U"Output", U"增幅"},
                                                 {U"Minimum", U"保底"}, {U"Wireless", U"无线"}};

static const Caption *power_tabs(SuiteLayout layout, uint32_t id) {
    if (extended_group(id) == 35) return battery_tabs;
    return compact_categories(layout) ? short_transformer_tabs : transformer_tabs;
}

static TextButtons extended_group_buttons(SuiteLayout layout, uint32_t id, uint32_t count) {
    const Rect pane = layout.detail;
    return text_buttons((Rect){pane.x, pane.y + 25, pane.width, 25}, power_tabs(layout, id), count, 13);
}

static bool extended_is_scope(uint32_t id, uint32_t field) {
    return id != 43 && !(id==96 && field<2) && (ext_action(id)->flags & ExtArea || (id == 48 && field == 2));
}

static bool extended_has_amount(uint32_t id, uint32_t field) {
    const uint32_t type = ext_field(id, field)->type;
    return id == 52 || (type != ExtSwitch && type != ExtNoValue);
}

static bool extended_restorable(uint32_t id) {
    if(id==36 && !ext_draft(id)->field)return false;
    if (id==75 && ext_draft(id)->field) return false;
    if (id==105 && !ext_draft(id)->field) return false;
    if (id==133 && (ext_draft(id)->field==1 || ext_draft(id)->field>=5)) return false;
    if (id==103 && ext_draft(id)->field!=3) return false;
    if (id == 71 && (ext_draft(id)->field == 0 || ext_draft(id)->field == 3)) return false;
    return (ext_action(id)->flags & ExtRestorable) != 0;
}

#include "territory_layout.inc"
#include "extended_checks.inc"

static void extended_paginate(uint32_t category, bool next) {
    if (!ensure_extended()) return;
    uint8_t *page = &CheatExtendedState->page[category];
    if ((next && *page >= extended_last_page(category)) || (!next && !*page)) return;
    *page += next ? 1 : -1;
    CheatExtendedState->edit = 0;
    if (*page) {
        const uint32_t id = extended_row_id(category, *page, 0);
        CheatExtendedState->action[category] = (uint8_t)id;
        enter_extended(id);
    } else if (extended_current()) enter_extended(extended_current());
}

static void extended_pick(uint32_t purpose) {
    CheatExtendedState->awaiting = (uint8_t)purpose;
    CheatExtendedState->dragging = false;
    CheatExtendedState->edit = 0;
    CheatPanelState.open = false;
}

#include "funds.inc"

static uint32_t inmate_form_hit(SuiteLayout layout, int32_t x, int32_t y);
static bool activate_inmate_form(SuiteLayout layout, uint32_t hit);
static bool inmate_form_keys(void);

static const uint32_t speeds[]={25,50,1,2,3,5,10,15,20};
static Rect speed_button(SuiteLayout l,uint32_t i) {
    return equal_button(extended_input(l,150,i/3),3,i%3);
}
static Rect kind_box(SuiteLayout layout,uint32_t id,uint32_t kind) {
    if(id==66) return equal_button(extended_input(layout,id,3+kind/2),2,kind%2);
    const bool last=id==112 && kind>=3;
    return equal_button(extended_input(layout,id,last?4:3),id==112 && !last?3:2,last?kind-3:kind);
}

#include "extended_lists.inc"

static uint32_t extended_hit(SuiteLayout layout, int32_t x, int32_t y) {
    const uint32_t id = extended_current();
    if (!id) return NoHit;
    if (!contains(layout.detail, x, y)) return NoHit;
    if (id == CheatFunds) return funds_hit(layout, x, y);
    if (id == 52) return inmate_form_hit(layout, x, y);
    const uint32_t group_count = extended_group_count(id);
    if (group_count) {
        const TextButtons tabs = extended_group_buttons(layout, id, group_count);
        for (uint32_t i = 0; i < group_count; ++i)
            if (contains(tabs.boxes[i], x, y)) return ExtendedGroupHit + i;
    }
    const ExtendedAction *action = ext_action(id);
    const ExtendedDraft *draft = ext_draft(id);
    const Rect footer = button_row(layout);
    const bool split = extended_restorable(id) && id!=144 && id!=145;
    const uint32_t jump=related_hit(extended_switch_row(layout,id),id,x,y);
    if(jump!=NoHit)return jump;
    if (contains(split ? equal_button(footer, 2, 0) : footer, x, y))
        return extended_can_apply(id, false) ? ExtendedApply : Blocked;
    if (split && contains(equal_button(footer, 2, 1), x, y))
        return extended_can_apply(id, true) ? ExtendedRestore : Blocked;
    if(extended_is_list(id,draft->field))return list_selector_hit(layout,id,x,y);
    if(territory_listing(id))return territory_hit(layout,x,y);
    if(id==146 && contains(extended_input(layout,id,1),x,y))
        return contains(equal_button(extended_input(layout,id,1),2,0),x,y)?ExtendedDayAbsolute:ExtendedDayRelative;
    if ((action->flags & ExtInmate) && contains(inmate_button(layout), x, y)) return ExtendedPickInmate;
    for (uint32_t i = 0; i < action->count; ++i)
        if ((catalog_current_field(id) == UINT32_MAX || catalog_current_field(id) == i) && contains(extended_fields_row(layout, id, i), x, y)) return ExtendedFieldHit + i;
    if (!extended_supported(id, draft->field)) return Blocked;
    const Rect first = extended_input(layout, id, 0), second = extended_input(layout, id, 1);
    if(batch_kinds(id,draft->field)) {
        if(contains(first,x,y))return contains(equal_button(first,2,0),x,y)?SelectAllKinds:ClearAllKinds;
        for(uint32_t k=0;k<batch_kinds(id,draft->field);k++)if(contains(kind_box(layout,id,k),x,y))return BatchKindHit+k;
    }
    if(id==137 && draft->field==1 && contains(second,x,y))return ExtendedSourceList;
    if (id==150) {
        for (uint32_t i=0;i<COUNT(speeds);++i) if (contains(speed_button(layout,i),x,y)) return SpeedHit+i;
        return Blocked;
    }
    if (id == 43 && contains(second, x, y))
        return contains(equal_button(second, 2, 0), x, y) ? ExtendedSelectRange : ExtendedSelectReceiver;
    if (id == 50 || id == 57 || id==61) {
        if (contains(first, x, y)) return ExtendedSourceList;
        if (id == 50 && contains(second, x, y)) return ExtendedVariant;
    }
    if ((id == 48 || id == 51) && contains(first, x, y)) return ExtendedVariant;
    if (extended_has_amount(id, draft->field)) {
        const uint32_t type = ext_field(id, draft->field)->type;
        const uint32_t number = extended_number_hit(field_value(first), extended_number_unit(type), x, y, ExtendedNumber);
        if (number) return number;
    }
    if (extended_is_scope(id, draft->field)) {
        if (id == 48) return contains(second, x, y) ? ExtendedSelectRange : Blocked;
        const TextButtons scopes = scope_buttons(second, 12);
        for (uint32_t i = 0; i < COUNT(scope_labels); ++i)
            if (extended_scope_available(id, i + 1) && contains(scopes.boxes[i], x, y))
                return ExtendedScopeHit + i;
    }
    return Blocked;
}

static void extended_select_choice(uint32_t action, uint32_t value) {
    ExtendedDraft *draft = ext_draft(action);
    extended_clear_pending();
    draft->choice = value;
    CheatExtendedState->wrote = false;
    if(action==137) {
        draft->values_set &= (uint8_t)~2u;
        extended_init_field(action,1);
    }
    if (action != 50) refresh_extended(action);
}

static bool activate_extended(SuiteLayout layout, uint32_t hit) {
    if(related_activate(hit))return true;
    if(CheatExtendedState) {
        if (hit!=ExtendedApply)extended_clear_pending();
        if(hit>=TerritoryBack && hit<=TerritoryNext && territory_listing(extended_current())) {
            uint32_t *page=&CheatExtendedState->territory_page[ext_draft(133)->field];
            if(hit==TerritoryBack && *page)--*page;
            if(hit==TerritoryNext && (*page+1)*2<territory_count())++*page;
            CheatExtendedState->wrote=false;
            refresh_extended(133);
            return true;
        }
        if (list_activate(layout,hit)) return true;
        if (extended_current()==146 && (hit==ExtendedDayRelative || hit==ExtendedDayAbsolute)) {
            ExtendedDraft *d=ext_draft(146);
            const bool relative=hit==ExtendedDayRelative;
            const uint32_t now=current_operating_day(), target=desired_operating_day(d->value[0]);
            if(relative!=CheatExtendedState->relative_day){
                d->value[0]=relative?(target>now?target-now:1):(target?target:now+1);
                CheatExtendedState->relative_day=relative;
            }
            CheatExtendedState->edit=0;
            CheatExtendedState->wrote=false;
            refresh_extended(146);
            return true;
        }
    }
    if (hit == ExtendedNumberUnit) {
        CheatExtendedState->edit = 0;
        return true;
    }
    if ((hit >= ExtendedFundsHit && hit <= ExtendedFundsStopFloor) || hit == FundsRestoreLock || (hit >= FundsPresetFirst && hit < FundsPresetFirst + FundsPresetCount))
        return extended_current() == CheatFunds && activate_funds(hit);
    if (extended_current() == 52 && hit == ReleaseInmate) { apply_action(17, true); return true; }
    if (activate_inmate_form(layout, hit)) return true;
    if (hit < ExtendedPrevious || hit >= ExtendedGroupHit + 4) return false;
    if (hit == ExtendedPrevious || hit == ExtendedNext) {
        extended_paginate(CheatPanelState.page, hit == ExtendedNext);
        return true;
    }
    if (hit >= ExtendedGroupHit) {
        const uint32_t id = extended_group(extended_current()) + hit - ExtendedGroupHit;
        CheatExtendedState->action[CheatPanelState.page] = (uint8_t)id;
        enter_extended(id);
        return true;
    }
    if (hit >= ExtendedActionHit && hit <= ExtendedActionHit + ExtendedClassicLast - ExtendedFirst) {
        const uint32_t id = hit - ExtendedActionHit + ExtendedFirst;
        CheatExtendedState->action[CheatPanelState.page] = (uint8_t)id;
        enter_extended(id);
        return true;
    }
    const uint32_t id = extended_current();
    if (!id) return true;
    ExtendedDraft *draft = ext_draft(id);
    CheatExtendedState->edit = 0;
    if(batch_kinds(id,draft->field) && (hit==SelectAllKinds || hit==ClearAllKinds ||
       (hit>=BatchKindHit && hit<BatchKindHit+batch_kinds(id,draft->field)))) {
        if(hit==SelectAllKinds)draft->choice=(1u<<batch_kinds(id,draft->field))-1;
        else if(hit==ClearAllKinds)draft->choice=0;
        else draft->choice^=1u<<(hit-BatchKindHit);
        CheatExtendedState->wrote=false;
        refresh_extended(id);
        return true;
    }
    if(id==150 && hit>=SpeedHit && hit<SpeedHit+COUNT(speeds)) {
        draft->value[0]=speeds[hit-SpeedHit];draft->values_set=1;
    } else if (hit >= ExtendedFieldHit && hit < ExtendedFieldHit + 8) {
        if(hit-ExtendedFieldHit>=ext_action(id)->count)return false;
        draft->field = (uint8_t)(hit - ExtendedFieldHit);
        draft->restore_selected = false;
        extended_init_field(id, draft->field);
    } else if (hit >= ExtendedScopeHit && hit < ExtendedScopeHit + 3) {
        ExtendedDraft *range = extended_range_draft(id);
        CheatExtendedState->previous_scope = range->scope;
        range->scope = (uint8_t)(hit - ExtendedScopeHit + 1);
        if (range->scope != WholeScope) extended_pick(1);
    } else {
        switch (hit) {
            case ExtendedApply:
                extended_apply(id, false);
                return true;
            case ExtendedRestore:
                draft->restore_selected=false;
                extended_apply(id,true);
                return true;
            case ExtendedNumber: case ExtendedExtraNumber:
                CheatExtendedState->edit_backup=draft->value[draft->field];
                CheatExtendedState->edit = hit == ExtendedNumber ? 1 : 2;
                break;
            case ExtendedVariant:
                draft->variant = (uint8_t)((draft->variant + 1) % (id == 51 ? 3 : 2));
                break;
            case ExtendedPickInmate:
                choose_inmate();
                break;
            case ExtendedSourceList: search_open(selector_box(layout), id); break;
            case ExtendedSelectRange: case ExtendedSelectReceiver:
                extended_pick(hit == ExtendedSelectReceiver ? 2 : id == 43 ? 3 : id == 48 ? 4 : 1);
                break;
        }
    }
    CheatExtendedState->wrote = false;
    refresh_extended(id);
    return true;
}

static uint32_t extension_step(uint32_t id,uint32_t field,uint32_t current,int delta) {
    uint32_t type=ext_field(id,field)->type;
    uint32_t step=type==ExtRate?100u:1u,limit=type==ExtRate?CheatRateMax:ext_limit(id,type);
    uint32_t min=type==ExtRate?100:id==104?18:id==146&&!CheatExtendedState->relative_day?current_operating_day()+1:
        (id==43 || id==122 || id==90 || id==91 || id==149 || id==146 || (id==103&&(field==1 || field==2))) ? 1 : 0;
    if(current>limit)return limit;
    if(current<min)return min;
    return delta>0?(limit-current<step?limit:current+step):(current-min<step?min:current-step);
}

static bool extended_keys(void) {
    if (!CheatExtendedState || !CheatExtendedState->edit) return false;
    const uint32_t id = extended_current();
    if (!id) return false;
    if (KeysPressed[0x1b] || KeysPressed[0x0d]) {
        if(KeysPressed[0x1b]) {
            if(id==CheatFunds)CheatExtendedState->funds[(CheatExtendedState->edit&3u)==EditFundsMinimum]=CheatExtendedState->funds_backup;
            else if(id==52) {
                if((CheatExtendedState->edit&3u)==1)CheatExtendedState->term_amount=CheatExtendedState->edit_backup;
                else CheatExtendedState->served_amount=CheatExtendedState->edit_backup;
            } else {
                ExtendedDraft *d=ext_draft(id);
                d->value[d->field]=CheatExtendedState->edit_backup;
                refresh_extended(id);
            }
        }
        CheatExtendedState->edit = 0;
        return true;
    }
    if (id == CheatFunds) return funds_keys();
    if (id == 52) return inmate_form_keys();
    ExtendedDraft *draft = ext_draft(id);
    const uint32_t type = ext_field(id, draft->field)->type;
    const bool second = (CheatExtendedState->edit & 3u) == 2u;
    uint32_t *number = second ? &draft->hours : &draft->value[draft->field];
    if (KeysPressed[0x2e]) *number = 0;
    else if (KeysPressed[0x26] || KeysPressed[0x28]) {
        *number=extension_step(id,draft->field,*number,KeysPressed[0x26]?1:-1);
    }
    else if (type == ExtRate) {
        const uint32_t digit = extended_digit();
        uint32_t value = *number % CheatRateUnit ? 0 : *number / CheatRateUnit;
        if (KeysPressed[0x08]) value /= 10;
        else if (digit > 9) return false;
        else if (CheatExtendedState->edit & EditTyped) value = value < 100 ? value * 10 + digit : value;
        else value = digit;
        *number = value * CheatRateUnit;
    } else if (KeysPressed[0x08]) *number /= 10;
    else {
        const uint32_t digit = extended_digit();
        if (digit == 10) return false;
        if (CheatExtendedState->edit < 4) *number = digit;
        else if (*number <= (UINT32_MAX-digit) / 10) *number = *number * 10 + digit;
    }
    CheatExtendedState->edit |= 4;
    CheatExtendedState->wrote = false;
    if (id == 52) draft->variant |= second ? 2 : 1;
    if (ext_action(id)->flags & ExtArea) refresh_extended(id);
    return true;
}

static bool extended_selecting(void) { return CheatExtendedState && CheatExtendedState->awaiting; }

static void close_extended_selection(void) {
    if (!extended_selecting()) return;
    const uint32_t id = extended_current();
    const bool scoped = CheatExtendedState->awaiting == 1 && id != 0;
    if (scoped) extended_range_draft(id)->scope = CheatExtendedState->previous_scope;
    CheatExtendedState->awaiting = 0;
    CheatExtendedState->dragging = false;
    CheatPanelState.open = true;
    if (scoped) refresh_extended(id);
}

static bool extended_map_tile(const Byte *tool, uint32_t valid, int32_t *tile) {
    const Byte *world = current_world();
    if (!tool || !world || !valid || READ(uint32_t, tool, 0x84)) return false;
    const float x = READ(float, tool, 0x30), y = READ(float, tool, 0x34);
    if (!(x >= 0 && y >= 0 && x < (float)READ(int32_t, world, 0x60) && y < (float)READ(int32_t, world, 0x64)))
        return false;
    tile[0] = (int32_t)x;
    tile[1] = (int32_t)y;
    return true;
}

static uint64_t extended_hover(const Byte *tool) {
    const Byte *world = current_world();
    if (!world) return UINT64_MAX;
    if (Game[0x3b80]) WaitForExtendedUpdate(Game);
    if (world != current_world() || Game[0xe4f]) return UINT64_MAX;
    _Alignas(16) Byte cursor[0xc8];
    *(uint32_t *)(cursor + 0x04) = 0;
    *(uint32_t *)(cursor + 0x70) = 0;
    *(uint64_t *)(cursor + 0xb0) = UINT64_MAX;
    ReadExtendedStockHover(cursor, (const float *)(tool + 0x30));
    return READ(uint64_t, cursor, 0xb0);
}

static bool extended_map_scope(uint32_t id) {
    return CheatExtendedState->awaiting == 1 && extended_scope(id) == RectangleScope;
}

static void extended_map_bounds(int32_t bounds[4]) {
    for (uint32_t axis = 0; axis < 2; ++axis) {
        const int32_t first = CheatExtendedState->start[axis], last = CheatExtendedState->end[axis];
        bounds[axis] = first < last ? first : last;
        bounds[axis + 2] = first < last ? last : first;
    }
}

static uint64_t extended_transformer(uint64_t hovered, int32_t x, int32_t y) {
    CheatRequest lookup = {41, CheatPreview, 0, CheatRateUnit, -1, -1, -1, -1, hovered, 0, 0};
    if (CheatValidTarget(hovered) && RunExtendedCheat(&lookup) > 0) return hovered;
    const Byte *world = current_world();
    if (!world || world != CheatPanelState.world || Game[0xe4f]) return UINT64_MAX;

    // The native cursor may prefer a wall, actor or attachment over a transformer.
    // Resolve the installed transformer by its footprint only on a completed pick.
    const Byte *const *objects = READ(const Byte *const *, world, 0x44b8);
    const Byte *present = READ(const Byte *, world, 0x44c0);
    const int32_t count = READ(int32_t, world, 0x44b4);
    if (!objects || !present || count < 1 || count > 0x400000) return UINT64_MAX;
    const CheatRequest point = {.left = x, .top = y, .right = x, .bottom = y, .target = UINT64_MAX};
    uint64_t found = UINT64_MAX;
    for (int32_t i = 0; i < count; ++i) {
        const Byte *object = present[i] ? objects[i] : NULL;
        if (!object || READ(const void *, object, 0) != CheatTransformerVtable ||
            !object[0x1e8] || object[0x6c] || object[0x70] || READ(int32_t, object, 0x3c) != i) continue;
        const uint64_t handle = READ(uint64_t, object, 0x38);
        if (!CheatValidTarget(handle) || !CheatPlacedWithin(&point, CheatPoint, handle, object)) continue;
        lookup.target = handle;
        if (RunExtendedCheat(&lookup) <= 0) continue;
        if (found != UINT64_MAX) return UINT64_MAX;
        found = handle;
    }
    return found;
}

static void finish_extended_selection(uint32_t id, const Byte *tool) {
    ExtendedDraft *draft = ext_draft(id);
    const uint32_t purpose = CheatExtendedState->awaiting;
    if (purpose == 1) draft = extended_range_draft(id);
    if (extended_map_scope(id)) {
        extended_map_bounds(draft->rectangle);
        draft->has_rectangle = true;
    } else {
        uint64_t handle = extended_hover(tool);
        if (id == 43 || id == 48) {
            if (id == 43)
                handle = extended_transformer(handle, CheatExtendedState->end[0], CheatExtendedState->end[1]);
            else if (CheatValidTarget(handle)) {
                CheatRequest lookup = extended_request(id, CheatPreview, draft->field);
                lookup.target = handle;
                if (RunExtendedCheat(&lookup) < 0) handle = UINT64_MAX;
            }
            const bool same = id == 43 && CheatValidTarget(handle) &&
                handle == (purpose == 2 ? draft->sender : draft->receiver);
            if (!CheatValidTarget(handle) || same) {
                CheatExtendedState->result = same ? -2 : -1;
                CheatExtendedState->wrote = true;
                close_extended_selection();
                return;
            }
            if (purpose == 2) draft->receiver = handle;
            else draft->sender = handle;
        } else {
            draft->point[0] = CheatExtendedState->end[0];
            draft->point[1] = CheatExtendedState->end[1];
            draft->point_target = handle;
            draft->has_point = true;
        }
    }
    if (purpose == 1) CheatExtendedState->previous_scope = draft->scope;
    close_extended_selection();
    refresh_extended(id);
}

static bool route_extended_map(const Byte *tool, uint32_t map_valid, bool down, bool was_down) {
    if (!extended_selecting()) return false;
    if (KeysPressed[0x1b]) {
        close_extended_selection();
        return true;
    }
    const Rect status = status_box(entry_box());
    const int32_t x = READ(int32_t, Input, 0x154), y = READ(int32_t, Input, 0x158);
    if (!CheatExtendedState->dragging && contains(status, x, y)) {
        if (!down && was_down && contains(status_button(status, 1), x, y)) close_extended_selection();
        return down || was_down;
    }
    const uint32_t id = extended_current();
    int32_t tile[2];
    const bool valid = extended_map_tile(tool, map_valid, tile);
    if (down && !was_down && valid) {
        CheatExtendedState->start[0] = CheatExtendedState->end[0] = tile[0];
        CheatExtendedState->start[1] = CheatExtendedState->end[1] = tile[1];
        CheatExtendedState->dragging = true;
    }
    if (!CheatExtendedState->dragging) return false;
    if (valid && extended_map_scope(id)) {
        CheatExtendedState->end[0] = tile[0];
        CheatExtendedState->end[1] = tile[1];
    }
    if (!down) {
        if (valid && (extended_map_scope(id) || (tile[0] == CheatExtendedState->start[0] &&
                                               tile[1] == CheatExtendedState->start[1])))
            finish_extended_selection(id, tool);
        else close_extended_selection();
    }
    return true;
}

static int32_t extended_clip(float value, int32_t maximum) {
    return value <= 0 ? 0 : value >= (float)maximum ? maximum : (int32_t)value;
}

static void draw_extended_selection(Rect status) {
    if (!extended_selecting()) return;
    const uint32_t id = extended_current(), purpose = CheatExtendedState->awaiting;
    const Byte *tool = CheatPanelState.map_tool;
    if (CheatExtendedState->dragging && tool) {
        const float scale = READ(float, tool, 0x2c);
        const float cx = READ(float, tool, 0x24), cy = READ(float, tool, 0x28);
        const int32_t w = READ(int32_t, Viewport, 0x20), h = READ(int32_t, Viewport, 0x24);
        if (scale > 0.0f && scale < 100.0f && cx == cx && cy == cy) {
            int32_t bounds[4];
            extended_map_bounds(bounds);
            const float ox = (float)w * 0.5f - cx / scale, oy = (float)h * 0.5f - cy / scale;
            const int32_t x0 = extended_clip(ox + (float)bounds[0] / scale, w);
            const int32_t x1 = extended_clip(ox + (float)(bounds[2] + 1) / scale, w);
            const int32_t y0 = extended_clip(oy + (float)bounds[1] / scale, h);
            const int32_t y1 = extended_clip(oy + (float)(bounds[3] + 1) / scale, h);
            if (x1 - x0 > 2 && y1 - y0 > 2) {
                quad((Rect){x0, y0, x1 - x0, y1 - y0}, 0x34a5d943);
                quad((Rect){x0, y0, x1 - x0, 1}, 0xffa5d943);
                quad((Rect){x0, y1 - 1, x1 - x0, 1}, 0xffa5d943);
                quad((Rect){x0, y0, 1, y1 - y0}, 0xffa5d943);
                quad((Rect){x1 - 1, y0, 1, y1 - y0}, 0xffa5d943);
            }
        }
    }
    frame_surface(status);
    fit_label((Rect){status.x + 8, status.y + 7, status.width - 16, 25}, extended_title(id), Ink, 15, false);
    const uint32_t *text = caption(extended_map_scope(id) ? &drag_hint : &point_hint);
    if (purpose == 2) text = chinese() ? U"点选接收变压器，Esc 取消" : U"Pick the receiving transformer. Esc cancels.";
    if (purpose == 3) text = chinese() ? U"点选发送变压器，Esc 取消" : U"Pick the sending transformer. Esc cancels.";
    if (purpose == 4) text = chinese() ? U"点选一名员工或囚犯，Esc 取消" : U"Pick a staff member or prisoner. Esc cancels.";
    fit_label((Rect){status.x + 8, status.y + 40, status.width - 16, 20}, text, MutedInk, 13, false);
    fit_label(status_button(status, 0), chinese() ? U"返回面板后应用" : U"Apply in the panel", AccentInk, 13, false);
    button(status_button(status, 1), &cancel_label, true);
}

static void draw_extended_nav(SuiteLayout layout) {
    const uint32_t category = CheatPanelState.page, page = extended_page(category);
    const uint32_t last = extended_last_page(category);
    const Rect nav = extended_nav(layout);
    surface_button(equal_button(nav, 3, 0), caption(&arrow_left), false, page != 0, false, 14);
    surface_button(equal_button(nav, 3, 2), caption(&arrow_right), false, page != last, false, 14);
    uint32_t text[18], *out = text;
    copy_count(&out, page + 1);
    *out++ = '/';
    copy_count(&out, last + 1);
    *out = 0;
    fit_label(equal_button(nav, 3, 1), text, AccentInk, 12, false);
}

static void draw_extended_list(SuiteLayout layout, uint32_t page) {
    const uint32_t category = CheatPanelState.page, current = extended_current();
    for (uint32_t i = 0; i < ExtendedPageRows; ++i) {
        const uint32_t id = extended_row_id(category, page, i);
        if (!id) break;
        const bool available = extended_available(id);
        const Rect row = action_row(layout, i);
        surface_button(row, U"", id == extended_group(current), available, true, 13);
        const uint32_t *title = id == 35 ? (chinese() ? U"电池" : U"Batteries") :
            id == 40 ? (chinese() ? U"变压器" : U"Transformers") : extended_title(id);
        if (!chinese() && compact_categories(layout)) {
            if (id == 29) title = U"Prevent damage";
            if (id == 32) title = U"Max renewables";
            if (id == 55) title = U"Find all contraband";
        }
        draw_action_title(row, title, available ? Ink : MutedInk);
    }
}

static void copy_extended_number(uint32_t **out, uint32_t value, uint32_t type) {
    if (type==ExtTempo && (value==25 || value==50)) { copy_text(out,value==25?U"0.25":U"0.5"); return; }
    if (type == ExtRate) {
        copy_count(out, value / CheatRateUnit);
        if (value % CheatRateUnit) {
            *(*out)++ = '.';
            *(*out)++ = '0' + value / 10 % 10;
            if (value % 10) *(*out)++ = '0' + value % 10;
        }
    } else copy_count(out, value);
}

static void format_extended_value(uint32_t *text, uint32_t value, uint32_t type) {
    uint32_t *out = text;
    copy_extended_number(&out, value, type);
    const uint32_t *unit = extended_number_unit(type);
    if (unit) {
        if (type == ExtPower || type == ExtYears || (type == ExtRate && chinese())) *out++ = ' ';
        copy_text(&out, unit);
    }
    *out = 0;
}

static void copy_hundredths(uint32_t **out, uint32_t value) {
    copy_count(out, value / 100);
    *(*out)++ = '.';
    *(*out)++ = '0' + value / 10 % 10;
    *(*out)++ = '0' + value % 10;
}

static void draw_extended_number(Rect row, const uint32_t *name, uint32_t value, uint32_t type, bool editing) {
    const Rect input = field_value(row);
    fit_label((Rect){row.x, row.y, input.x - row.x, row.height}, name, MutedInk, 12, true);
    uint32_t text[33], *out = text;
    copy_extended_number(&out, value, type);
    *out = 0;
    draw_numeric_field(input, text, extended_number_unit(type), editing, true);
}

static void draw_extended_selection_row(Rect row, const ExtendedDraft *draft, uint32_t scope) {
    uint32_t text[82], *out = text;
    if (scope == PointScope && draft->has_point) {
        copy_text(&out, chinese() ? U"已选择 " : U"Selected ");
        copy_count(&out, (uint32_t)draft->point[0]); *out++ = ',';
        copy_count(&out, (uint32_t)draft->point[1]);
    } else if (scope == RectangleScope && draft->has_rectangle) {
        copy_text(&out, chinese() ? U"已选择 " : U"Selected ");
        copy_count(&out, (uint32_t)draft->rectangle[0]); *out++ = ',';
        copy_count(&out, (uint32_t)draft->rectangle[1]);
        copy_text(&out, U" - ");
        copy_count(&out, (uint32_t)draft->rectangle[2]); *out++ = ',';
        copy_count(&out, (uint32_t)draft->rectangle[3]);
    } else copy_text(&out, chinese() ? U"尚未选择范围" : U"No selection");
    *out = 0;
    fit_label(row, text, MutedInk, 12, true);
}

typedef struct { uint8_t id; ExtendedText name; } TraitName;
static const TraitName trait_names[] = {
    {1, {U"Strong", U"强壮"}}, {2, {U"Tough", U"强韧"}}, {3, {U"Volatile", U"易怒"}},
    {4, {U"Stoical", U"坚忍"}}, {5, {U"Snitch", U"告密者"}}, {6, {U"Deadly", U"致命"}},
    {7, {U"Ex-Law", U"前执法人员"}}, {8, {U"Cop Killer", U"杀警犯"}},
    {9, {U"Fearless", U"无畏"}}, {10, {U"Quick", U"敏捷"}}, {11, {U"Instigator", U"煽动者"}},
    {12, {U"Fighter", U"斗士"}}, {15, {U"Preacher", U"布道者"}}, {16, {U"Connected", U"人脉广"}},
    {17, {U"Workaholic", U"工作狂"}}, {18, {U"Clean", U"爱干净"}},
    {19, {U"Pickpocket", U"扒手"}}, {20, {U"Copycat", U"模仿者"}}, {21, {U"Escape Artist", U"越狱高手"}},
    {23, {U"Swimmer", U"游泳健将"}}, {24, {U"Dealer", U"毒贩"}},
    {25, {U"Supplier", U"供货人"}}, {26, {U"Green Thumb", U"园艺高手"}},
    {27, {U"Foodie", U"美食家"}}, {28, {U"Recruiter", U"招募者"}},
    {29, {U"Resourceful", U"随机应变"}}, {34, {U"Gym Rat", U"健身狂"}},
    {35, {U"Disrespect Surroundings", U"破坏环境"}}, {36, {U"Battle Tendency", U"好战"}},
    {37, {U"Sneak Thief", U"窃贼"}}, {38, {U"Loyal", U"忠诚"}},
};

static bool extended_choice_name(uint32_t action, uint32_t value, uint32_t *text, uint32_t capacity) {
    if(action==61) {
        const uint32_t *name=value?CheatRoomName(value):NULL;
        if(!name || !*name || !capacity) return false;
        uint32_t i=0;
        while (name[i] && i+1<capacity) {text[i]=name[i];++i;}
        text[i]=0;
        return i>0;
    }
    if (action == 50) {
        for (uint32_t i = 0; i < COUNT(trait_names); ++i) {
            if (trait_names[i].id != value) continue;
            uint32_t *out = text;
            copy_text(&out, ext_text(&trait_names[i].name));
            *out = 0;
            return true;
        }
    } else if ((action == 57 || action==137) && value && value < 64) {
        const CheatRequest capability = {57, ExtendedCapability, value, 0, -1, -1, -1, -1, UINT64_MAX, 0, 0};
        if (RunExtendedCheat(&capability) != 1) return false;
        WideText name;
        NativeCourseCaption(&name, (int32_t)value);
        const uint32_t *source = name.capacity < 4 ? (const uint32_t *)&name : name.characters;
        uint32_t length = 0;
        while (length < name.length && length + 1 < capacity) {
            text[length] = source[length];
            ++length;
        }
        if (name.capacity >= 4) FreeCourseCaption(&name, name.characters, name.capacity + 1);
        text[length] = 0;
        return length != 0;
    }
    return false;
}

#include "inmate.inc"

static const uint32_t *extension_hint(uint32_t id,uint32_t field) {
    switch(id) {
        case 32:return chinese()?U"忽略风速或日照不足，按满功率发电。":U"Run at rated output regardless of sun or wind.";
        case 33:return chinese()?U"选区内的设备用电量乘以 1–10。":U"Multiply power drawn in this area by 1–10.";
        case 36:return !field?(chinese()?U"只改当前电量一次，0–100%。":U"Set charge once, 0–100%."):
            (chinese()?U"锁定与最低电量不能叠加。取值 0–100%。":U"Lock and minimum replace each other. Range 0–100%.");
        case 37:return chinese()?U"过载时保持供电，不会自动接入设备。":U"Keep overloaded grids on. Wiring is unchanged.";
        case 38:return chinese()?U"允许发电站并网，仍需有效供电线路。":U"Allow connected generators to share a grid.";
        case 40:return chinese()?U"默认 5,000，最高 1,000,000 kW。":U"Stock 5,000 · Max 1,000,000 kW";
        case 42:return field?(chinese()?U"无输入时仍使用设定的保底供电。":U"Maintain the output floor even with no input."):
            (chinese()?U"设置最低输出，最高 1,000,000 kW。":U"Set minimum output up to 1,000,000 kW.");
        case 43:return chinese()?U"按顺序选择两个变压器，设定传输配额。":U"Pick two different transformers and a transfer limit.";
        case 47:return chinese()?U"在原范围持续施肥，不消耗库存。":U"No stock used in this area.";
        case 53:return chinese()?U"锁定危险度，按原版恢复时解除。":U"Set danger from 0–100%. Disable to release.";
        case 55:return chinese()?U"警卫实际搜查时保证查获。":U"Applies only when a search takes place.";
        case 56:return chinese()?U"阻止新挖及延长地道，保留已有地道。":U"Stop new digging. Existing tunnels stay.";
        case 61:return chinese()?U"先选择房间，仅免除该类房间的物件要求。":U"Choose a room type to waive its required objects.";
        case 63:return chinese()?U"选择牢房后查看品质上限，输入 0–15。":U"Pick cells to see grade limits. Enter 0–15.";
        case 64:return chinese()?U"在原版购买土地界面免除地价。":U"Waive land prices in the game’s purchase screen.";
        case 65:return chinese()?U"只更改空闲自然地格。无法直接还原。":U"Empty natural ground only. Cannot be undone.";
        case 66:return chinese()?U"直接移除选区内植被，不安排砍伐工单。":U"Clear vegetation immediately without work orders.";
        case 67:return chinese()?U"只阻止自然扩散，保留已种下的树。":U"Block natural spreading. Existing trees stay.";
        case 68:return chinese()?U"全部岗位免薪时，优先于单个岗位设置。":U"All-staff wage waiver overrides individual roles.";
        case 70:return chinese()?U"后续账期免企业税，不返还已缴税款。":U"Waive future corporation tax. No refunds.";
        case 71:
            if(field==2)return chinese()?U"设置贷款日利率，范围 0–100%。":U"Set daily loan interest from 0–100%.";
            if(field==1)return chinese()?U"设置借款上限，不改已借本金。":U"Change the limit without changing outstanding debt.";
            return chinese()?U"直接修改剩余本金，不向监狱账户入账。":U"Change principal only. No deposit to your balance.";
        case 72:return chinese()?U"解除同时接取补助的数量限制。":U"Remove the cap on simultaneous grants.";
        case 76:return chinese()?U"免除设备的热水供给条件。":U"Bypass hot water supply requirements.";
        case 80:return chinese()?U"只锁定所选区域。室外气温另设。0–50 °C。":U"Area only, 0–50 °C. Outdoor lock is separate.";
        case 83:return chinese()?U"选择供餐桌，按当前膳食政策补充空位。":U"Fill free slots using the current meal policy.";
        case 87:return chinese()?U"维持干净餐盘供应，不额外制作食物。":U"Keep clean trays available. No extra meals.";
        case 90:return chinese()?U"恢复至指定生命百分比，1–100%，仅一次。":U"Heal to 1–100% once. Does not reduce health.";
        case 91:return chinese()?U"每 5 游戏分钟恢复 1–100% 生命。":U"Heal by 1–100% every five game minutes.";
        case 93:return chinese()?U"治疗已有常见疾病，不提供持续免疫。":U"Cure existing common illness once. No immunity.";
        case 94:return chinese()?U"持续阻止新发病。已有疾病需另行治疗。":U"Prevent new cases. Treat existing illness separately.";
        case 95:return chinese()?U"解除当前成瘾，不阻止以后再次成瘾。":U"Treat existing addiction once. No prevention.";
        case 96:return chinese()?U"只保护所选囚犯，已有成瘾需另行治疗。":U"Prevent new addiction for selected prisoners.";
        case 97:return chinese()?U"锁定员工士气，0–100%。":U"Hold staff morale at 0–100%.";
        case 98:return chinese()?U"阻止新罢工，不结束正在进行的罢工。":U"Prevent new strikes. Active strikes continue.";
        case 103:return field==3?(chinese()?U"持续锁定每名所选囚犯的个人余额。":U"Hold each selected prisoner’s balance."):
            (chinese()?U"按人计算金额，不改变监狱余额。":U"Amount per prisoner. Prison funds stay unchanged.");
        case 104:return chinese()?U"每名所选囚犯统一设为 18–120 岁。":U"Set all selected ages to the same value, 18–120.";
        case 107:return chinese()?U"阻止指定囚犯主动破坏设施。":U"Prevent vandalism by the selected prisoners.";
        case 109:return chinese()?U"本次处罚剩余 0–1,440 分钟，0 为结束。":U"Set remaining punishment to 0–1,440 minutes.";
        case 110:return chinese()?U"锁定再犯罪率，0–100%，取消后重新计算。":U"Lock risk at 0–100%. Disable to recalculate.";
        case 112:return field==5?(chinese()?U"人数为已有 / 可授予":U"Counts show held / eligible"):(chinese()?U"授予所选囚犯工作资格，不代替完整课程。":U"Grant qualifications, not a full course history.");
        case 114:return chinese()?U"持续保持选区清洁，不清走库存。":U"Keep floors clean in this area. Stock is left intact.";
        case 117:return chinese()?U"沿用已分配的洗衣服务。":U"Uses the existing laundry assignment.";
        case 118:return chinese()?U"保持穿着中的囚服洁净。":U"Keep uniforms clean while worn.";
        case 122:return chinese()?U"设定每间劳动房间的岗位上限，1–100。":U"Set 1–100 job slots per work room.";
        case 126:return chinese()?U"果树收获后可继续结果。":U"Fruit trees keep bearing after harvest.";
        case 133:return field?(chinese()?U"清除现有领地，不阻止再次占领。":U"Clear current control. Allows future takeovers."):
            (chinese()?U"阻止新占领，不清除现有领地。":U"Prevent new takeovers. Existing control stays.");
        case 135:return chinese()?U"全监狱该帮派成员退出，不能直接撤销。":U"Remove all members of this gang. Cannot be undone.";
        case 136:return chinese()?U"对符合假释听证条件的囚犯生效。":U"Applies only to eligible parole hearings.";
        case 141:return chinese()?U"减少设备耗电量，0–100%。":U"Reduce equipment demand by 0–100%.";
        case 142:return chinese()?U"只覆盖选区内需要供电的设备。":U"Power only the selected electrical devices.";
        case 143:return chinese()?U"只改出售数量，售价在财政中设置。":U"Changes volume only. Set price in Finance.";
        case 144:case 145:return chinese()?U"仅改变画面光照，作息和时钟照常推进。":U"Lighting only. The clock and regime continue.";
        case 147:return chinese()?U"室外气温 0–50 °C，需开启温度模拟。":U"Lock outdoor temperature at 0–50 °C. Requires weather.";
        case 149:return chinese()?U"1 倍速下一天相当于 1–1,440 现实分钟。":U"Set 1–1,440 real minutes per game day at 1×.";
        case 150:return chinese()?U"选择模拟倍速。暂停时恢复运行后生效。":U"Choose simulation speed. Resume if paused.";
        case 58:return chinese()?U"墙和地面免材料。设备照常采购。":U"Walls and floors only. Items still need delivery.";
        case 60:return chinese()?U"按现价返还，拆卸入库不重复给钱。":U"Current material price. No payout for stored items.";
        case 73:return field?(chinese()?U"勾选需要结算的补助。":U"Browse, check grants, then apply together."):
            (chinese()?U"只结算已接取的普通补助。":U"Accepted standard grants only.");
        case 74:return chinese()?U"立即重估，出售按持股份额结算。":U"Revalue now. Sale pays your share.";
        case 28:return chinese()?U"在下一笔对应收入入账时生效。":U"Applies to the next matching income.";
        case 75:return field?(chinese()?U"设置后解除锁定，事故照常重置天数。":U"Set and unlock. Incidents reset the counter."):(chinese()?U"锁定 0–9,999 天，取消后按原版统计。":U"Hold at 0–9,999 days. Disable for normal counts.");
        case 88:return chinese()?U"选择来源厨房。沿用原有食堂分配。":U"Select source kitchens. Existing links are kept.";
        case 100:return chinese()?U"快速走完可达路线，仍需正常开门。":U"Follow reachable routes. Doors must still open.";
        case 101:return chinese()?U"合并同格、同类、未预留的入库散堆。":U"Same item and tile. Reserved stacks excluded.";
        case 102:return chinese()?U"仅拦截薪资罢工后的自愿离职。":U"Resignations after wage strikes only.";
        case 105:return chinese()?U"设置原版压制效果的强度。":U"Sets the strength of the suppression effect.";
        case 106:return chinese()?U"阻止主动攻击，保留受击自卫。":U"Prevents starting a fight. Self-defence stays.";
        case 108:return chinese()?U"阻止新的越狱，不中断已开始的行动。":U"Prevents new attempts. Existing ones continue.";
        case 111:if(field==5)return chinese()?U"加至改造分，最高100。锁定改造分优先。":U"Adds to reform, max 100. Fixed grade takes priority.";return chinese()?U"输入 0 至 100。取消后重新计算此项。":U"0–100. Cancel recalculates this grade.";
        case 116:return chinese()?U"按来源洗衣房生效，空篮不生成囚服。":U"Source laundry only. Empty baskets stay empty.";
        case 121:return chinese()?U"同时开启两种锯床配方时按批轮换。":U"When both are on, saw recipes alternate by batch.";
        case 131:return chinese()?U"选收获地块。无可用货架时按原版处理。":U"Select crop tiles. Full shelves keep stock handling.";
        case 113:return chinese()?U"保留在途、有预留和收运区内的垃圾。":U"Skips reserved waste, transit and collection zones.";
        case 134:return chinese()?U"影响领地争夺和新招募进度。禁招优先。":U"Territory and new recruitment. Bans take priority.";
        case 137:if(field)return chinese()?U"先选课程，取消后继承默认理解速度。":U"Choose course. Cancel to inherit the default.";break;
        case 140:return chinese()?U"只免除设备定义中实际收取的维护费。":U"Only devices with an actual upkeep charge.";
        case 146:return chinese()?U"以 20 倍速推进到未来日期。收支和事件照常。":U"Future day only. Finances and events continue.";
        case 148:return chinese()?U"调整当前时段，后续预报顺延或提前。":U"Moves later forecasts with the current end time.";
        case 151:return field?(chinese()?U"按名称筛选运行中的事件。":U"Choose a supported active event."):
            (chinese()?U"混有不能收尾的事件时，请改用单项。":U"Mixed event types may need individual selection.");
    }
    return ext_field(id,field)->type==ExtRate ?
        (chinese()?U"1–10 倍，1 倍为原版":U"1–10×. Default 1×"):
        (chinese()?U"确认作用对象及当前状态后再提交。":U"Review the current value and targets.");
}

#include "extended_feedback.inc"

static void extended_title_line(Rect box,uint32_t id,const uint32_t *title);
static void nav_text(Rect box,const uint32_t *name,const uint32_t *brief,uint32_t ink,int32_t preferred,bool left);
static void draw_extended_detail(SuiteLayout layout, uint32_t id) {
    if (id == CheatFunds) {
        draw_funds_detail(layout);
        return;
    }
    if (id == 52) {
        draw_inmate_form(layout);
        return;
    }
    const ExtendedAction *action = ext_action(id);
    const ExtendedDraft *draft = ext_draft(id);
    const Rect pane = layout.detail;
    extended_title_line((Rect){pane.x,pane.y,pane.width,24},id,catalog_title(id,extended_title(id)));
    const uint32_t group_count = extended_group_count(id);
    const int32_t hint_height=extension_body_top(layout,id)-24-(related_strip(id)?25:0);
    if(related_strip(id))related_draw(extended_switch_row(layout,id),id);
    if (extended_is_list(id,draft->field)) {
        list_selector_draw(layout,id);
    } else if (group_count) {
        const uint32_t group = extended_group(id);
        const Caption *tabs = power_tabs(layout, id);
        const TextButtons buttons = extended_group_buttons(layout, id, group_count);
        for (uint32_t i = 0; i < group_count; ++i)
            surface_button(buttons.boxes[i], caption(&tabs[i]), id == group + i, true, false, buttons.font);
    } else if (action->flags & ExtInmate) {
        const Rect picker = inmate_button(layout);
        surface_button(picker, caption(&pick_inmate), false, true, false, 12);
        uint32_t name[72];
        const uint32_t *title = CheatPanelState.inmate != UINT64_MAX &&
            CheatInmateCaption(CheatPanelState.inmate, name, COUNT(name)) ? name :
            (chinese() ? U"未选择囚犯" : U"No prisoner selected");
        fit_label((Rect){pane.x, pane.y + 27, picker.x - pane.x - 3, 22}, title, AccentInk, 13, true);
        if (id == 52 && CheatExtendedState->status[0] >= 0 && CheatExtendedState->status_extra >= 0) {
            uint32_t status[80], *out = status;
            copy_text(&out, chinese() ? U"判处 " : U"Total ");
            copy_hundredths(&out, (uint32_t)CheatExtendedState->status[0]);
            copy_text(&out, chinese() ? U" 年，已服 " : U" yr.  Served ");
            copy_hundredths(&out, (uint32_t)CheatExtendedState->status_extra);
            copy_text(&out, chinese() ? U" 年" : U" yr.");
            *out = 0;
            fit_label((Rect){pane.x, pane.y + 49, pane.width, 15}, status, MutedInk, 11, true);
        }
    } else if ((id==90 || id==96 || id==97 || id==103) && hint_height>=15 && CheatExtendedState->people_valid && !CheatExtendedState->awaiting) {
        draw_people_sample((Rect){pane.x,pane.y+23,pane.width,hint_height},id);
    } else if ((id==80 || id==112) && hint_height>=15 && has_scope_sample(CheatExtendedState)) {
        draw_scope_sample((Rect){pane.x,pane.y+23,pane.width,hint_height},id);
    } else if (id==88 && CheatExtendedState->preview && CheatExtendedState->matched>0) {
        const int32_t *a=CheatExtendedState->dining;
        const bool zh=chinese();
        uint32_t line[96],*out=line;
        if(a[0]<0)copy_text(&out,zh?U"食堂分配暂不可读":U"Assignment unavailable");
        else if(!a[0])copy_text(&out,zh?U"尚未分配有效囚犯食堂":U"No assigned prisoner canteen");
        else {
            copy_text(&out,zh?U"已分配食堂 ":U"Canteens ");copy_count(&out,(uint32_t)a[0]);
            for(int i=1;i<=2 && a[i]>=0;++i){
                copy_text(&out,U" (");copy_count(&out,(uint32_t)a[i]>>16);*out++=',';
                copy_count(&out,(uint32_t)a[i]&65535u);*out++=')';
            }
            if(a[0]>2)copy_text(&out,zh?U" 等":U" +");
        }
        *out=0;
        nav_text(hint_height>=15?(Rect){pane.x,pane.y+23,pane.width,hint_height}:extended_input(layout,88,0),line,NULL,AccentInk,11,true);
    } else if (id==65 && CheatExtendedState->preview && CheatExtendedState->matched>=0) {
        uint32_t line[114],*out=line;
        const bool zh=chinese();
        const uint32_t *keys[]={zh?U"边界":U"Edge ",zh?U"相同":U"Same ",zh?U"非自然":U"Built ",zh?U"占用":U"Busy "};
        for(uint32_t j=0;j<4;j++)if(CheatExtendedState->ground_skip[j]>0) {
            if(out!=line)*out++=' ';
            copy_text(&out,keys[j]);
            copy_count(&out,(uint32_t)CheatExtendedState->ground_skip[j]);
        }
        *out=0;
        nav_text(hint_height>=15?(Rect){pane.x,pane.y+23,pane.width,hint_height}:extended_input(layout,65,0),out==line?extension_hint(65,0):line,NULL,MutedInk,11,true);
    } else if ((id==149 || id==150) && hint_height>=15) {
        uint32_t line[90],*out=line;
        const bool zh=chinese();
        const int32_t other=CheatExtendedState->related_speed;
        const int32_t day=id==149?(int32_t)draft->value[0]:other;
        const int32_t speed=id==150?(int32_t)draft->value[0]:other;
        copy_text(&out,zh?U"目标日长 ":U"Target day ");
        if(day>0){copy_count(&out,(uint32_t)day);copy_text(&out,zh?U" 现实分钟":U" real min");}
        else copy_text(&out,zh?U"原版":U"stock");
        copy_text(&out,zh?U" · 倍速 ":U" · ");
        if(speed>0){
            uint32_t label[24];format_extended_value(label,(uint32_t)speed,ExtTempo);
            copy_text(&out,label);
        }else copy_text(&out,zh?U"原版":U"stock speed");
        *out=0;
        nav_text((Rect){pane.x,pane.y+23,pane.width,hint_height},line,NULL,MutedInk,11,true);
    } else if (id==63 && CheatExtendedState->preview && CheatExtendedState->status_extra>=0) {
        const uint32_t low=(uint32_t)CheatExtendedState->status_extra>>8;
        const uint32_t high=(uint32_t)CheatExtendedState->status_extra&255;
        uint32_t tip[72], *out=tip;
        copy_text(&out,chinese()?U"所选牢房的品质上限  ":U"Selected cell grade limits  ");
        copy_count(&out,low);
        if(low!=high){ *out++='-';copy_count(&out,high); }
        *out=0;
        fit_label((Rect){pane.x,pane.y+22,pane.width,17},tip,MutedInk,11,true);
    } else {
        fit_label((Rect){pane.x, pane.y + 23, pane.width, hint_height},
                  extension_hint(id,draft->field), MutedInk, 11, true);
    }
    const uint32_t field = draft->field, type = ext_field(id, field)->type;
    const uint32_t *unavailable = chinese() ? U"不可用" : U"Unavailable";
    const int32_t badge_font = appearance_size(11, extended_fields_row(layout, id, 0).height);
    const int32_t badge_width = dock_min(pane.width * 2 / 5,
        (int32_t)text_width(unavailable, text_length(unavailable), (float)badge_font) + 13);
    for (uint32_t i = 0; !extended_is_list(id,field) && i < action->count; ++i) {
        if (catalog_current_field(id) != UINT32_MAX && catalog_current_field(id) != i) continue;
        const Rect row = extended_fields_row(layout, id, i);
        if(territory_listing(id)){territory_draw(layout);break;}
        if((id==90 || id==96 || id==97 || id==103) && hint_height<15 && CheatExtendedState->people_valid && !CheatExtendedState->awaiting) {
            draw_people_sample(row,id);
            continue;
        }
        if(id==112 && hint_height<15 && has_scope_sample(CheatExtendedState)) {
            draw_scope_sample(row,id);
            continue;
        }
        const int32_t width = row.width / 4 > badge_width ? row.width / 4 : badge_width;
        const Rect badge = {row.x + row.width - width, row.y, width, row.height};
        const bool available = extended_supported(id, i);
        surface_button(row, U"", i == field, available, false, 12);
        /* A single-field command already has its name in the header. Label
         * the status cell by what it reports instead of repeating that name. */
        const bool single=catalog_current_field(id)!=UINT32_MAX;
        const uint32_t *description=single ?
            (extension_once(id,i)?(chinese()?U"执行方式":U"Mode"):(chinese()?U"当前生效":U"Live")) :
            ext_text(&ext_field(id,i)->title);
        const uint32_t *short_name=!single && id==47 && !chinese()?(i?U"Premium":U"Compost"):NULL;
        nav_text((Rect){row.x,row.y,badge.x-row.x,row.height},description,short_name,available?Ink:MutedInk,12,true);
        if (!available) fit_label(badge, unavailable, MutedInk, 11, false);
        else {
            const int32_t reading = CheatExtendedState->status[i];
            const uint32_t field_type = ext_field(id, i)->type;
            uint32_t text[32];
            if (id==63 && reading<0 && CheatExtendedState->matched>1)
                fit_label(badge,chinese()?U"多种":U"Mixed",MutedInk,11,false);
            else if (extension_once(id,i))
                fit_label(badge, chinese()?U"单次":U"Once", MutedInk, 11, false);
            else if (id==137 && i==1 && reading==0)
                fit_label(badge, chinese()?U"继承默认":U"Default", MutedInk, 11, false);
            else if (id==146 && reading==0)
                fit_label(badge, chinese()?U"关闭":U"Off", MutedInk, 11, false);
            else if ((id > ExtendedClassicLast || (id == 36 && i)) && reading < 0)
                fit_label(badge, chinese() ? U"关闭" : U"Off", MutedInk, 11, false);
            else if (reading >= 0 && (field_type == ExtSwitch || id==61))
                fit_label(badge, reading ? (chinese() ? U"开启" : U"On") : (chinese() ? U"关闭" : U"Off"),
                          reading ? GoodInk : MutedInk, 11, false);
            else if (id == 50 && reading >= 0)
                fit_label(badge, reading ? (chinese() ? U"已具备" : U"Present") : (chinese() ? U"未具备" : U"Absent"),
                          reading ? GoodInk : MutedInk, 11, false);
            else if (id == 51 && reading == (int32_t)i)
                fit_label(badge, chinese() ? U"当前" : U"Current", GoodInk, 11, false);
            else if (reading >= 0 && field_type != ExtNoValue) {
                format_extended_value(text, (uint32_t)reading, field_type);
                fit_label(badge, text, AccentInk, 11, false);
            }
        }
    }
    const bool supported = extended_supported(id, field);
    if(id==140 || id==58 || id==33 || id==142 || id==61)
        draw_supply_info(layout,id,extended_input(layout,id,0),extended_input(layout,id,1),extended_input(layout,id,2));
    if (supported) {
        const Rect first = extended_input(layout, id, 0), second = extended_input(layout, id, 1);
        const Rect third = extended_input(layout, id, 2);
        if(batch_kinds(id,field)) {
            surface_button(equal_button(first,2,0),chinese()?U"全选":U"Select all",false,true,false,12);
            surface_button(equal_button(first,2,1),chinese()?U"清空":U"Clear",false,true,false,12);
            static const ExtendedText captions[]={{U"Shop",U"工坊"},{U"Cook",U"厨房"},
                {U"Wood",U"木工"},{U"Education",U"通识教育"},{U"Farming",U"农业"},
                {U"Drugs",U"药物"},{U"Alcohol",U"酒精"},{U"Trees",U"普通树木"},{U"Shrubs",U"灌木"},
                {U"Stumps",U"树桩"},{U"Fallen",U"倒木"}};
            for(uint32_t k=0;k<batch_kinds(id,field);k++) {
                const Rect cell=kind_box(layout,id,k);
                const bool checked=(draft->choice&(1u<<k))!=0;
                surface_button(cell,U"",checked,true,true,12);
                draw_native_check(cell,checked);
                uint32_t text[45],*out=text;
                const uint32_t *label=ext_text(&captions[id==95?5+k:id==66?7+k:k]);
                copy_text(&out,label);
                if(CheatExtendedState->preview && CheatExtendedState->batch_count[k]>=0) {
                    *out++=' ';
                    if(id==112 && CheatExtendedState->people_valid) {
                        copy_count(&out,CheatExtendedState->people.held[k]); *out++='/';
                    }
                    copy_count(&out,(uint32_t)CheatExtendedState->batch_count[k]);
                }
                *out=0;
                nav_text((Rect){cell.x+22,cell.y,cell.width-22,cell.height},text,label,Ink,12,true);
            }
        } else if(id==150) {
            for (uint32_t k=0;k<COUNT(speeds);k++) {
                uint32_t label[24];format_extended_value(label,speeds[k],ExtTempo);
                surface_button(speed_button(layout,k),label,draft->value[0]==speeds[k],true,false,12);
            }
        } else if(id==146) {
            const bool relative=CheatExtendedState->relative_day;
            draw_extended_number(first,relative?(chinese()?U"再过":U"Add"):(chinese()?U"到第":U"Day"),draft->value[0],ExtDays,CheatExtendedState->edit!=0);
            surface_button(equal_button(second,2,0),chinese()?U"指定日":U"Date",!relative,true,false,12);
            surface_button(equal_button(second,2,1),chinese()?U"增加天数":U"Days +",relative,true,false,12);
            uint32_t label[80],*out=label;
            copy_text(&out,chinese()?U"当前第 ":U"Today ");
            copy_count(&out,current_operating_day());copy_text(&out,chinese()?U" 天 → 第 ":U"  →  Day ");
            copy_count(&out,desired_operating_day(draft->value[0]));
            copy_text(&out,chinese()?U" 天 00:00":U" 00:00");*out=0;
            fit_label(third,label,AccentInk,12,true);
        } else if (extended_has_amount(id, field)) {
            const uint32_t *title = type == ExtRate ? (chinese() ? U"倍率" : U"Rate") :
                id == 52 ? (chinese() ? U"判处" : U"Total") : (chinese() ? U"设定值" : U"Amount");
            const uint32_t value = draft->values_set & (1u << field) ? draft->value[field] : 0;
            draw_extended_number(first, catalog_current_field(id) != UINT32_MAX ? (chinese() ? U"待应用" : U"Draft") : title, value, id == 52 ? ExtYears : type, (CheatExtendedState->edit & 3u) == 1);
        }
        if (id == 52) draw_extended_number(second, chinese() ? U"已服" : U"Served", draft->hours, ExtYears,
                                          (CheatExtendedState->edit & 3u) == 2);
        if (id == 50 || id == 57 || id==61 || (id==137 && field==1)) {
            uint32_t choice[90];
            const uint32_t *title = extended_choice_name(id, draft->choice, choice, COUNT(choice)) ? choice :
                (chinese() ? U"搜索并选择…" : U"Search and choose…");
            surface_button(id==137?second:first, title, false, true, true, 12);
        }
        if (id == 48 || id == 50 || id == 51) {
            static const ExtendedText immunity[] = {{U"Prevent damage", U"免伤"}, {U"Prevent death", U"不死"}};
            static const ExtendedText trait[] = {{U"Add trait", U"添加特质"}, {U"Remove trait", U"移除特质"}};
            static const ExtendedText rank[] = {{U"Member", U"普通成员"}, {U"Lieutenant", U"帮派副手"}, {U"Leader", U"帮派首领"}};
            const ExtendedText *items = id == 48 ? immunity : id == 50 ? trait : rank;
            surface_button(id == 50 ? second : first, ext_text(&items[draft->variant]), false, true, true, 12);
        }
        if (id == 43) {
            draw_power_reading(third,id);
            const bool sender = (CheatExtendedState->power_valid&1)!=0, receiver = (CheatExtendedState->power_valid&2)!=0;
            surface_button(equal_button(second, 2, 0),
                           sender ? (chinese() ? U"发送端已选" : U"Sender selected") :
                                    (chinese() ? U"选择发送端" : U"Select sender"), sender, true, false, 12);
            surface_button(equal_button(second, 2, 1),
                           receiver ? (chinese() ? U"接收端已选" : U"Receiver selected") :
                                      (chinese() ? U"选择接收端" : U"Select receiver"), receiver, true, false, 12);
        } else if (extended_is_scope(id, field)) {
            const uint32_t scope = extended_scope(id);
            if (id == 48) {
                surface_button(second, draft->sender == UINT64_MAX ? (chinese() ? U"点选人员" : U"Pick a person") :
                               (chinese() ? U"人员已选，点此重选" : U"Person selected. Click to change"),
                               false, true, false, 12);
            } else {
                const TextButtons scopes = scope_buttons(second, 12);
                for (uint32_t i = 0; i < COUNT(scope_labels); ++i)
                    surface_button(scopes.boxes[i], caption(&scope_labels[i]),
                                   scope == i + 1, extended_scope_available(id, i + 1), false, 12);
                if (scope != WholeScope && id!=33 && id!=142 && !draw_power_reading(third,id)) draw_extended_selection_row(third, extended_range_draft(id), scope);
            }
        }
    }

    extension_feedback(layout,id,field,supported);
}

static void draw_supply_info(SuiteLayout layout,uint32_t id,Rect first,Rect second,Rect third){
    const ExtendedState *s=CheatExtendedState;
    const bool zh=chinese();
    if (id==58) {
        fit_label(first,s->power_valid?(zh?U"新工单免建造费已开启":U"New orders are free"):(zh?U"未开启免费建造":U"Free build is off"),AccentInk,12,true);
    } else if(id==61) {
        fit_label(second,zh?U"面积与室内外条件另行全局设置":U"Size and indoor rules are global",MutedInk,12,true);
    } else if(id==33 || id==142) {
        if(extended_scope(id)!=WholeScope && !s->preview) {
            draw_extended_selection_row(third,extended_range_draft(id),extended_scope(id));
            return;
        }
        uint32_t line[96],*out=line;
        copy_text(&out,s->power_valid&1u?(zh?U"全图免接线":U"Global bypass"):(zh?U"全图免接线关":U"Global off"));
        if (s->power_valid&2u)copy_text(&out,s->power_valid&4u?(zh?U"  本机独立供电":U"  Local on"):(zh?U"  本机独立关":U"  Local off"));
        if(s->transformer[0][0]<=100u) {
            copy_text(&out,zh?U"  全局减耗 ":U"  Saving ");copy_count(&out,s->transformer[0][0]);*out++='%';
        }
        *out=0;fit_label(third,line,AccentInk,12,true);
    } else if(id==140 && s->power_valid) {
        static const Caption models[]={{U"Station",U"发电机"},{U"Capacitor",U"电容"},{U"Wind",U"风电"},{U"Hybrid",U"风光"},{U"Solar",U"光伏"},{U"Battery",U"电池"},{U"Transformer",U"变压器"},{U"Backup",U"备用"},{U"Large cap",U"大电容"}};
        const int32_t pitch=second.y-first.y;
        unsigned n=0;
        for(unsigned i=0;i<COUNT(models);++i)if(s->power_valid&(1u<<i)) {
            Rect cell=equal_button(first,3,n%3);cell.y+=pitch*(int32_t)(n/3);
            if(cell.y+cell.height<=button_row(layout).y-24)fit_label(cell,caption(&models[i]),AccentInk,12,true);
            ++n;
        }
    }
}
