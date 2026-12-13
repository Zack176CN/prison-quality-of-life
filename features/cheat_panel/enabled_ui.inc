/* Enabled rules are a separate global browser, never a filter on the ordinary directory. */
enum {
    EnabledPrevious=2060, EnabledNext, EnabledOpen=2070 };

static void enabled_invalidate(void) {
    if (CheatCatalogState) CheatCatalogState->enabled_valid = false;
}

static uint32_t enabled_entries(void) {
    CatalogUIState *state = CheatCatalogState;
    if (!state->enabled_valid) {
        state->enabled_count = 0;
        for(uint32_t g=0;g<COUNT(state->group_live);++g){
            state->group_total[g]=state->group_live[g]=0;
        }
        for(uint32_t i=0;i<COUNT(catalog_entries);++i){
            state->value_type[i]=0;
            const int32_t g=grouped_index(i);
            if(g>=0)++state->group_total[g];
            state->enabled_flags[i]=catalog_entry_active(i);
            if(!state->enabled_flags[i])continue;
            /* Open the first enabled member. A disabled leader must not hide a live group. */
            if(g>=0 && state->group_live[g]++)continue;
            state->enabled_cache[state->enabled_count++]=i;
        }
        state->enabled_valid = true;
        state->enabled_at = state->enabled_frame;
    }
    return state->enabled_count;
}

static bool enabled_cached_active(uint32_t index) {
    enabled_entries();
    return index < COUNT(catalog_entries) && CheatCatalogState->enabled_flags[index];
}

static int32_t enabled_expanded_height(void) {
    if (!CheatCatalogState || !CheatCatalogState->active_only) return 0;
    return CheatCatalogState->enabled_count ? 76 : 26;
}

static Rect enabled_row(SuiteLayout l,uint32_t row) {
    const int32_t inset = catalog_enabled_height(l)==24 && CheatCatalogState->enabled_count ? 21 : 0;
    return (Rect){l.list.x+inset,l.list.y+25+(int32_t)row*22,l.list.width-inset*2,20};
}

static Rect enabled_nav(SuiteLayout l,uint32_t i) {
    const int32_t h = catalog_enabled_height(l);
    if (h == 24) return (Rect){i==0 ? l.list.x : l.list.x+l.list.width-20,l.list.y+25,20,20};
    return equal_button((Rect){l.list.x,l.list.y+(h==76 ? 69 : 47),l.list.width,21},3,i);
}

static uint32_t enabled_module_hit(SuiteLayout l,int32_t x,int32_t y) {
    if(!CheatCatalogState->active_only)return NoHit;
    const uint32_t n=enabled_entries(),first=CheatCatalogState->active_first;
    const int32_t h=catalog_enabled_height(l);
    if (!n || !h || first>=n) return NoHit;
    const uint32_t rows=h==76 ? 2 : 1;
    if(contains(enabled_nav(l,0),x,y))return first ? EnabledPrevious : Blocked;
    if(contains(enabled_nav(l,2),x,y))return first+rows<n ? EnabledNext : Blocked;
    for(uint32_t i=0;i<rows&&first+i<n;++i)if(contains(enabled_row(l,i),x,y))return EnabledOpen+i;
    return NoHit;
}

static bool activate_enabled_module(uint32_t hit) {
    if(hit>=EnabledOpen && hit<EnabledOpen+2){
        const uint32_t pos=CheatCatalogState->active_first+hit-EnabledOpen;
        if(pos<enabled_entries()){
            const uint32_t index=CheatCatalogState->enabled_cache[pos];
            catalog_clear_query();
            CheatCatalogState->tab=NavOrdinary;
            catalog_choose(index);
        }
        return true;
    }
    if(hit!=EnabledPrevious&&hit!=EnabledNext)return false;
    const uint32_t n=enabled_entries();
    const uint32_t rows=catalog_enabled_height(suite_layout(entry_box()))==76 ? 2 : 1;
    uint32_t *first=&CheatCatalogState->active_first;
    if(hit==EnabledPrevious)*first=*first>rows?*first-rows:0;
    else if(*first+rows<n)*first+=rows;
    return true;
}

static bool enabled_scroll(uint32_t message,uint64_t wparam) {
    if(message!=0x20a||!Input||!Viewport||!CheatCatalogState||!CheatCatalogState->active_only||!CheatPanelState.open||
       CheatPanelSession.category_menu||CheatAppearance.open||CheatPanelState.release_confirm||search_active()||
       CheatPanelState.field==FixedOpen)return false;
    const SuiteLayout l=suite_layout(entry_box());
    const Rect box={
        l.list.x,l.list.y+23,l.list.width,catalog_enabled_height(l)};
    if(!contains(box,READ(int32_t,Input,0x154),READ(int32_t,Input,0x158)))return false;
    activate_enabled_module((int16_t)(wparam>>16)>0?EnabledPrevious:EnabledNext);
    return true;
}

static void draw_enabled_module(SuiteLayout l) {
    const uint64_t now = PanelTickCount();
    if (now - CheatCatalogState->enabled_tick >= 333) {
        CheatCatalogState->enabled_valid = false;
        CheatCatalogState->enabled_tick = now;
    }
    uint32_t n=enabled_entries(),text[72],*out=text;
    copy_text(&out,CheatCatalogState->active_only?U"v ":U"> ");
    copy_text(&out,chinese()?U"已启用的作弊 ":U"Enabled cheats ");
    copy_count(&out,n);
    *out=0;
    uint32_t short_name[32];out=short_name;
    copy_text(&out,CheatCatalogState->active_only?U"v ":U"> ");
    copy_text(&out,chinese()?U"已启用 ":U"Active ");copy_count(&out,n);*out=0;
    nav_button(catalog_filter_rect(l),text,short_name,CheatCatalogState->active_only,true,true,12);
    const int32_t h=catalog_enabled_height(l);
    if(!h)return;
    const uint32_t rows=h==76 ? 2 : 1;
    uint32_t *first=&CheatCatalogState->active_first;
    if(*first>=n)*first=n?(n-1)/rows*rows:0;
    for(uint32_t i=0;i<rows&&*first+i<n;++i){
        const uint32_t index=CheatCatalogState->enabled_cache[*first+i];
        Rect row=enabled_row(l,i);
        draw_nav_row(row,index,catalog_row_selected(index),false,false);
    }
    if(!n) {
        nav_text(enabled_row(l,0),chinese()?U"暂无已启用规则":U"None enabled",NULL,MutedInk,11,true);
        return;
    }
    surface_button(enabled_nav(l,0),U"<",false,*first>0,false,12);
    surface_button(enabled_nav(l,2),U">",false,*first+rows<n,false,12);
    if(h==24)return;
    out=text;
    copy_count(&out,n?*first/rows+1:0);
    *out++='/';
    copy_count(&out,(n+rows-1)/rows);
    *out=0;
    nav_text(enabled_nav(l,1),text,NULL,MutedInk,11,false);
}

static void draw_window_mode(SuiteLayout l) {
    const Rect r=catalog_mode_rect(l);
    const bool available=catalog_wide_available();
    surface_button(r,U"",catalog_wide(),available,false,12);
    const uint32_t color=available?Ink:MutedInk;
    const int32_t width=catalog_wide()?17:29,height=catalog_wide()?12:18;
    const Rect icon={
        r.x+(r.width-width)/2,r.y+(r.height-height)/2,width,height};
    quad(icon,color);
    quad((Rect){icon.x+2,icon.y+4,icon.width-4,icon.height-6},Shade);
    const uint32_t *tip=chinese()?(catalog_wide()?U"切换小窗口":available?U"切换大窗口":U"窗口空间不足，无法使用大窗口"):(catalog_wide()?U"Use small window":available?U"Use large window":U"Not enough space for large window");
    offer_text_tooltip(r,tip,text_length(tip),appearance_size(12,r.height));
}
