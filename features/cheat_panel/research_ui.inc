/* Research rows use the native table and localized labels; no static project list. */
extern int32_t CheatResearchName(uint32_t, uint32_t *, uint32_t);
typedef struct { uint32_t first[3]; int32_t result[3]; } ResearchUI;
extern ResearchUI *CheatResearchUI;
static ResearchUI *research_ui_state(void) {
    if (!CheatResearchUI) {
        CheatResearchUI=CheatSearchAllocate(sizeof(*CheatResearchUI));
        if(CheatResearchUI) { Byte *p=(Byte *)CheatResearchUI; for(size_t i=0;i<sizeof(*CheatResearchUI);++i)p[i]=0; }
    }
    return CheatResearchUI;
}
static void research_ui_reset(void) { if(CheatResearchUI)CheatSearchFree(CheatResearchUI);CheatResearchUI=0; }
static Rect research_ui_row(SuiteLayout l,int n) { return (Rect){l.detail.x,l.detail.y+30+n*28,l.detail.width,26}; }
static Rect research_ui_footer(SuiteLayout l) { return (Rect){l.detail.x,l.detail.y+l.detail.height-28,l.detail.width,26}; }
static int research_ui_rows(SuiteLayout l) { const int n=(research_ui_footer(l).y-research_ui_row(l,1).y-30)/28;return n>0?n:1; }
static int32_t research_ui_read(uint32_t flags,uint32_t nth,uint32_t kind) { const CheatRequest r={.id=7,.mode=CheatRead,.kind=kind,.amount=nth,.flags=flags};return RunCheat(&r); }
static uint32_t research_ui_flag(uint32_t mode) { return mode==0?4:mode==2?5:6; }
static uint32_t research_ui_hit(SuiteLayout l,int32_t x,int32_t y) {
    if(catalog_current_action()!=7)return 0;
    if(contains(equal_button(research_ui_footer(l),2,0),x,y))return 5000;
    if(catalog_selected_kind()==2&&contains(equal_button(research_ui_footer(l),2,1),x,y))return 5001;
    const Rect p={l.detail.x,research_ui_footer(l).y-29,l.detail.width,26};
    if(contains(equal_button(p,3,0),x,y))return 5002;
    if(contains(equal_button(p,3,2),x,y))return 5003;
    return 0;
}
static bool research_ui_activate(uint32_t hit) {
    if(hit<5000||hit>5003||catalog_current_action()!=7)return false;
    ResearchUI *s=research_ui_state();if(!s)return true;
    const uint32_t mode=catalog_selected_kind();if(mode>2)return true;
    if(hit==5002){if(s->first[mode])--s->first[mode];return true;}
    if(hit==5003){if(research_ui_read(research_ui_flag(mode),s->first[mode]+1,0)>=0)++s->first[mode];return true;}
    const CheatRequest r={.id=7,.mode=mode==2?(hit==5001?CheatDisable:CheatEnable):CheatApply,.flags=mode};
    s->result[mode]=RunCheat(&r);enabled_invalidate();return true;
}
static bool research_ui_draw(SuiteLayout l) {
    if(catalog_current_action()!=7)return false;
    ResearchUI *s=research_ui_state();if(!s)return true;
    const uint32_t mode=catalog_selected_kind();if(mode>2)return true;
    fit_label((Rect){l.detail.x,l.detail.y,l.detail.width,26},catalog_title(7,U""),Ink,17,true);
    const bool enabled=mode==2&&research_ui_read(2,0,0)>0;
    fit_label(research_ui_row(l,0),mode==0?(chinese()?U"本局已排队研发":U"Queued research"):mode==1?(chinese()?U"本局未完成研发":U"Available unfinished research"):(enabled?(chinese()?U"前置已豁免的研发":U"Research with prerequisites waived"):(chinese()?U"前置条件阻塞的研发":U"Research blocked by prerequisites")),Ink,14,true);
    const uint32_t flag=research_ui_flag(mode);int rows=research_ui_rows(l);bool any=false;
    for(int n=0;n<rows;++n) {
        const int32_t id=research_ui_read(flag,s->first[mode]+(uint32_t)n,0);if(id<0)break;any=true;
        uint32_t text[192],*out=text;uint32_t name[140];CheatResearchName((uint32_t)id,name,COUNT(name));copy_text(&out,name);
        if(mode==0){const uint32_t status=(uint32_t)research_ui_read(3,0,(uint32_t)id);copy_text(&out,(status&4)?((status&16)?(chinese()?U" · 可完成（前置豁免）":U" · Ready (prerequisites waived)"):(chinese()?U" · 前置阻塞":U" · Prerequisite blocked")):(chinese()?U" · 可完成":U" · Ready"));}
        *out=0;fit_label(research_ui_row(l,n+1),text,Ink,14,true);
    }
    if(!any)fit_label(research_ui_row(l,1),chinese()?U"无":U"None",MutedInk,14,false);
    const Rect p={l.detail.x,research_ui_footer(l).y-29,l.detail.width,26};
    surface_button(equal_button(p,3,0),U"<",false,s->first[mode]>0,false,14);
    surface_button(equal_button(p,3,2),U">",false,research_ui_read(flag,s->first[mode]+1,0)>=0,false,14);
    surface_button(equal_button(research_ui_footer(l),2,0),mode==2?(chinese()?U"启用前置豁免":U"Enable prerequisite waiver"):(chinese()?U"完成上述研发":U"Complete listed research"),enabled,true,false,14);
    if(mode==2)surface_button(equal_button(research_ui_footer(l),2,1),chinese()?U"取消前置豁免":U"Disable waiver",false,enabled,false,14);
    return true;
}
