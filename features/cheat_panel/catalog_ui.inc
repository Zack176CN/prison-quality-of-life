/* Native compact catalog navigation; all draw and hit routes share these rectangles. */
enum { CatalogCategoryHit = 1000, CatalogModeHit = 1020, CatalogFilterHit,
       CatalogQueryHit, CatalogClearHit, CatalogPreviousHit, CatalogNextHit,
       CatalogEntryHit = 1100 };
typedef struct {
    uint32_t values[5], baseline[5], mask, edit, result;
    uint8_t initialized, wrote, focus;
    int32_t outcomes[5];
} PanelGroupDraft;
typedef struct {
    uint32_t category, selected, first[15], remembered[15];
    uint32_t query[64], length, surrogate;
    bool wide, active_only, query_focus, initialized;
    bool saved[160];
    ActionDraft basic[160];
    ExtendedDraft extended[160];
    FundsDraft funds[160][2];
    bool match[160], cache_valid;
    uint32_t search_first;
    CheatSelectionSnapshot selections[160];
    uint32_t shared_inmate_security;
    bool consumed_query_key;
    uint32_t active_first;
    PanelGroupDraft groups[7];
    uint32_t enabled_cache[160], enabled_count, enabled_frame, enabled_at;
    bool enabled_valid, enabled_flags[160];
    uint64_t enabled_tick;
    uint32_t farm_counts[8];
    bool farm_valid;
} CatalogUIState;
extern CatalogUIState *CheatCatalogState;
extern bool CheatSelectorMatches(const WideText *name, const WideText *query);
static void catalog_select(uint32_t index);

static void catalog_reset(void) {
    if (CheatCatalogState) CheatSearchFree(CheatCatalogState);
    CheatCatalogState = NULL;
}
static bool catalog_ensure(void) {
    if (CheatCatalogState) return true;
    CatalogUIState *state = CheatSearchAllocate(sizeof(*state));
    if (!state) return false;
    for (size_t i = 0; i < sizeof(*state); ++i) ((Byte *)state)[i] = 0;
    for (uint32_t i = 0; i < 15; ++i) state->remembered[i] = UINT32_MAX;
    state->selected = UINT32_MAX;
    CheatCatalogState = state;
    catalog_select(0);
    return true;
}
static bool catalog_wide_available(void) { return READ(int32_t, Viewport, 0x20) >= 760 && cheat_dock_panel_height(entry_box(), 406) >= 330; }
static bool catalog_wide(void) { return CheatCatalogState && CheatCatalogState->wide && catalog_wide_available(); }
static uint32_t *catalog_first(void) { return CheatCatalogState->length ? &CheatCatalogState->search_first : &CheatCatalogState->first[CheatCatalogState->category]; }
static uint32_t catalog_current_action(void) {
    return CheatCatalogState && CheatCatalogState->selected < COUNT(catalog_entries) ? catalog_entries[CheatCatalogState->selected].action : 0;
}
static const CatalogEntry *catalog_selected(void) {
    return CheatCatalogState && CheatCatalogState->selected < COUNT(catalog_entries) ? &catalog_entries[CheatCatalogState->selected] : NULL;
}
static uint32_t catalog_current_field(uint32_t id) {
    const CatalogEntry *entry = catalog_selected();
    return entry && entry->action == id ? entry->field : UINT32_MAX;
}
static uint32_t catalog_kind(uint32_t fallback) {
    const CatalogEntry *entry = catalog_selected();
    return entry ? catalog_request_kind(entry, fallback) : fallback;
}
static bool catalog_accepts(uint32_t kind) {
    const CatalogEntry *entry = catalog_selected();
    return !entry || catalog_picker_accepts(entry, kind);
}
static const uint32_t *catalog_title(uint32_t id, const uint32_t *fallback) {
    const CatalogEntry *entry = catalog_selected();
    return entry && (entry->action == id || (id == 52 && entry->action == 17)) ? caption(&entry->title) : fallback;
}
static void catalog_save(void) {
    CatalogUIState *state = CheatCatalogState;
    if (!state || state->selected >= COUNT(catalog_entries)) return;
    const uint32_t n = state->selected, id = catalog_entries[n].action;
    if (id == 17 || id == 50 || id == 51 || id == 52) {
        CheatPanelSession.inmate = CheatPanelState.inmate;
        state->shared_inmate_security = CheatPanelState.security;
    }
    state->basic[n] = (ActionDraft){CheatPanelState.option, CheatPanelState.quantity,
        CheatPanelState.variant, CheatPanelState.scope, CheatPanelState.security,
        DraftInitialized | (CheatPanelSession.restore_selected ? DraftRestore : 0)};
    if (id >= ExtendedFirst && CheatExtendedState) state->extended[n] = *ext_draft(id);
    if (id == 27 && CheatExtendedState) {
        state->funds[n][0] = CheatExtendedState->funds[0];
        state->funds[n][1] = CheatExtendedState->funds[1];
    }
    if (id < ExtendedFirst) CheatAreaExportSelection(id, &state->selections[n]);
    state->saved[n] = true;
}
static uint32_t catalog_legacy_category(uint32_t id) {
    if (id <= 7 || (id >= 27 && id <= 43)) return 0;
    if (id <= 12 || (id >= 44 && id <= 47)) return 1;
    if (id <= 19 || id == 48 || id == 49 || id == 50 || id == 51 || id == 52 || id == 57) return 2;
    return 3;
}
static void catalog_select(uint32_t index) {
    if (!CheatCatalogState || index >= COUNT(catalog_entries)) return;
    catalog_save();
    CatalogUIState *state = CheatCatalogState;
    const CatalogEntry *entry = &catalog_entries[index];
    state->selected = index;
    if (!state->length && state->category != entry->category) state->cache_valid = false;
    state->category = entry->category;
    state->remembered[entry->category] = index;
    state->query_focus = false;
    CheatPanelSession.category_menu = false;
    CheatPanelState.field = NumberIdle;
    CheatPanelState.page = catalog_legacy_category(entry->action);
    const bool inmate = entry->action == 17 || entry->action == 50 || entry->action == 51 || entry->action == 52;
    if (inmate && ensure_extended()) {
        CheatPanelState.action = 17;
        CheatPanelState.inmate = CheatPanelSession.inmate;
        enter_extended(52);
        CheatPanelState.security = state->shared_inmate_security;
        return;
    }
    if (entry->action < ExtendedFirst) {
        select_action(entry->action);
        if (!state->saved[index]) {
            CheatPanelState.option = CheatPanelState.variant = CheatPanelState.security = 0;
            CheatPanelState.quantity = entry->action == 25 ? 800 : entry->action == 13 || entry->action == 14 ? CheatPanelState.saved_hours[entry->action - 13] : 1;
            CheatPanelState.scope = default_scope(entry->action);
            CheatPanelSession.restore_selected = false;
            if (native_picker(entry->action)) {
                uint32_t title[44];
                CheatPanelState.option = (uint32_t)CheatLogisticsChoice(entry->action, -1, 1, title, COUNT(title));
            }
        }
        if (state->saved[index]) {
            const ActionDraft *draft = &state->basic[index];
            CheatPanelState.option = draft->option;
            CheatPanelState.quantity = draft->quantity;
            CheatPanelState.variant = draft->variant;
            CheatPanelState.scope = draft->scope;
            CheatPanelState.security = draft->security;
            CheatPanelSession.restore_selected = (draft->flags & DraftRestore) != 0;
        }
        if (entry->flags & CatalogVariant) CheatPanelState.variant = entry->kind;
        if (entry->flags & CatalogHold) { CheatPanelState.option = 0; CheatPanelState.variant = 1; }
        if (entry->flags & CatalogOnce) { CheatPanelState.variant = 0; if (entry->action == 24 && !CheatPanelState.option) CheatPanelState.option = 1; }
        if (entry->action == 9 && entry->kind) CheatPanelState.option = entry->kind;
        CheatAreaImportSelection(entry->action, &state->selections[index]);
        refresh_area_preview();
    } else if (ensure_extended()) {
        if (state->saved[index]) *ext_draft(entry->action) = state->extended[index];
        else *ext_draft(entry->action) = (ExtendedDraft){.sender = UINT64_MAX, .receiver = UINT64_MAX, .scope = WholeScope};
        if (entry->field != UINT32_MAX) ext_draft(entry->action)->field = (uint8_t)entry->field;
        if (entry->action == 27 && state->saved[index]) {
            CheatExtendedState->funds[0] = state->funds[index][0];
            CheatExtendedState->funds[1] = state->funds[index][1];
        }
        if (entry->action == 27 && !state->saved[index]) {
            CheatExtendedState->funds[0] = (FundsDraft){0};
            CheatExtendedState->funds[1] = (FundsDraft){0};
        }
        enter_extended(entry->action);
    }
    grouped_focus(index);
}
static bool catalog_entry_active(uint32_t index) {
    const CatalogEntry *entry = &catalog_entries[index];
    const uint32_t id = entry->action;
    if (id==7 && entry->kind==2) {
        const CheatRequest request={7,CheatRead,0,0,-1,-1,-1,-1,UINT64_MAX,0,2};
        return RunCheat(&request)>0;
    }
    if (id == 33 || id == 36 || (id >= 40 && id <= 43)) return CheatPowerActive(id, entry->field) > 0;
    if (id == 47) return CheatEconomyActive(id, entry->field) > 0;
    if (id == 22) return read_cheat(22, 1, 0, 0) > 0 || read_cheat(22, 2, 0, 0) > 0;
    if (id == 13 || id == 14) return CheatPeopleNeedActive(id == 13 ? 1 : 0, 0) > 0;
    if (id == 19) return CheatPeopleNeedActive(entry->kind, 1) > 0;
    if (id == 48) return CheatProtectionActive(entry->field) > 0;
    if (id == 57) return CheatCourseTypeMask() != 0;
    if ((entry->flags & CatalogOnce) || (id == 36 && entry->field == 0)) return false;
    if (id >= ExtendedFirst) {
        if (id == 27) {
            CheatBalance balance;
            if (!read_cheat_balance(&balance)) return false;
            return entry->kind == 3 ? balance.mode == BalanceLocked : entry->kind == 4 && balance.mode == BalanceMinimum;
        }
        if (id == 52 || id == 50 || id == 51) return false;
        const uint32_t field = entry->field == UINT32_MAX ? 0 : entry->field;
        CheatRequest request = {id, CheatRead, field, 0, -1, -1, -1, -1, UINT64_MAX, 0, 0};
        const ExtendedDraft *draft = CheatCatalogState->selected == index && CheatExtendedState ? ext_draft(id) : CheatCatalogState->saved[index] ? &CheatCatalogState->extended[index] : NULL;
        if (draft) {
            request.flags = id == 48 ? (uint32_t)draft->variant + 1 : draft->variant;
            if (draft->scope == PointScope && draft->has_point) {
                request.left = request.right = draft->point[0]; request.top = request.bottom = draft->point[1];
                request.target = draft->point_target;
            } else if (draft->scope == RectangleScope && draft->has_rectangle) {
                request.left = draft->rectangle[0]; request.top = draft->rectangle[1]; request.right = draft->rectangle[2]; request.bottom = draft->rectangle[3];
            }
            if (id == 43) { request.target = draft->sender; request.hours = (uint32_t)(draft->receiver >> 32); request.flags = (uint32_t)draft->receiver; }
            if (id == 57) request.kind = draft->choice;
        }
        const int32_t value = RunExtendedCheat(&request);
        if (value < 0) return false;
        const uint32_t type = ext_field(id, field)->type;
        if (id == 40) return value != 5000;
        if (type == ExtRate) return value != CheatRateUnit;
        return value > 0;
    }
    if ((entry->flags & CatalogOnce) || (id == 36 && entry->field == 0)) return false;
    if (!(actions[id - 1].inputs & Switch)) return false;
    if (id == 13 || id == 14) return CheatPanelState.saved_lock[id - 13] != 0;
    if (id == 19) return active_needs(entry->kind) != 0;
    return read_cheat(id, entry->kind, 0, 0) > 0;
}
static bool catalog_matches(uint32_t index) {
    CatalogUIState *state = CheatCatalogState;
    const CatalogEntry *entry = &catalog_entries[index];
    if (!state->length && entry->category != state->category) return false;
    if (!state->length) return true;
    const WideText query = {state->query, 0, state->length, state->length < 4 ? 4 : state->length};
    const uint32_t en_length = text_length(entry->title.english), zh_length = text_length(entry->title.chinese);
    const WideText en = {entry->title.english, 0, en_length, en_length < 4 ? 4 : en_length};
    const WideText zh = {entry->title.chinese, 0, zh_length, zh_length < 4 ? 4 : zh_length};
    if (CheatSelectorMatches(&en, &query) || CheatSelectorMatches(&zh, &query) || grouped_matches(index,&query)) return true;
    if (entry->action==4) {
        const uint32_t *legacy=U"无限供水供电";
        const WideText old={legacy,0,text_length(legacy),text_length(legacy)};
        const uint32_t *english=U"Unlimited water and power";
        const WideText old_en={english,0,25,25};
        return CheatSelectorMatches(&old,&query)||CheatSelectorMatches(&old_en,&query);
    }
    return false;
}
static bool catalog_row_selected(uint32_t index) {
    const CatalogUIState *state = CheatCatalogState;
    return index == state->selected || (!state->length && grouped_same(index, state->selected));
}

static uint32_t catalog_results(uint32_t *entries) {
    CatalogUIState *state = CheatCatalogState;
    if (!state->cache_valid) {
        for (uint32_t i = 0; i < COUNT(catalog_entries); ++i) state->match[i] = catalog_matches(i);
        state->cache_valid = true;
    }
    uint32_t count = 0;
    for (uint32_t i = 0; i < COUNT(catalog_entries); ++i)
        if (state->match[i]) {
            bool duplicate = false;
            for (uint32_t j = 0; j < count; ++j) if (grouped_same(entries[j], i)) duplicate = true;
            if (!duplicate) entries[count++] = i;
        }
    return count;
}

static Rect catalog_query_rect(SuiteLayout layout) {
    const Rect p = layout.panel;
    const int32_t nav = dock_min(180, (p.width - 185) / 2);
    return (Rect){p.x + nav + 16, p.y + 8, p.width - nav - 165, 28};
}
static Rect catalog_mode_rect(SuiteLayout layout) { return (Rect){layout.panel.x + layout.panel.width - 145, layout.panel.y + 8, 63, 28}; }
static Rect catalog_nav_rect(SuiteLayout layout, uint32_t side) {
    Rect r = {layout.panel.x + 10, layout.panel.y + 8, catalog_query_rect(layout).x - layout.panel.x - 16, 28};
    if (side == 0) r.width = 22;
    else if (side == 2) { r.x += r.width - 22; r.width = 22; }
    else { r.x += 25; r.width -= 50; }
    return r;
}
static Rect catalog_system_rect(SuiteLayout layout, uint32_t index) {
    Rect r = layout.systems;
    const int32_t pitch = dock_min(23, r.height / 15);
    r.y += (int32_t)index * pitch;
    r.height = pitch - 1;
    return r;
}
static Rect catalog_menu_rect(SuiteLayout layout) {
    const Rect p = layout.panel;
    return (Rect){p.x + 10, p.y + 43, p.width - 20, dock_min(210, p.height - 52)};
}
static Rect catalog_menu_entry(SuiteLayout layout, uint32_t index) {
    const Rect box = catalog_menu_rect(layout);
    const int32_t pitch = (box.height - 12) / 5, column = (box.width - 12) / 3;
    return (Rect){box.x + 6 + (int32_t)(index / 5) * column, box.y + 6 + (int32_t)(index % 5) * pitch, column - 3, pitch - 3};
}
static Rect catalog_filter_rect(SuiteLayout layout) { return (Rect){layout.list.x, layout.list.y, layout.list.width, 23}; }
static Rect catalog_list_row(SuiteLayout layout, uint32_t row) {
    Rect r = action_row(layout, row);
    r.y += 26 + enabled_expanded_height();
    return r;
}
static Rect catalog_page_rect(SuiteLayout layout, uint32_t index) {
    Rect r = extended_nav(layout);
    r.y -= layout.list.width < 180 ? 54 : 27;
    return equal_button(r, 3, index);
}
static uint32_t catalog_page_rows(SuiteLayout layout) {
    const int32_t available = catalog_page_rect(layout, 0).y - layout.list.y - 27 - enabled_expanded_height();
    return available > layout.row_height ? (uint32_t)(available / layout.row_height) : 1;
}
static Rect catalog_quick_funds(SuiteLayout layout, uint32_t index) {
    const Rect footer = button_row(layout);
    const Rect row = {layout.list.x, footer.y - (layout.list.width < 180 ? (2 - (int32_t)index) * 27 : 27), layout.list.width, footer.height};
    return layout.list.width < 180 ? row : equal_button(row, 2, index);
}
static uint32_t catalog_hit(SuiteLayout layout, int32_t x, int32_t y) {
    if (!catalog_ensure()) return Blocked;
    CatalogUIState *state = CheatCatalogState;
    if (CheatPanelSession.category_menu) {
        for (uint32_t i = 0; i < 15; ++i) if (contains(catalog_menu_entry(layout, i), x, y)) return CatalogCategoryHit + i;
        return ToggleCategoryMenu;
    }
    if (contains(catalog_mode_rect(layout), x, y)) return CatalogModeHit;
    if (contains(catalog_query_rect(layout), x, y)) return CatalogQueryHit;
    for (uint32_t i = 0; i < 3; ++i) if (contains(catalog_nav_rect(layout, i), x, y))
        return i == 1 ? ToggleCategoryMenu : CatalogCategoryHit + (state->category + (i == 0 ? 14 : 1)) % 15;
    if (layout.systems.width > 0)
        for (uint32_t i = 0; i < 15; ++i) if (contains(catalog_system_rect(layout, i), x, y)) return CatalogCategoryHit + i;
    if (contains(catalog_quick_funds(layout, 0), x, y)) return funds_shortcut_available(false) ? AddTen : Blocked;
    if (contains(catalog_quick_funds(layout, 1), x, y)) return funds_shortcut_available(true) ? SubtractTen : Blocked;
    if (contains(catalog_filter_rect(layout), x, y)) return CatalogFilterHit;
    const uint32_t enabled = enabled_module_hit(layout, x, y);
    if (enabled) return enabled;
    if (contains(catalog_page_rect(layout, 0), x, y)) return CatalogPreviousHit;
    if (contains(catalog_page_rect(layout, 2), x, y)) return CatalogNextHit;
    uint32_t results[160];
    const uint32_t count = catalog_results(results), first = *catalog_first();
    const uint32_t rows = catalog_page_rows(layout);
    for (uint32_t i = 0; i < rows && first + i < count; ++i)
        if (contains(catalog_list_row(layout, i), x, y)) return CatalogEntryHit + results[first + i];
    return NoHit;
}
static bool catalog_activate(uint32_t hit) {
    if (CheatCatalogState && (hit == NeedsTabHit || hit == NeedsTabHit + 1 || hit == NeedsFreezeTabHit)) {
        const uint32_t current = catalog_current_action();
        const uint32_t next = hit == NeedsFreezeTabHit ? 19 : 13 + hit - NeedsTabHit;
        const uint32_t group = current == 13 ? 1 : current == 14 ? 0 : CheatPanelState.variant;
        for (uint32_t i = 0; i < COUNT(catalog_entries); ++i)
            if (catalog_entries[i].action == next && (next != 19 || catalog_entries[i].kind == group)) { catalog_select(i); return true; }
        return true;
    }
    if (hit < CatalogCategoryHit) {
        if (CheatCatalogState && hit != Blocked && hit != ToggleCategoryMenu) CheatCatalogState->query_focus = false;
        return false;
    }
    if (!catalog_ensure()) return true;
    CatalogUIState *state = CheatCatalogState;
    if (activate_enabled_module(hit)) return true;
    if (hit >= CatalogEntryHit && hit < CatalogEntryHit + COUNT(catalog_entries)) { catalog_select(hit - CatalogEntryHit); return true; }
    if (hit >= CatalogCategoryHit && hit < CatalogCategoryHit + 15) {
        catalog_save();
        state->category = hit - CatalogCategoryHit;
        state->cache_valid = false;
        state->query_focus = false;
        CheatPanelSession.category_menu = false;
        const uint32_t saved = state->remembered[state->category];
        if (saved != UINT32_MAX) catalog_select(saved);
        else for (uint32_t i = 0; i < COUNT(catalog_entries); ++i) if (catalog_entries[i].category == state->category) { catalog_select(i); break; }
        return true;
    }
    if (hit == CatalogModeHit) { if (catalog_wide_available()) state->wide = !state->wide; return true; }
    if (hit == CatalogQueryHit) { state->query_focus = true; return true; }
    if (hit == CatalogFilterHit) { state->active_only = !state->active_only; return true; }
    if (hit == CatalogPreviousHit || hit == CatalogNextHit) {
        uint32_t results[160];
        const uint32_t count = catalog_results(results), rows = catalog_page_rows(suite_layout(entry_box()));
        uint32_t *first = catalog_first();
        if (hit == CatalogPreviousHit) *first = *first > rows ? *first - rows : 0;
        else if (*first + rows < count) *first += rows;
        return true;
    }
    return false;
}
static bool catalog_capture(uint32_t message, uint64_t wparam) {
    CatalogUIState *state = CheatCatalogState;
    if (!state || !state->query_focus || !CheatPanelState.open) return false;
    if (message == 0x100) {
        if (wparam == 0x1b || wparam == 0x0d) {
            if (wparam == 0x1b) { state->length = 0; state->query[0] = 0; state->cache_valid = false; state->surrogate = state->search_first = 0; }
            state->query_focus = false; state->consumed_query_key = true;
        }
        return true;
    }
    if (message != 0x102 && message != 0x109) return false;
    uint32_t point = (uint32_t)wparam;
    if (point >= 0xd800 && point <= 0xdbff) { state->surrogate = point; return true; }
    if (point >= 0xdc00 && point <= 0xdfff) {
        if (!state->surrogate) return true;
        point = 0x10000 + ((state->surrogate - 0xd800) << 10) + point - 0xdc00;
    }
    state->surrogate = 0;
    if (point == 8 && state->length) --state->length;
    else if (point == 27) { state->length = 0; state->query_focus = false; }
    else if (point >= 32 && point <= 0x10ffff && state->length < 63) state->query[state->length++] = point;
    state->query[state->length] = 0;
    state->cache_valid = false;
    *catalog_first() = 0;
    return true;
}
static void catalog_draw_categories(SuiteLayout layout) {
    frame_surface(catalog_menu_rect(layout));
    for (uint32_t i = 0; i < 15; ++i)
        surface_button(catalog_menu_entry(layout, i), caption(&catalog_categories[i]), i == CheatCatalogState->category, true, false, 13);
}
static void catalog_draw(SuiteLayout layout) {
    if (!catalog_ensure()) return;
    CatalogUIState *state = CheatCatalogState;
    surface_button(catalog_nav_rect(layout, 0), U"<", false, true, false, 14);
    surface_button(catalog_nav_rect(layout, 1), caption(&catalog_categories[state->category]), true, true, false, 13);
    surface_button(catalog_nav_rect(layout, 2), U">", false, true, false, 14);
    draw_window_mode(layout);
    surface_button(catalog_query_rect(layout), state->length ? state->query : (chinese() ? U"搜索全部功能…" : U"Search all…"), state->query_focus, true, true, 12);
    if (layout.systems.width > 0) {
        for (uint32_t i = 0; i < 15; ++i)
            surface_button(catalog_system_rect(layout, i), caption(&catalog_categories[i]), i == state->category, true, true, 12);
        quad((Rect){layout.list.x - 5, layout.list.y, 1, layout.list.height}, Edge);
    }
    draw_enabled_module(layout);
    surface_button(catalog_quick_funds(layout, 0), U"+10,000", false, funds_shortcut_available(false), false, 12);
    surface_button(catalog_quick_funds(layout, 1), U"−10,000", false, funds_shortcut_available(true), false, 12);
    uint32_t results[160];
    const uint32_t count = catalog_results(results), rows = catalog_page_rows(layout);
    uint32_t *first = catalog_first();
    if (*first >= count) *first = count ? (count - 1) / rows * rows : 0;
    for (uint32_t row = 0; row < rows && *first + row < count; ++row) {
        const uint32_t index = results[*first + row];
        Rect box = catalog_list_row(layout, row);
        const bool active = enabled_cached_active(index);
        surface_button(box, U"", catalog_row_selected(index), true, true, 13);
        if (active) {
            const uint32_t *status = chinese() ? U"开" : U"Active";
            const int32_t status_width = (int32_t)text_width(status, text_length(status), (float)appearance_size(11, box.height)) + 12;
            fit_label((Rect){box.x + box.width - status_width, box.y, status_width, box.height}, status, GoodInk, 11, false);
            box.width -= status_width;
        }
        draw_action_title(box, grouped_title(index), Ink);
    }
    if (!count) fit_label(catalog_list_row(layout, 0), chinese() ? U"无匹配功能" : U"No matching functions", MutedInk, 12, true);
    surface_button(catalog_page_rect(layout, 0), U"<", false, *first > 0, false, 14);
    surface_button(catalog_page_rect(layout, 2), U">", false, *first + rows < count, false, 14);
    uint32_t text[32], *out = text;
    copy_count(&out, count ? *first / rows + 1 : 0); *out++ = '/'; copy_count(&out, (count + rows - 1) / rows); *out = 0;
    fit_label(catalog_page_rect(layout, 1), text, MutedInk, 12, false);
}

static bool catalog_query_focused(void) {
    if (!CheatCatalogState) return false;
    const bool consumed = CheatCatalogState->consumed_query_key;
    CheatCatalogState->consumed_query_key = false;
    if (consumed) return true;
    if (!CheatCatalogState->query_focus) return false;
    /* Text focus suppresses keyboard edits in the detail form. Mouse-only frames
       must reach the normal hit route so results and controls stay clickable. */
    for (uint32_t key = 8; key < 256; ++key)
        if (KeysPressed[key]) return true;
    return false;
}

static uint32_t catalog_selected_flags(void) { const CatalogEntry *entry = catalog_selected(); return entry ? entry->flags : 0; }
static uint32_t catalog_selected_kind(void) { const CatalogEntry *entry = catalog_selected(); return entry ? entry->kind : UINT32_MAX; }
