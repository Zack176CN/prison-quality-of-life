/* Editable selector for the native item, role, program and event lists. */

enum {
    SearchRowFirst = 160, SearchRowLast = 169, SearchPrevious, SearchNext, SearchClear,
    SearchClose, SearchOutside, SearchBackground,
    SearchFilterFirst = 176, SearchFilterLast = 179,
    SearchQueryCapacity = 64, SearchNameCapacity = 96,
    SearchRowHeight = 24, SearchRowTop = 62, SearchFilterHeight = 24,
};
enum { SearchAll, SearchSeeds, SearchFertilizer, SearchOther };

typedef struct {
    uint32_t query[SearchQueryCapacity];
    uint32_t *results;
    uint32_t action, length, first, count, selected, command, surrogate, capacity;
    uint16_t page_size;
    uint8_t filter;
    bool dirty, incomplete;
    uint32_t restore_choice;
} CheatSearchStateValue;

typedef struct {
    uint32_t query[SearchQueryCapacity], length, choice;
    uint8_t filter;
    bool saved;
} SearchPreference;

enum { SearchableActions = 9 };
extern SearchPreference *CheatSearchPreferences;

extern CheatSearchStateValue *CheatSelectorSearch;
extern bool CheatSelectorMatches(const WideText *name, const WideText *query);
extern const Byte *const CheatSearchDefinitions;
extern const int32_t CheatSearchDefinitionCount;
extern void *CheatSearchAllocate(size_t bytes);
extern void CheatSearchFree(void *allocation);

#define Selector (*CheatSelectorSearch)

static const Caption search_title = {U"Choose an option", U"搜索并选择"};
static const Caption search_hint = {U"Search name or Pinyin", U"输入名称或拼音"};
static const Caption search_empty = {U"No matching options", U"没有符合的项目"};
static const Caption search_incomplete = {U"Narrow your search", U"请缩小搜索范围"};
static const Caption search_reset = {U"×", U"×"};
static const Caption search_filters[] = {
    {U"All", U"全部"}, {U"Seeds", U"种子"}, {U"Fertilizer", U"肥料"}, {U"Other", U"其他"},
};

static bool search_active(void) { return CheatSelectorSearch != NULL; }

static uint32_t search_slot(uint32_t action) {
    switch (action) {
        case 8: return 0;
        case 9: return 1;
        case 15: return 2;
        case 18: return 3;
        case 24: return 4;
        case 50: return 5;
        case 57: return 6;
        case 61: return 7;
        case 137: return 8;
        default: return SearchableActions;
    }
}

static void search_reset_memory(void) {
    if (CheatSearchPreferences) CheatSearchFree(CheatSearchPreferences);
    CheatSearchPreferences = NULL;
}

static void search_close(void) {
    CheatSearchStateValue *state = CheatSelectorSearch;
    if (!state) return;
    const uint32_t slot = search_slot(state->action);
    if (slot < SearchableActions) {
        if (!CheatSearchPreferences) {
            CheatSearchPreferences = CheatSearchAllocate(SearchableActions * sizeof(SearchPreference));
            if (CheatSearchPreferences)
                for (uint32_t i = 0; i < SearchableActions; ++i) CheatSearchPreferences[i].saved = false;
        }
        if (CheatSearchPreferences) {
            SearchPreference *pref = &CheatSearchPreferences[slot];
            pref->saved = true;
            pref->length = state->length;
            pref->filter = state->filter;
            pref->choice = state->selected < state->count && !state->dirty ? state->results[state->selected] : UINT32_MAX;
            for (uint32_t i = 0; i <= state->length; ++i) pref->query[i] = state->query[i];
        }
    }
    CheatSelectorSearch = NULL;
    if (state->results) CheatSearchFree(state->results);
    CheatSearchFree(state);
}

static uint32_t search_filter_count(void) {
    return Selector.action == 8 ? 4 : Selector.action == 9 && !catalog_selected_kind() ? 3 : 0;
}

static int32_t search_row_top(void) {
    return SearchRowTop + (search_filter_count() ? SearchFilterHeight : 0);
}

static int32_t search_row_height(void) {
    return appearance_size(SearchRowHeight - 3, 36) + 3;
}

static uint32_t search_page_size(Rect box) {
    const int32_t rows = (box.height - search_row_top() - 33) / search_row_height();
    return rows < 1 ? 1 : rows > 10 ? 10 : (uint32_t)rows;
}

static void search_changed(void) {
    Selector.first = Selector.selected = 0;
    Selector.restore_choice = UINT32_MAX;
    Selector.dirty = true;
}

static void search_open(Rect box, uint32_t action) {
    if (search_slot(action) == SearchableActions) return;
    search_close();
    CheatSelectorSearch = CheatSearchAllocate(sizeof(*CheatSelectorSearch));
    if (!CheatSelectorSearch) return;
    Selector.results = NULL;
    Selector.capacity = 0;
    Selector.incomplete = false;
    Selector.filter = SearchAll;
    Selector.action = action;
    Selector.query[0] = Selector.length = Selector.count = 0;
    Selector.command = Selector.surrogate = 0;
    Selector.page_size = (uint16_t)search_page_size(box);
    search_changed();
    const uint32_t slot = search_slot(action);
    if (slot < SearchableActions && CheatSearchPreferences && CheatSearchPreferences[slot].saved) {
        const SearchPreference *pref = &CheatSearchPreferences[slot];
        Selector.filter = pref->filter < search_filter_count() ? pref->filter : SearchAll;
        Selector.length = pref->length;
        for (uint32_t i = 0; i <= pref->length; ++i) Selector.query[i] = pref->query[i];
        Selector.restore_choice = pref->choice;
    }
}

static uint32_t search_copy_name(uint32_t *out, const uint32_t *source) {
    uint32_t length = 0;
    while (source && source[length] && length + 1 < SearchNameCapacity) {
        out[length] = source[length];
        ++length;
    }
    out[length] = 0;
    return length;
}

static bool search_choice_name(uint32_t action, uint32_t option, uint32_t *text) {
    text[0] = 0;
    if (native_picker(action))
        return CheatLogisticsChoice(action, (int32_t)option, 0, text, SearchNameCapacity) >= 0;
    if (action == 50 || action == 57 || action==61 || action==137) return extended_choice_name(action, option, text, SearchNameCapacity);
    if (action == 24) {
        if (option >= option_count(action)) return false;
        if (!option) {
            search_copy_name(text, chinese() ? U"暂停随机事件" : U"Pause random events");
            return true;
        }
        const uint32_t *caption = event_caption(text, SearchNameCapacity, CheatEventName(option));
        if (caption != text) search_copy_name(text, caption);
        return text[0] != 0;
    }
    if (action == 18) {
        if (option > INT32_MAX) return false;
        uint32_t *out = copy_course_name(text, SearchNameCapacity - 13, (int32_t)option);
        if (out == text) return false;
        copy_text(&out, U" #");
        copy_count(&out, option);
        *out = 0;
        return true;
    }
    return false;
}

static bool search_matches_text(const uint32_t *text) {
    const uint32_t length = Selector.length;
    if (!length) return true;
    uint32_t size = 0;
    while (text[size] && size + 1 < SearchNameCapacity) ++size;
    if (!size) return false;
    const WideText name = {text, 0, size, size < 4 ? 4 : size};
    const WideText query = {Selector.query, 0, length, length < 4 ? 4 : length};
    return CheatSelectorMatches(&name, &query);
}

static bool search_ascii_alias(uint32_t action, uint32_t option) {
    uint32_t text[SearchNameCapacity];
    if (action == 24) {
        if (!option) return search_matches_text(U"Pause random events");
        ascii_title(text, SearchNameCapacity, CheatEventName(option));
        return search_matches_text(text);
    }
    if (action == 50) {
        for (uint32_t i = 0; i < COUNT(trait_names); ++i)
            if (trait_names[i].id == option) return search_matches_text(trait_names[i].name.en);
        return false;
    }
    if (!native_picker(action) || !CheatSearchDefinitions || CheatSearchDefinitionCount <= 0 ||
        option >= (uint32_t)CheatSearchDefinitionCount) return false;
    const NativeName *name = (const NativeName *)(CheatSearchDefinitions + (size_t)option * 0x198);
    const char *identifier = name->capacity < 16 ? name->value.inline_text : name->value.long_text;
    if (!identifier || !name->length || name->length > 80 || name->length > name->capacity) return false;
    ascii_title(text, SearchNameCapacity, identifier);
    if (search_matches_text(text)) return true;
    if (action == 9 && option != 0x174 && option != 0x1aa && name->length > 4) {
        // Native agronomy identifiers contain the species and a Plant or Tree suffix.
        // Match the English species plus Seed even when the display language is Chinese.
        const char *start = identifier;
        if (identifier[0] == 'C' && identifier[1] == 'r' && identifier[2] == 'o' && identifier[3] == 'p')
            start += 4;
        uint32_t end = 0;
        ascii_title(text, SearchNameCapacity, start);
        while (text[end]) ++end;
        if (end >= 6 && text[end - 6] == ' ' && text[end - 5] == 'P' && text[end - 4] == 'l' &&
            text[end - 3] == 'a' && text[end - 2] == 'n' && text[end - 1] == 't') end -= 6;
        if (end + 6 < SearchNameCapacity) {
            uint32_t *tail = text + end;
            copy_text(&tail, U" Seed");
            *tail = 0;
            return search_matches_text(text);
        }
    }
    return false;
}

static bool search_append(uint32_t value) {
    if (Selector.count == Selector.capacity) {
        if (Selector.capacity > UINT32_MAX / 2) return false;
        const uint32_t capacity = Selector.capacity ? 2 * Selector.capacity : 32;
        uint32_t *items = CheatSearchAllocate((size_t)capacity * sizeof(*items));
        if (!items) return false;
        for (uint32_t i = 0; i < Selector.count; ++i) items[i] = Selector.results[i];
        if (Selector.results) CheatSearchFree(Selector.results);
        Selector.results = items;
        Selector.capacity = capacity;
    }
    Selector.results[Selector.count++] = value;
    return true;
}

static bool search_add_if_matching(uint32_t action, uint32_t value, const uint32_t *text) {
    if (action == 9 && !catalog_accepts(value)) return true;
    if (action == 24 && (catalog_selected_flags() & 32) && !value) return true;
    if (Selector.filter != SearchAll) {
        const bool seed = value - 0x175u <= 3 || value - 0x17au <= 6 || value - 0x19eu <= 4;
        const uint32_t group = seed ? SearchSeeds : value == 0x174u || value == 0x1aau ? SearchFertilizer : SearchOther;
        if (group != Selector.filter) return true;
    }
    if (!search_matches_text(text) && !search_ascii_alias(action, value)) return true;
    if (search_append(value)) return true;
    Selector.incomplete = true;
    return false;
}

static void search_refresh(void) {
    if (!Selector.dirty) return;
    Selector.dirty = false;
    const uint32_t action = Selector.action;
    Selector.count = 0;
    Selector.incomplete = false;
    uint32_t text[SearchNameCapacity];
    if (native_picker(action)) {
        for (int32_t previous = -1;;) {
            const int32_t next = CheatLogisticsChoice(action, previous, 1, text, SearchNameCapacity);
            if (next <= previous || !search_add_if_matching(action, (uint32_t)next, text)) break;
            previous = next;
        }
    } else {
        const uint32_t limit = action == 24 ? option_count(action) : action == 50 ? 39 : (action == 57 || action==137) ? 64 : action==61 ? 512 : INT32_MAX;
        for (uint32_t option = 0; option < limit; ++option) {
            const int32_t value = action == 18 ? read_cheat(action, 0, option, 0) : (int32_t)option;
            if (value < 0) break;
            if (search_choice_name(action, (uint32_t)value, text) &&
                !search_add_if_matching(action, (uint32_t)value, text)) break;
        }
    }
    if (Selector.restore_choice != UINT32_MAX) {
        for (uint32_t i = 0; i < Selector.count; ++i) {
            if (Selector.results[i] != Selector.restore_choice) continue;
            Selector.selected = i;
            Selector.first = i / Selector.page_size * Selector.page_size;
            break;
        }
        Selector.restore_choice = UINT32_MAX;
    }
}

static void search_input_point(uint32_t point) {
    uint32_t length = Selector.length;
    if (point == 8) {
        if (!length) return;
        --length;
    } else {
        if (point < 32 || point == 127 || point > 0x10ffff || length + 1 >= SearchQueryCapacity) return;
        Selector.query[length++] = point;
    }
    Selector.query[length] = 0;
    Selector.length = length;
    search_changed();
}

bool CheatSearchCapture(uint32_t message, uint64_t wparam) {
    if (enabled_scroll(message, wparam)) return true;
    if (catalog_capture(message, wparam)) return true;
    if (personnel_course_capture(message, wparam) || extended_list_capture(message, wparam)) return true;
    if (message == 0x20a && CheatPanelState.open && Input && Viewport && Game && !Game[0xe4f] &&
        !CheatAppearance.open && !CheatPanelSession.category_menu && !CheatPanelState.release_confirm &&
        CheatPanelState.field != FixedOpen && catalog_detail_ready()) {
        const SuiteLayout layout = suite_layout(entry_box());
        const int32_t x=READ(int32_t,Input,0x154), y=READ(int32_t,Input,0x158), delta=(int16_t)(wparam>>16);
        if (search_active() && contains(selector_box(layout),x,y)) {
            if (delta) Selector.command = delta > 0 ? 0x21 : 0x22;
            return true;
        }
        if (!search_active() && delta && contains(layout.detail,x,y) &&
            (extended_number_wheel(layout,x,y,delta) || classic_wheel(layout,x,y,delta))) return true;
    }
    if (!search_active() || !CheatPanelState.open || !Game || Game[0xe4f]) return false;
    const uint32_t active = extended_current();
    if (CheatPanelState.action != Selector.action && active != Selector.action &&
        !(active == 52 && Selector.action == 50)) return false;
    if (message == 0x100) { // WM_KEYDOWN. WndProc receives the text separately as WM_CHAR.
        if (wparam == 0x1b || wparam == 0x0d || (wparam >= 0x21 && wparam <= 0x28))
            Selector.command = (uint32_t)wparam;
        return true;
    }
    if (message != 0x102 && message != 0x109) return false; // WM_CHAR and WM_UNICHAR
    if (wparam > 0x10ffff || (message == 0x109 && wparam == 0xffff)) return false;
    uint32_t point = (uint32_t)wparam;
    if (point >= 0xd800 && point <= 0xdbff) {
        Selector.surrogate = point;
        return true;
    }
    const uint32_t high = Selector.surrogate;
    Selector.surrogate = 0;
    if (point >= 0xdc00 && point <= 0xdfff) {
        if (!high) return true;
        point = 0x10000 + ((high - 0xd800) << 10) + point - 0xdc00;
    }
    search_input_point(point);
    return true;
}

static Rect search_query_box(Rect box) { return (Rect){box.x + 8, box.y + 32, box.width - 16, 24}; }
static Rect search_filter_box(Rect box, uint32_t option, uint32_t choices) {
    const int32_t pitch = (box.width - 13) / (int32_t)choices;
    return (Rect){box.x + 8 + (int32_t)option * pitch, box.y + SearchRowTop - 2, pitch - 3, 20};
}
static Rect search_row_box(Rect box, uint32_t row) {
    const int32_t height = search_row_height();
    return (Rect){box.x + 8, box.y + search_row_top() + (int32_t)row * height, box.width - 16, height - 2};
}
static Rect search_arrow_box(Rect box, bool next) {
    return (Rect){next ? box.x + box.width - 46 : box.x + 10, box.y + box.height - 25, 36, 20};
}
static Rect search_close_box(Rect box) { return (Rect){box.x + box.width - 61, box.y + 5, 52, 20}; }
static Rect search_clear_box(Rect box) { return (Rect){box.x + box.width - 33, box.y + 33, 24, 22}; }

static uint32_t search_hit(Rect box, int32_t x, int32_t y) {
    if (!search_active()) return 0;
    search_refresh();
    if (!contains(box, x, y)) return SearchOutside;
    if (contains(search_close_box(box), x, y)) return SearchClose;
    if (Selector.length && contains(search_clear_box(box), x, y)) return SearchClear;
    if (contains(search_arrow_box(box, false), x, y)) return SearchPrevious;
    if (contains(search_arrow_box(box, true), x, y)) return SearchNext;
    const uint32_t filters = search_filter_count();
    for (uint32_t n = 0; n < filters; ++n)
        if (contains(search_filter_box(box, n, filters), x, y)) return SearchFilterFirst + n;
    for (uint32_t row = 0; row < search_page_size(box) && Selector.first + row < Selector.count; ++row)
        if (contains(search_row_box(box, row), x, y)) return SearchRowFirst + row;
    return SearchBackground;
}

static void search_select(uint32_t index) {
    if (index >= Selector.count) return;
    uint32_t text[SearchNameCapacity];
    const uint32_t value = Selector.results[index];
    if (!search_choice_name(Selector.action, value, text)) { search_changed(); return; }
    if (Selector.action == 50 || Selector.action == 57 || Selector.action==61 || Selector.action==137) extended_select_choice(Selector.action, value);
    else CheatPanelState.option = value;
    Selector.selected = index;
    CheatPanelState.outcome = NoOutcome;
    CheatPanelState.result = 0;
    search_close();
}

static void search_page(bool next) {
    const uint32_t page = Selector.page_size;
    const uint32_t first = Selector.first;
    if (next && first + page < Selector.count) Selector.first += page;
    else if (!next && first) Selector.first = first > page ? first - page : 0;
    Selector.selected = Selector.first;
}

static void search_activate(Rect box, uint32_t hit) {
    if (!search_active()) return;
    Selector.page_size = (uint16_t)search_page_size(box);
    if (hit == SearchClear) {
        Selector.query[0] = Selector.length = Selector.filter = 0;
        search_changed();
    } else if (hit == SearchClose || hit == SearchOutside) search_close();
    else if (hit == SearchPrevious || hit == SearchNext) search_page(hit == SearchNext);
    else if (hit >= SearchFilterFirst && hit <= SearchFilterLast) {
        const uint32_t filter = hit - SearchFilterFirst;
        if (filter < search_filter_count() && Selector.filter != filter) {
            Selector.filter = (uint8_t)filter;
            search_changed();
        }
    }
    else if (hit >= SearchRowFirst && hit <= SearchRowLast)
        search_select(Selector.first + hit - SearchRowFirst);
}

static bool search_keys(void) {
    if (!search_active()) return false;
    search_refresh();
    const uint32_t key = Selector.command;
    Selector.command = 0;
    if (key == 0x1b) search_close();
    else if (key == 0x0d) search_select(Selector.selected);
    else if (key == 0x21 || key == 0x22) search_page(key == 0x22);
    else if ((key == 0x26 || key == 0x28) && Selector.count) {
        uint32_t selected = Selector.selected;
        if (key == 0x26 && selected) --selected;
        else if (key == 0x28 && selected + 1 < Selector.count) ++selected;
        Selector.selected = selected;
        if (selected < Selector.first || selected >= Selector.first + Selector.page_size)
            Selector.first = selected / Selector.page_size * Selector.page_size;
    }
    return key != 0;
}

static void search_fit_query(uint32_t *text, int32_t pixels, int32_t size) {
    const uint32_t length = text_length(text);
    if (!length || pixels <= 0) return;
    if (text_width(text, length, (float)size) <= (float)pixels) return;
    const float room = (float)pixels - text_width(U"…", 1, (float)size);
    uint32_t first = 1, last = length;
    while (first < last) {
        const uint32_t middle = first + (last - first) / 2;
        if (text_width(text + middle, length - middle, (float)size) <= room) last = middle;
        else first = middle + 1;
    }
    const uint32_t kept = length - first;
    for (uint32_t i = 0; i < kept; ++i) text[i + 1] = text[first + i];
    text[0] = 0x2026;
    text[kept + 1] = 0;
}

static void draw_search(Rect box) {
    if (!search_active()) return;
    search_refresh();
    Selector.page_size = (uint16_t)search_page_size(box);
    frame_surface(box);
    fit_label((Rect){box.x + 8, box.y + 5, box.width - 72, 24}, caption(&search_title), Ink, 15, true);
    surface_button(search_close_box(box), caption(&close_label), false, true, false, 13);

    const Rect query = search_query_box(box);
    const Rect query_text = {query.x, query.y, search_clear_box(box).x - query.x, query.height};
    surface_button(query, U"", true, true, true, 13);
    if (Selector.length) {
        uint32_t text[SearchNameCapacity];
        search_copy_name(text, Selector.query);
        search_fit_query(text, query_text.width - 10, appearance_size(13, query.height));
        fit_label(query_text, text, Ink, 13, true);
        surface_button(search_clear_box(box), caption(&search_reset), false, true, false, 13);
    } else fit_label(query_text, caption(&search_hint), MutedInk, 13, true);

    const uint32_t filters = search_filter_count();
    for (uint32_t n = 0; n < filters; ++n) {
        const Rect filter = search_filter_box(box, n, filters);
        const bool active = n == Selector.filter;
        surface_button(filter, caption(&search_filters[n]), active, true, false, box.width < 270 ? 11 : 13);
    }

    const uint32_t count = Selector.count, first = Selector.first;
    for (uint32_t row = 0; row < Selector.page_size && first + row < count; ++row) {
        const Rect line = search_row_box(box, row);
        uint32_t text[SearchNameCapacity];
        if (!search_choice_name(Selector.action, Selector.results[first + row], text)) continue;
        surface_button(line, text, first + row == Selector.selected, true, true, 13);
    }
    if (!count) fit_label(search_row_box(box, 0), caption(&search_empty), MutedInk, 13, true);

    surface_button(search_arrow_box(box, false), caption(&arrow_left), false, first != 0, false, 13);
    surface_button(search_arrow_box(box, true), caption(&arrow_right), false, first + Selector.page_size < count, false, 13);
    uint32_t matches[13], *tail = matches;
    copy_count(&tail, count);
    *tail = 0;
    fit_label((Rect){box.x + 51, box.y + box.height - 26, box.width - 102, 22},
              Selector.incomplete ? caption(&search_incomplete) : matches, AccentInk, 13, false);
}

#undef Selector
