/* Additional commands use the same viewport, category tabs and game input route. */

enum {
    ExtendedFirst = 27, ExtendedLast = 57, ExtendedPageRows = 7,
    ExtendedCapability = 6,
    ExtendedPrevious = 512, ExtendedNext, ExtendedApply, ExtendedRestore, ExtendedNumber,
    ExtendedCycle, ExtendedSelectRange, ExtendedPickInmate, ExtendedSelectReceiver,
    ExtendedExtraNumber, ExtendedVariant, ExtendedSourceList, ExtendedNumberUnit,
    ExtendedActionHit = 544, ExtendedFieldHit = 576, ExtendedScopeHit = 584,
    ExtendedGroupHit = 592,
    ExtendedFundsHit = 600, ExtendedFundsAmount = ExtendedFundsHit + 5, ExtendedFundsFloor, ExtendedFundsStopFloor,
    EditFundsAmount = 1, EditFundsMinimum = 2, EditTyped = 4,
};
enum { ExtSwitch, ExtRate, ExtPercent, ExtPower, ExtNoValue, ExtYears };
enum { ExtArea = 1, ExtInmate = 2, ExtRestorable = 4 };

typedef struct { uint32_t en[35], zh[17]; } ExtendedText;
typedef struct { ExtendedText title; uint8_t first, count, flags; } ExtendedAction;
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
};

#define EXT_ACTION(en, zh, first, count, flags) {{U##en, U##zh}, first, count, flags}

static const ExtendedAction extended_actions[] = {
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
};

_Static_assert(COUNT(extended_actions) == ExtendedLast - ExtendedFirst + 1, "extension catalog size");
_Static_assert(COUNT(extended_fields) == CourseField + 1, "extension field layout");

typedef struct {
    uint32_t value[5], hours, choice;
    uint64_t sender, receiver;
    int32_t point[2], rectangle[4];
    uint64_t point_target;
    uint8_t field, variant, scope, values_set;
    bool has_point, has_rectangle, restore_selected;
} ExtendedDraft;

typedef struct { uint32_t magnitude; bool negative, entered; } FundsDraft;

typedef struct {
    ExtendedDraft drafts[COUNT(extended_actions)];
    FundsDraft funds[2];
    uint8_t page[4], action[4];
    uint8_t edit, previous_scope, awaiting;
    uint8_t term_mode, trait_operation, gang_choice, gang_rank;
    bool edit_served, edit_gang_rank;
    uint32_t term_amount, served_amount;
    uint64_t inmate;
    int32_t start[2], end[2];
    int32_t result, status[5], status_extra, matched;
    bool wrote, preview, dragging;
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
    if (id == 43 || id == 48) return scope == PointScope;
    if (id == 33 || id == 47) return scope == RectangleScope || scope == WholeScope;
    return (id == 36 || (id >= 40 && id <= 42)) && scope >= PointScope && scope <= WholeScope;
}

static uint32_t extended_scope(uint32_t id) {
    const ExtendedDraft *draft = extended_range_draft(id);
    if (draft->scope) return draft->scope;
    if (extended_scope_available(id, RectangleScope)) return RectangleScope;
    if (extended_scope_available(id, PointScope)) return PointScope;
    return WholeScope;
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
    if (id == 52) hours = draft->hours;
    const uint32_t amount = ext_field(id, field)->type == ExtSwitch ? (mode != CheatDisable) :
        draft->values_set & (1u << field) ? draft->value[field] : 0;
    CheatRequest request = {id, mode, kind, amount, -1, -1, -1, -1, target, hours, flags};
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
    if (type == ExtPercent) return 100;
    if (type == ExtPower) return 1000000;
    return 0;
}

static int32_t extended_read(uint32_t id, uint32_t field) {
    if (!extended_supported(id, field)) return -1;
    CheatRequest request = extended_request(id, CheatRead, field);
    request.amount = id == 53 ? 1 : 0;
    return RunExtendedCheat(&request);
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
    draft->value[field] = value;
    draft->values_set |= bit;
}

static void refresh_extended(uint32_t id) {
    ExtendedState *state = CheatExtendedState;
    state->preview = false;
    state->matched = -1;
    ExtendedDraft *draft = ext_draft(id);
    for (uint32_t field = 0; field < ext_action(id)->count; ++field) state->status[field] = extended_read(id, field);
    state->status_extra = -1;
    if (id == 51 || id == 52 || id == 53) {
        CheatRequest lookup = extended_request(id, CheatRead, draft->field);
        lookup.amount = id == 53 ? 0 : 1;
        state->status_extra = RunExtendedCheat(&lookup);
    }
    if (!(ext_action(id)->flags & ExtArea) || id == 43 || !extended_supported(id, draft->field)) return;
    const uint32_t scope = extended_scope(id);
    const ExtendedDraft *range = extended_range_draft(id);
    state->preview = scope == WholeScope ||
        (scope == PointScope && range->has_point) || (scope == RectangleScope && range->has_rectangle);
    if (state->preview) {
        const CheatRequest request = extended_request(id, CheatPreview, draft->field);
        state->matched = RunExtendedCheat(&request);
    }
}

static void enter_extended(uint32_t id) {
    ExtendedDraft *draft = ext_draft(id);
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

static Rect extended_fields_row(SuiteLayout layout, uint32_t id, uint32_t index) {
    const bool personal = (ext_action(id)->flags & ExtInmate) != 0;
    const bool compact = layout.field_height < 30;
    const int32_t pitch = compact ? (personal ? 17 : 18) : 23;
    Rect row = layout.detail;
    const uint32_t selected = catalog_current_field(id);
    if (selected != UINT32_MAX) index = index >= ext_action(id)->count ? index - ext_action(id)->count + 1 : 0;
    row.y += (personal ? (compact ? 63 : 70) : extended_group_count(id) ? 52 : 40) + (int32_t)index * pitch;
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
    return id != 43 && (ext_action(id)->flags & ExtArea || (id == 48 && field == 2));
}

static bool extended_has_amount(uint32_t id, uint32_t field) {
    const uint32_t type = ext_field(id, field)->type;
    return id == 52 || (type != ExtSwitch && type != ExtNoValue);
}

static bool extended_can_apply(uint32_t id, bool restore) {
    ExtendedDraft *draft = ext_draft(id);
    if (!extended_supported(id, draft->field)) return false;
    if (restore && id == 36 && (!draft->field || CheatExtendedState->status[draft->field] < 0)) return false;
    if (!restore && ext_field(id, draft->field)->type == ExtRate &&
        !cheat_valid_rate(draft->value[draft->field])) return false;
    if ((ext_action(id)->flags & ExtInmate) && CheatPanelState.inmate == UINT64_MAX) return false;
    if (id == 43)
        return draft->sender != UINT64_MAX && (restore ||
            (draft->receiver != UINT64_MAX && draft->receiver != draft->sender && draft->value[0] != 0));
    if (id == 48 && draft->field == 2) return draft->sender != UINT64_MAX;
    if (id == 57) return draft->choice != UINT32_MAX;
    if (id == 52) return draft->variant != 0;
    if (extended_is_scope(id, draft->field))
        return CheatExtendedState->preview && CheatExtendedState->matched >= 0;
    return true;
}

static void extended_apply(uint32_t id, bool restore) {
    if (!extended_can_apply(id, restore)) return;
    const uint32_t field = ext_draft(id)->field;
    const CheatRequest request = extended_request(id, restore ? CheatDisable : CheatApply, field);
    CheatExtendedState->result = RunExtendedCheat(&request);
    if (CheatExtendedState->result >= 0) ext_draft(id)->restore_selected = false;
    if (id == 52 && CheatExtendedState->result >= 0) ext_draft(id)->variant = 0;
    refresh_extended(id);
    if (CheatExtendedState->result >= 0 && ext_field(id, field)->type == ExtRate &&
        CheatExtendedState->status[field] >= 0) {
        ext_draft(id)->value[field] = (uint32_t)CheatExtendedState->status[field];
    }
    CheatExtendedState->wrote = true;
}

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
    const bool split = (action->flags & ExtRestorable) != 0;
    if (contains(split ? equal_button(footer, 2, 0) : footer, x, y))
        return extended_can_apply(id, draft->restore_selected) ? ExtendedApply : Blocked;
    if (split && contains(equal_button(footer, 2, 1), x, y))
        return extended_can_apply(id, true) ? ExtendedRestore : Blocked;
    if ((action->flags & ExtInmate) && contains(inmate_button(layout), x, y)) return ExtendedPickInmate;
    for (uint32_t i = 0; i < action->count; ++i)
        if ((catalog_current_field(id) == UINT32_MAX || catalog_current_field(id) == i) && contains(extended_fields_row(layout, id, i), x, y)) return ExtendedFieldHit + i;
    if (!extended_supported(id, draft->field)) return Blocked;
    const Rect first = extended_input(layout, id, 0), second = extended_input(layout, id, 1);
    if (id == 43 && contains(second, x, y))
        return contains(equal_button(second, 2, 0), x, y) ? ExtendedSelectRange : ExtendedSelectReceiver;
    if (id == 50 || id == 57) {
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
    draft->choice = value;
    CheatExtendedState->wrote = false;
    if (action != 50) refresh_extended(action);
}

static bool activate_extended(SuiteLayout layout, uint32_t hit) {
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
    if (hit >= ExtendedActionHit && hit < ExtendedActionHit + COUNT(extended_actions)) {
        const uint32_t id = hit - ExtendedActionHit + ExtendedFirst;
        CheatExtendedState->action[CheatPanelState.page] = (uint8_t)id;
        enter_extended(id);
        return true;
    }
    const uint32_t id = extended_current();
    if (!id) return true;
    ExtendedDraft *draft = ext_draft(id);
    CheatExtendedState->edit = 0;
    if (hit >= ExtendedFieldHit && hit < ExtendedFieldHit + 5) {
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
                extended_apply(id, draft->restore_selected);
                return true;
            case ExtendedRestore:
                if (id == 43 || extended_is_scope(id, draft->field))
                    draft->restore_selected = !draft->restore_selected;
                else extended_apply(id, true);
                return true;
            case ExtendedNumber: case ExtendedExtraNumber:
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

static bool extended_keys(void) {
    if (!CheatExtendedState || !CheatExtendedState->edit) return false;
    if (KeysPressed[0x1b] || KeysPressed[0x0d]) {
        CheatExtendedState->edit = 0;
        return true;
    }
    const uint32_t id = extended_current();
    if (!id) return false;
    if (id == CheatFunds) return funds_keys();
    if (id == 52) return inmate_form_keys();
    ExtendedDraft *draft = ext_draft(id);
    const uint32_t type = ext_field(id, draft->field)->type, limit = ext_limit(id, type);
    const bool second = (CheatExtendedState->edit & 3u) == 2u;
    uint32_t *number = second ? &draft->hours : &draft->value[draft->field];
    if (KeysPressed[0x2e]) *number = 0;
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
        else if (*number <= (limit - digit) / 10) *number = *number * 10 + digit;
    }
    CheatExtendedState->edit |= 4;
    CheatExtendedState->wrote = false;
    if (id == 52) draft->variant |= second ? 2 : 1;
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
    if (action == 50) {
        for (uint32_t i = 0; i < COUNT(trait_names); ++i) {
            if (trait_names[i].id != value) continue;
            uint32_t *out = text;
            copy_text(&out, ext_text(&trait_names[i].name));
            *out = 0;
            return true;
        }
    } else if (action == 57 && value && value < 256) {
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
    fit_label((Rect){pane.x, pane.y, pane.width, 24}, catalog_title(id, extended_title(id)), Ink, 17, true);
    const uint32_t group_count = extended_group_count(id);
    if (group_count) {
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
    } else {
        fit_label((Rect){pane.x, pane.y + 22, pane.width, 17},
                  ext_field(id, draft->field)->type == ExtRate ?
                  (chinese() ? U"输入 1 至 10 的整数，1 倍为原版。" : U"Whole numbers 1–10. 1× is stock.") :
                  (chinese() ? U"选择要调整的项目，然后应用。" : U"Select a setting, then apply."), MutedInk, 11, true);
    }
    const uint32_t field = draft->field, type = ext_field(id, field)->type;
    const uint32_t *unavailable = chinese() ? U"不可用" : U"Unavailable";
    const int32_t badge_font = appearance_size(11, extended_fields_row(layout, id, 0).height);
    const int32_t badge_width = dock_min(pane.width * 2 / 5,
        (int32_t)text_width(unavailable, text_length(unavailable), (float)badge_font) + 13);
    for (uint32_t i = 0; i < action->count; ++i) {
        if (catalog_current_field(id) != UINT32_MAX && catalog_current_field(id) != i) continue;
        const Rect row = extended_fields_row(layout, id, i);
        const int32_t width = row.width / 4 > badge_width ? row.width / 4 : badge_width;
        const Rect badge = {row.x + row.width - width, row.y, width, row.height};
        const bool available = extended_supported(id, i);
        surface_button(row, U"", i == field, available, false, 12);
        fit_label((Rect){row.x, row.y, badge.x - row.x, row.height},
                  (catalog_current_field(id) != UINT32_MAX ? (chinese() ? U"当前生效" : U"Live") : ext_text(&ext_field(id, i)->title)), available ? Ink : MutedInk, 12, true);
        if (!available) fit_label(badge, unavailable, MutedInk, 11, false);
        else {
            const int32_t reading = CheatExtendedState->status[i];
            const uint32_t field_type = ext_field(id, i)->type;
            uint32_t text[32];
            if (id == 36 && i && reading < 0)
                fit_label(badge, chinese() ? U"关闭" : U"Off", MutedInk, 11, false);
            else if (reading >= 0 && field_type == ExtSwitch)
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
    if (supported) {
        const Rect first = extended_input(layout, id, 0), second = extended_input(layout, id, 1);
        const Rect third = extended_input(layout, id, 2);
        if (extended_has_amount(id, field)) {
            const uint32_t *title = type == ExtRate ? (chinese() ? U"倍率" : U"Rate") :
                id == 52 ? (chinese() ? U"判处" : U"Total") : (chinese() ? U"设定值" : U"Amount");
            const uint32_t value = draft->values_set & (1u << field) ? draft->value[field] : 0;
            draw_extended_number(first, catalog_current_field(id) != UINT32_MAX ? (chinese() ? U"待应用" : U"Draft") : title, value, id == 52 ? ExtYears : type, (CheatExtendedState->edit & 3u) == 1);
        }
        if (id == 52) draw_extended_number(second, chinese() ? U"已服" : U"Served", draft->hours, ExtYears,
                                          (CheatExtendedState->edit & 3u) == 2);
        if (id == 50 || id == 57) {
            uint32_t choice[90];
            const uint32_t *title = extended_choice_name(id, draft->choice, choice, COUNT(choice)) ? choice :
                (chinese() ? U"搜索并选择…" : U"Search and choose…");
            surface_button(first, title, false, true, true, 12);
        }
        if (id == 48 || id == 50 || id == 51) {
            static const ExtendedText immunity[] = {{U"Prevent damage", U"免伤"}, {U"Prevent death", U"不死"}};
            static const ExtendedText trait[] = {{U"Add trait", U"添加特质"}, {U"Remove trait", U"移除特质"}};
            static const ExtendedText rank[] = {{U"Member", U"普通成员"}, {U"Lieutenant", U"帮派副手"}, {U"Leader", U"帮派首领"}};
            const ExtendedText *items = id == 48 ? immunity : id == 50 ? trait : rank;
            surface_button(id == 50 ? second : first, ext_text(&items[draft->variant]), false, true, true, 12);
        }
        if (id == 43) {
            const bool sender = draft->sender != UINT64_MAX, receiver = draft->receiver != UINT64_MAX;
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
                if (scope != WholeScope) draw_extended_selection_row(third, extended_range_draft(id), scope);
            }
        }
    }

    const Rect footer = button_row(layout), feedback = {footer.x, footer.y - 25, footer.width, 21};
    uint32_t matched[42];
    const uint32_t *message = NULL;
    uint32_t message_ink = MutedInk;
    if (!supported) message = chinese() ? U"此项目当前不可用。" : U"This setting is unavailable.";
    else if (CheatExtendedState->wrote) {
        message = CheatExtendedState->result < 0 ? (chinese() ? U"条件未满足，未应用。" : U"Conditions not met.") :
            (chinese() ? U"游戏已接受此设置。" : U"Setting accepted.");
        if (id == 43 && CheatExtendedState->result < 0)
            message = CheatExtendedState->result == -2 ?
                (chinese() ? U"发送和接收端需为不同变压器。" : U"Choose two different transformers.") :
                (chinese() ? U"请选择已建成的变压器。" : U"Pick a built transformer.");
        message_ink = CheatExtendedState->result < 0 ? WarningInk : GoodInk;
    } else if (CheatExtendedState->edit) message = caption(&edit);
    else if (id == 53 && CheatExtendedState->status_extra >= 0)
        message = CheatExtendedState->status_extra ? (chinese() ? U"当前危险度已锁定" : U"Danger level is locked") :
            (chinese() ? U"危险度按原版规则变化" : U"Danger level follows the game");
    else if (CheatExtendedState->matched >= 0) {
        uint32_t *out = matched;
        copy_text(&out, chinese() ? U"匹配目标 " : U"Matching targets ");
        copy_count(&out, (uint32_t)CheatExtendedState->matched);
        *out = 0;
        message = matched;
    }
    if (message) fit_label(feedback, message, message_ink, 12, true);
    const bool second = (action->flags & ExtRestorable) != 0;
    surface_button(second ? equal_button(footer, 2, 0) : footer, caption(&apply_label),
                   false, extended_can_apply(id, draft->restore_selected), false, 13);
    if (second)
        surface_button(equal_button(footer, 2, 1), chinese() ? U"取消应用" : U"Cancel applied",
                       draft->restore_selected, extended_can_apply(id, true), false, 13);
}
