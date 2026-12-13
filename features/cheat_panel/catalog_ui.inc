/* Native compact catalog navigation; all draw and hit routes share these rectangles. */
enum { CatalogCategoryHit = 1000, CatalogModeHit = CatalogCategoryHit + CatalogSystemCount, CatalogFilterHit,
       CatalogQueryHit, CatalogPreviousHit, CatalogNextHit, CatalogSystemsUp, CatalogSystemsDown,
       CatalogEntryHit = 1100 };
_Static_assert(CatalogSystemsDown < CatalogEntryHit && CatalogEntryHit + CatalogEntryCapacity <= 2000,
               "catalog mouse targets must not overlap grouped controls");
static int32_t grouped_index(uint32_t index);
static int32_t grouped_current(void);
static bool group_dirty(uint32_t index);
#include "catalog_sections.inc"
enum {
    NavOrdinary, NavFavorites, NavRecent, NavContext, NavTabCount,
    NavFavoriteHit = 2100, NavClearQuery, NavJump, NavTabFirst,
    NavBackHit = NavTabFirst + NavTabCount, NavRelatedFirst,
    NavSectionHit = NavRelatedFirst + 2, NavLast = 2249
};
_Static_assert(NavSectionHit + COUNT(catalog_sections) < NavLast, "section hit ids");
enum { NavRecordMagic = 0x514e5646, NavRecordVersion = 1 };
typedef struct {
    uint32_t magic, version, flags, reserved;
    /* Stable request identity rather than a visible row, position or translated title. */
    uint32_t favorites[384];
} NavProfile;
_Static_assert(sizeof(NavProfile)==1552,"navigation preferences format");

typedef struct {
    uint32_t values[5], baseline[5], mask, edit, result;
    uint8_t initialized, wrote, focus;
    int32_t outcomes[5];
} PanelGroupDraft;
typedef struct {
    uint32_t category, selected, first[CatalogSystemCount], remembered[CatalogSystemCount], system_first;
    bool reveal_system, reveal_entry;
    uint32_t query[64], length, surrogate;
    bool wide, active_only, query_focus, initialized;
    bool saved[CatalogEntryCapacity];
    ActionDraft basic[CatalogEntryCapacity];
    ExtendedDraft extended[CatalogEntryCapacity];
    FundsDraft funds[CatalogEntryCapacity][2];
    bool cache_valid;
    uint32_t search_first;
    CheatSelectionSnapshot selections[CatalogEntryCapacity];
    uint32_t shared_inmate_security;
    uint32_t active_first;
    TextTooltip tooltip;
    PanelGroupDraft groups[40];
    uint32_t enabled_cache[CatalogEntryCapacity], enabled_count, enabled_frame, enabled_at;
    bool enabled_valid, enabled_flags[CatalogEntryCapacity];
    uint64_t enabled_tick;
    uint32_t farm_counts[8];
    bool farm_valid;
    NavProfile profile;
    uint32_t tab, tab_first[NavTabCount], cursor, key_command;
    uint32_t last[16], last_count, sequence[CatalogEntryCapacity], sequence_count;
    uint32_t section[CatalogEntryCapacity], anchor[CatalogEntryCapacity];
    uint32_t result_indices[CatalogEntryCapacity], result_count;
    uint32_t group_live[40], group_total[40];
    uint32_t setting_flags;
    bool order_ready, choose_result, favorite_error, section_menu, show_cursor;
    bool direct[CatalogEntryCapacity];
    uint32_t live_value[CatalogEntryCapacity];
    uint8_t value_type[CatalogEntryCapacity];
    uint32_t jump_section, history[8][2], history_count;
    void *interaction;
} CatalogUIState;
extern CatalogUIState *CheatCatalogState;
static TextTooltip *catalog_tooltip(void) {
    return CheatCatalogState ? &CheatCatalogState->tooltip : NULL;
}
extern bool CheatSelectorMatches(const WideText *name, const WideText *query);
static void catalog_select(uint32_t index);

static void context_refresh(void);
static int32_t context_rank(uint32_t catalog_index);
static const uint32_t *context_caption(void);
static void reset_entry_transients(void);
static bool catalog_detail_ready(void);
static const uint16_t navigation_filename[]=u"qol-cheats-navigation.dat";
_Static_assert(COUNT(navigation_filename) <= 31,"profile path suffix");
static uint32_t favorite_key(uint32_t index) {
    if (index>=COUNT(catalog_entries)) return 0;
    const CatalogEntry *e=&catalog_entries[index];
    if (!e->action || e->action>255 || e->kind>=4096 || e->flags>=128 ||
        (e->field!=UINT32_MAX && e->field>=31)) return 0;
    return (e->action<<24)|(e->kind<<12)|(e->flags<<5)|((e->field+1u)&31u);
}
static void load_navigation(NavProfile *prefs) {
    if (read_profile_record(navigation_filename,prefs,sizeof(*prefs)) &&
        prefs->magic==NavRecordMagic && prefs->version==NavRecordVersion &&
        !(prefs->flags&~(NavHideMoney|NavHideContext)) && !prefs->reserved) return;
    prefs->magic=NavRecordMagic;
    prefs->version=NavRecordVersion;
    prefs->flags=prefs->reserved=0;
    for(uint32_t i=0;i<COUNT(prefs->favorites);++i)prefs->favorites[i]=0;
}
static bool store_navigation(void) {
    if(!CheatCatalogState)return false;
    NavProfile *p=&CheatCatalogState->profile;
    p->magic=NavRecordMagic;
    p->version=NavRecordVersion;
    return write_profile_record(navigation_filename,p,sizeof(*p));
}
static uint32_t favorite_slot(uint32_t index) {
    NavProfile *prefs=&CheatCatalogState->profile;
    const uint32_t key=favorite_key(index);
    if(key) for(uint32_t i=0;i<COUNT(prefs->favorites);++i)if(prefs->favorites[i]==key)return i;
    return UINT32_MAX;
}
static bool catalog_is_favorite(uint32_t index) { return favorite_slot(index)!=UINT32_MAX; }
static void catalog_favorite(void) {
    CatalogUIState *st=CheatCatalogState;
    if(!st||!catalog_detail_ready())return;
    NavProfile *p=&st->profile;
    const uint32_t key=favorite_key(st->selected);
    uint32_t slot=favorite_slot(st->selected);
    if(slot==UINT32_MAX)for(uint32_t i=0;i<COUNT(p->favorites);++i)if(!p->favorites[i]){slot=i;break;}
    if(!key || slot==UINT32_MAX){st->favorite_error=true;return;}
    const uint32_t before=p->favorites[slot];
    p->favorites[slot]=before?0:key;
    st->favorite_error=!store_navigation();
    if(st->favorite_error)p->favorites[slot]=before;
    else if(st->tab==NavFavorites&&!st->length){
        st->cache_valid=false;
        if(before)st->choose_result=true;
    }
}
static void navigation_settings_open(void) {
    if(CheatCatalogState)CheatCatalogState->setting_flags=CheatCatalogState->profile.flags;
}
static uint32_t navigation_settings_flags(void) {
    return CheatCatalogState?CheatCatalogState->setting_flags:0;
}
static void navigation_settings_toggle(uint32_t flags) {
    if(CheatCatalogState)CheatCatalogState->setting_flags^=flags;
}
static bool navigation_settings_apply(void) {
    CatalogUIState *st=CheatCatalogState;
    if(!st||st->profile.flags==st->setting_flags)return true;
    const uint32_t original=st->profile.flags;
    st->profile.flags=st->setting_flags;
    if(!store_navigation()){st->profile.flags=original;return false;}
    if((st->profile.flags&NavHideContext)&&st->tab==NavContext){
        st->tab=NavOrdinary;
        if(!st->length)st->choose_result=false;
        st->cache_valid=false;
    }
    st->reveal_entry=true;
    return true;
}
static void catalog_recent(uint32_t index) {
    CatalogUIState *st=CheatCatalogState;
    if(index>=COUNT(catalog_entries))return;
    uint32_t pos=0;
    while(pos<st->last_count && st->last[pos]!=index)++pos;
    if(pos==st->last_count && st->last_count<COUNT(st->last))++st->last_count;
    if(pos==COUNT(st->last))--pos;
    for(;pos;--pos)st->last[pos]=st->last[pos-1];
    st->last[0]=index;
    if(st->tab==NavRecent && !st->length)st->cache_valid=false;
}
static bool catalog_detail_ready(void) {
    return CheatCatalogState && CheatCatalogState->selected<COUNT(catalog_entries) && !CheatCatalogState->choose_result;
}
static void catalog_prepare_order(void) {
    CatalogUIState *st=CheatCatalogState;
    if(st->order_ready)return;
    uint32_t anchors[COUNT(st->groups)];
    for(uint32_t g=0;g<COUNT(anchors);++g)anchors[g]=UINT32_MAX;
    for(uint32_t i=0;i<COUNT(catalog_entries);++i){
        st->section[i]=UINT32_MAX;
        st->anchor[i]=UINT32_MAX;
    }
    st->sequence_count=0;
    /* Future entries without a section remain reachable at the end of their system. */
    for(uint32_t s=0;s<=COUNT(catalog_sections);++s){
        const CatalogSection *sec=s<COUNT(catalog_sections)?&catalog_sections[s]:NULL;
        const uint32_t count=sec?sec->count:COUNT(catalog_entries);
        for(uint32_t j=0;j<count;++j){
            const uint32_t i=sec?sec->items[j]:j;
            if(i>=COUNT(catalog_entries)||st->anchor[i]!=UINT32_MAX||
               (sec&&catalog_entries[i].category!=sec->category))continue;
            const int32_t g=grouped_index(i);
            if(g>=0 && anchors[g]!=UINT32_MAX){
                st->anchor[i]=anchors[g];
                st->section[i]=st->section[anchors[g]];
                continue;
            }
            if(g>=0)anchors[g]=i;
            st->anchor[i]=i;
            st->section[i]=s;
            st->sequence[st->sequence_count++]=i;
        }
    }
    st->order_ready=true;
}
static void catalog_reset(void) {
    if(CheatCatalogState&&CheatCatalogState->interaction)CheatSearchFree(CheatCatalogState->interaction);
    if (CheatCatalogState) CheatSearchFree(CheatCatalogState);
    CheatCatalogState = NULL;
}
static bool catalog_ensure(void) {
    if (CheatCatalogState) return true;
    CatalogUIState *state = CheatSearchAllocate(sizeof(*state));
    if (!state) return false;
    for (size_t i = 0; i < sizeof(*state); ++i) ((Byte *)state)[i] = 0;
    for (uint32_t i = 0; i < CatalogSystemCount; ++i) state->remembered[i] = UINT32_MAX;
    state->selected = UINT32_MAX;
    load_navigation(&state->profile);
    CheatCatalogState = state;
    catalog_select(0);
    return true;
}
static bool catalog_wide_available(void) { return READ(int32_t, Viewport, 0x20) >= 760 && cheat_dock_panel_height(entry_box(), 406) >= 330; }
static bool catalog_wide(void) { return CheatCatalogState && CheatCatalogState->wide && catalog_wide_available(); }
static uint32_t *catalog_first(void) {
    CatalogUIState *s=CheatCatalogState;
    if(s->length)return &s->search_first;
    return s->tab&&s->tab<NavTabCount?&s->tab_first[s->tab]:&s->first[s->category];
}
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
        DraftInitialized};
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
/* The stock picker also enumerates fertilizers. Only a seed may be
 * preselected, including after an old per-command draft is restored. */
static uint32_t catalog_seed_option(const CatalogEntry *entry,uint32_t current) {
    uint32_t title[44];
    if(catalog_picker_accepts(entry,current) &&
       CheatLogisticsChoice(9,(int32_t)current,0,title,COUNT(title))==(int32_t)current)return current;
    for(int32_t prev=-1;prev<4096;){
        const int32_t next=CheatLogisticsChoice(9,prev,1,title,COUNT(title));
        if(next<=prev||next>=4096)break;
        if(catalog_picker_accepts(entry,(uint32_t)next))return (uint32_t)next;
        prev=next;
    }
    return UINT32_MAX;
}
static void catalog_select(uint32_t index) {
    if (!CheatCatalogState || index >= COUNT(catalog_entries) || catalog_entries[index].category >= CatalogSystemCount) return;
    catalog_save();
    CatalogUIState *state = CheatCatalogState;
    const CatalogEntry *entry = &catalog_entries[index];
    if(state->selected!=index)reset_entry_transients();
    state->choose_result=state->show_cursor=state->favorite_error=false;
    state->key_command=state->surrogate=0;
    state->selected = index;
    if (!state->length && state->category != entry->category) state->cache_valid = false;
    state->category = entry->category;
    state->reveal_system = state->reveal_entry = true;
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
            CheatPanelSession.restore_selected = false;
        }
        if (entry->flags & CatalogVariant) CheatPanelState.variant = entry->kind;
        if (entry->flags & CatalogHold) { CheatPanelState.option = 0; CheatPanelState.variant = 1; }
        if (entry->flags & CatalogOnce) { CheatPanelState.variant = 0; if (entry->action == 24 && !CheatPanelState.option) CheatPanelState.option = 1; }
        if(entry->action==9)CheatPanelState.option=entry->kind?entry->kind:catalog_seed_option(entry,CheatPanelState.option);
        CheatAreaImportSelection(entry->action, &state->selections[index]);
        refresh_area_preview();
    } else if (ensure_extended()) {
        if (state->saved[index]) *ext_draft(entry->action) = state->extended[index];
        else *ext_draft(entry->action) = (ExtendedDraft){.sender = UINT64_MAX, .receiver = UINT64_MAX, .scope = 0};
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
    if (id == 142 || id == 33 || id == 36 || (id >= 40 && id <= 43)) return CheatPowerActive(id, entry->field) > 0;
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
            /* The enabled list represents the entire prison. A local draft,
               including a just-removed area, must not hide another active rule. */
            const bool full_query=id>ExtendedClassicLast && (ext_action(id)->flags&ExtArea);
            if (!full_query && draft->scope == PointScope && draft->has_point) {
                request.left = request.right = draft->point[0]; request.top = request.bottom = draft->point[1];
                request.target = draft->point_target;
            } else if (!full_query && draft->scope == RectangleScope && draft->has_rectangle) {
                request.left = draft->rectangle[0]; request.top = draft->rectangle[1]; request.right = draft->rectangle[2]; request.bottom = draft->rectangle[3];
            }
            if (id == 43) { request.target = draft->sender; request.hours = (uint32_t)(draft->receiver >> 32); request.flags = (uint32_t)draft->receiver; }
            if (id == 57) request.kind = draft->choice;
        }
        if(id==137 && field==1) {
            request.flags=UINT32_MAX;
            return RunExtendedCheat(&request)>0;
        }
        if (id==61) request.amount=UINT32_MAX;
        const int32_t value = RunExtendedCheat(&request);
        if (value < 0) return false;
        const uint32_t shown=ext_field(id,field)->type;
        if(CheatCatalogState && !(ext_action(id)->flags&ExtArea) &&
           (shown==ExtRate||shown==ExtPercent||shown==ExtDays||shown==ExtMinutes||shown==ExtCash||shown==ExtTempo)){
            CheatCatalogState->live_value[index]=(uint32_t)value;
            CheatCatalogState->value_type[index]=(uint8_t)(shown+1);
        }
        if ((id==105 && field==1) || id==111 || id==60 || id==63 || id==110 || (id==103 && field==3) || id==80 || id == 75 || id == 97 || id == 147 || (id == 71 && (field == 1 || field == 2))) return true;
        const uint32_t type = ext_field(id, field)->type;
        if (id == 40) return value != 5000;
        if (type == ExtRate || id==134) return value != CheatRateUnit;
        return value > 0;
    }
    if ((entry->flags & CatalogOnce) || (id == 36 && entry->field == 0)) return false;
    if (!(actions[id - 1].inputs & Switch)) return false;
    if (id == 13 || id == 14) return CheatPanelState.saved_lock[id - 13] != 0;
    if (id == 19) return active_needs(entry->kind) != 0;
    return read_cheat(id, entry->kind, 0, 0) > 0;
}
#include "catalog_shortnames.inc"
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
    /* The text actually shown on narrow panels must itself be searchable. */
    if (index<COUNT(compact_catalog_titles) && compact_catalog_titles[index].en[0]) {
        const CompactCatalogTitle *title=&compact_catalog_titles[index];
        const uint32_t e=text_length(title->en), z=text_length(title->zh);
        const WideText brief_en={title->en,0,e,e<4?4:e}, brief_zh={title->zh,0,z,z<4?4:z};
        if (CheatSelectorMatches(&brief_en,&query) || CheatSelectorMatches(&brief_zh,&query)) return true;
    }
    if (entry->action==4) {
        const uint32_t *legacy=U"无限供水供电";
        const WideText old={legacy,0,text_length(legacy),text_length(legacy)};
        const uint32_t *english=U"Unlimited water and power";
        const WideText old_en={english,0,25,25};
        return CheatSelectorMatches(&old,&query)||CheatSelectorMatches(&old_en,&query);
    }
    return false;
}
static bool catalog_direct_match(uint32_t index) {
    const CatalogEntry *entry=&catalog_entries[index];
    const CatalogUIState *state=CheatCatalogState;
    const WideText query={state->query,0,state->length,state->length<4?4:state->length};
    const uint32_t n=text_length(entry->title.english),m=text_length(entry->title.chinese);
    const WideText en={entry->title.english,0,n,n<4?4:n}, zh={entry->title.chinese,0,m,m<4?4:m};
    return CheatSelectorMatches(&en,&query)||CheatSelectorMatches(&zh,&query);
}
static bool catalog_row_selected(uint32_t index) {
    const CatalogUIState *st=CheatCatalogState;
    return catalog_detail_ready() && (index==st->selected ||
        (!st->length&&st->tab==NavOrdinary&&grouped_same(index,st->selected)));
}
/* Cache only the presentation order. A search hit identifies the exact member,
 * even when the ordinary catalog collapses several fields into a single row. */
static uint32_t catalog_results(uint32_t *entries) {
    CatalogUIState *st=CheatCatalogState;
    catalog_prepare_order();
    if(!st->cache_valid){
        uint32_t n=0;
        uint32_t *results=st->result_indices;
        if(st->length){
            bool found[COUNT(st->groups)]={false};
            for(uint32_t i=0;i<COUNT(catalog_entries);++i){
                st->direct[i]=catalog_direct_match(i);
                if(st->direct[i]){
                    results[n++]=i;
                    const int32_t g=grouped_index(i);
                    if(g>=0)found[g]=true;
                }
            }
            for(uint32_t j=0;j<st->sequence_count;++j){
                const uint32_t i=st->sequence[j];
                const int32_t g=grouped_index(i);
                if(!st->direct[i] && (g<0||!found[g]) && catalog_matches(i))results[n++]=i;
            }
        } else if(st->tab==NavRecent){
            for(uint32_t i=0;i<st->last_count;++i)results[n++]=st->last[i];
        } else if(st->tab==NavFavorites) {
            for(uint32_t i=0;i<COUNT(catalog_entries);++i)
                if(catalog_is_favorite(i))results[n++]=i;
        } else if(st->tab==NavContext) {
            for(uint32_t j=0;j<st->sequence_count;++j){
                const uint32_t i=st->sequence[j];
                const int32_t rank=context_rank(i);
                if(rank<=0)continue;
                uint32_t slot=n++;
                while(slot && context_rank(results[slot-1])<rank){
                    results[slot]=results[slot-1]; --slot;
                }
                results[slot]=i;
            }
        } else {
            for(uint32_t j=0;j<st->sequence_count;++j){
                const uint32_t i=st->sequence[j];
                if(catalog_entries[i].category==st->category)results[n++]=i;
            }
        }
        st->result_count=n;
        st->cache_valid=true;
        if(st->cursor>=n)st->cursor=n?n-1:0;
    }
    if(entries && entries!=st->result_indices)
        for(uint32_t i=0;i<st->result_count;++i)entries[i]=st->result_indices[i];
    return st->result_count;
}

static Rect catalog_query_rect(SuiteLayout layout) {
    const Rect p=layout.panel;
    const int32_t nav=dock_min(167,(p.width-164)*2/5+(p.width>=370?8:0));
    return (Rect){p.x+nav+14,p.y+8,p.width-nav-189,28};
}
static Rect catalog_clear_rect(SuiteLayout l) {
    const Rect q=catalog_query_rect(l);
    return (Rect){q.x+q.width-22,q.y,22,q.height};
}
static Rect catalog_favorite_rect(SuiteLayout l) {
    return (Rect){l.panel.x+l.panel.width-171,l.panel.y+8,48,28};
}
static Rect catalog_mode_rect(SuiteLayout l) {
    return (Rect){l.panel.x+l.panel.width-119,l.panel.y+8,38,28};
}
static Rect catalog_nav_rect(SuiteLayout layout, uint32_t side) {
    Rect r = {layout.panel.x + 10, layout.panel.y + 8, catalog_query_rect(layout).x - layout.panel.x - 16, 28};
    const int32_t width=layout.panel.width<460?16:22;
    if(side==0)r.width=width;
    else if(side==2){r.x+=r.width-width;r.width=width;}
    else{r.x+=width+2;r.width-=width*2+4;}
    return r;
}
static uint32_t catalog_system_rows(SuiteLayout layout) {
    return (uint32_t)dock_clamp((layout.systems.height - 42) / 23, 1, CatalogSystemCount);
}
static uint32_t catalog_system_first(SuiteLayout layout) {
    CatalogUIState *state = CheatCatalogState;
    const uint32_t rows = catalog_system_rows(layout), last = CatalogSystemCount - rows;
    if (state->system_first > last) state->system_first = last;
    if (state->reveal_system) {
        if (state->category < state->system_first) state->system_first = state->category;
        else if (state->category >= state->system_first + rows) state->system_first = state->category - rows + 1;
        state->reveal_system = false;
    }
    return state->system_first;
}
static Rect catalog_system_rect(SuiteLayout layout, uint32_t row) {
    const Rect r = layout.systems;
    return (Rect){r.x, r.y + 21 + (int32_t)row * 23, r.width, 22};
}
static Rect catalog_system_arrow(SuiteLayout layout, bool down) {
    const Rect r = layout.systems;
    return (Rect){r.x, down ? r.y + r.height - 20 : r.y, r.width, 20};
}
static Rect catalog_menu_rect(SuiteLayout layout) {
    const Rect p = layout.panel;
    return (Rect){p.x + 10, p.y + 43, p.width - 20, dock_min(240, p.height - 52)};
}
static Rect catalog_menu_entry(SuiteLayout layout, uint32_t index) {
    const Rect box = catalog_menu_rect(layout);
    const int32_t rows = (CatalogSystemCount + 2) / 3;
    const int32_t pitch = (box.height - 12) / rows, column = (box.width - 12) / 3;
    return (Rect){box.x + 6 + (int32_t)(index / rows) * column, box.y + 6 + (int32_t)(index % rows) * pitch, column - 3, pitch - 3};
}
static Rect catalog_filter_rect(SuiteLayout layout) { return (Rect){layout.list.x, layout.list.y, layout.list.width, 23}; }
static bool catalog_money_visible(SuiteLayout layout) {
    return !(CheatCatalogState->profile.flags&NavHideMoney) &&
        layout.list.height>=164 && layout.list.width>=112;
}
static Rect catalog_tabs_rect(SuiteLayout l) {
    return (Rect){l.list.x,l.list.y+l.list.height-23,l.list.width,23};
}
static uint32_t catalog_tabs(void) {
    return CheatCatalogState->profile.flags&NavHideContext?NavTabCount-1:NavTabCount;
}
static Rect catalog_page_rect(SuiteLayout layout, uint32_t index) {
    Rect r=catalog_tabs_rect(layout);
    r.y-=catalog_money_visible(layout)?52:26;
    const int32_t w=dock_min(25,r.width/5);
    if(index==0)r.width=w;
    else if(index==2){r.x+=r.width-w;r.width=w;}
    else{r.x+=w+2;r.width-=w*2+4;}
    return r;
}
static int32_t catalog_enabled_height(SuiteLayout layout) {
    const int32_t desired=enabled_expanded_height();
    /* Never take the last ordinary row, including the short-viewport layout. */
    const int32_t available=catalog_page_rect(layout,0).y-layout.list.y-26-layout.row_height;
    if(!desired||available<24)return 0;
    if(desired<=26)return 24;
    if(available>=76)return 76;
    return available>=54?54:24;
}
static Rect catalog_list_row(SuiteLayout layout, uint32_t row) {
    Rect r = action_row(layout, row);
    r.y += 26 + catalog_enabled_height(layout);
    return r;
}
static uint32_t catalog_page_rows(SuiteLayout layout) {
    const int32_t available = catalog_page_rect(layout, 0).y - layout.list.y - 26 - catalog_enabled_height(layout);
    return available > 0 ? (uint32_t)(available / layout.row_height) : 0;
}
static uint32_t catalog_position(const uint32_t *entries, uint32_t count, uint32_t rows) {
    CatalogUIState *state = CheatCatalogState;
    uint32_t *first = catalog_first();
    if (!rows) return 0;
    if (*first >= count) *first = count ? (count - 1) / rows * rows : 0;
    if (state->reveal_entry) {
        for (uint32_t i = 0; i < count; ++i)
            if (entries[i] == state->selected || (!state->length && state->tab==NavOrdinary && grouped_same(entries[i], state->selected))) {
                if (i < *first || i >= *first + rows) *first = i / rows * rows;
                break;
            }
        state->reveal_entry = false;
    }
    return *first;
}
static void catalog_scroll_systems(SuiteLayout layout, bool down, uint32_t steps) {
    const uint32_t first = catalog_system_first(layout), last = CatalogSystemCount - catalog_system_rows(layout);
    CheatCatalogState->system_first = down ? (uint32_t)dock_min((int32_t)(first + steps), (int32_t)last) :
                                             first > steps ? first - steps : 0;
}
static Rect catalog_quick_funds(SuiteLayout layout, uint32_t index) {
    Rect r=catalog_tabs_rect(layout);
    r.y-=26;
    return equal_button(r,2,index);
}
static uint32_t catalog_local_sections(uint32_t *ids) {
    uint32_t n=0;
    for(uint32_t i=0;i<COUNT(catalog_sections);++i)
        if(catalog_sections[i].category==CheatCatalogState->category)ids[n++]=i;
    return n;
}
static uint32_t catalog_visible_section(uint32_t count,uint32_t first,uint32_t rows) {
    const CatalogUIState *s=CheatCatalogState;
    if(!count || first>=count || s->length || s->tab!=NavOrdinary)return UINT32_MAX;
    for(uint32_t r=0;r<rows && first+r<count;++r){
        const uint32_t i=s->result_indices[first+r];
        if(i==s->selected || grouped_same(i,s->selected))return s->section[i];
    }
    return s->section[s->result_indices[first]];
}
static Rect catalog_jump_box(SuiteLayout l) {
    const int32_t width=dock_min(486,l.panel.width-26);
    uint32_t ids[COUNT(catalog_sections)];
    const int32_t rows=(int32_t)(catalog_local_sections(ids)+1)/2;
    const int32_t height=dock_min(122+36*dock_clamp(rows,1,3),l.panel.height-24);
    return (Rect){l.panel.x+(l.panel.width-width)/2,l.panel.y+(l.panel.height-height)/2,width,height};
}
static Rect catalog_jump_cell(SuiteLayout l,uint32_t row,uint32_t n) {
    const Rect box=catalog_jump_box(l);
    const uint32_t rows=(n+1)/2;
    const int32_t row_h=dock_min(36,(box.height-120)/(int32_t)(rows?rows:1));
    const Rect strip={box.x+6,box.y+32+(int32_t)(row/2)*row_h,box.width-12,row_h-3};
    return equal_button(strip,row+1==n&&n%2?1:2,row%2);
}
static Rect catalog_link_cell(SuiteLayout l,uint32_t slot) {
    const Rect b=catalog_jump_box(l);
    if(slot==2)return (Rect){b.x+b.width-115,b.y+4,108,24};
    return (Rect){b.x+6,b.y+b.height-61+28*(int32_t)slot,b.width-12,25};
}
static uint32_t catalog_related_target(uint32_t slot) {
    const CatalogUIState *s=CheatCatalogState;
    if(slot>=2 || s->jump_section>=COUNT(catalog_relations) ||
       catalog_sections[s->jump_section].category!=s->category)return UINT32_MAX;
    uint32_t target=catalog_relations[s->jump_section][slot];
    /* Reach the precise complementary field, even in a grouped editor. */
    if(s->selected<COUNT(catalog_entries) && s->section[s->selected]==s->jump_section){
        const uint32_t i=s->selected;
        if(i==106 && slot==1)target=107;                         /* all wages -> by job */
        if(i>=107 && i<=110 && slot==1)target=106;              /* by job -> all wages */
        if(i==19 && slot==1)target=69;                           /* intake income -> intake */
        if(i==69 && slot==1)target=19;
        if(i==179 && slot==1)target=180;                         /* pipe reach -> boiler */
        if(i==238 && slot==1)target=255;                         /* direct service -> kitchen training */
        if(i==74 && slot==1)target=76;                           /* group -> personal protection */
        if(i==75 && slot==1)target=76;
        if((i==45||i==46) && slot==0)target=i+19;               /* compost or premium */
        if((i==64||i==65) && slot==0)target=i-19;               /* corresponding shed stock */
        if(i==66 && slot==0)target=142;                          /* food -> kitchen */
        if(i==67 && slot==0)target=195;                          /* building supplies */
        if(i==111 && slot==0)target=66;
        if(i==112 && slot==0)target=5;
        if(i==113 && slot==0)target=195;
        if(i==114 && slot==0)target=44;
    }
    return target<COUNT(catalog_entries) && target!=s->selected?target:UINT32_MAX;
}
static void catalog_clear_query(void) {
    CatalogUIState *s=CheatCatalogState;
    s->query[0]=s->length=s->search_first=s->surrogate=s->key_command=0;
    s->query_focus=s->choose_result=s->cache_valid=s->show_cursor=false;
    s->reveal_entry=true;
}
static bool catalog_jump(uint32_t section) {
    CatalogUIState *st=CheatCatalogState;
    if(section>=COUNT(catalog_sections)||catalog_sections[section].category!=st->category)return false;
    st->tab=NavOrdinary;
    catalog_clear_query();
    const uint32_t n=catalog_results(NULL);
    for(uint32_t j=0;j<n;++j){
        const uint32_t i=st->result_indices[j];
        if(st->section[i]!=section)continue;
        catalog_select(i);
        *catalog_first()=j;
        st->reveal_entry=false;
        st->section_menu=false;
        return true;
    }
    return false;
}
static void catalog_change_tab(uint32_t tab) {
    CatalogUIState *s=CheatCatalogState;
    if(tab>=catalog_tabs())return;
    catalog_clear_query();
    if(tab==NavContext)context_refresh();
    s->tab=tab;
    s->choose_result=tab!=NavOrdinary;
    s->cursor=*catalog_first();
    s->reveal_entry=tab==NavOrdinary;
    reset_entry_transients();
}
static void catalog_choose(uint32_t index) {
    if(index>=COUNT(catalog_entries))return;
    catalog_select(index);
    catalog_recent(index);
    CheatCatalogState->choose_result=false;
    CheatCatalogState->show_cursor=false;
}

static bool catalog_follow(uint32_t slot) {
    CatalogUIState *s=CheatCatalogState;
    if(!s || !s->section_menu || !CheatPanelSession.category_menu || s->length || s->tab!=NavOrdinary ||
       s->selected>=COUNT(catalog_entries))return false;
    const bool back=slot==2;
    const uint32_t end=s->history_count;
    if(end>COUNT(s->history) || (back&&!end))return false;
    const uint32_t target=back?s->history[end-1][0]:catalog_related_target(slot);
    if(target>=COUNT(catalog_entries) || catalog_entries[target].category>=CatalogSystemCount)return false;
    if(!back){
        if(end==COUNT(s->history)){
            for(uint32_t i=1;i<end;++i){
                s->history[i-1][0]=s->history[i][0];
                s->history[i-1][1]=s->history[i][1];
            }
            --s->history_count;
        }
        s->history[s->history_count][0]=s->selected;
        s->history[s->history_count++][1]=*catalog_first();
    }
    s->section_menu=false;
    catalog_clear_query();
    catalog_choose(target);
    if(back){
        --s->history_count;
        *catalog_first()=s->history[s->history_count][1];
        s->reveal_entry=false;
    }
    return true;
}
static void catalog_begin_query(void) {
    if(!CheatCatalogState)return;
    reset_entry_transients();
    CatalogUIState *s=CheatCatalogState;
    s->query_focus=true;
    s->surrogate=s->key_command=0;
    s->show_cursor=s->length!=0;
    s->cursor=*catalog_first();
}
static void catalog_move_rows(int32_t step) {
    CatalogUIState *s=CheatCatalogState;
    const uint32_t count=catalog_results(NULL);
    const uint32_t rows=catalog_page_rows(suite_layout(entry_box()));
    if(!count||!rows)return;
    uint32_t *first=catalog_first();
    const int32_t last=count>rows?(int32_t)(count-rows):0;
    *first=(uint32_t)dock_clamp((int32_t)*first+step,0,last);
    s->cursor=*first;
    s->show_cursor=s->query_focus||s->choose_result;
    s->reveal_entry=false;
}
static bool catalog_key(uint32_t key) {
    CatalogUIState *s=CheatCatalogState;
    if(key==0x1b){
        if(!s->length && s->tab!=NavOrdinary)catalog_change_tab(NavOrdinary);
        else catalog_clear_query();
        return true;
    }
    const uint32_t n=catalog_results(NULL);
    const uint32_t rows=catalog_page_rows(suite_layout(entry_box()));
    if(key==0x0d){
        if(n && rows && (s->length||s->choose_result||s->show_cursor))
            catalog_choose(s->result_indices[s->cursor<n?s->cursor:0]);
        else if(!s->length && s->tab==NavOrdinary)s->query_focus=false;
        return true;
    }
    if(!n||!rows)return false;
    uint32_t *first=catalog_first();
    int32_t k=(int32_t)s->cursor;
    if(!s->show_cursor){
        k=(int32_t)*first;
        if(!s->choose_result)for(uint32_t j=0;j<n;++j)
            if(catalog_row_selected(s->result_indices[j])){k=(int32_t)j;break;}
    }
    if(key==0x26)--k;
    else if(key==0x28)++k;
    else if(key==0x21)k-=(int32_t)rows;
    else if(key==0x22)k+=(int32_t)rows;
    else if(key==0x24)k=0;
    else if(key==0x23)k=(int32_t)n-1;
    else return false;
    s->cursor=(uint32_t)dock_clamp(k,0,(int32_t)n-1);
    s->show_cursor=true;
    if(s->cursor<*first)*first=s->cursor;
    else if(s->cursor>=*first+rows)*first=s->cursor-rows+1;
    s->reveal_entry=false;
    return true;
}
static bool catalog_nav_keys(void) {
    CatalogUIState *s=CheatCatalogState;
    if(!s || CheatPanelSession.category_menu || CheatPanelState.field!=NumberIdle)return false;
    const int32_t group=grouped_current();
    if((CheatExtendedState&&CheatExtendedState->edit) ||
       (group>=0 && (uint32_t)group<COUNT(s->groups) && s->groups[group].edit))return false;
    if(KeysPressed[0x72]){catalog_begin_query();return true;} /* F3 */
    if(KeysPressed[0x1b] && (s->length||s->tab!=NavOrdinary))return catalog_key(0x1b);
    if(KeysPressed[0x0d] && (s->choose_result||s->show_cursor))return catalog_key(0x0d);
    const uint32_t keys[]={0x26,0x28,0x21,0x22,0x24,0x23};
    for(uint32_t i=0;i<COUNT(keys);++i)if(KeysPressed[keys[i]])return catalog_key(keys[i]);
    return false;
}

static uint32_t catalog_hit(SuiteLayout layout, int32_t x, int32_t y) {
    if (!catalog_ensure()) return Blocked;
    CatalogUIState *state = CheatCatalogState;
    if (CheatPanelSession.category_menu) {
        if(state->section_menu){
            uint32_t ids[COUNT(catalog_sections)];
            const uint32_t n=catalog_local_sections(ids);
            for(uint32_t i=0;i<n;++i)
                if(contains(catalog_jump_cell(layout,i,n),x,y))return NavSectionHit+ids[i];
            for(uint32_t i=0;i<2;++i)
                if(contains(catalog_link_cell(layout,i),x,y))
                    return catalog_related_target(i)<COUNT(catalog_entries)?NavRelatedFirst+i:Blocked;
            if(state->history_count && contains(catalog_link_cell(layout,2),x,y))return NavBackHit;
            return ToggleCategoryMenu;
        }
        for (uint32_t i = 0; i < CatalogSystemCount; ++i) if (contains(catalog_menu_entry(layout, i), x, y)) return CatalogCategoryHit + i;
        return ToggleCategoryMenu;
    }
    if (contains(catalog_mode_rect(layout), x, y)) return CatalogModeHit;
    if (state->length && contains(catalog_clear_rect(layout),x,y)) return NavClearQuery;
    if (contains(catalog_favorite_rect(layout),x,y))return catalog_detail_ready()?NavFavoriteHit:Blocked;
    if (contains(catalog_query_rect(layout), x, y)) return CatalogQueryHit;
    for(uint32_t i=0;i<catalog_tabs();++i)
        if(contains(equal_button(catalog_tabs_rect(layout),catalog_tabs(),i),x,y))return NavTabFirst+i;
    for (uint32_t i = 0; i < 3; ++i) if (contains(catalog_nav_rect(layout, i), x, y))
        return i == 1 ? ToggleCategoryMenu : CatalogCategoryHit + (state->category + (i == 0 ? CatalogSystemCount - 1 : 1)) % CatalogSystemCount;
    if (layout.systems.width > 0 && contains(layout.systems, x, y)) {
        const uint32_t rows = catalog_system_rows(layout), first = catalog_system_first(layout);
        if (contains(catalog_system_arrow(layout, false), x, y)) return first ? CatalogSystemsUp : Blocked;
        if (contains(catalog_system_arrow(layout, true), x, y)) return first + rows < CatalogSystemCount ? CatalogSystemsDown : Blocked;
        for (uint32_t row = 0; row < rows; ++row)
            if (contains(catalog_system_rect(layout, row), x, y)) return CatalogCategoryHit + first + row;
    }
    if (catalog_money_visible(layout) && contains(catalog_quick_funds(layout, 0), x, y)) return funds_shortcut_available(false) ? AddTen : Blocked;
    if (catalog_money_visible(layout) && contains(catalog_quick_funds(layout, 1), x, y)) return funds_shortcut_available(true) ? SubtractTen : Blocked;
    if (contains(catalog_filter_rect(layout), x, y)) return CatalogFilterHit;
    const uint32_t enabled = enabled_module_hit(layout, x, y);
    if (enabled) return enabled;
    if (contains(catalog_page_rect(layout,1),x,y)) {
        if(!state->tab&&!state->length)return NavJump;
        return catalog_results(NULL)?Blocked:NavTabFirst;
    }
    if (contains(catalog_page_rect(layout, 0), x, y)) return CatalogPreviousHit;
    if (contains(catalog_page_rect(layout, 2), x, y)) return CatalogNextHit;
    uint32_t results[CatalogEntryCapacity];
    const uint32_t count = catalog_results(results), rows = catalog_page_rows(layout);
    const uint32_t first = catalog_position(results, count, rows);
    for (uint32_t i = 0; i < rows && first + i < count; ++i)
        if (contains(catalog_list_row(layout, i), x, y)) return CatalogEntryHit + results[first + i];
    return NoHit;
}
static void catalog_select_system(uint32_t category) {
    CatalogUIState *state = CheatCatalogState;
    catalog_save();
    if(category>=CatalogSystemCount)return;
    state->tab=NavOrdinary;
    state->choose_result=state->section_menu=state->show_cursor=false;
    state->category = category;
    state->length = state->search_first = state->surrogate = state->query[0] = 0;
    state->reveal_system = state->reveal_entry = true;
    state->cache_valid = state->query_focus = CheatPanelSession.category_menu = false;
    state->selected = UINT32_MAX;
    const uint32_t saved = state->remembered[category];
    if (saved < COUNT(catalog_entries) && catalog_entries[saved].category == category) {
        catalog_select(saved);
        return;
    }
    if(catalog_results(NULL)){catalog_select(state->result_indices[0]);return;}
    CheatPanelState.action = 0;
    CheatPanelState.field = NumberIdle;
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
    if(CheatCatalogState && hit==ToggleCategoryMenu){
        CheatCatalogState->section_menu=false;
        CheatCatalogState->query_focus=false;
    }
    if (hit < CatalogCategoryHit) {
        if (CheatCatalogState && hit != Blocked && hit != ToggleCategoryMenu) CheatCatalogState->query_focus = false;
        return false;
    }
    if (!catalog_ensure()) return true;
    CatalogUIState *state = CheatCatalogState;
    if (activate_enabled_module(hit)) return true;
    if(hit>=NavSectionHit && hit<NavSectionHit+COUNT(catalog_sections)){catalog_jump(hit-NavSectionHit);return true;}
    if(hit==NavBackHit){catalog_follow(2);return true;}
    if(hit>=NavRelatedFirst && hit<NavRelatedFirst+2){catalog_follow(hit-NavRelatedFirst);return true;}
    if(hit==NavJump){
        const uint32_t n=catalog_results(NULL),rows=catalog_page_rows(suite_layout(entry_box()));
        const uint32_t first=catalog_position(state->result_indices,n,rows);
        state->jump_section=catalog_visible_section(n,first,rows);
        state->query_focus=false;
        state->section_menu=CheatPanelSession.category_menu=true;
        return true;
    }
    if(hit==NavFavoriteHit){catalog_favorite();return true;}
    if(hit==NavClearQuery){catalog_clear_query();state->tab=NavOrdinary;return true;}
    if(hit>=NavTabFirst && hit<NavTabFirst+NavTabCount){catalog_change_tab(hit-NavTabFirst);return true;}
    if (hit >= CatalogEntryHit && hit < CatalogEntryHit + COUNT(catalog_entries)) { catalog_choose(hit-CatalogEntryHit); return true; }
    if (hit >= CatalogCategoryHit && hit < CatalogCategoryHit + CatalogSystemCount) {
        catalog_select_system(hit - CatalogCategoryHit);
        return true;
    }
    if (hit == CatalogSystemsUp || hit == CatalogSystemsDown) {
        const SuiteLayout layout = suite_layout(entry_box());
        catalog_scroll_systems(layout, hit == CatalogSystemsDown, catalog_system_rows(layout));
        return true;
    }
    if (hit == CatalogModeHit) { if (catalog_wide_available()) { state->wide = !state->wide; state->reveal_system = state->reveal_entry = true; } return true; }
    if(hit==CatalogQueryHit){catalog_begin_query();return true;}
    if (hit == CatalogFilterHit) { state->active_only = !state->active_only; state->reveal_entry=true; return true; }
    if (hit == CatalogPreviousHit || hit == CatalogNextHit) {
        uint32_t results[CatalogEntryCapacity];
        const uint32_t count = catalog_results(results), rows = catalog_page_rows(suite_layout(entry_box()));
        uint32_t *first = catalog_first();
        if (hit == CatalogPreviousHit) *first = *first > rows ? *first - rows : 0;
        else if (*first + rows < count) *first += rows;
        state->cursor=*first;
        state->show_cursor=state->choose_result||state->query_focus;
        state->reveal_entry=false;
        return true;
    }
    return false;
}
static bool catalog_capture(uint32_t message,uint64_t wparam) {
    CatalogUIState *s=CheatCatalogState;
    if(!s||!CheatPanelState.open||CheatPanelSession.category_menu||CheatAppearance.open||
       CheatPanelState.release_confirm||search_active()||CheatPanelState.field==FixedOpen)return false;
    if(message==0x20a){
        if(!Input||!Viewport)return false;
        const SuiteLayout layout=suite_layout(entry_box());
        const int32_t delta=(int16_t)(wparam>>16);
        if(!delta)return false;
        const int32_t x=READ(int32_t,Input,0x154),y=READ(int32_t,Input,0x158);
        if(catalog_wide()&&contains(layout.systems,x,y)){
            catalog_scroll_systems(layout,delta<0,1);
            return true;
        }
        if(contains(layout.list,x,y)){catalog_move_rows(delta<0?1:-1);return true;}
        return false;
    }
    if(!s->query_focus)return false;
    if(message==0x100){
        if(wparam==0x1b||wparam==0x0d||wparam==0x26||wparam==0x28||(wparam>=0x21&&wparam<=0x24))
            s->key_command=(uint32_t)wparam;
        return true;
    }
    if(message!=0x102&&message!=0x109)return false;
    if(wparam>0x10ffff||(message==0x109&&wparam==0xffff))return false;
    uint32_t point=(uint32_t)wparam;
    if(point>=0xd800 && point<=0xdbff){s->surrogate=point;return true;}
    if(point>=0xdc00 && point<=0xdfff){
        if(!s->surrogate)return true;
        point=0x10000+((s->surrogate-0xd800)<<10)+point-0xdc00;
    }
    s->surrogate=0;
    if(point==8 && s->length)--s->length;
    else if(point>=32&&s->length+1<COUNT(s->query))s->query[s->length++]=point;
    else return true; /* WM_CHAR Enter/Escape must not issue an action. */
    s->query[s->length]=0;
    s->cache_valid=false;
    s->reveal_entry=!s->length && s->tab==NavOrdinary;
    s->choose_result=!s->reveal_entry;
    s->show_cursor=s->choose_result;
    s->cursor=s->search_first=0;
    return true;
}
/* The generic label reserves ten pixels and may reduce a four-tab strip to
 * bare ellipses at 400px. Measure navigation text against its actual inset.
 * Prefer concise vocabulary over squeezing the player's chosen type size. */
static void nav_text(Rect box,const uint32_t *name,const uint32_t *brief,uint32_t ink,int32_t preferred,bool left) {
    if(!name || !*name || box.width<6 || box.height<8)return;
    const int32_t pad=left?4:2;
    const int32_t available=box.width-pad*2;
    int32_t size=appearance_size(preferred,box.height);
    if(size<10 && box.height>=13)size=10;
    const uint32_t *shown=name;
    const uint32_t length=text_length(name);
    uint32_t n=length;
    float width=text_width(shown,n,(float)size);
    if(width>available && brief && *brief && width*12.0f > (float)(size*available)){
        const uint32_t k=text_length(brief);
        const float w=text_width(brief,k,(float)size);
        if(w<width){shown=brief;n=k;width=w;}
    }
    if(width>available && size>10){
        const int32_t ratio=(int32_t)((float)(size*available)/width);
        size=dock_clamp(ratio,10,size);
        width=text_width(shown,n,(float)size);
    }
    if(width<=available) {
        const float x=(float)box.x+(left?(float)pad+width*.5f:(float)box.width*.5f);
        label(shown,x,(float)(box.y+(box.height-size)/2),ink,(float)size);
    } else {
        draw_label_line(box,shown,n,width,ink,size,left);
    }
    if(shown!=name||width>available)offer_text_tooltip(box,name,length,appearance_size(preferred,box.height));
}
static void nav_button(Rect box,const uint32_t *name,const uint32_t *brief,bool active,bool allowed,bool left,int32_t font) {
    surface_button(box,U"",active,allowed,left,font);
    nav_text(box,name,brief,allowed?Ink:MutedInk,font,left);
}
static const uint32_t *catalog_short_title(uint32_t i) {
    if(i>=COUNT(compact_catalog_titles))return NULL;
    const CompactCatalogTitle *t=&compact_catalog_titles[i];
    return chinese()?t->zh:t->en;
}
static const uint32_t *short_category(uint32_t id) {
    static const uint32_t en[][10]={U"Build",U"Map",U"Money",U"Loans",U"Power",U"Water",U"Heat",
        U"Farm",U"Meals",U"Cargo",U"Stock",U"Work",U"Clean",U"Health",U"Staff",U"Inmates",
        U"Gangs",U"R&D",U"Reform",U"Safety",U"Time",U"Climate",U"Events"};
    return !chinese()&&id<COUNT(en)?en[id]:NULL;
}
static void catalog_draw_categories(SuiteLayout layout) {
    if(CheatCatalogState->section_menu){
        const Rect box=catalog_jump_box(layout);
        frame_surface(box);
        const bool zh=chinese(),back=CheatCatalogState->history_count!=0;
        const uint32_t sec=CheatCatalogState->jump_section;
        nav_text((Rect){box.x+7,box.y+3,box.width-(back?125:14),27},zh?U"跳转到分区":U"Jump to section",NULL,Ink,14,true);
        if(back)nav_button(catalog_link_cell(layout,2),zh?U"< 返回原项":U"< Back",NULL,false,true,false,13);
        uint32_t ids[COUNT(catalog_sections)];
        const uint32_t n=catalog_local_sections(ids);
        for(uint32_t i=0;i<n;++i)
            nav_button(catalog_jump_cell(layout,i,n),caption(&catalog_sections[ids[i]].title),NULL,sec==ids[i],true,false,13);
        nav_text((Rect){box.x+7,box.y+box.height-85,box.width-14,22},
            zh?U"相关功能 · 仅跳转，不执行":U"Related · view only, no changes",NULL,MutedInk,12,true);
        for(uint32_t i=0;i<2;++i){
            const uint32_t k=catalog_related_target(i);
            if(k>=COUNT(catalog_entries))continue;
            const uint32_t cat=catalog_entries[k].category;
            if(cat>=CatalogSystemCount)continue;
            Rect cell=catalog_link_cell(layout,i);
            const int32_t tag=cell.width/4;
            surface_button(cell,U"",false,true,true,13);
            nav_text((Rect){cell.x,cell.y,tag,cell.height},caption(&catalog_categories[cat]),short_category(cat),AccentInk,12,true);
            cell.x+=tag;cell.width-=tag;
            const bool family=k==2||k==6||k==63||k==95||k==107||k==131||k==144||
                              k==149||k==204||k==235||k==241||k==275;
            const uint32_t *name=family?grouped_title(k):caption(&catalog_entries[k].title);
            nav_text(cell,name,catalog_short_title(k),Ink,13,true);
        }
        return;
    }
    frame_surface(catalog_menu_rect(layout));
    for(uint32_t i=0;i<CatalogSystemCount;++i)
        nav_button(catalog_menu_entry(layout,i),caption(&catalog_categories[i]),short_category(i),i==CheatCatalogState->category,true,false,13);
}
static void draw_catalog_empty(SuiteLayout l) {
    if(!CheatCatalogState)return;
    const CatalogUIState *s=CheatCatalogState;
    const uint32_t n=catalog_results(NULL);
    const bool zh=chinese();
    const uint32_t *title=n?(zh?U"选择一项功能":U"Choose a command"):
        s->length?(zh?U"无匹配功能":U"No matches"):
        s->tab==NavFavorites?(zh?U"还没有收藏":U"No favorites yet"):
        s->tab==NavRecent?(zh?U"还没有最近使用的功能":U"No recent commands"):
        s->tab==NavContext?(zh?U"当前对象没有相关推荐":U"No suggestions"):
        (zh?U"此分类暂无功能":U"No commands available");
    const uint32_t *hint=n?(zh?U"点击左侧名称，或用上下键定位后按回车。":U"Pick a row or use Up / Down and Enter."):
        s->length?(zh?U"试试拼音或首字母，按 Esc 清空。":U"Try a shorter term. Press Esc to clear."):
        s->tab==NavFavorites?(zh?U"打开常用功能，点击顶部的「收藏」。":U"Open a command, then choose Pin."):
        s->tab==NavContext?(zh?U"在地图上点击对象，再点击「推荐」。":U"Click a map object, then choose For you."):
        (zh?U"点击「全部」返回分类。":U"Choose All to return to the catalog.");
    Rect r=l.detail;r.height=27;
    nav_text(r,title,NULL,Ink,16,true);
    r.y+=31;r.height=40;
    fit_label(r,hint,MutedInk,13,true);
    if(n){
        r.y+=47;
        const CatalogEntry *e=&catalog_entries[s->result_indices[s->cursor<n?s->cursor:0]];
        nav_text(r,caption(&e->title),NULL,AccentInk,14,true);
    }
    if(s->tab==NavContext&&!s->length){
        r.y+=45; r.height=38;
        fit_label(r,zh?U"仅推荐功能，仍需另选作用范围。":U"Suggestions do not change the target.",MutedInk,12,true);
    }
}
static void draw_nav_row(Rect r,uint32_t index,bool selected,bool cursor,bool specific) {
    const CatalogUIState *s=CheatCatalogState;
    const int32_t g=grouped_index(index);
    const bool group=g>=0&&!specific;
    const bool active=group?s->group_live[g]>0:enabled_cached_active(index);
    const bool dirty=g>=0&&group_dirty(index);
    surface_button(r,U"",selected,true,true,12);
    if(cursor)quad((Rect){r.x,r.y+r.height-2,r.width,2},AccentInk);
    if(active||dirty){
        uint32_t text[44],*out=text;
        if(dirty)copy_text(&out,chinese()?U"改 ":U"Edit ");
        if(active){
            if(group){
                if(r.width>=150 || chinese())copy_text(&out,chinese()?U"开 ":U"On ");
                copy_count(&out,s->group_live[g]);
                *out++='/';copy_count(&out,s->group_total[g]);
            }else if(s->value_type[index]){
                const uint32_t type=s->value_type[index]-1;
                copy_extended_number(&out,s->live_value[index],type);
                if(extended_number_unit(type))copy_text(&out,extended_number_unit(type));
            }else copy_text(&out,chinese()?U"开":U"On");
        }
        *out=0;
        int32_t w=(int32_t)text_width(text,text_length(text),(float)appearance_size(11,r.height))+12;
        w=dock_min(w,r.width/2);
        nav_text((Rect){r.x+r.width-w,r.y,w,r.height},text,NULL,dirty?WarningInk:GoodInk,11,false);
        r.width-=w;
    }
    const uint32_t *name=specific?caption(&catalog_entries[index].title):grouped_title(index);
    const uint32_t ref=specific?index:s->anchor[index];
    const uint32_t *brief=specific&&g>=0?NULL:catalog_short_title(ref);
    if(specific && g>=0){
        if(index==19)brief=chinese()?U"接收费倍数":U"Intake income";
        if(index==20)brief=chinese()?U"出口倍数":U"Export income";
        if(index==41)brief=chinese()?U"售电价格":U"Power price";
    }
    nav_text(r,name,brief,Ink,14,true);
}
static void catalog_draw_footer(SuiteLayout l,uint32_t count,uint32_t first,uint32_t rows) {
    CatalogUIState *s=CheatCatalogState;
    const bool zh=chinese();
    const Rect prev=catalog_page_rect(l,0),next=catalog_page_rect(l,2),mid=catalog_page_rect(l,1);
    surface_button(prev,U"<",false,first>0,false,14);
    surface_button(next,U">",false,rows&&first+rows<count,false,14);
    const uint32_t sec=catalog_visible_section(count,first,rows);
    const bool jump=!s->length && !s->tab && sec<COUNT(catalog_sections);
    const uint32_t *title=jump?caption(&catalog_sections[sec].title):
        s->length?(zh?U"搜索":U"Matches"):s->tab==NavContext?context_caption():U"";
    if(!count || !rows){
        nav_button(mid,zh?U"返回全部":U"Show all",zh?U"返回":U"Back",false,true,false,12);
    } else {
        uint32_t pages[24],*out=pages;
        copy_count(&out,count&&rows?first/rows+1:0);*out++='/';copy_count(&out,rows?(count+rows-1)/rows:0);*out=0;
        surface_button(mid,U"",false,jump,false,12);
        const int32_t part=title&&title[0]?dock_min(mid.width/2,(int32_t)text_width(pages,text_length(pages),12)+6):mid.width;
        nav_text((Rect){mid.x+mid.width-part,mid.y,part,mid.height},pages,NULL,MutedInk,11,false);
        if(part<mid.width)nav_text((Rect){mid.x,mid.y,mid.width-part,mid.height},title,
            jump?(zh?U"分区":U"Go"):(s->length?(zh?U"搜索":U"Find"):NULL),AccentInk,12,false);
        if(jump){
            const uint32_t *tip=zh?U"分区与相关功能":U"Sections and related commands";
            offer_text_tooltip(mid,tip,text_length(tip),12);
        }
    }
    if(catalog_money_visible(l)){
        const bool narrow=l.list.width<165;
        for(uint32_t i=0;i<2;++i){
            const Rect b=catalog_quick_funds(l,i);
            const uint32_t *money=zh?(narrow?(i?U"−1万":U"+1万"):(i?U"立即 −1万":U"立即 +1万")):
                (narrow?(i?U"−10k":U"+10k"):(i?U"−10k now":U"+10k now"));
            nav_button(b,money,NULL,false,funds_shortcut_available(i!=0),false,12);
            const uint32_t *tip=zh?(i?U"立即扣除 10,000":U"立即增加 10,000"):(i?U"Withdraw 10,000 now":U"Add 10,000 now");
            offer_text_tooltip(b,tip,text_length(tip),12);
        }
    }
    static const Caption tabs[]={ {U"All",U"全部"}, {U"Pins",U"收藏"}, {U"Recent",U"最近"}, {U"For you",U"推荐"} };
    static const uint32_t short_tabs[][6]={U"All",U"Pin",U"Log",U"Map"};
    const uint32_t n=catalog_tabs();
    for(uint32_t i=0;i<n;++i){
        const Rect b=equal_button(catalog_tabs_rect(l),n,i);
        nav_button(b,caption(&tabs[i]),zh?NULL:short_tabs[i],!s->length&&s->tab==i,true,false,12);
    }
}
static void catalog_draw(SuiteLayout layout) {
    if(!catalog_ensure())return;
    CatalogUIState *s=CheatCatalogState;
    const bool zh=chinese();
    nav_button(catalog_nav_rect(layout,0),U"<",NULL,false,true,false,14);
    nav_button(catalog_nav_rect(layout,1),caption(&catalog_categories[s->category]),short_category(s->category),true,true,false,13);
    nav_button(catalog_nav_rect(layout,2),U">",NULL,false,true,false,14);
    draw_window_mode(layout);
    Rect q=catalog_query_rect(layout);
    if(s->length)q.width-=23;
    nav_button(q,s->length?s->query:(zh?U"搜索名称或拼音  F3":U"Search commands  F3"),
        s->length?NULL:(zh?U"搜索 F3":U"Search F3"),s->query_focus,true,true,12);
    if(s->length)surface_button(catalog_clear_rect(layout),U"×",false,true,false,15);
    const bool pinned=catalog_detail_ready()&&catalog_is_favorite(s->selected);
    nav_button(catalog_favorite_rect(layout),s->favorite_error?(zh?U"重试":U"Retry"):
        pinned?(zh?U"移除":U"Unpin"):(zh?U"收藏":U"Pin"),NULL,pinned,catalog_detail_ready(),false,12);
    if(layout.systems.width>0){
        const uint32_t rows=catalog_system_rows(layout), first=catalog_system_first(layout);
        surface_button(catalog_system_arrow(layout,false),U"▲",false,first>0,false,12);
        for(uint32_t row=0;row<rows;++row)
            nav_button(catalog_system_rect(layout,row),caption(&catalog_categories[first+row]),short_category(first+row),first+row==s->category,true,true,12);
        surface_button(catalog_system_arrow(layout,true),U"▼",false,first+rows<CatalogSystemCount,false,12);
        quad((Rect){layout.list.x-5,layout.list.y,1,layout.list.height},Edge);
    }
    catalog_prepare_order();
    draw_enabled_module(layout);
    const uint32_t count=catalog_results(NULL),rows=catalog_page_rows(layout);
    const uint32_t first=catalog_position(s->result_indices,count,rows);
    for(uint32_t r=0;r<rows&&first+r<count;++r){
        const uint32_t j=first+r,i=s->result_indices[j];
        Rect box=catalog_list_row(layout,r);
        if(r&&!s->length&&!s->tab&&s->section[i]!=s->section[s->result_indices[j-1]])
            quad((Rect){box.x,box.y-2,box.width,1},Edge);
        const bool specific=s->length?s->direct[i]:(s->tab==NavFavorites||s->tab==NavRecent);
        draw_nav_row(box,i,catalog_row_selected(i),s->show_cursor&&s->cursor==j,specific);
    }
    if(!count&&rows)fit_label(catalog_list_row(layout,0),zh?U"暂无结果":U"No results",MutedInk,12,true);
    catalog_draw_footer(layout,count,first,rows);
}
static bool catalog_query_focused(void) {
    CatalogUIState *s=CheatCatalogState;
    if(!s||!s->query_focus||CheatAppearance.open||CheatPanelSession.category_menu)return false;
    const uint32_t key=s->key_command;
    s->key_command=0;
    if(key){catalog_key(key);return true;}
    for(uint32_t k=8;k<256;++k)if(KeysPressed[k])return true;
    return false;
}
static uint32_t catalog_selected_flags(void) { const CatalogEntry *entry = catalog_selected(); return entry ? entry->flags : 0; }
static uint32_t catalog_selected_kind(void) { const CatalogEntry *entry = catalog_selected(); return entry ? entry->kind : UINT32_MAX; }
