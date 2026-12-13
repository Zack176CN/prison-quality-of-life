enum {
    SuiteExecute = 32, SuiteDisable, SetNumber, OpenSearch, ToggleHold,
    OpenOptions, CloseOptions, ReleaseInmate, ScopeHit = 40, SelectInmate = 43,
    ConfirmRelease, CancelRelease, NeedsTabHit = 46,
    CategoryHit = 48, ActionHit = 64, StatusHit = 100,
    SelectAllNeeds = 127, ClearNeedSelection, ResetEntry, OpenAppearance,
    ToggleCategoryMenu, PreviousCategory, NextCategory,
    NumberUnit, ClassicCancel, ClassicRefresh, ShedPrevious, ShedNext,
    FixedChoiceHit = 200, ModeHit = 240, NeedHit = 300, NeedsFreezeTabHit = 322,
};
enum { NumberIdle, NumberEditing, NumberReplace, FixedOpen };
enum { DraftInitialized = 1, DraftRestore = 2 };
enum { FieldChoice, FieldMode, FieldNumber, FieldScope, FieldHold };
enum { PanelPreferredWidth = 640, PanelMaxHeight = 337, MatureAction = 26 };
enum { TabHeight = 28, TabIconSize = 14, TabGap = 5, TabPadding = 7, TabSpacing = 3, TabFontSize = 14 };
enum { SelectArea = 1, Switch = 2, HasQuantity = 4, HasHours = 8, HasVariant = 16 };
enum { ConstructionCategory = 0, EnvironmentCategory = 3 };
typedef struct { uint32_t value; Caption title; } Choice;
typedef struct {
    Caption title, detail;
    uint32_t inputs;
} Action;

static const Caption categories[] = {
    {U"Construction & Facilities", U"建造与设施"}, {U"Logistics & Farming", U"物流与农业"},
    {U"People & Programs", U"人员与课程"}, {U"Security, Time & Environment", U"安保、时间与环境"},
};
static const uint32_t boundaries[] = {1, 8, 13, 20, 26};
static const Caption fund_amounts[] = {{U"+10,000", U"+10,000"}, {U"−10,000", U"−10,000"}};

static const Action actions[] = {
    {{U"Finish selected construction", U"选区施工立即完工"}, {U"Finish eligible queued jobs in the selected area.", U"框选后完成区内可以施工的建造工单。"}, SelectArea},
    {{U"Repair facilities", U"一键修复设施"}, {U"Repair damaged doors, furniture and equipment.", U"修复受损的门、家具和设备。"}, SelectArea},
    {{U"Free construction", U"免费建造"}, {U"Waive costs for new construction orders.", U"开启期间，新提交的建造工单免除费用。"}, Switch},
    {{U"Unlimited water and power", U"无限供水供电"}, {U"Run equipment without water or power supplies.", U"开启期间，设备无需接入水电。"}, Switch},
    {{U"Remove minimum room size", U"无房间面积限制"}, {U"Waive the minimum room area requirement.", U"开启期间，房间免除最小面积要求。"}, Switch},
    {{U"Map expansion", U"地图拓展"}, {U"Apply expands the map by one parcel in this direction.", U"选择方向，应用后拓展一块原版地皮。"}, 0},
    {{U"Finish queued research", U"立即完成研发"}, {U"Complete all research currently queued.", U"立即完成已加入研发队列的项目。"}, 0},
    {{U"Get an item", U"获取指定物品"}, {U"Place the selected amount in a Deliveries zone.", U"把指定数量的物品放到运载区。"}, HasQuantity},
    {{U"Refill a shed", U"补充小屋物资"}, {U"Supply each shed up to its remaining capacity.", U"按每间小屋的剩余容量补充物资。"}, SelectArea | HasQuantity},
    {{U"Run farm equipment", U"立即运行农业装置"}, {U"Run available farm devices in the selected area.", U"运行范围内可启动的农用装置。"}, SelectArea},
    {{U"Prevent plants from wilting", U"关闭植物枯萎"}, {U"Protect plants in the selected area from wilting.", U"框选保护区域，作物照常生长和收获。"}, SelectArea | Switch},
    {{U"Clear selected cargo", U"立即清运指定区域"}, {U"Clear garbage or export cargo from its zone.", U"清运范围内垃圾区或出货区里的货物。"}, SelectArea},
    {{U"Satisfy staff needs", U"满足员工需求"}, {U"Fill staff needs. Enter a duration in game hours.", U"满足员工需求，持续时间按游戏小时。"}, HasHours | Switch | HasVariant},
    {{U"Satisfy prisoner needs", U"满足囚犯需求"}, {U"Fill prisoner needs for the specified game hours.", U"满足囚犯需求，持续时间按游戏小时。"}, HasHours | Switch | HasVariant},
    {{U"Spawn staff", U"生成员工"}, {U"Pick a placement tile and hire at no cost.", U"选择放置点，免费补充指定岗位员工。"}, SelectArea | HasQuantity},
    {{U"Receive new prisoners", U"立即接收囚犯"}, {U"Choose a security category and intake count.", U"选择安保类别和接收人数。"}, HasQuantity},
    {{U"Adjust a prisoner", U"调整囚犯"}, {U"Set the sentence and security category together.", U"可同时调整刑期和安保类别。"}, SelectArea | HasQuantity | HasVariant},
    {{U"Settle a reform program", U"立即结算课程"}, {U"Choose a course and how to grade attendees.", U"选择改造课程和在场学员的结算方式。"}, HasVariant},
    {{U"Freeze selected needs", U"冻结员工／囚犯需求"}, {U"Choose several needs, then apply in one step.", U"可勾选多项需求，一次应用。"}, Switch | HasVariant},
    {{U"Reveal the whole map", U"全图可见"}, {U"Temporarily remove fog of war.", U"临时解除全图视野遮挡。"}, Switch},
    {{U"Highlight contraband", U"高亮违禁品"}, {U"Mark carried and hidden items on the map.", U"标记地图上携带或藏匿的违禁品。"}, Switch},
    {{U"Control selected doors", U"批量控制门禁"}, {U"Select doors. Restore reverts their prior modes.", U"框选门禁，关闭时恢复之前的设置。"}, SelectArea | Switch},
    {{U"Set or hold weather", U"指定天气"}, {U"Choose weather or hold the current conditions.", U"指定天气，或保持当前天气。"}, Switch},
    {{U"Control random events", U"控制随机事件"}, {U"Pause random starts or trigger a chosen event.", U"暂停随机事件，或手动触发指定事件。"}, Switch},
    {{U"Jump to a time", U"跳到指定时刻"}, {U"Use 24-hour HHMM or jump to the next activity.", U"输入 24 小时制时分，或跳到指定作息。"}, HasQuantity},
    {{U"Mature crops", U"作物立即成熟"}, {U"Bring eligible plants to their ripe stage.", U"让范围内符合条件的作物立即成熟。"}, SelectArea},
};

#define CHOICE(ident, en, zh) {ident, {U##en, U##zh}}
#define COUNT(table) (sizeof(table) / sizeof((table)[0]))

static const Choice security[] = {
    CHOICE(1, "Minimum Security", "轻刑"), CHOICE(2, "Medium Security", "普通"),
    CHOICE(3, "Maximum Security", "重刑"), CHOICE(5, "Supermax", "超重刑"),
    CHOICE(6, "Death Row", "死刑"), CHOICE(7, "Criminally Insane", "精神病犯"),
    CHOICE(4, "Protective Custody", "保护性拘禁"),
};
static const Choice prisoner_needs[] = {
    CHOICE(1, "Bladder", "排尿"), CHOICE(2, "Bowels", "排便"), CHOICE(3, "Sleep", "睡眠"),
    CHOICE(4, "Food", "食物"), CHOICE(5, "Safety", "安全"), CHOICE(6, "Hygiene", "卫生"),
    CHOICE(7, "Exercise", "锻炼"), CHOICE(8, "Family", "家庭"), CHOICE(9, "Recreation", "娱乐"),
    CHOICE(10, "Comfort", "舒适"), CHOICE(11, "Environment", "环境"), CHOICE(12, "Warmth", "保暖"),
    CHOICE(13, "Privacy", "隐私"), CHOICE(14, "Freedom", "自由"), CHOICE(15, "Clothing", "衣物"),
    CHOICE(16, "Drugs", "毒品"), CHOICE(17, "Alcohol", "酒精"), CHOICE(18, "Spirituality", "精神寄托"),
    CHOICE(19, "Literacy", "识字"), CHOICE(22, "Luxuries", "奢侈品"),
};
static const Choice staff_needs[] = {
    CHOICE(24, "Bladder", "排尿"), CHOICE(25, "Bowels", "排便"), CHOICE(26, "Food", "食物"),
    CHOICE(27, "Safety", "安全"), CHOICE(28, "Recreation", "娱乐"), CHOICE(29, "Comfort", "舒适"),
    CHOICE(30, "Environment", "环境"), CHOICE(31, "Rest", "休息"), CHOICE(32, "Warmth", "保暖"),
};
static const Choice directions[] = {
    CHOICE(3, "Up", "上"), CHOICE(4, "Down", "下"),
    CHOICE(1, "Left", "左"), CHOICE(2, "Right", "右"),
};
static const Choice door_modes[] = {
    CHOICE(2, "Hold open", "门锁打开"),
    CHOICE(1, "Hold closed", "门锁关闭"),
    CHOICE(4, "Open once", "仅打开一次"),
    CHOICE(3, "Close once", "仅关闭一次"),
};
static const Choice weather[] = {
    CHOICE(0, "Hold current weather", "保持当前天气"), CHOICE(1, "Clear", "晴朗"),
    CHOICE(2, "Rain", "下雨"), CHOICE(3, "Snow", "下雪"), CHOICE(4, "Overcast", "阴天"),
    CHOICE(5, "Heatwave", "热浪"), CHOICE(6, "Torrential Rain", "暴雨"), CHOICE(7, "Deep Freeze", "严寒"),
    CHOICE(8, "Lightning Storm", "雷暴"), CHOICE(9, "Extreme Heatwave", "极端热浪"),
};
static const Choice time_choices[] = {
    CHOICE(0, "Specific time", "指定时刻"), CHOICE(1, "Next meal", "下一次用餐"),
    CHOICE(2, "Next sleep", "下一次睡觉"), CHOICE(3, "Next free time", "下一次自由活动"),
};
static const Choice groups[] = {CHOICE(0, "Prisoners", "囚犯"), CHOICE(1, "Staff", "员工")};
static const Choice grades[] = {CHOICE(0, "Normal grading", "正常结算"), CHOICE(1, "Pass attendees", "在场学员通过")};

typedef struct { const Choice *entries; uint32_t count; } Choices;
#define CHOICES(table) ((Choices){table, COUNT(table)})

static uint32_t catalog_selected_flags(void);
static uint32_t catalog_selected_kind(void);
static uint32_t suite_inputs(uint32_t id) {
    if (id == 22 && CheatPanelState.option >= 2) return actions[id - 1].inputs & ~Switch;
    return (catalog_selected_flags() & 32) && (id == 23 || id == 24) ? actions[id - 1].inputs & ~Switch : actions[id - 1].inputs;
}

static Choices options(uint32_t id, uint32_t variant) {
    switch (id) {
    case 6: return CHOICES(directions);
    case 16: return (Choices){security, COUNT(security) - 1};
    case 17: return CHOICES(security);
    case 19: return variant ? CHOICES(staff_needs) : CHOICES(prisoner_needs);
    case 22: return CHOICES(door_modes);
    case 23: return (catalog_selected_flags() & 32) ? (Choices){weather + 1, COUNT(weather) - 1} : CHOICES(weather);
    case 25: return CHOICES(time_choices);
    }
    return (Choices){0};
}

static int32_t read_cheat(uint32_t id, uint32_t kind, uint32_t amount, uint32_t flags) {
    const CheatRequest request = {id, CheatRead, kind, amount, -1, -1, -1, -1, UINT64_MAX, 0, flags};
    return RunCheat(&request);
}

static bool native_picker(uint32_t id) { return id == 8 || id == 9 || id == 15; }

static uint32_t option_count(uint32_t id) {
    if (id == 24) {
        const int32_t count = read_cheat(id, 1, 0, 0);
        return count > 0 ? (uint32_t)count + 1 : 1;
    }
    if (id == 18 || native_picker(id)) return 1;
    return options(id, CheatPanelState.variant).count;
}

static bool has_cheat(uint32_t id) { return id == MatureAction || (CheatAvailable & (1u << id)) != 0; }

static void ascii_title(uint32_t *text, uint32_t capacity, const char *name) {
    uint32_t n = 0, last = 0;
    if (name) {
        for (uint32_t c = (unsigned char)*name; c && n + 2 < capacity; c = (unsigned char)*++name) {
            if (c >= 'A' && c <= 'Z' && last >= 'a' && last <= 'z') text[n++] = ' ';
            text[n++] = c == '_' ? ' ' : c;
            last = c;
        }
    }
    text[n] = 0;
}

static const uint32_t *event_caption(uint32_t *text, uint32_t capacity, const char *name) {
    // Event positions depend on enabled DLC. Match native identifiers rather
    // than the current list index when presenting a Chinese name.
    static const struct { char name[36]; uint32_t chinese[18]; } titles[] = {
        {"PowerStationFire", U"发电站火灾"}, {"PowerStationFireLarge", U"发电站大火"},
        {"KitchenFire", U"厨房火灾"}, {"WaterPipeBurst", U"水管爆裂"}, {"BulkIntake", U"大批囚犯到达"},
        {"WorkshopAccident", U"工坊事故"}, {"Subsidence", U"地面沉降"}, {"Virus", U"传染病暴发"},
        {"MassAssassination", U"大规模暗杀"}, {"TVRemovalDemand", U"要求移除电视"},
        {"WeightsRemovalDemand", U"要求移除举重器材"}, {"LessFoodDemand", U"要求减少餐食"},
        {"RemoveVisitationDemand", U"要求停止探访"}, {"LessWorkDemand", U"要求缩短工作时间"},
        {"MoreSleepDemand", U"要求延长睡眠时间"}, {"MoreFreeTimeDemand", U"要求延长自由活动"},
        {"TorrentialRain", U"暴雨"}, {"Heatwave", U"热浪"}, {"ContrabandSurge", U"违禁品激增"},
        {"TreeFire", U"树木起火"}, {"FoodPoisoning", U"食物中毒"}, {"AgitatingRadio", U"电台煽动"},
        {"CIListLeak", U"线人名单泄露"}, {"KeyserSoze", U"凯瑟·索泽"},
        {"MassTunneling", U"集体挖掘地道"}, {"PreacherConversion", U"布道者事件"},
        {"CorruptingSpiritualist", U"腐化的精神导师"}, {"FrozenPipe", U"管道冻结"},
        {"FrozenValve", U"阀门冻结"}, {"FrozenPump", U"水泵冻结"},
        {"RollingBlackoutLow", U"轻度轮流停电"}, {"RollingBlackoutMedium", U"中度轮流停电"},
        {"RollingBlackoutHigh", U"重度轮流停电"}, {"FaultyWiringDueToHighLoad", U"过载导致线路故障"},
        {"CalamitySubsidence", U"严重地面沉降"}, {"HeatwaveLow", U"轻度热浪"},
        {"HeatwaveMedium", U"中度热浪"}, {"HeatwaveHigh", U"重度热浪"}, {"FluOutbreak", U"流感暴发"},
        {"FallingTree", U"树木倒塌"}, {"BuildingMaterialDeliverySurplus", U"建筑材料额外到货"},
        {"IngredientsDeliverySurplus", U"食材额外到货"}, {"PrisonerUniformDeliverySurplus", U"囚服额外到货"},
        {"CrateFellOfTruck", U"货箱从卡车掉落"}, {"PipeBurstDeepFreeze", U"严寒导致水管爆裂"},
        {"PipeBurstLightningStorm", U"雷暴导致水管爆裂"},
    };
    if (name && chinese()) {
        for (uint32_t i = 0; i < COUNT(titles); ++i) {
            uint32_t len = 0;
            while (name[len] && name[len] == titles[i].name[len]) ++len;
            if (name[len] == titles[i].name[len]) return titles[i].chinese;
        }
    }
    ascii_title(text, capacity, name);
    return text;
}

static uint32_t *copy_course_name(uint32_t *begin, uint32_t capacity, int32_t course) {
    const int32_t type = read_cheat(18, (uint32_t)course, 0, 1);
    if (type < 0 || type >= 256) return begin;
    WideText name;
    NativeCourseCaption(&name, type);
    const uint32_t *source = name.capacity < 4 ? (const uint32_t *)&name : name.characters;
    uint64_t size = 0;
    while (size < name.length && size < capacity) {
        begin[size] = source[size];
        ++size;
    }
    if (name.capacity >= 4) FreeCourseCaption(&name, name.characters, name.capacity + 1);
    return begin + size;
}

static void search_open(Rect box, uint32_t action);
static void search_close(void);
static void search_reset_memory(void);
static bool search_active(void);
static uint32_t search_hit(Rect box, int32_t x, int32_t y);
static void search_activate(Rect box, uint32_t hit);
static bool search_keys(void);
static void draw_search(Rect box);

static const Caption clear_all = {U"Cancel applied", U"取消应用"};
static const Caption restore_range = {U"Cancel in range", U"取消应用"};
static const Caption select_all_needs = {U"Select all", U"全选"};
static const Caption clear_need_selection = {U"Clear", U"清空"};
static const Caption reset_entry = {U"Reset entry position", U"重置入口位置"};
static const Caption reset_entry_failed = {U"Position reset, but could not save it.", U"入口位置已重置，写入设置失败。"};
static const Caption reset_entry_done = {U"Entry position reset", U"已重置入口位置"};
static const Caption release_inmate = {U"Release…", U"正常释放…"};
static const Caption release_title = {U"Confirm normal release", U"确认正常释放"};
static const Caption release_confirm = {U"Confirm release", U"确认释放"};
static const Caption release_explain = {U"Start the game's normal release process.", U"确认后开始游戏的正常释放流程。"};
static const Caption pick_inmate = {U"Pick prisoner", U"选择囚犯"};
static const Caption close_popup = {U"Back", U"返回"};
static const Caption search_label = {U"Open to search by name.", U"点开后可输名称或拼音。"};
static const Caption arrow_left = {U"<", U"<"}, arrow_right = {U">", U">"};
static const Caption scope_labels[] = {{U"Point", U"点选"}, {U"Area", U"框选"}, {U"Whole map", U"全地图"}};
static const Caption sentence_modes[] = {{U"Keep", U"不变"}, {U"Shorten", U"减刑"}, {U"Extend", U"加刑"}};
static const Caption keep_category = {U"Keep current", U"保持原类别"};
static const Caption hold_labels[] = {{U"Keep needs filled", U"长期锁定需求"}, {U"Hold this weather", U"锁定设置后的天气"}};
static const Caption ask_scope = {U"Choose what to affect before applying.", U"先选择处理范围，再应用。"};
static const Caption death_row_hint = {U"Death row has no editable sentence.", U"死刑组无法同时调整有限刑期。"};
static const Caption inmate_missing = {U"This prisoner is no longer available.", U"所选囚犯已不可操作，请重新选择。"};
static const Caption edit = {U"Type a value. Enter to finish.", U"直接输入数值，回车结束编辑"};

typedef struct {
    Rect panel, list, detail, systems;
    int32_t row_height, field_height, field_top, label_width;
    int32_t tab_font, tab_width[COUNT(categories)];
    float tab_text_width[COUNT(categories)];
} SuiteLayout;

typedef struct {
    const void *font, *face;
    int32_t viewport_width, viewport_height, preferred_size, font_size;
    int32_t widths[COUNT(categories)];
    float text_widths[COUNT(categories)];
    int32_t panel_width;
    bool chinese;
} CategoryLayout;

_Static_assert(sizeof(CategoryLayout) == 72, "writable category layout size");
extern CategoryLayout CheatCategoryLayout;

typedef struct {
    uint32_t title[100];
    Rect source;
    int32_t size;
} TextTooltip;

_Static_assert(sizeof(TextTooltip) == 420, "writable tooltip size");
static TextTooltip *catalog_tooltip(void);

static void extended_reset(void);
static bool ensure_extended(void);
static uint32_t extended_current(void);
static uint32_t extended_page(uint32_t category);
static uint32_t extended_hit(SuiteLayout layout, int32_t x, int32_t y);
static bool activate_extended(SuiteLayout layout, uint32_t hit);
static bool extended_keys(void);
static void enter_extended(uint32_t id);
static uint32_t appearance_hit(SuiteLayout layout, int32_t x, int32_t y);
static bool activate_appearance(uint32_t hit);
static bool appearance_keys(void);
static Rect numeric_field_rect(Rect base, const uint32_t *unit);
static uint32_t field_list(uint32_t id, uint32_t *fields);
static const uint32_t *describe_field(uint32_t id, uint32_t kind);

static bool personnel_ui_begin_selection(uint32_t slot, uint32_t group, uint32_t scope);
static bool research_ui_draw(SuiteLayout layout);
static uint32_t research_ui_hit(SuiteLayout layout,int32_t x,int32_t y);
static bool research_ui_activate(uint32_t hit);
static void research_ui_reset(void);
static bool personnel_ui_draw(SuiteLayout layout);
static uint32_t personnel_ui_hit(SuiteLayout layout, int32_t x, int32_t y);
static bool personnel_ui_activate(uint32_t hit);
static bool personnel_ui_keys(void);
static void personnel_ui_reset(void);
static bool personnel_ui_selection_complete(uint32_t outcome);
static void draw_native_check(Rect row, bool checked);
static int32_t enabled_expanded_height(void);
static void farm_cache(const CheatRequest *request,uint32_t scope);
static uint32_t shed_nav_hit(SuiteLayout layout,int32_t x,int32_t y);
static void shed_navigate(uint32_t hit);
static const uint32_t *shed_issue(void);
static void preview_retry(bool busy);
static void draw_farm_diagnostics(SuiteLayout layout);
static void draw_classic_title(Rect title,const uint32_t *name);
static void related_draw(Rect row,uint32_t id);
static uint32_t related_hit(Rect row,uint32_t id,int32_t x,int32_t y);
static void enabled_invalidate(void);
static bool enabled_cached_active(uint32_t index);
static void grouped_focus(uint32_t index);
static bool grouped_matches(uint32_t index, const WideText *query);
static bool grouped_same(uint32_t a, uint32_t b);
static const uint32_t *grouped_title(uint32_t index);
static uint32_t grouped_hit(SuiteLayout layout, int32_t x, int32_t y);
static bool grouped_activate(uint32_t hit);
static bool grouped_keys(void);
static bool grouped_draw(SuiteLayout layout);
static void draw_window_mode(SuiteLayout layout);
static void draw_enabled_module(SuiteLayout layout);
static uint32_t enabled_module_hit(SuiteLayout layout, int32_t x, int32_t y);
static bool activate_enabled_module(uint32_t hit);
static bool enabled_scroll(uint32_t message, uint64_t wparam);
static bool catalog_detail_ready(void);
static void draw_catalog_empty(SuiteLayout layout);
static bool catalog_nav_keys(void);
static int32_t context_rank(uint32_t index);
static const uint32_t *context_caption(void);
static bool personnel_course_capture(uint32_t message,uint64_t wparam);
static bool extended_number_wheel(SuiteLayout layout,int32_t x,int32_t y,int32_t delta);
static bool extended_bounds(int32_t bounds[4],uint64_t *target);
static bool extended_cancel_confirmation(void);
static bool extended_list_capture(uint32_t message,uint64_t wparam);
static bool extended_list_focused(void);
static void extended_clear_pending(void);
static bool catalog_ensure(void);
static bool catalog_wide(void);
static uint32_t catalog_current_action(void);
static uint32_t catalog_current_field(uint32_t id);
static uint32_t catalog_hit(SuiteLayout layout, int32_t x, int32_t y);
static bool catalog_activate(uint32_t hit);
static void catalog_draw(SuiteLayout layout);
static void catalog_reset(void);
static bool catalog_capture(uint32_t message, uint64_t wparam);
static uint32_t catalog_kind(uint32_t fallback);
static bool catalog_accepts(uint32_t kind);
static bool catalog_query_focused(void);
static uint32_t catalog_selected_flags(void);
static uint32_t catalog_selected_kind(void);
static const uint32_t *catalog_title(uint32_t id, const uint32_t *fallback);

static void measure_categories(int32_t view, int32_t height, int32_t width) {
    const int32_t preferred = appearance_size(TabFontSize, TabHeight);
    const void *face = panel_typeface();
    const bool zh = chinese();
    CategoryLayout *cache = &CheatCategoryLayout;
    if (cache->font == Font && cache->face == face && cache->viewport_width == view &&
        cache->viewport_height == height && cache->preferred_size == preferred && cache->chinese == zh) return;
    *cache = (CategoryLayout){.font = Font, .face = face, .viewport_width = view,
        .viewport_height = height, .preferred_size = preferred, .panel_width = width, .chinese = zh};
    if (!face) return;

    for (int32_t size = preferred; size >= preferred - 2; --size) {
        int32_t required = 0;
        for (uint32_t i = 0; i < COUNT(categories); ++i) {
            const uint32_t *title = caption(&categories[i]);
            cache->text_widths[i] = text_width(title, text_length(title), (float)size);
            const int32_t measured = (int32_t)cache->text_widths[i] + 1;
            cache->widths[i] = measured + 2 * TabPadding + TabIconSize + TabGap + TabSpacing;
            required += cache->widths[i];
        }
        const int32_t necessary = required + 94;
        if (necessary > view - 20) continue;
        cache->panel_width = necessary > width ? necessary : width;
        const int32_t extra = cache->panel_width - necessary;
        for (uint32_t i = 0; i < COUNT(categories); ++i)
            cache->widths[i] += extra / (int32_t)COUNT(categories) + ((int32_t)i < extra % (int32_t)COUNT(categories));
        cache->font_size = size;
        break;
    }
}

static SuiteLayout suite_layout(Rect entry) {
    const int32_t view = READ(int32_t, Viewport, 0x20);
    catalog_ensure();
    const bool wide = catalog_wide() && view >= 760;
    int32_t width = dock_min(view - 20, wide ? 828 : 628);
    const int32_t height = cheat_dock_panel_height(entry, wide ? 406 : PanelMaxHeight);
    const Rect panel = place_cheat_dock_panel(entry, width, height);
    const int32_t x = panel.x, y = panel.y;
    const int32_t system_width = wide ? 112 : 0;
    const int32_t left = wide ? 340 : width * 35 / 100;
    const bool compact = height < 350;
    SuiteLayout layout = {
        panel,
        {x + 10 + system_width, y + 48, left - system_width - 16, height - 60},
        {x + left + 7, y + 47, width - left - 18, height - 58},
        {x + 7, y + 48, system_width - 7, height - 60},
        compact ? 22 : 26, compact ? 25 : 32, compact ? 65 : 72, 0,
        0, {0}, {0},
    };
    const uint32_t id = CheatPanelState.action;
    if(id==9)layout.field_top=height<318?28:48;
    layout.label_width = layout.detail.width > 270 ? 98 : 67;
    if (id && id <= COUNT(actions) && !extended_page(CheatPanelState.page)) {
        uint32_t fields[4];
        const uint32_t count = field_list(id, fields);
        const float size = (float)appearance_size(13, layout.field_height - 4);
        for (uint32_t i = 0; i < count; ++i) {
            if (fields[i] == FieldScope && width < 560) continue;
            const uint32_t *title = describe_field(id, fields[i]);
            const int32_t needed = (int32_t)text_width(title, text_length(title), size) + 11;
            if (needed > layout.label_width) layout.label_width = needed;
        }
        layout.label_width = dock_min(layout.label_width, layout.detail.width * 2 / 5);
    }

    return layout;
}

static Rect tab_rect(SuiteLayout layout, uint32_t index) {
    int32_t x = layout.panel.x + 10;
    for (uint32_t i = 0; i < index; ++i) x += layout.tab_width[i];
    return (Rect){x, layout.panel.y + 8, layout.tab_width[index] - TabSpacing, TabHeight};
}

static Rect appearance_button(SuiteLayout layout) {
    const Rect panel = layout.panel;
    return (Rect){panel.x + panel.width - 77, panel.y + 8, 31, 28};
}

static bool compact_categories(SuiteLayout layout) { return layout.systems.width <= 0; }

static Rect category_control(SuiteLayout layout, uint32_t button) {
    const Rect panel = layout.panel;
    const int32_t x = panel.x + 10, y = panel.y + 8, width = panel.width - 94;
    if (button == 0) return (Rect){x, y, 30, 28};
    if (button == 1) return (Rect){x + 34, y, width - 68, 28};
    return (Rect){x + width - 30, y, 30, 28};
}

static Rect category_menu_box(SuiteLayout layout) {
    const Rect panel = layout.panel;
    return (Rect){panel.x + 10, panel.y + 42, panel.width - 20, 152};
}

static Rect category_menu_row(SuiteLayout layout, uint32_t index) {
    const Rect box = category_menu_box(layout);
    return (Rect){box.x + 7, box.y + 6 + (int32_t)index * 36, box.width - 14, 32};
}

static Rect action_row(SuiteLayout layout, uint32_t index) {
    Rect row = layout.list;
    row.y += (int32_t)index * layout.row_height;
    row.height = layout.row_height - 3;
    return row;
}

static bool needs_action(uint32_t id) { return id == 13 || id == 14 || id == 19; }

static bool listed_action(uint32_t id) { return id != 14 && id != 19; }

static Rect needs_tabs(SuiteLayout layout) {
    const Rect pane = layout.detail;
    return (Rect){pane.x, pane.y + 24, pane.width, 25};
}

static Rect status_cell(Rect row) {
    const int32_t width = row.width >= 210 ? 75 : 54;
    return (Rect){row.x + row.width - width - 3, row.y + 3, width, row.height - 6};
}

static Rect equal_button(Rect row, uint32_t count, uint32_t index) {
    const int32_t width = (row.width + 4) / (int32_t)count;
    return (Rect){row.x + (int32_t)index * width, row.y, width - 4, row.height};
}

typedef struct {
    Rect boxes[4];
    int32_t font;
} TextButtons;

static TextButtons text_button_layout(Rect row, const uint32_t *const titles[], uint32_t count, int32_t font) {
    TextButtons buttons = {.font = font};
    int32_t pixels[COUNT(buttons.boxes)], required = 0;
    const int32_t text_size = appearance_size(font, row.height);
    const int32_t inner = row.width - 4 * ((int32_t)count - 1);
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t *title = titles[i];
        pixels[i] = (int32_t)text_width(title, text_length(title), (float)text_size) + 11;
        required += pixels[i];
    }
    int32_t cumulative = 0, previous = 0;
    for (uint32_t i = 0; i < count; ++i) {
        cumulative += required <= inner ? pixels[i] * (int32_t)count + inner - required : pixels[i] * inner;
        const int32_t end = cumulative / (required <= inner ? (int32_t)count : required);
        buttons.boxes[i] = (Rect){row.x + previous + 4 * (int32_t)i, row.y, end - previous, row.height};
        previous = end;
    }
    return buttons;
}

static TextButtons text_buttons(Rect row, const Caption titles[], uint32_t count, int32_t font) {
    const uint32_t *labels[4];
    for (uint32_t i = 0; i < count; ++i) labels[i] = caption(&titles[i]);
    return text_button_layout(row, labels, count, font);
}

static TextButtons scope_buttons(Rect row, int32_t font) {
    return text_buttons(row, scope_labels, COUNT(scope_labels), font);
}

static Rect field_row(SuiteLayout layout, uint32_t index) {
    Rect row = layout.detail;
    row.y += (needs_action(CheatPanelState.action) ? 53 : layout.field_top) + (int32_t)index * layout.field_height;
    if (CheatPanelState.action == 17 && layout.field_top < 68) row.y += 3;
    row.height = layout.field_height - 4;
    return row;
}

static Rect field_value(Rect row) {
    const int32_t margin = row.width > 270 ? 98 : 67;
    return (Rect){row.x + margin, row.y, row.width - margin, row.height};
}

static Rect suite_field_value(SuiteLayout layout, Rect row, uint32_t field) {
    if (field == FieldScope && compact_categories(layout)) return row;
    const uint32_t id = CheatPanelState.action;
    if (field == FieldMode && layout.detail.width < 340 && (id == 6 || id == 18)) {
        row.y += 20;
        return row;
    }
    return (Rect){row.x + layout.label_width, row.y, row.width - layout.label_width, row.height};
}

static const uint32_t *suite_number_unit(uint32_t id) {
    if (id == 13 || id == 14) return chinese() ? U"小时" : U"h";
    if (id == 17) return chinese() ? U"年" : U"yr";
    if (id == 25) return U"HHMM";
    if (id == 15 || id == 16) return chinese()?U"人":NULL;
    if (id == 9) return chinese()?U"袋":NULL;
    return NULL;
}

static Rect button_row(SuiteLayout layout) {
    return (Rect){layout.detail.x, layout.detail.y + layout.detail.height - 27, layout.detail.width, 26};
}

static Rect dock_reset_rect(SuiteLayout layout) {
    const Rect footer = button_row(layout);
    return (Rect){layout.list.x, footer.y, layout.list.width, footer.height};
}

static Rect inmate_button(SuiteLayout layout) {
    const Rect pane = layout.detail;
    const int32_t width = dock_min(pane.width / 2,
        (int32_t)text_width(caption(&pick_inmate), text_length(caption(&pick_inmate)),
                            (float)appearance_size(13, 24)) + 12);
    return (Rect){pane.x + pane.width - width, pane.y + 26, width, 24};
}

static Rect release_box(SuiteLayout layout) {
    const Rect panel = layout.panel;
    const int32_t width = panel.width > 436 ? 412 : panel.width - 24;
    return (Rect){panel.x + (panel.width - width) / 2, panel.y + (panel.height - 148) / 2, width, 148};
}

static Rect release_button(Rect box, uint32_t index) {
    return equal_button((Rect){box.x + 14, box.y + 108, box.width - 28, 27}, 2, index);
}

static Rect selector_box(SuiteLayout layout) {
    if (layout.detail.width < 215 || layout.detail.height < 270)
        return (Rect){layout.panel.x + 10, layout.panel.y + 8, layout.panel.width - 20, layout.panel.height - 18};
    return layout.detail;
}

static Rect fixed_row(Rect box, uint32_t index) {
    const int32_t width = (box.width - 16) / 2;
    return (Rect){box.x + 8 + ((int32_t)index % 2) * width, box.y + 54 + ((int32_t)index / 2) * 26, width - 4, 23};
}

static uint32_t field_list(uint32_t id, uint32_t *fields) {
    if (id == 17 && CheatPanelState.inmate == UINT64_MAX) return 0;
    if ((id == 23 || id == 24) && (catalog_selected_flags() & 64)) return 0;
    uint32_t count = 0;
    if (id == 17) {
        fields[count++] = FieldMode;
        if (CheatPanelState.variant) fields[count++] = FieldNumber;
        fields[count++] = FieldChoice;
    } else {
        if (id == 6) fields[count++] = FieldMode;
        if (id != 6 && !(id == 9 && catalog_selected_kind()) && (id == 18 || native_picker(id) || id == 24 || (id != 19 && options(id, 0).count))) fields[count++] = FieldChoice;
        if ((id == 18 || id == 19) && !(catalog_selected_flags() & 4)) fields[count++] = FieldMode;
        if (id == 13 || id == 14 || (id == 23 && !(catalog_selected_flags() & 96))) fields[count++] = FieldHold;
        if ((suite_inputs(id) & (HasQuantity | HasHours)) && (id != 25 || !CheatPanelState.option))
            fields[count++] = FieldNumber;
    }
    if ((suite_inputs(id) & SelectArea) && id != 17) fields[count++] = FieldScope;
    return count;
}

static uint32_t default_scope(uint32_t id) {
    return CheatAreaScopeAvailable(id, RectangleScope) ? RectangleScope : PointScope;
}

static uint64_t active_needs(uint32_t group) {
    const Choices choices = options(19, group);
    uint64_t mask = 0;
    for (uint32_t i = 0; i < choices.count; ++i) {
        const uint32_t kind = choices.entries[i].value;
        if (read_cheat(19, kind, 0, group) > 0) mask |= UINT64_C(1) << kind;
    }
    return mask;
}

static void refresh_area_preview(void);

static void save_action_draft(void) {
    const uint32_t id = CheatPanelState.action;
    if (!id) return;
    if (id == 17) CheatPanelSession.inmate = CheatPanelState.inmate;
    CheatPanelSession.drafts[id] = (ActionDraft){
        .option = CheatPanelState.option,
        .variant = CheatPanelState.variant, .quantity = CheatPanelState.quantity,
        .scope = CheatPanelState.scope, .security = CheatPanelState.security,
        .flags = DraftInitialized,
    };
}

static void select_action(uint32_t id) {
    save_action_draft();
    CheatPanelState.action = id;
    if (needs_action(id)) CheatPanelSession.needs_tab = (uint8_t)id;
    CheatPanelSession.category_action[CheatPanelState.page] = (uint8_t)id;
    CheatPanelSession.inline_preview = CheatPanelSession.restore_selected = false;
    const ActionDraft draft = CheatPanelSession.drafts[id];
    CheatPanelState.option = CheatPanelState.variant = CheatPanelState.field = CheatPanelState.security = 0;
    CheatPanelState.inmate = UINT64_MAX;
    CheatPanelState.quantity = id == 25 ? 800 : 1;
    CheatPanelState.scope = default_scope(id);
    CheatPanelState.outcome = NoOutcome;
    if (draft.flags & DraftInitialized) {
        if (id == 17) CheatPanelState.inmate = CheatPanelSession.inmate;
        CheatPanelState.option = draft.option;
        CheatPanelState.variant = draft.variant;
        CheatPanelState.quantity = draft.quantity;
        CheatPanelState.scope = draft.scope;
        CheatPanelState.security = draft.security;

        return;
    }
    if (id == 13 || id == 14) {
        const uint32_t group = id - 13;
        CheatPanelState.quantity = CheatPanelState.saved_hours[group];
        CheatPanelState.variant = CheatPanelState.saved_lock[group];
    }
    if (id == 19) {
        CheatPanelState.variant = CheatPanelState.last_need_group;
        CheatPanelState.needs[0] = active_needs(0);
        CheatPanelState.needs[1] = active_needs(1);
    }
    if (id == 18) CheatPanelState.option = (uint32_t)read_cheat(18, 0, 0, 0);
    if (native_picker(id)) {
        uint32_t text[44];
        CheatPanelState.option = (uint32_t)CheatLogisticsChoice(id, -1, 1, text, COUNT(text));
    }
}

static void reset_suite(void) {
    for (uint32_t id = 0; id <= MatureAction; ++id)
        CheatPanelSession.drafts[id].flags = 0;
    CheatPanelSession.needs_tab = 13;
    for (uint32_t group = 0; group < COUNT(categories); ++group)
        CheatPanelSession.category_action[group] = (uint8_t)boundaries[group];
    CheatPanelSession.inline_preview = CheatPanelSession.awaiting_selection = false;
    CheatPanelSession.restore_selected = false;
    CheatPanelSession.inmate = UINT64_MAX;
    search_reset_memory();
    research_ui_reset();
    personnel_ui_reset();
    catalog_reset();
    extended_reset();
    CheatPanelState.saved_hours[0] = CheatPanelState.saved_hours[1] = 1;
    CheatPanelState.inmate = UINT64_MAX;
    select_action(1);
}

static bool is_searchable(uint32_t id) { return native_picker(id) || id == 18 || id == 24; }

static void close_selector(void) {
    appearance_close();
    CheatPanelSession.category_menu = false;
    search_close();
    CheatPanelState.field = NumberIdle;
    CheatPanelState.release_confirm = false;
}

static int32_t list_status(uint32_t id) {
    if (id == 13 || id == 14) return read_cheat(id, 1, 0, 0);
    if (id == 19) return read_cheat(id, 0, 0, 2);
    return read_cheat(id, 0, 0, 0);
}

static void set_outcome(uint32_t id, uint32_t outcome, uint32_t result) {
    CheatPanelState.result_action = id;
    CheatPanelState.outcome = outcome;
    CheatPanelState.result = result;
    CheatPanelState.units = CheatPanelState.skipped = 0;
}

static void record_result(uint32_t id, int32_t result, uint32_t success) {
    set_outcome(id, result < 0 ? Invalid : !result && success == Processed ? Nothing : success,
                result > 0 ? (uint32_t)result : 0);
}

static Choices fixed_options(uint32_t id) { return options(id, CheatPanelState.variant); }

static uint32_t fixed_choice_count(uint32_t id) { return fixed_options(id).count + (id == 17); }

static const Caption *fixed_choice(uint32_t id, uint32_t index) {
    if (id == 17 && !index) return &keep_category;
    return &fixed_options(id).entries[index - (id == 17)].title;
}

static uint32_t mode_count(uint32_t id) { return id == 17 ? COUNT(sentence_modes) : id == 6 ? COUNT(directions) : 2u; }

static const Caption *mode_option(uint32_t id, uint32_t mode) {
    if (id == 6) return &directions[mode].title;
    if (id == 17) return &sentence_modes[mode];
    if (id == 18) return &grades[mode].title;
    return &groups[mode].title;
}

static TextButtons mode_buttons(Rect row, uint32_t id) {
    const uint32_t count = mode_count(id);
    const uint32_t *titles[4];
    for (uint32_t i = 0; i < count; ++i) titles[i] = caption(mode_option(id, i));
    return text_button_layout(row, titles, count, 13);
}

static Rect need_rect(SuiteLayout layout, uint32_t index) {
    Rect row = field_row(layout, 1);
    const uint32_t columns = layout.field_height < 30 ? 4 : 3;
    const int32_t pitch = layout.field_height < 30 ? 16 : 22;
    row.y += 20 + (int32_t)(index / columns) * pitch;
    row.height = pitch - 2;
    if (columns == 4) {
        // The third column contains the longest English name, Environment.
        static const int32_t boundaries[] = {0, 24, 48, 77, 100};
        const uint32_t column = index % columns;
        const int32_t left = row.width * boundaries[column] / 100;
        const int32_t right = row.width * boundaries[column + 1] / 100;
        return (Rect){row.x + left, row.y, right - left - 4, row.height};
    }
    return equal_button(row, columns, index % columns);
}

static Rect need_group_controls(SuiteLayout layout) {
    Rect row = field_row(layout, 1);
    row.height = layout.field_height < 30 ? 15 : 18;
    return row;
}

static TextButtons need_controls_layout(SuiteLayout layout) {
    const uint32_t *titles[] = {caption(&select_all_needs), caption(&clear_need_selection),
        chinese() ? U"20 选，20 已冻结" : U"20 selected, 20 active"};
    return text_button_layout(need_group_controls(layout), titles, COUNT(titles), 11);
}

static bool death_row_conflict(void) {
    return CheatPanelState.security && security[CheatPanelState.security - 1].value == 6 && CheatPanelState.variant != 0;
}

static CheatRequest make_request(uint32_t id) {
    const uint32_t variant = CheatPanelState.variant, option = CheatPanelState.option;
    const Choices fixed = fixed_options(id);
    const uint32_t selected = option < fixed.count ? fixed.entries[option].value : 0;
    CheatRequest request = {id, CheatApply, selected, CheatPanelState.quantity, -1, -1, -1, -1, UINT64_MAX, 0, variant};
    if (suite_inputs(id) & Switch) request.mode = CheatEnable;
    if (id == 6) request.kind = variant<COUNT(directions)?directions[variant].value:0;
    if (native_picker(id)) request.kind = option;
    if (id == 13 || id == 14) {
        request.hours = request.amount;
        request.mode = CheatApply;
    }
    if (id == 17) {
        request.kind = CheatPanelState.security ? security[CheatPanelState.security - 1].value : 0;
        request.flags = 4;
        request.hours = variant;
    }
    if (id == 18) request.kind = option;
    if (id == 23) request.flags = variant != 0;
    if (id == 24) {
        request.kind = option;
        request.mode = option ? CheatApply : CheatEnable;
    }
    if (id == 25 && !selected) request.amount = request.amount / 100 * 60 + request.amount % 100;
    if (id == 4 || id == 9 || id == 10 || id == 12) request.kind = catalog_kind(request.kind);
    if (id == 23 && (catalog_selected_flags() & 32)) request.flags = 0;
    if ((id == 23 || id == 24) && (catalog_selected_flags() & 64)) {
        request.kind = 0;
        request.mode = CheatEnable;
        if (id == 23) request.flags = 1;
    }
    if (id == 24 && (catalog_selected_flags() & 32)) request.mode = CheatApply;
    return request;
}

static bool is_inline_area(uint32_t id) { return id != 17 && (suite_inputs(id) & SelectArea); }

static void refresh_area_preview_at(uint32_t shed_index) {
    const uint32_t id = CheatPanelState.action;
    CheatPanelSession.inline_preview = false;
    if (id>=8 && id<=10) {
        const CheatRequest r=make_request(id);
        farm_cache(id==8?&r:NULL,CheatPanelState.scope);
    }
    if (!is_inline_area(id) || !CheatAreaHasSelection(id, CheatPanelState.scope)) return;
    const CheatRequest request = make_request(id);
    if (native_picker(id) && request.kind == UINT32_MAX) return;
    const int32_t result = CheatAreaPreviewSaved(&request, CheatPanelState.scope);
    CheatPanelSession.inline_preview = result >= 0;
    if((id==9 || id==10) && result>=0) {
        CheatRequest detail=request;
        if(id==9)detail.hours=shed_index;
        farm_cache(&detail,CheatPanelState.scope);
    }
    preview_retry(result==-3);
    if (result == -3) set_outcome(id, SelectionBusy, 0);
    else if(CheatPanelState.outcome==SelectionBusy) set_outcome(id, NoOutcome, 0);
}

static void refresh_area_preview(void) { refresh_area_preview_at(0); }
static void record_area_result(uint32_t id, uint32_t result) {
    set_outcome(id, result ? Processed : Nothing, result);
    CheatPanelState.units = CheatAreaResultUnits();
    CheatPanelState.skipped = CheatAreaResultSkipped();
}

static void set_export_receipt(bool valid,float delta);
static void apply_saved_range(const CheatRequest *request) {
    const uint32_t id = request->id, scope = CheatPanelState.scope;
    if (!CheatPanelSession.inline_preview) {
        refresh_area_preview();
        if (CheatPanelSession.inline_preview) set_outcome(id, ReviewSelection, 0);
        return;
    }
    CheatBalance before,after;
    const bool sale=id==12 && request->kind==30 && read_cheat_balance(&before);
    const int32_t result = CheatAreaApplySaved(request, scope);
    if(id==12) {
        const bool measured=sale && result>0 && read_cheat_balance(&after);
        set_export_receipt(measured,measured?after.current-before.current:0);
    }
    if (result >= 0) {
        record_area_result(id,(uint32_t)result);
        if(id==9 || id==10) farm_cache(request,scope);
    }
    else if (result == -2) {
        /* The service has already replaced its preview with the new target set. */
        if(id==9 || id==10)farm_cache(request,scope);
        set_outcome(id, ReviewSelection, 0);
    } else if (result == -3) {
        CheatPanelSession.inline_preview=false;
        if(id==9 || id==10)farm_cache(NULL,scope);
        set_outcome(id, SelectionBusy, 0);
        preview_retry(true);
    }
    else {
        CheatPanelSession.inline_preview = false;
        record_result(id, result, Processed);
    }
}

static void begin_map_selection(uint32_t id) {
    const uint32_t scope = CheatPanelState.scope;
    CheatRequest request = make_request(id);
    if ((native_picker(id) && request.kind == UINT32_MAX) || !CheatAreaStartSelection(&request, scope)) {
        CheatPanelState.scope = CheatPanelSession.previous_scope;
        record_result(id, -1, Processed);
        return;
    }
    CheatPanelState.pending_scope = scope;
    CheatPanelState.pending_pick = false;
    CheatPanelSession.awaiting_selection = true;
    CheatPanelState.open = false;
}

static void finish_map_selection(uint32_t outcome) {
    if (personnel_ui_selection_complete(outcome)) return;
    const uint32_t id = CheatPanelState.action;
    CheatPanelSession.awaiting_selection = false;
    CheatPanelState.pending_scope = 0;
    CheatPanelState.open = true;
    if (CheatPanelState.pending_pick) {
        CheatPanelState.pending_pick = false;
        if (outcome == 1) {
            CheatPanelState.inmate = CheatPanelSession.inmate = CheatAreaTarget();
            refresh_extended_inmate();
            set_outcome(id, NoOutcome, 0);
        } else set_outcome(id, Cancelled, 0);
        return;
    }
    if (outcome == 4) {
        CheatPanelState.scope = CheatPanelSession.previous_scope;
        refresh_area_preview();
        set_outcome(id, Cancelled, 0);
        return;
    }
    CheatPanelSession.inline_preview = true;
    if (id==9 || id==10) {
        const CheatRequest r=make_request(id);
        farm_cache(&r,CheatPanelState.scope);
    }
    set_outcome(id, NoOutcome, 0);
}

static int32_t toggle_needs(bool enabled, uint32_t group, uint64_t mask) {
    if (!mask) return 0;
    const CheatRequest request = {19, enabled ? CheatEnable : CheatDisable, 0, 0,
                                  -1, -1, -1, -1, mask, 0, 2 + group};
    return RunCheat(&request);
}

static bool needs_group_selected(uint32_t group) {
    return catalog_current_action() != 19 || group == catalog_selected_kind();
}

static void apply_needs(void) {
    int32_t result = 0;
    for (uint32_t group = 0; group < 2; ++group) {
        if (!needs_group_selected(group)) continue;
        const uint64_t old = active_needs(group), selected = CheatPanelState.needs[group];
        const int32_t added = toggle_needs(true, group, selected & ~old);
        const int32_t removed = toggle_needs(false, group, old & ~selected);
        if (added < 0 || removed < 0) { record_result(19, -1, Processed); return; }
        if ((selected ^ old) != 0) ++result;
    }
    record_result(19, result ? list_status(19) : 0, result ? (list_status(19) ? Enabled : Disabled) : Nothing);
}

static void restore_frozen_needs(void) {
    const Byte *const world = current_world();
    if (!world || world != CheatPanelState.world) return;
    const uint64_t frozen[2] = {needs_group_selected(0) ? active_needs(0) : 0,
                                needs_group_selected(1) ? active_needs(1) : 0};
    if (!(frozen[0] | frozen[1])) { record_result(19, 0, Processed); return; }
    for (uint32_t group = 0; group < 2; ++group) {
        if (!needs_group_selected(group)) continue;
        if (world != current_world() || toggle_needs(false, group, frozen[group]) < 0) {
            record_result(19, -1, Disabled);
            return;
        }
        CheatPanelState.needs[group] &= ~frozen[group];
    }
    record_result(19, 0, Disabled);
}

static void toggle_from_list(uint32_t id) {
    const int32_t status = list_status(id);
    const bool active = status > 0 || ((id == 13 || id == 14) && status == -2);
    if (!active && (id == 11 || id == 19 || id == 22)) {
        select_action(id);
        refresh_area_preview();
        return;
    }
    if (id == 19) {
        restore_frozen_needs();
        return;
    }
    CheatRequest request = {id, active ? CheatDisable : CheatEnable, 0, 0,
                            -1, -1, -1, -1, UINT64_MAX, 0, 0};
    if (!active && (id == 13 || id == 14)) {
        request.hours = CheatPanelState.saved_hours[id - 13];
        request.flags = CheatPanelState.saved_lock[id - 13];
        if (!request.hours && !request.flags) { select_action(id); return; }
        request.mode = CheatApply;
    }
    const int32_t result = RunCheat(&request);
    record_result(id, result, active ? Disabled : Enabled);
}

static CheatRequest inmate_release_request(uint32_t mode) {
    return (CheatRequest){17, mode, 0, 0, -1, -1, -1, -1, CheatPanelState.inmate, 0, 2};
}

static void approve_release(void) {
    if (!CheatPanelState.release_confirm) return;
    CheatPanelState.release_confirm = false;
    if (CheatPanelState.world != current_world()) { record_result(17, -1, Processed); return; }
    CheatRequest request = inmate_release_request(CheatPreview);
    if ((CheatPeopleCount(0)>0 ? CheatApplyPeople(&request,0) : RunCheat(&request)) <= 0) { record_result(17, -1, Processed); return; }
    request.mode = CheatApply;
    record_result(17, CheatPeopleCount(0)>0 ? CheatApplyPeople(&request,0) : RunCheat(&request), Processed);
}

#include "classic.inc"
static void set_export_receipt(bool valid,float delta){
    Interaction *s=interactions(valid);
    if(!s)return;
    s->sale_read=valid && delta>=0 && delta<2147483648.0f;
    if(s->sale_read)s->sale_net=(uint32_t)(delta+0.5f);
}
static void apply_action(uint32_t id, bool release) {
    if (id == 19) { apply_needs(); return; }
    CheatRequest request = make_request(id);
    if (id==23 && (catalog_selected_flags()&32)) {
        const int32_t hold=read_cheat(23,0,0,0);
        if(hold<0 || !request.kind) {record_result(id,-1,Processed);return;}
        request.flags=hold!=0;
    }
    if (id == 17) {
        if (release) { request.flags = 2; request.hours = request.kind = 0; }
        else if ((!request.kind && !request.hours) || death_row_conflict()) { record_result(id, -1, Processed); return; }
        if (CheatPanelState.inmate != UINT64_MAX) {
            if (release) {
                const CheatRequest check = inmate_release_request(CheatPreview);
                if ((CheatPeopleCount(0)>0 ? CheatApplyPeople(&check,0) : RunCheat(&check)) > 0) CheatPanelState.release_confirm = true;
                else record_result(id, -1, Processed);
                return;
            }
            request.target = CheatPanelState.inmate;
            record_result(id, RunCheat(&request), Processed);
            return;
        }
    }
    if ((native_picker(id) || id == 18) && request.kind == UINT32_MAX) { record_result(id, -1, Processed); return; }
    if (id == 25 && !request.kind && (CheatPanelState.quantity / 100 > 23 || CheatPanelState.quantity % 100 > 59)) {
        record_result(id, -1, Processed);
        return;
    }
    if (id == 13 || id == 14) {
        if (request.hours > 720u) { record_result(id, -1, Processed); return; }
        CheatPanelState.saved_hours[id - 13] = request.hours;
        CheatPanelState.saved_lock[id - 13] = request.flags;
    }
    if (id == 17) return;
    if (is_inline_area(id)) {
        apply_saved_range(&request);
        return;
    }
    const int32_t result = RunCheat(&request);
    if (id==23 && (catalog_selected_flags()&32)) {
        record_result(id,result,Processed);
        return;
    }
    if (id == 6 && result > 0) {
        synchronize(current_world());
        CheatPanelState.open = true;
        select_action(id);
        CheatPanelState.variant = request.flags;
    }
    if (classic_switch(id)) {
        const int32_t status=classic_read(id);
        if (result<0 || status<=0) record_result(id,-1,Processed);
        else record_result(id,result,Enabled);
        return;
    }
    const bool persistent = (suite_inputs(id) & Switch) && ((id != 13 && id != 14 && id != 23 && id != 24) ||
        ((id == 13 || id == 14) && (request.hours || request.flags)) ||
        (id == 23 && (!request.kind || request.flags)) || (id == 24 && !request.kind));
    record_result(id, result, persistent ? Enabled : Processed);
}

static void choose_inmate(void) {
    if (!ensure_extended() || !personnel_ui_begin_selection(0, 0, PointScope)) {
        record_result(17, -1, Processed);
    }
}

static uint32_t fixed_hit(SuiteLayout layout, int32_t x, int32_t y) {
    const Rect box = selector_box(layout);
    if (!contains(box, x, y) || contains(close_button(box), x, y)) return CloseOptions;
    const uint32_t id = CheatPanelState.action;
    for (uint32_t i = 0; i < fixed_choice_count(id); ++i)
        if (contains(fixed_row(box, i), x, y)) return FixedChoiceHit + i;
    return Blocked;
}

static Rect weather_links(SuiteLayout layout) {
    Rect r=field_row(layout,(catalog_selected_flags()&64)?0:1);
    r.height=22;
    return r;
}
static Rect refresh_box(SuiteLayout layout) {
    Rect r=button_row(layout);int32_t w=chinese()?52:76;
    r.y-=50;r.height=22;r.x+=r.width-w;r.width=w;
    return r;
}

static uint32_t suite_hit(Rect entry, int32_t x, int32_t y) {
    const SuiteLayout layout = suite_layout(entry);
    if (CheatAppearance.open) return appearance_hit(layout, x, y);
    if (CheatPanelState.release_confirm) {
        const Rect box = release_box(layout);
        if (contains(release_button(box, 0), x, y)) return ConfirmRelease;
        if (contains(release_button(box, 1), x, y)) return CancelRelease;
        return Blocked;
    }
    if (search_active()) return search_hit(selector_box(layout), x, y);
    if (CheatPanelState.field == FixedOpen) return fixed_hit(layout, x, y);
    if (!contains(layout.panel, x, y)) return NoHit;
    if (contains((Rect){layout.panel.x + layout.panel.width - 42, layout.panel.y + 8, 32, 28}, x, y)) return ClosePanel;
    if (contains(appearance_button(layout), x, y)) return OpenAppearance;
    const uint32_t navigation = catalog_hit(layout, x, y);
    if (navigation) return navigation;
    if (!catalog_current_action() || !catalog_detail_ready()) return Blocked;
    const uint32_t research = research_ui_hit(layout,x,y);
    if(research) return research;
    const uint32_t people = personnel_ui_hit(layout, x, y);
    if (people) return people;
    const uint32_t grouped = grouped_hit(layout, x, y);
    if (grouped) return grouped;
    const uint32_t extension = extended_hit(layout, x, y);
    if (extension) return extension;
    if (extended_current()) return Blocked;
    const uint32_t id = CheatPanelState.action;
    if (!has_cheat(id) || !contains(layout.detail, x, y)) return Blocked;
    if (needs_action(id)) {
        const Rect tabs = needs_tabs(layout);
        if (contains(equal_button(tabs, 3, 0), x, y)) return NeedsTabHit;
        if (contains(equal_button(tabs, 3, 1), x, y)) return NeedsTabHit + 1;
        if (contains(equal_button(tabs, 3, 2), x, y)) return NeedsFreezeTabHit;
    }
    if (id == 17 && contains(inmate_button(layout), x, y)) return SelectInmate;
    if (id==23) {
        const uint32_t hit=related_hit(weather_links(layout),id,x,y);
        if (hit)return hit;
    }
    if ((id==8 || (is_inline_area(id) && CheatAreaHasSelection(id,CheatPanelState.scope))) &&
        contains(refresh_box(layout),x,y))return ClassicRefresh;
    if(id==9) {
        const uint32_t page=shed_nav_hit(layout,x,y);
        if(page!=NoHit)return page;
    }
    const Rect footer = button_row(layout);
    if (contains(footer,x,y)) {
        const ClassicFooter actions=classic_footer(id,classic_read(id));
        if (contains(actions.split?equal_button(footer,2,0):footer,x,y)) return actions.first;
        return actions.split && contains(equal_button(footer,2,1),x,y)?actions.second:Blocked;
    }
    if (id == 19) {
        const TextButtons controls = need_controls_layout(layout);
        if (contains(controls.boxes[0], x, y)) return SelectAllNeeds;
        if (contains(controls.boxes[1], x, y)) return ClearNeedSelection;
        const Choices choices = options(19, CheatPanelState.variant);
        for (uint32_t n = 0; n < choices.count; ++n)
            if (contains(need_rect(layout, n), x, y)) return NeedHit + n;
    }

    uint32_t fields[4];
    const uint32_t count = field_list(id, fields);
    for (uint32_t n = 0; n < count; ++n) {
        const Rect value = suite_field_value(layout, field_row(layout, n), fields[n]);
        if (!contains(value, x, y)) continue;
        switch (fields[n]) {
            case FieldChoice: return is_searchable(id) ? OpenSearch : OpenOptions;
            case FieldNumber:
                return contains(numeric_field_rect(value, suite_number_unit(id)), x, y) ? SetNumber : NumberUnit;
            case FieldHold: return ToggleHold;
            case FieldMode: {
                const TextButtons modes = mode_buttons(value, id);
                for (uint32_t index = 0; index < mode_count(id); ++index)
                    if (contains(modes.boxes[index], x, y)) return ModeHit + index;
                break;
            }
            case FieldScope: {
                const TextButtons scopes = scope_buttons(value, 13);
                for (uint32_t index = 0; index < COUNT(scope_labels); ++index)
                    if (contains(scopes.boxes[index], x, y) && CheatAreaScopeAvailable(id, index + 1))
                        return ScopeHit + index;
                break;
            }
        }
    }
    return Blocked;
}

static void suite_activate(uint32_t hit) {
    enabled_invalidate();
    const uint32_t id = CheatPanelState.action;
    const SuiteLayout layout = suite_layout(entry_box());
    if (hit!=SuiteExecute && hit!=Blocked) clear_classic_confirm();
    if(id==9 && (hit==ShedPrevious || hit==ShedNext || hit==ClassicRefresh)) { shed_navigate(hit);return; }
    if (hit==ClassicRefresh) { set_outcome(id,NoOutcome,0);refresh_area_preview();return; }
    if (hit==ClassicCancel) { set_outcome(id,Cancelled,0); return; }
    personnel_blur(hit);
    if (activate_appearance(hit)) return;
    if (catalog_activate(hit)) return;
    if (research_ui_activate(hit)) return;
    if (personnel_ui_activate(hit)) return;
    if (grouped_activate(hit)) return;
    if (hit == ToggleCategoryMenu) {
        CheatPanelSession.category_menu = !CheatPanelSession.category_menu;
        return;
    }
    if (hit == PreviousCategory)
        hit = CategoryHit + (CheatPanelState.page + COUNT(categories) - 1) % COUNT(categories);
    if (hit == NextCategory) hit = CategoryHit + (CheatPanelState.page + 1) % COUNT(categories);
    if (search_active()) {
        const uint32_t previous = CheatPanelState.option;
        search_activate(selector_box(layout), hit);
        if (previous != CheatPanelState.option) refresh_area_preview();
        return;
    }
    CheatPanelState.field = NumberIdle;
    if (activate_extended(layout, hit)) return;
    if (hit >= CategoryHit && hit < CategoryHit + COUNT(categories)) {
        CheatPanelSession.category_menu = false;
        CheatPanelState.page = hit - CategoryHit;
        select_action(CheatPanelSession.category_action[CheatPanelState.page]);
        refresh_area_preview();
        const uint32_t active_extension = extended_current();
        if (active_extension) enter_extended(active_extension);
    } else if (hit > ActionHit && hit <= ActionHit + COUNT(actions)) {
        select_action(hit - ActionHit);
        refresh_area_preview();
        const uint32_t active_extension = extended_current();
        if (active_extension) enter_extended(active_extension);
    } else if (hit > StatusHit && hit <= StatusHit + COUNT(actions)) {
        toggle_from_list(hit - StatusHit);
    } else if (hit >= ScopeHit && hit < ScopeHit + COUNT(scope_labels)) {
        CheatPanelSession.previous_scope = (uint8_t)CheatPanelState.scope;
        CheatPanelState.scope = hit - ScopeHit + 1;
        CheatPanelState.outcome = NoOutcome;
        if (CheatPanelState.scope != WholeScope) begin_map_selection(id);
        else refresh_area_preview();
    } else if (hit >= FixedChoiceHit && hit < FixedChoiceHit + fixed_choice_count(id)) {
        if (id == 17) CheatPanelState.security = hit - FixedChoiceHit;
        else CheatPanelState.option = hit - FixedChoiceHit;
        CheatPanelState.outcome = NoOutcome;
        refresh_area_preview();
    } else if (hit >= ModeHit && hit < ModeHit + mode_count(id)) {
        CheatPanelState.variant = hit - ModeHit;
        if (id == 19) CheatPanelState.last_need_group = CheatPanelState.variant;
        CheatPanelState.outcome = NoOutcome;
    } else if (hit == NeedsTabHit || hit == NeedsTabHit + 1 || hit == NeedsFreezeTabHit) {
        const uint32_t next = hit == NeedsFreezeTabHit ? 19 : 13 + hit - NeedsTabHit;
        if (has_cheat(next)) select_action(next);
    } else if (id == 19 && hit >= NeedHit && hit < NeedsFreezeTabHit) {
        const uint32_t group = CheatPanelState.variant;
        const Choices choices = options(id, group);
        if (hit - NeedHit < choices.count) CheatPanelState.needs[group] ^= UINT64_C(1) << choices.entries[hit - NeedHit].value;
        CheatPanelState.outcome = NoOutcome;
    } else {
        switch (hit) {
            case SelectAllNeeds: case ClearNeedSelection: {
                const uint32_t group = CheatPanelState.variant;
                const Choices choices = options(19, group);
                uint64_t selected = 0;
                if (hit == SelectAllNeeds)
                    for (uint32_t i = 0; i < choices.count; ++i)
                        if (read_cheat(19, choices.entries[i].value, 0, group) >= 0)
                            selected |= UINT64_C(1) << choices.entries[i].value;
                CheatPanelState.needs[group] = selected;
                CheatPanelState.outcome = NoOutcome;
                break;
            }
            case ResetEntry:
                set_outcome(id, restore_cheat_dock() ? EntryReset : EntryResetFailed, 0);
                break;
            case OpenSearch: search_open(selector_box(layout), id); break;
            case OpenOptions: CheatPanelState.field = FixedOpen; break;
            case SetNumber: {
                Interaction *state=interactions(true);
                if(state){state->old_number=CheatPanelState.quantity;state->number_saved=true;}
                CheatPanelState.field = NumberReplace; break;
            }
            case ToggleHold: CheatPanelState.variant ^= 1; break;
            case SelectInmate: choose_inmate(); break;
            case ConfirmRelease: approve_release(); break;
            case CancelRelease: CheatPanelState.release_confirm = false; break;
            case ReleaseInmate: apply_action(id,true); break;
            case SuiteExecute:
                if (!classic_problem(id) && (!(classic_switch(id)||id==11) || classic_read(id)==0) && accept_classic(id)) {
                    apply_action(id,false);
                    receipt_result();
                }
                break;
            case SuiteDisable:
                if (is_inline_area(id)) {
                    CheatRequest r;
                    if (!selected_rule(&r)) { record_result(id,-1,Processed);break; }
                    const int32_t before=RunCheat(&r);
                    if (before<=0) { record_result(id,before,Processed); break; }
                    r.mode=CheatDisable;
                    const int32_t result=RunCheat(&r);
                    refresh_area_preview();
                    if (result<0 || classic_read(id)!=0) record_result(id,-1,Processed);
                    else record_result(id,result,Disabled);
                } else if (id==19) restore_frozen_needs();
                else if (classic_switch(id) && classic_read(id)>0) {
                    CheatRequest r=make_request(id);
                    r.mode=CheatDisable;
                    const int32_t result=RunCheat(&r);
                    if (result<0 || classic_read(id)!=0) record_result(id,-1,Processed);
                    else record_result(id,result,Disabled);
                }
                receipt_result();
                break;
        }
    }
}

static bool suite_keys(void) {
    if (catalog_query_focused()) return true;
    if (CheatAppearance.open) return appearance_keys();
    if (CheatPanelSession.category_menu && KeysPressed[0x1b]) {
        CheatPanelSession.category_menu = false;
        return true;
    }
    if (CheatPanelState.release_confirm) {
        if (KeysPressed[0x1b]) CheatPanelState.release_confirm = false;
        else if (KeysPressed[0x0d]) approve_release();
        else return false;
        return true;
    }
    if (search_active()) {
        const uint32_t previous = CheatPanelState.option;
        const bool handled = search_keys();
        if (previous != CheatPanelState.option) refresh_area_preview();
        return handled;
    }
    if (extended_list_focused()) return true;
    if (KeysPressed[0x1b] && classic_confirming(CheatPanelState.action)) {
        clear_classic_confirm();set_outcome(CheatPanelState.action,Cancelled,0);return true;
    }
    if (KeysPressed[0x1b] && extended_cancel_confirmation()) return true;
    if (catalog_nav_keys()) return true;
    if (!catalog_current_action() || !catalog_detail_ready()) {
        if (KeysPressed[0x1b]) { activate(ClosePanel); return true; }
        return false;
    }
    if (personnel_ui_keys()) return true;
    if (grouped_keys()) return true;
    if (extended_keys()) return true;
    const uint32_t field = CheatPanelState.field;
    if (KeysPressed[0x1b]) {
        if (field) {
            CheatPanelState.field = NumberIdle;
            if (field == NumberEditing) {
                Interaction *state=interactions(false);
                if (state && state->number_saved) CheatPanelState.quantity=state->old_number;
                refresh_area_preview();
            }
        }
        else activate(ClosePanel);
        return true;
    }
    if (field != NumberEditing && field != NumberReplace) return false;
    if (KeysPressed[0x0d]) {
        CheatPanelState.field = NumberIdle;
        refresh_area_preview();
        return true;
    }
    uint32_t value = CheatPanelState.quantity;
    if (KeysPressed[0x2e]) value = 0;
    else if (KeysPressed[0x08]) value /= 10;
    else {
        uint32_t digit = 0;
        while (digit < 10 && !KeysPressed['0' + digit] && !KeysPressed[0x60 + digit]) ++digit;
        if (digit == 10) return false;
        if (field == NumberReplace) value = digit;
        else if (value <= 9999) value = value * 10 + digit;
    }
    CheatPanelState.field = NumberEditing;
    CheatPanelState.quantity = value;
    CheatPanelState.outcome = NoOutcome;
    refresh_area_preview();
    return true;
}

static void frame_surface(Rect box) {
    quad((Rect){box.x + 3, box.y + 4, box.width, box.height}, 0xa0000000u);
    quad(box, Edge);
    quad((Rect){box.x + 1, box.y + 1, box.width - 2, box.height - 2}, Surface);
}

static uint32_t fitting_prefix(const uint32_t *text, uint32_t length, float width, int32_t size) {
    uint32_t first = 0, last = length;
    while (first < last) {
        const uint32_t next = first + (last - first + 1) / 2;
        if (text_width(text, next, (float)size) <= width) first = next;
        else last = next - 1;
    }
    return first;
}

static void draw_measured_line(Rect box, const uint32_t *text, float width, uint32_t ink, int32_t size, bool left) {
    // The native renderer takes the string's center. Offset by its own measured width.
    const float x = (float)box.x + (left ? 5.0f + width * 0.5f : (float)box.width * 0.5f);
    label(text, x, (float)(box.y + (box.height - size) / 2), ink, (float)size);
}

static void draw_label_line(Rect box, const uint32_t *text, uint32_t length, float width,
                            uint32_t ink, int32_t size, bool left) {
    const float limit = (float)(box.width - 10);
    if (width <= limit) {
        draw_measured_line(box, text, width, ink, size, left);
        return;
    }
    const float ellipsis = text_width(U"…", 1, (float)size);
    if (limit < ellipsis) return;
    uint32_t line[100];
    const uint32_t cap = COUNT(line) - 2;
    const uint32_t clipped = fitting_prefix(text, length < cap ? length : cap, limit - ellipsis, size);
    for (uint32_t i = 0; i < clipped; ++i) line[i] = text[i];
    line[clipped] = U'…';
    line[clipped + 1] = 0;
    draw_measured_line(box, line, text_width(line, clipped + 1, (float)size), ink, size, left);
}

static bool draw_wrapped_label(Rect box, const uint32_t *text, uint32_t length, uint32_t ink,
                               int32_t size, bool left) {
    uint32_t first[100];
    if (length < 2 || length >= COUNT(first) || box.height < 2 * size + 1) return false;
    const float limit = (float)(box.width - 10);
    uint32_t boundary = fitting_prefix(text, length - 1, limit, size);
    if (!chinese())
        while (boundary && text[boundary] != ' ') --boundary;
    if (!boundary) return false;
    const uint32_t rest = boundary + (text[boundary] == ' ');
    if (rest >= length) return false;
    const float last_width = text_width(text + rest, length - rest, (float)size);
    if (last_width > limit) return false;
    for (uint32_t i = 0; i < boundary; ++i) first[i] = text[i];
    first[boundary] = 0;
    const int32_t half = box.height / 2;
    draw_measured_line((Rect){box.x, box.y, box.width, half}, first,
                       text_width(first, boundary, (float)size), ink, size, left);
    draw_measured_line((Rect){box.x, box.y + half, box.width, box.height - half},
                       text + rest, last_width, ink, size, left);
    return true;
}

static void offer_text_tooltip(Rect box, const uint32_t *text, uint32_t length, int32_t size) {
    if (!contains(box, READ(int32_t, Input, 0x154), READ(int32_t, Input, 0x158))) return;
    TextTooltip *tip = catalog_tooltip();
    if (!tip) return;
    const uint32_t count = length < COUNT(tip->title) ? length : COUNT(tip->title) - 1;
    for (uint32_t i = 0; i < count; ++i) tip->title[i] = text[i];
    tip->title[count] = 0;
    tip->source = box;
    tip->size = size;
}

static void draw_text_tooltip(void) {
    const TextTooltip *tip = catalog_tooltip();
    if (!tip || !tip->title[0]) return;
    const int32_t view = READ(int32_t, Viewport, 0x20), height = READ(int32_t, Viewport, 0x24);
    const int32_t size = tip->size, pitch = size + 5;
    const uint32_t length = text_length(tip->title);
    const int32_t width = dock_min(view - 20, (int32_t)text_width(tip->title, length, (float)size) + 18);
    if (width < 24) return;
    uint32_t start[5], end[5], lines = 0, at = 0;
    while (at < length && lines < COUNT(start)) {
        uint32_t count = fitting_prefix(tip->title + at, length - at, (float)(width - 16), size);
        if (!count) return;
        if (!chinese() && at + count < length) {
            uint32_t word = count;
            while (word > 0 && tip->title[at + word] != ' ') --word;
            if (word) count = word;
        }
        start[lines] = at;
        end[lines++] = at + count;
        at += count;
        while (tip->title[at] == ' ') ++at;
    }
    const int32_t box_height = 8 + (int32_t)lines * pitch;
    const int32_t below = tip->source.y + tip->source.height + 5;
    const Rect box = {dock_clamp(tip->source.x, 6, view - width - 8),
        dock_clamp(below + box_height <= height - 8 ? below : tip->source.y - box_height - 5,
                   6, height - box_height - 8), width, box_height};
    frame_surface(box);
    for (uint32_t row = 0; row < lines; ++row) {
        uint32_t line[COUNT(tip->title)];
        const uint32_t count = end[row] - start[row];
        for (uint32_t i = 0; i < count; ++i) line[i] = tip->title[start[row] + i];
        line[count] = 0;
        draw_measured_line((Rect){box.x + 3, box.y + 4 + (int32_t)row * pitch, width - 6, pitch},
                           line, text_width(line, count, (float)size), Ink, size, true);
    }
}

static void fit_label(Rect box, const uint32_t *text, uint32_t ink, int32_t size, bool left) {
    if (box.width <= 10 || box.height <= 0 || !text[0]) return;
    size = appearance_size(size, box.height);
    const uint32_t length = text_length(text);
    const float limit = (float)(box.width - 10);
    const float natural = text_width(text, length, (float)size);
    if (natural > limit) {
        if (draw_wrapped_label(box, text, length, ink, size, left)) return;
        /* Only overflowing labels adapt. Preserve the full-size hover text,
         * never expand a control's hit box, and remeasure before painting.
         * Prefer a modest single-line fit over tiny captions or ellipses. */
        offer_text_tooltip(box, text, length, size);
        const int32_t minimum = 11;
        if (size > minimum) {
            const int32_t single = (int32_t)((float)size * limit / natural);
            if (single >= minimum) {
                const float width = text_width(text, length, (float)single);
                if (width <= limit) {
                    draw_measured_line(box, text, width, ink, single, left);
                    return;
                }
            }
            const int32_t two = dock_min(size - 1, (box.height - 1) / 2);
            if (two >= minimum && single * 2 + 1 >= minimum) {
                if (draw_wrapped_label(box, text, length, ink, two, left)) return;
                if (two > minimum && draw_wrapped_label(box, text, length, ink, minimum, left)) return;
            }
        }
    }
    draw_label_line(box, text, length, natural, ink, size, left);
}

static void draw_native_check(Rect row, bool checked) {
    const int32_t size = dock_min(18, row.height - 4);
    const Rect box = {row.x + 4, row.y + (row.height - size) / 2, size, size};
    quad(box, Ink);
    quad((Rect){box.x + 2, box.y + 2, size - 4, size - 4}, Shade);
    if (!checked) return;
    const int32_t x = box.x + 3, y = box.y + size / 2;
    for (int32_t i = 0; i < 4; ++i) quad((Rect){x + i, y + i, 2, 2}, GoodInk);
    for (int32_t i = 0; i < size - 8; ++i) quad((Rect){x + 3 + i, y + 3 - i, 2, 2}, GoodInk);
}

static void surface_button(Rect box, const uint32_t *text, bool active, bool enabled, bool left, int32_t size) {
    const bool hover = enabled && contains(box, READ(int32_t, Input, 0x154), READ(int32_t, Input, 0x158));
    const uint32_t paint = active ? Selected : hover ? Hovered : Shade;
    quad(box, paint);
    if (active) quad((Rect){box.x, box.y, 2, box.height}, AccentInk);
    fit_label(box, text, enabled ? Ink : MutedInk, size, left);
}

static Rect numeric_field_rect(Rect base, const uint32_t *unit) {
    if (!unit || !unit[0]) return base;
    const int32_t unit_width = (int32_t)text_width(unit, text_length(unit), (float)appearance_size(12, base.height)) + 13;
    base.width -= dock_min(unit_width, base.width / 3);
    return base;
}

static void draw_numeric_field(Rect base, const uint32_t *text, const uint32_t *unit, bool editing, bool enabled) {
    const Rect input = numeric_field_rect(base, unit);
    surface_button(input, text, editing, enabled, true, 14);
    if (input.width < base.width) {
        const Rect suffix = {input.x + input.width, base.y, base.width - input.width, base.height};
        fit_label(suffix, unit, MutedInk, 12, true);
    }
}

#include "appearance_menu.inc"

static void draw_category_icon(int32_t x, int32_t y, uint32_t category, uint32_t ink) {
    switch (category) {
        case 0:
            for (int32_t row = 0; row < 3; ++row) {
                const int32_t seam = row == 1 ? 8 : 5;
                quad((Rect){x, y + row * 5, seam, 4}, ink);
                quad((Rect){x + seam + 1, y + row * 5, 13 - seam, 4}, ink);
            }
            break;
        case 1:
            quad((Rect){x, y + 1, 14, 2}, ink);
            quad((Rect){x, y + 11, 14, 2}, ink);
            quad((Rect){x, y + 3, 2, 8}, ink);
            quad((Rect){x + 12, y + 3, 2, 8}, ink);
            quad((Rect){x + 2, y + 5, 10, 1}, ink);
            quad((Rect){x + 6, y + 3, 2, 6}, ink);
            break;
        case 2:
            quad((Rect){x + 5, y, 4, 6}, ink);
            quad((Rect){x + 4, y + 1, 6, 4}, ink);
            quad((Rect){x + 3, y + 8, 8, 2}, ink);
            quad((Rect){x + 1, y + 10, 12, 4}, ink);
            break;
        case 3:
            quad((Rect){x + 3, y, 8, 2}, ink);
            quad((Rect){x + 3, y + 12, 8, 2}, ink);
            quad((Rect){x, y + 3, 2, 8}, ink);
            quad((Rect){x + 12, y + 3, 2, 8}, ink);
            for (int32_t corner_x = 1; corner_x <= 11; corner_x += 10) {
                quad((Rect){x + corner_x, y + 1, 2, 2}, ink);
                quad((Rect){x + corner_x, y + 11, 2, 2}, ink);
            }
            quad((Rect){x + 6, y + 3, 2, 5}, ink);
            quad((Rect){x + 7, y + 6, 4, 2}, ink);
            break;
    }
}

static void draw_tab(SuiteLayout layout, uint32_t index, bool active) {
    const Rect box = tab_rect(layout, index);
    const int32_t size = layout.tab_font;
    const int32_t icon_x = box.x + TabPadding;
    surface_button(box, U"", active, true, false, size);
    draw_category_icon(icon_x, box.y + (TabHeight - TabIconSize) / 2, index, active ? AccentInk : MutedInk);
    const float text_x = (float)(icon_x + TabIconSize + TabGap) + layout.tab_text_width[index] * 0.5f;
    label(caption(&categories[index]), text_x, (float)(box.y + (TabHeight - size) / 2), Ink, (float)size);
}

static void result_summary(uint32_t *text, uint32_t id, bool preview, uint32_t targets, uint32_t units, uint32_t skipped) {
    uint32_t *out = text;
    if (id==12 && catalog_selected_kind()==30) {
        const bool zh=chinese();
        const Interaction *s=interactions(false);
        copy_text(&out,preview?(zh?U"待售 ":U"Eligible "):(zh?U"已出售 ":U"Sold "));
        copy_count(&out,targets);
        copy_text(&out,preview?(zh?U"  预估原价 $":U"  Est. base $"):(zh?U"  原价 $":U"  Base $"));
        copy_count(&out,units);
        if(!preview && s && s->sale_read) {
            copy_text(&out,zh?U"  余额增加 $":U"  Net +$");copy_count(&out,s->sale_net);
        }
        if(skipped){copy_text(&out,zh?U"  跳过 ":U"  Skipped ");copy_count(&out,skipped);}
        *out=0;return;
    }
    if (id == 10) {
        if (chinese()) {
            copy_text(&out, preview ? U"可启动 " : U"已启动 ");
            copy_count(&out, targets);
            copy_text(&out, U" 台设备");
        } else {
            copy_count(&out, targets);
            copy_text(&out, preview ? U" devices ready to start" : U" devices started");
        }
        const Byte *world=current_world();
        if (!preview && world && READ(float,world,0x88)==0.0f)
            copy_text(&out,chinese()?U"；恢复运行后完成周期":U"; resume to finish cycle");
        if(skipped) {
            copy_text(&out,chinese()?U"；跳过 ":U"; skipped ");
            copy_count(&out,skipped);
        }
        *out=0;
        return;
    }
    if (chinese()) {
        copy_text(&out, preview ? U"将处理 " : U"已处理 ");
        copy_count(&out, targets);
        copy_text(&out, U" 个目标");
        if (units && (id == 12 || units != targets)) {
            copy_text(&out, id == 12 ? U"，出口收入 $" : U"，共 ");
            copy_count(&out, units);
            if (id != 12) copy_text(&out, U" 份");
        }
        if (skipped) { copy_text(&out, U"，略过 "); copy_count(&out, skipped); }
    } else {
        copy_count(&out, targets);
        copy_text(&out, preview ? U" targets eligible" : U" targets processed");
        if (units && (id == 12 || units != targets)) {
            copy_text(&out, id == 12 ? U" · export value $" : U" · ");
            copy_count(&out, units);
            if (id != 12) copy_text(&out, U" units");
        }
        if (skipped) { copy_text(&out, U" · "); copy_count(&out, skipped); copy_text(&out, U" skipped"); }
    }
    *out = 0;
}

static void draw_result(Rect box) {
    uint32_t text[90];
    const uint32_t id = CheatPanelState.result_action, count = CheatPanelState.result;
    const uint32_t outcome = CheatPanelState.outcome;
    const uint32_t *message;
    uint32_t ink = MutedInk;
    if (outcome == NoOutcome) return;
    if (outcome == Invalid) { message = caption(&failed_hint); ink = WarningInk; }
    else if (outcome == EntryReset) message = caption(&reset_entry_done);
    else if (outcome == EntryResetFailed) { message = caption(&reset_entry_failed); ink = WarningInk; }
    else if (outcome == SelectionBusy) {
        message = chinese() ? U"监狱暂时忙碌，请稍后再试。" : U"Prison is busy. Try again shortly.";
        ink = WarningInk;
    } else if (outcome == ReviewSelection) {
        message = chinese() ? U"请核对最新预览，再点应用。" : U"Check the updated preview, then Apply.";
        ink = WarningInk;
    }
    else if (outcome == Nothing) message = chinese() ? U"没有符合条件的目标或无需更改" : U"No eligible targets or changes";
    else if (outcome == Cancelled) message = chinese() ? U"已取消，监狱数据未更改" : U"Cancelled. Nothing changed.";
    else {
        message = text;
        ink = GoodInk;
        uint32_t *out = text;
        if (outcome == Enabled || outcome == Disabled) {
            if (id) {
                copy_text(&out, catalog_title(id, caption(&actions[id - 1].title)));
                copy_text(&out, U"  ·  ");
            }
            copy_text(&out, chinese() ? (outcome == Enabled ? U"已开启" : U"已关闭") : (outcome == Enabled ? U"Enabled" : U"Off"));
            *out = 0;
        } else if (outcome == FundsAdded || outcome == FundsRemoved) {
            copy_text(&out, outcome == FundsAdded ? (chinese() ? U"已增加资金  " : U"Funds added  ") :
                      (chinese() ? U"已减少资金  " : U"Funds removed  "));
            copy_count(&out, count);
            *out = 0;
        } else if (id == 26 || id == 2 || id == 15 || id == 16) {
            if (chinese()) copy_text(&out, id == 26 ? U"已催熟 " : id == 2 ? U"已修复 " : id == 15 ? U"已招聘 " : U"已接收 ");
            else copy_text(&out, id == 26 ? U"Plants ripened  " : id == 2 ? U"Facilities repaired  " : id == 15 ? U"Staff hired  " : U"Prisoners received  ");
            copy_count(&out, count);
            if (CheatPanelState.skipped) {
                copy_text(&out, chinese() ? U"，略过 " : U" · skipped ");
                copy_count(&out, CheatPanelState.skipped);
            }
            *out = 0;
        } else result_summary(text, id, false, count, CheatPanelState.units, CheatPanelState.skipped);
    }
    fit_label(box, message, ink, 13, true);
}

static int32_t inmate_preview(uint32_t *text, uint32_t capacity, uint64_t handle, uint32_t *name_length) {
    if (capacity < 72 || handle == UINT64_MAX) return -1;
    CheatRequest request = {17, CheatRead, 0, 0, -1, -1, -1, -1, handle, 0, 0};
    const int32_t category = RunCheat(&request);
    if (category < 0) return -1;
    uint32_t length = CheatInmateCaption(handle, text, 25);
    if (!length || length > 24) {
        uint32_t *name = text;
        copy_text(&name, chinese() ? U"囚犯 #" : U"Prisoner #");
        copy_count(&name, (uint32_t)handle);
        length = (uint32_t)(name - text);
    }
    if (name_length) *name_length = length;
    uint32_t *out = text + length;
    const Caption *category_title = NULL;
    for (uint32_t i = 0; i < COUNT(security); ++i)
        if ((int32_t)security[i].value == category) category_title = &security[i].title;
    if (category_title) { copy_text(&out, U"  ·  "); copy_text(&out, caption(category_title)); }
    request.amount = 1;
    const int32_t remaining = RunCheat(&request);
    if (remaining >= 0) {
        copy_text(&out, chinese() ? U"  ·  剩余 " : U"  ·  ");
        copy_count(&out, (uint32_t)remaining / 100);
        *out++ = '.';
        *out++ = '0' + (uint32_t)remaining / 10 % 10;
        *out++ = '0' + (uint32_t)remaining % 10;
        copy_text(&out, chinese() ? U" 年" : U" years remaining");
    }
    *out = 0;
    return category;
}

static const uint32_t *describe_field(uint32_t id, uint32_t kind) {
    if (kind == FieldScope) return chinese() ? U"范围" : U"Scope";
    if (kind == FieldMode) {
        if (id == 6) return chinese() ? U"方向" : U"Direction";
        if (id == 17) return chinese() ? U"刑期调整" : U"Sentence";
        if (id == 19) return chinese() ? U"人员" : U"Group";
        return chinese() ? U"结算方式" : U"Grading";
    }
    if (kind == FieldHold) return chinese() ? U"持续" : U"Duration";
    if (kind == FieldNumber) {
        if (id == 13 || id == 14) return chinese() ? U"持续时间" : U"Duration";
        if (id == 17) return chinese() ? U"调整刑期" : U"Change";
        if (id == 25) return chinese() ? U"指定时刻" : U"Time";
        return chinese() ? U"数量" : U"Quantity";
    }
    switch (id) {
        case 9: return chinese() ? U"通用种子" : U"Seed list";
        case 15: return chinese() ? U"岗位" : U"Role";
        case 16: case 17: return chinese() ? U"安保类别" : U"Security";
        case 18: return chinese() ? U"课程" : U"Course";
        case 22: return chinese() ? U"门禁模式" : U"Door mode";
        case 23: return chinese() ? U"天气" : U"Weather";
        case 24: return chinese() ? U"事件" : U"Event";
        case 25: return chinese() ? U"目标时刻" : U"Go to";
        default: return chinese() ? U"物品" : U"Item";
    }
}

static const uint32_t *selected_option(uint32_t id, uint32_t *text, uint32_t capacity) {
    const uint32_t option = CheatPanelState.option;
    if (id == 17) return caption(fixed_choice(id, CheatPanelState.security));
    if (native_picker(id)) {
        if (CheatLogisticsChoice(id, (int32_t)option, 0, text, capacity) >= 0) return text;
    } else if (id == 18 && option != UINT32_MAX) {
        uint32_t *out = copy_course_name(text, capacity - 14, (int32_t)option);
        if (out != text) {
            copy_text(&out, U"  #");
            copy_count(&out, option);
            *out = 0;
            return text;
        }
    } else if (id == 24) {
        if (option) return event_caption(text, capacity, CheatEventName(option));
        return chinese() ? U"暂停随机事件" : U"Pause random events";
    } else if (option < fixed_choice_count(id)) return caption(fixed_choice(id, option));
    return chinese() ? U"暂无可选项目" : U"None available";
}

static void draw_field(SuiteLayout layout, uint32_t id, uint32_t kind, uint32_t index) {
    const Rect row = field_row(layout, index), value = suite_field_value(layout, row, kind);
    if (value.x > row.x)
        fit_label((Rect){row.x, row.y, value.x - row.x, row.height}, describe_field(id, kind), MutedInk, 13, true);
    else if (value.y > row.y)
        fit_label((Rect){row.x, row.y, row.width, value.y - row.y}, describe_field(id, kind), MutedInk, 13, true);
    if (kind == FieldScope || kind == FieldMode) {
        const uint32_t count = kind == FieldScope ? 3 : mode_count(id);
        const TextButtons buttons = kind == FieldScope ? scope_buttons(value, 13) : mode_buttons(value, id);
        for (uint32_t i = 0; i < count; ++i) {
            const bool available = kind != FieldScope || CheatAreaScopeAvailable(id, i + 1);
            const bool selected = kind == FieldScope ? CheatPanelState.scope == i + 1 &&
                CheatAreaHasSelection(id,i+1) : CheatPanelState.variant == i;
            const Caption *title = kind == FieldScope ? &scope_labels[i] : mode_option(id, i);
            surface_button(buttons.boxes[i], caption(title), selected, available, false, buttons.font);
        }
        return;
    }
    if (kind == FieldHold) {
        const bool active = CheatPanelState.variant != 0;
        surface_button(value, U"", active, true, true, 13);
        draw_native_check(value, active);
        fit_label((Rect){value.x + 26, value.y, value.width - 26, value.height},
                  caption(&hold_labels[id == 23]), Ink, 13, true);
        return;
    }
    uint32_t text[70], *out = text;
    const bool focused = CheatPanelState.field == NumberEditing || CheatPanelState.field == NumberReplace;
    if (kind == FieldNumber) {
        const uint32_t amount = CheatPanelState.quantity;
        if (id == 25 && amount <= 9999) {
            const uint32_t hours = amount / 100, minutes = amount % 100;
            *out++ = '0' + hours / 10;
            *out++ = '0' + hours % 10;
            *out++ = '0' + minutes / 10;
            *out++ = '0' + minutes % 10;
        } else copy_count(&out, amount);
        *out = 0;
        draw_numeric_field(value, text, suite_number_unit(id), focused, true);
    } else {
        const uint32_t *title = selected_option(id, text, COUNT(text));
        Rect label_box = value;
        label_box.width -= 21;
        surface_button(value, U"", false, true, true, 13);
        fit_label(label_box, title, Ink, 13, true);
        const int32_t x = value.x + value.width - 11, y = value.y + (value.height - 5) / 2;
        for (int32_t row = 0; row < 5; ++row)
            quad((Rect){x - 4 + row, y + row, 9 - 2 * row, 1}, AccentInk);
    }
}

static void draw_need_checklist(SuiteLayout layout) {
    const uint32_t group = CheatPanelState.variant;
    const Choices choices = options(19, group);
    const TextButtons controls = need_controls_layout(layout);
    const uint64_t frozen = active_needs(group);
    uint32_t selected_count = 0, frozen_count = 0;
    for (uint32_t i = 0; i < choices.count; ++i) {
        const uint64_t bit = UINT64_C(1) << choices.entries[i].value;
        const bool active = (CheatPanelState.needs[group] & bit) != 0;
        selected_count += active;
        frozen_count += (frozen & bit) != 0;
        const Rect box = need_rect(layout, i);
        surface_button(box, caption(&choices.entries[i].title), active, true, true, layout.field_height < 30 ? 10 : 12);
    }
    surface_button(controls.boxes[0], caption(&select_all_needs), false, true, false, controls.font);
    surface_button(controls.boxes[1], caption(&clear_need_selection), false, true, false, controls.font);
    uint32_t selected[40], *out = selected;
    copy_count(&out, selected_count);
    copy_text(&out, chinese() ? U" 选，" : U" selected, ");
    copy_count(&out, frozen_count);
    copy_text(&out, chinese() ? U" 已冻结" : U" active");
    *out = 0;
    fit_label(controls.boxes[2], selected, AccentInk, controls.font, false);
}

static void draw_static_picker(SuiteLayout layout, uint32_t id) {
    const Rect box = selector_box(layout);
    frame_surface(box);
    fit_label((Rect){box.x + 7, box.y + 6, box.width - 70, 25}, describe_field(id, FieldChoice), Ink, 15, true);
    surface_button(close_button(box), caption(&close_popup), false, true, false, 13);
    for (uint32_t i = 0; i < fixed_choice_count(id); ++i) {
        const bool current = i == (id == 17 ? CheatPanelState.security : CheatPanelState.option);
        surface_button(fixed_row(box, i), caption(fixed_choice(id, i)), current, true, true, 13);
    }
}

static void draw_status_cell(Rect row, uint32_t id, bool available) {
    const int32_t state = available ? list_status(id) : -1;
    const bool timed = id == 13 || id == 14;
    const bool active = state > 0 || (timed && state == -2);
    const uint32_t *message;
    uint32_t text[28], *out = text;
    if (!available || (state < 0 && !(timed && state == -2))) message = U"—";
    else if (timed && state == -2) message = chinese() ? U"已锁定" : U"Locked";
    else if (timed && state > 0) {
        copy_count(&out, (uint32_t)state);
        copy_text(&out, chinese() ? U" 分钟" : U" min");
        *out = 0;
        message = text;
    } else if (active && (id == 11 || id == 19 || id == 22)) {
        copy_count(&out, (uint32_t)state);
        copy_text(&out, chinese() ? (id == 11 ? U" 区" : id == 22 ? U" 扇" : U" 项") : U" active");
        *out = 0;
        message = text;
    } else if (!active && (id == 11 || id == 19 || id == 22)) message = chinese() ? U"配置" : U"Set up";
    else message = chinese() ? (active ? U"已开启" : U"已关闭") : (active ? U"On" : U"Off");
    const Rect badge = status_cell(row);
    surface_button(badge, message, active, available, false, 11);
}

static void draw_action_title(Rect box, const uint32_t *name, uint32_t ink) {
    fit_label(box, name, ink, 14, true);
}

static const uint32_t *action_list_title(SuiteLayout layout, uint32_t id) {
    if (needs_action(id)) return chinese() ? U"人员需求" : U"People's needs";
    if (compact_categories(layout)) {
        switch (id) {
            case 1: return chinese() ? U"选区立即完工" : U"Finish construction";
            case 3: return chinese() ? U"免费建造" : U"Free build";
            case 4: return chinese() ? U"无限水电" : U"Water/power";
            case 5: return chinese() ? U"免面积限制" : U"Room size";
            case 7: return chinese() ? U"完成研发" : U"Finish research";
            case 10: return chinese() ? U"运行农业装置" : U"Run farm devices";
            case 11: return chinese() ? U"防枯萎" : U"Stop wilting";
            case 12: return chinese() ? U"清运区域" : U"Clear cargo";
            case 16: return chinese() ? U"接收囚犯" : U"Prisoner intake";
            case 18: return chinese() ? U"结算课程" : U"Settle programs";
            case 20: return chinese() ? U"全图可见" : U"Reveal map";
            case 21: return chinese() ? U"违禁品高亮" : U"Contraband";
            case 22: return chinese() ? U"批量门禁" : U"Door control";
            case 23: return chinese() ? U"指定天气" : U"Weather";
            case 24: return chinese() ? U"随机事件" : U"Events";
        }
    }
    return caption(&actions[id - 1].title);
}

static void draw_category(SuiteLayout layout) {
    const uint32_t group = CheatPanelState.page;
    uint32_t row_index = 0;
    for (uint32_t id = boundaries[group]; id < boundaries[group + 1]; ++id) {
        if (!listed_action(id)) continue;
        const Rect row = action_row(layout, row_index++);
        const bool needs = needs_action(id);
        const bool available = has_cheat(id), selected = id == CheatPanelState.action || (needs && needs_action(CheatPanelState.action));
        const uint32_t *title = action_list_title(layout, id);
        if ((suite_inputs(id) & Switch) && !needs) {
            Rect text = row;
            text.width = status_cell(row).x - row.x - 3;
            surface_button(row, U"", selected, available, true, 14);
            draw_action_title(text, title, available ? Ink : MutedInk);
            draw_status_cell(row, id, available);
        } else {
            surface_button(row, U"", selected, available, true, 14);
            draw_action_title(row, title, available ? Ink : MutedInk);
        }
    }
    const Rect row = action_row(layout, boundaries[group + 1] - boundaries[group]);
    if (group == ConstructionCategory) {
        surface_button(equal_button(row, 2, 0), caption(&fund_amounts[0]), false, funds_shortcut_available(false), false, 14);
        surface_button(equal_button(row, 2, 1), caption(&fund_amounts[1]), false, funds_shortcut_available(true), false, 14);
    } else if (group == EnvironmentCategory) {
        surface_button(row, caption(&actions[MatureAction - 1].title), CheatPanelState.action == MatureAction, true, true, 14);
    }
}

static void draw_inline_range(SuiteLayout layout, uint32_t id) {
    const uint32_t scope = CheatPanelState.scope;
    Rect controls = button_row(layout);
    controls.y -= 2;
    int32_t bounds[4];
    const bool selected = CheatAreaSelectionBounds(id, scope, bounds);
    uint32_t totals[92];
    const uint32_t *text = chinese() ? U"尚未选择范围" : U"No selection";
    if (CheatPanelSession.inline_preview) {
        result_summary(totals, id, true, CheatAreaCount(), CheatAreaUnits(), CheatAreaSkipped());
        text = totals;
    } else if (selected) text = chinese() ? U"范围已选，待更新预览" : U"Range selected. Update the preview.";
    fit_label((Rect){controls.x, controls.y - 49, controls.width-(selected?refresh_box(layout).width+3:0), 25}, text, selected ? AccentInk : MutedInk, 13, true);
    if (selected && layout.field_height >= 30 && id!=9 && id!=10) {
        uint32_t coordinates[64], *out = coordinates;
        copy_text(&out, caption(&scope_labels[scope - 1]));
        if (scope != WholeScope) {
            copy_text(&out, U"  ");
            copy_count(&out, (uint32_t)bounds[0]);
            *out++ = ',';
            copy_count(&out, (uint32_t)bounds[1]);
            if (scope == RectangleScope) {
                copy_text(&out, U" – ");
                copy_count(&out, (uint32_t)bounds[2]);
                *out++ = ',';
                copy_count(&out, (uint32_t)bounds[3]);
            }
        }
        *out = 0;
        fit_label((Rect){controls.x, controls.y - 70, controls.width, 18}, coordinates, MutedInk, 12, true);
    }
}

static const uint32_t *action_detail_text(uint32_t id) {
    if(id==3)return chinese()?U"只免新工单费用，材料另设。":U"New orders only. Materials are separate.";
    if(id==5)return chinese()?U"全图免最小面积，物品要求按房间另设。":U"Global size waiver. Set room items separately.";
    if(id==9)return catalog_selected_kind()?(chinese()?U"按每间余量和箱位补充。":U"Per shed, subject to space."):(chinese()?U"通用种子清单，按每间余量补充。":U"All seed types. Limit per shed.");
    if(id==12)return catalog_selected_kind()==30?(chinese()?U"出售未被领取的出口货物。":U"Sell unclaimed exports."):
        (chinese()?U"仅移走未被领取的垃圾。":U"Clear unclaimed garbage.");
    if(id==22)return CheatPanelState.option<2?(chinese()?U"取消规则后恢复原有门锁。":U"Undo restores prior door modes."):
        (chinese()?U"只操作一次，保留原有门锁。":U"One movement. Locks stay unchanged.");
    if(id==23)return (catalog_selected_flags()&64)?(chinese()?U"保持当前天气，直到关闭。":U"Hold the current weather until disabled."):
        (chinese()?U"立即切换一次天气。":U"Change the weather once.");
    if(id==24)return (catalog_selected_flags()&64)?(chinese()?U"只暂停新事件，进行中的事件继续。":U"Stops new events. Current events continue."):
        (chinese()?U"选择事件，确认后触发。":U"Choose an event and confirm to start.");
    if (id == 4) {
        if (catalog_selected_kind() == 1)
            return chinese() ? U"免除供电连接要求。" : U"Bypass power connection requirements.";
        if (catalog_selected_kind() == 2)
            return chinese() ? U"免除供水连接要求。" : U"Bypass water connection requirements.";
    }
    return caption(&actions[id - 1].detail);
}

static void draw_expansion_summary(SuiteLayout l) {
    const Byte *w=CheatPanelState.world;
    if (!w || w!=current_world())return;
    const uint32_t side=make_request(6).kind;
    const int32_t width=READ(int32_t,w,0x60),height=READ(int32_t,w,0x64);
    const int32_t parcel=READ(int32_t,w,side<=2?0x70:0x74)/2;
    if (width<=0 || height<=0 || parcel<=0 || parcel>32768)return;
    uint32_t line[84],*out=line;
    copy_count(&out,width); *out++=0xd7;copy_count(&out,height);
    copy_text(&out,U"  →  ");copy_count(&out,width+(side<=2?parcel:0));*out++=0xd7;
    copy_count(&out,height+(side>2?parcel:0));*out=0;
    const Rect row=field_row(l,0),footer=button_row(l);
    const int32_t y=row.y+row.height+(l.detail.width<340?25:5);
    if (y+20<=footer.y-24) fit_label((Rect){row.x,y,row.width,20},line,AccentInk,13,false);
}

static void draw_detail(SuiteLayout layout) {
    const uint32_t id = CheatPanelState.action;
    const Action *action = &actions[id - 1];
    const Rect pane = layout.detail;
    draw_classic_title((Rect){pane.x,pane.y,pane.width,25},catalog_title(id,caption(&action->title)));
    const bool picked = id == 17 && CheatPanelState.inmate != UINT64_MAX;
    if (id == 17) {
        const Rect button = inmate_button(layout);
        surface_button(button, caption(&pick_inmate), false, has_cheat(id), false, 13);
        const Rect selected = {pane.x, pane.y + 25, button.x - pane.x - 3, 25};
        if (picked) {
            uint32_t name[96];
            uint32_t length;
            const int32_t category = inmate_preview(name, COUNT(name), CheatPanelState.inmate, &length);
            if (category >= 0) {
                const bool has_details = name[length] != 0;
                name[length] = 0;
                fit_label(selected, name, AccentInk, 13, true);
                if (has_details) fit_label((Rect){pane.x, pane.y + 51, pane.width, 16}, name + length + 5, MutedInk, 12, true);
            } else fit_label(selected, caption(&inmate_missing), WarningInk, 13, true);
        } else fit_label(selected, chinese() ? U"未选择囚犯" : U"No prisoner selected", MutedInk, 13, true);
    } else if (needs_action(id)) {
        static const Caption tabs[] = {{U"Staff", U"员工"}, {U"Prisoners", U"囚犯"}, {U"Freeze", U"冻结需求"}};
        const Rect tab_row = needs_tabs(layout);
        for (uint32_t i = 0; i < COUNT(tabs); ++i) {
            const uint32_t tab_id = i == 2 ? 19 : 13 + i;
            surface_button(equal_button(tab_row, COUNT(tabs), i), caption(&tabs[i]), tab_id == id,
                           has_cheat(tab_id), false, 13);
        }
    } else if(layout.field_top>=43)
        fit_label((Rect){pane.x, pane.y + 26, pane.width, layout.field_top - 28},
                  action_detail_text(id), MutedInk, 13, true);

    uint32_t fields[4];
    const uint32_t count = field_list(id, fields);
    for (uint32_t index = 0; index < count; ++index) draw_field(layout, id, fields[index], index);
    if (id == 19) draw_need_checklist(layout);
    if (id>=8 && id<=10) draw_farm_diagnostics(layout);
    if (id==8 || (is_inline_area(id) && CheatAreaHasSelection(id,CheatPanelState.scope)))
        surface_button(refresh_box(layout),chinese()?U"刷新":U"Refresh",false,true,false,12);
    const bool inline_area = is_inline_area(id);
    if (inline_area) draw_inline_range(layout, id);

    const Rect footer = button_row(layout), feedback = {footer.x, footer.y - 24, footer.width, 22};
    const int32_t active=classic_read(id);
    const ClassicFooter footer_action=classic_footer(id,active);
    const uint32_t *problem=classic_problem(id);
    if (classic_switch(id)) {
        const int32_t top=pane.y+layout.field_top+(id==23?29:0);
        const int32_t h=feedback.y-top;
        Rect stripe={pane.x,top+(h>32?(h-32)/2:0),pane.width,h<32?h:32};
        if (id==3 && h>=56) {
            const CheatRequest r={58,CheatRead,0,0,-1,-1,-1,-1,UINT64_MAX,0,0};
            const int32_t m=RunExtendedCheat(&r);
            stripe.y=top;
            if(m>=0)fit_label((Rect){pane.x,top+34,pane.width,19},m?(chinese()?U"墙地免材料已开启":U"Free materials on"):(chinese()?U"墙地仍需材料":U"Walls and floors need supplies"),MutedInk,12,true);
        }
        if (stripe.height>=16) {
            quad(stripe,0xff303a42);
            quad((Rect){stripe.x,stripe.y,3,stripe.height},active>0?GoodInk:MutedInk);
            fit_label((Rect){stripe.x+9,stripe.y,stripe.width-14,stripe.height},
                active<0?(chinese()?U"无法读取状态":U"Status unavailable"):active?(chinese()?U"当前已开启":U"Currently on"):
                (chinese()?U"当前已关闭":U"Currently off"),active>0?GoodInk:MutedInk,14,true);
        }
    }
    if (id==6) draw_expansion_summary(layout);
    if (id==23) related_draw(weather_links(layout),23);
    if (classic_confirming(id)) fit_label(feedback,
        id==6?(chinese()?U"拓展后无法撤销，请核对方向":U"Check direction. Cannot undo"):
        id==24?(chinese()?U"确认触发这个事件？":U"Start this event now?"):
        id==15 || id==16?(chinese()?U"确认一次增加这些人员？":U"Add this many people?"):
        (chinese()?U"将处理全图，请核对目标数":U"Whole map. Check target count"),WarningInk,13,true);
    else if (problem && (!inline_area || CheatAreaHasSelection(id,CheatPanelState.scope)) &&
             CheatPanelState.outcome==NoOutcome && !(id==11 && active>0)) fit_label(feedback,problem,WarningInk,13,true);
    else if ((id==11 || id==22) && active>0 && CheatPanelState.outcome==NoOutcome) {
        fit_label(feedback,id==11?(chinese()?U"此选区已受保护":U"This area is protected"):
            (chinese()?U"选区内有门锁规则":U"Door overrides in range"),GoodInk,13,true);
    }
    else if (id == 17 && death_row_conflict()) fit_label(feedback, caption(&death_row_hint), WarningInk, 13, true);
    else if (CheatPanelState.field == NumberEditing || CheatPanelState.field == NumberReplace)
        fit_label(feedback, caption(&edit), AccentInk, 13, true);
    else if (CheatPanelState.outcome != NoOutcome) draw_result(feedback);
    else if (id == 13 || id == 14) {
        const int32_t status = list_status(id);
        uint32_t text[35], *out = text;
        if (status > 0) {
            copy_count(&out, (uint32_t)status);
            copy_text(&out, chinese() ? U" 分钟后结束" : U" min remaining");
        } else copy_text(&out, status == -2 ? (chinese() ? U"需求已锁定" : U"Needs locked") :
                              (chinese() ? U"未生效" : U"Inactive"));
        *out = 0;
        fit_label(feedback, text, status == -2 || status > 0 ? GoodInk : MutedInk, 13, true);
    }
    else if(id==9)fit_label(feedback,chinese()?U"仅补所选品种，作用于全部所选小屋":U"One type · All selected sheds",MutedInk,12,true);
    else if (is_searchable(id)) fit_label(feedback, caption(&search_label), MutedInk, 13, true);
    else if ((action->inputs & SelectArea) && !picked && !inline_area) fit_label(feedback, caption(&ask_scope), MutedInk, 13, true);

    uint32_t start[48],*cursor=start;
    const uint32_t *primary=footer_action.primary;
    if(id==10 && CheatPanelSession.inline_preview && CheatAreaCount()) {
        copy_text(&cursor,chinese()?U"启动 ":U"Start ");copy_count(&cursor,CheatAreaCount());
        copy_text(&cursor,chinese()?U" 台":U" devices");*cursor=0;primary=start;
    }
    surface_button(footer_action.split?equal_button(footer,2,0):footer,primary,
                   classic_confirming(id),footer_action.first!=Blocked,false,14);
    if(footer_action.split) surface_button(equal_button(footer,2,1),footer_action.secondary,false,
                   footer_action.second!=Blocked,false,14);
}

static void draw_release(SuiteLayout layout) {
    const Rect box = release_box(layout);
    quad(layout.panel, 0xb0000000);
    frame_surface(box);
    const int32_t width = box.width - 28;
    fit_label((Rect){box.x + 14, box.y + 8, width, 24}, caption(&release_title), Ink, 17, true);
    uint32_t name[72];
    bool present = CheatInmateCaption(CheatPanelState.inmate, name, COUNT(name)) > 0;
    const int32_t selected_count=CheatPeopleCount(0);
    if (selected_count>1) {
        uint32_t *out=name;
        copy_text(&out,chinese()?U"将释放囚犯人数：":U"Selected prisoners to release: ");
        copy_count(&out,(uint32_t)selected_count);
        *out=0;
        present=true;
    }
    fit_label((Rect){box.x + 14, box.y + 39, width, 24}, present ? name : caption(&inmate_missing),
              present ? AccentInk : WarningInk, 15, true);
    fit_label((Rect){box.x + 14, box.y + 67, width, 37}, caption(&release_explain), MutedInk, 13, true);
    surface_button(release_button(box, 0), caption(&release_confirm), false, true, false, 14);
    surface_button(release_button(box, 1), caption(&cancel_label), false, true, false, 14);
}

#include "extended.inc"
#include "catalog.inc"
#include "catalog_ui.inc"
#include "grouped_ui.inc"
#include "enabled_ui.inc"
#include "farm_ui.inc"

static void draw_suite(Rect entry) {
    const SuiteLayout layout = suite_layout(entry);
    const Rect box = layout.panel;
    frame_surface(box);
    quad((Rect){box.x + 8, box.y + 41, box.width - 16, 1}, Edge);
    quad((Rect){layout.detail.x - 6, layout.detail.y, 1, layout.detail.height}, Edge);
    catalog_draw(layout);
    draw_appearance_button(layout);
    surface_button((Rect){box.x + box.width - 42, box.y + 8, 32, 28}, U"×", false, true, false, 18);
    const uint32_t extension = extended_current();
    if (!catalog_current_action() || !catalog_detail_ready()) draw_catalog_empty(layout);
    else if (research_ui_draw(layout)) {}
    else if (personnel_ui_draw(layout)) {}
    else if (grouped_draw(layout)) {}
    else if (extension) draw_extended_detail(layout, extension);
    else draw_detail(layout);
    if (CheatAppearance.open || CheatPanelState.release_confirm || search_active() ||
        CheatPanelState.field == FixedOpen || CheatPanelSession.category_menu) CheatCatalogState->tooltip.title[0] = 0;
    if (CheatAppearance.open) draw_appearance_menu(layout);
    else if (CheatPanelState.release_confirm) draw_release(layout);
    else if (search_active()) draw_search(selector_box(layout));
    else if (CheatPanelState.field == FixedOpen) draw_static_picker(layout, CheatPanelState.action);
    else if (CheatPanelSession.category_menu) catalog_draw_categories(layout);
}

#include "search.inc"
#include "personnel_ui.inc"
#include "research_ui.inc"
#include "context.inc"



