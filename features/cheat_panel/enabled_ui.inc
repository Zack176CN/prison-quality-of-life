/* Enabled rules are a separate global browser, never a filter on the ordinary directory. */
enum {
    EnabledPrevious=2060, EnabledNext };
static void enabled_invalidate(void) {
    if (CheatCatalogState) CheatCatalogState->enabled_valid = false;
}

static uint32_t enabled_entries(uint32_t *entries) {
    CatalogUIState *state = CheatCatalogState;
    if (!state->enabled_valid) {
        state->enabled_count = 0;
        for (uint32_t i = 0; i < COUNT(catalog_entries); ++i) {
            state->enabled_flags[i] = catalog_entry_active(i);
            if (state->enabled_flags[i]) state->enabled_cache[state->enabled_count++] = i;
        }
        state->enabled_valid = true;
        state->enabled_at = state->enabled_frame;
    }
    if (entries)
    for (uint32_t i = 0; i < state->enabled_count; ++i) entries[i] = state->enabled_cache[i];
    return state->enabled_count;
}

static bool enabled_cached_active(uint32_t index) {
    enabled_entries(NULL);
    return index < COUNT(catalog_entries) && CheatCatalogState->enabled_flags[index];
}

static int32_t enabled_expanded_height(void) {
    if (!CheatCatalogState || !CheatCatalogState->active_only) return 0;
    return CheatCatalogState->enabled_count ? 76 : 26;
}

static Rect enabled_row(SuiteLayout l,uint32_t row) {
    return (Rect){
        l.list.x,l.list.y+25+(int32_t)row*22,l.list.width,20};
}

static Rect enabled_nav(SuiteLayout l,uint32_t i) {
    return equal_button((Rect){l.list.x,l.list.y+69,l.list.width,21},3,i);
}

static uint32_t enabled_module_hit(SuiteLayout l,int32_t x,int32_t y) {
    if(!CheatCatalogState->active_only)return NoHit;
    if(contains(enabled_nav(l,0),x,y))return EnabledPrevious;
    if(contains(enabled_nav(l,2),x,y))return EnabledNext;
    uint32_t entries[160];
    const uint32_t n=enabled_entries(entries),first=CheatCatalogState->active_first;
    for(uint32_t i=0;i<2&&first+i<n;++i)if(contains(enabled_row(l,i),x,y))return CatalogEntryHit+entries[first+i];
    return NoHit;
}

static bool activate_enabled_module(uint32_t hit) {
    if(hit!=EnabledPrevious&&hit!=EnabledNext)return false;
    uint32_t entries[160];
    const uint32_t n=enabled_entries(entries);
    uint32_t *first=&CheatCatalogState->active_first;
    if(hit==EnabledPrevious)*first=*first>2?*first-2:0;
    else if(*first+2<n)*first+=2;
    return true;
}

static bool enabled_scroll(uint32_t message,uint64_t wparam) {
    if(message!=0x20a||!CheatCatalogState||!CheatCatalogState->active_only||!CheatPanelState.open)return false;
    const SuiteLayout l=suite_layout(entry_box());
    const Rect box={
        l.list.x,l.list.y+23,l.list.width,76};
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
    uint32_t entries[160],n=enabled_entries(entries),text[72],*out=text;
    copy_text(&out,CheatCatalogState->active_only?U"v ":U"> ");
    copy_text(&out,chinese()?U"已启用的作弊 ":U"Enabled cheats ");
    copy_count(&out,n);
    *out=0;
    surface_button(catalog_filter_rect(l),text,CheatCatalogState->active_only,true,true,12);
    if(!CheatCatalogState->active_only)return;
    uint32_t *first=&CheatCatalogState->active_first;
    if(*first>=n)*first=n?(n-1)/2*2:0;
    for(uint32_t i=0;i<2&&*first+i<n;++i){
        const uint32_t index=entries[*first+i];
        Rect row=enabled_row(l,i);
        surface_button(row,U"",index==CheatCatalogState->selected,true,true,12);
        const uint32_t *tag=chinese()?U"开":U"Active";
        const int32_t reserved=(int32_t)text_width(tag,text_length(tag),(float)appearance_size(11,row.height))+12;
        fit_label((Rect){row.x+row.width-reserved,row.y,reserved,row.height},tag,GoodInk,11,false);
        row.width-=reserved;
        draw_action_title(row,caption(&catalog_entries[index].title),Ink);
    }
    if(!n) {
        fit_label(enabled_row(l,0),chinese()?U"暂无已启用规则":U"No enabled rules",MutedInk,11,true);
        return;
    }
    surface_button(enabled_nav(l,0),U"<",false,*first>0,false,12);
    surface_button(enabled_nav(l,2),U">",false,*first+2<n,false,12);
    out=text;
    copy_count(&out,n?*first/2+1:0);
    *out++='/';
    copy_count(&out,(n+1)/2);
    *out=0;
    fit_label(enabled_nav(l,1),text,MutedInk,11,false);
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
