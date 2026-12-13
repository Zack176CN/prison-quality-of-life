/* Research uses the game's localised labels. Paging never changes the operation. */
extern int32_t CheatResearchName(uint32_t, uint32_t *, uint32_t);
typedef struct {
    uint32_t first[3];
    int32_t result[3];
    bool wrote[3], confirm;
    int32_t stamp;
} ResearchUI;
extern ResearchUI *CheatResearchUI;
static ResearchUI *research_ui_state(void) {
    if (!CheatResearchUI) {
        CheatResearchUI = CheatSearchAllocate(sizeof(*CheatResearchUI));
        if (CheatResearchUI) *CheatResearchUI = (ResearchUI){0};
    }
    return CheatResearchUI;
}
static void research_ui_reset(void) {
    if (CheatResearchUI) CheatSearchFree(CheatResearchUI);
    CheatResearchUI = 0;
}
static Rect research_ui_row(SuiteLayout l,int n) { return (Rect){l.detail.x,l.detail.y+26+n*25,l.detail.width,23}; }
static Rect research_ui_footer(SuiteLayout l) { return (Rect){l.detail.x,l.detail.y+l.detail.height-28,l.detail.width,26}; }
static Rect research_ui_tools(SuiteLayout l) { Rect b=research_ui_footer(l); b.y-=55; b.height=24; return b; }
static int research_ui_rows(SuiteLayout l) {
    const int n=(research_ui_tools(l).y-research_ui_row(l,1).y)/25;
    return n>0?n:1;
}
static int32_t research_ui_read(uint32_t flags,uint32_t nth,uint32_t kind) {
    const CheatRequest r={.id=7,.mode=CheatRead,.kind=kind,.amount=nth,.flags=flags};
    return RunCheat(&r);
}
static uint32_t research_ui_flag(uint32_t mode) { return mode==0?4:mode==2?5:6; }
typedef struct { uint32_t flag, step, count, blocked, first, last; bool waived, ready; } ResearchList;
static ResearchList research_ui_list(SuiteLayout l,ResearchUI *s,uint32_t mode) {
    const uint32_t flag=research_ui_flag(mode), step=(uint32_t)research_ui_rows(l);
    const int32_t count=research_ui_read(7,0,flag), blocked=research_ui_read(8,0,flag);
    const int32_t waiver=research_ui_read(2,0,0);
    const bool valid=count>=0 && blocked>=0 && blocked<=count && waiver>=0;
    const uint32_t n=valid?(uint32_t)count:0, last=n?(n-1)/step*step:0;
    uint32_t first=s->first[mode]/step*step;
    if (first>last) first=last;
    const bool ready=valid && (mode==2 || (n && (blocked<count || (!mode && waiver))));
    return (ResearchList){flag,step,n,valid?(uint32_t)blocked:0,first,last,waiver>0,ready};
}
static uint32_t research_ui_hit(SuiteLayout l,int32_t x,int32_t y) {
    if (catalog_current_action()!=7 || !contains(l.detail,x,y)) return 0;
    const uint32_t mode=catalog_selected_kind();
    ResearchUI *s=research_ui_state();
    if (!s || mode>2) return Blocked;
    const ResearchList list=research_ui_list(l,s,mode);
    const bool armed=mode==1 && s->confirm;
    const Rect footer=research_ui_footer(l), tools=research_ui_tools(l);
    if (contains((mode==2 || armed)?equal_button(footer,2,0):footer,x,y))
        return list.ready && !(mode==2 && list.waived)?5000:Blocked;
    if ((armed || (mode==2 && list.waived)) && contains(equal_button(footer,2,1),x,y)) return 5001;
    if (list.first && contains(equal_button(tools,3,0),x,y)) return 5002;
    if (list.first<list.last && contains(equal_button(tools,3,2),x,y)) return 5003;
    return Blocked;
}
static bool research_ui_activate(uint32_t hit) {
    if (hit<5000 || hit>5003 || catalog_current_action()!=7) return false;
    ResearchUI *s=research_ui_state();
    const uint32_t mode=catalog_selected_kind();
    if (!s || mode>2) return true;
    const ResearchList list=research_ui_list(suite_layout(entry_box()),s,mode);
    if (hit>=5002) {
        if (hit==5002 && list.first) s->first[mode]=list.first-list.step;
        if (hit==5003 && list.first<list.last) s->first[mode]=list.first+list.step;
        return true;
    }
    if (hit==5001 && mode!=2) { s->confirm=false; return true; }
    if (!list.ready || (mode==2 && list.waived!=(hit==5001))) { s->confirm=false; return true; }
    if (mode==1) {
        const int32_t stamp=research_ui_read(9,0,list.flag);
        if (stamp<0 || !s->confirm || stamp!=s->stamp) {
            s->confirm=stamp>=0;
            s->stamp=stamp;
            s->wrote[mode]=false;
            return true;
        }
    }
    s->confirm=false;
    const CheatRequest r={.id=7,.mode=mode==2?(hit==5001?CheatDisable:CheatEnable):CheatApply,.flags=mode};
    s->result[mode]=RunCheat(&r);
    if (mode==2 && research_ui_read(2,0,0)!=(hit==5000)) s->result[mode]=-1;
    s->first[mode]=0;
    s->wrote[mode]=true;
    enabled_invalidate();
    return true;
}
static bool research_ui_draw(SuiteLayout l) {
    if (catalog_current_action()!=7) return false;
    ResearchUI *s=research_ui_state();
    const uint32_t mode=catalog_selected_kind();
    if (!s || mode>2) return true;
    const ResearchList list=research_ui_list(l,s,mode);
    s->first[mode]=list.first;
    if (mode!=1 || !list.ready || (s->confirm && s->stamp!=research_ui_read(9,0,list.flag))) s->confirm=false;
    fit_label((Rect){l.detail.x,l.detail.y,l.detail.width,24},catalog_title(7,U""),Ink,17,true);
    uint32_t text[220], *out=text;
    copy_text(&out,mode==0?(chinese()?U"已排队 ":U"Queued "):mode==1?(chinese()?U"未完成 ":U"Unfinished "):(chinese()?U"受前置限制 ":U"Prerequisites "));
    copy_count(&out,list.count);
    if (mode==2) copy_text(&out,list.waived?(chinese()?U" · 已豁免":U" · Waived"):(chinese()?U" · 未豁免":U" · Required"));
    else {
        copy_text(&out,list.waived && !mode?(chinese()?U" · 已豁免 ":U" · Waived "):(chinese()?U" · 当前阻塞 ":U" · Blocked "));
        copy_count(&out,list.blocked);
    }
    *out=0;
    fit_label(research_ui_row(l,0),text,AccentInk,14,true);
    for (uint32_t n=0;n<list.step && n+list.first<list.count;++n) {
        int32_t id=research_ui_read(list.flag,list.first+n,0);
        if (id<0) break;
        const int32_t status=research_ui_read(3,0,(uint32_t)id);
        if (status<0) continue;
        out=text;
        if (mode!=2 && (status&4)) copy_text(&out, !mode && list.waived?(chinese()?U"已豁免 · ":U"Waived · "):(chinese()?U"待前置 · ":U"Blocked · "));
        if (CheatResearchName((uint32_t)id,out,140)<1) { copy_text(&out,U"#"); copy_count(&out,(uint32_t)id); *out=0; }
        fit_label(research_ui_row(l,n+1),text,(status&4) && !list.waived?MutedInk:Ink,14,true);
    }
    if (!list.count) fit_label(research_ui_row(l,1),chinese()?U"无":U"None",MutedInk,14,true);
    const Rect tools=research_ui_tools(l), footer=research_ui_footer(l);
    out=text;
    copy_count(&out,list.count?list.first/list.step+1:0); *out++='/'; copy_count(&out,list.count?list.last/list.step+1:0); *out=0;
    surface_button(equal_button(tools,3,0),U"<",false,list.first>0,false,14);
    fit_label(equal_button(tools,3,1),text,MutedInk,13,false);
    surface_button(equal_button(tools,3,2),U">",false,list.first<list.last,false,14);
    out=text;
    if (s->confirm) copy_text(&out,chinese()?U"含未排队项目，完成后不可撤销":U"Includes unqueued work. Cannot undo.");
    else if (s->wrote[mode] && s->result[mode]<0) copy_text(&out,chinese()?U"操作失败，请重试":U"Not applied. Retry.");
    else if (mode==2) copy_text(&out,chinese()?U"只改变前置要求，不完成研发":U"Changes prerequisites only.");
    else if (s->wrote[mode]) {
        copy_text(&out,chinese()?U"已完成 ":U"Completed "); copy_count(&out,(uint32_t)s->result[mode]);
        copy_text(&out,chinese()?U" · 余下 ":U" · Left "); copy_count(&out,list.count);
    } else if (!list.ready && list.count) copy_text(&out,chinese()?U"请先完成前置项目":U"Meet prerequisites first.");
    else copy_text(&out,mode==0?(chinese()?U"跨页处理，受阻项保留排队":U"Blocked work stays queued."):(chinese()?U"按前置顺序完成各页项目":U"All pages, prerequisites first."));
    *out=0;
    fit_label((Rect){footer.x,footer.y-28,footer.width,25},text,s->confirm || (s->wrote[mode] && s->result[mode]<0)?WarningInk:MutedInk,13,true);
    if (mode==2) {
        surface_button(equal_button(footer,2,0),chinese()?U"豁免前置":U"Waive",false,list.ready && !list.waived,false,14);
        surface_button(equal_button(footer,2,1),chinese()?U"恢复前置":U"Restore",false,list.waived,false,14);
    } else if (s->confirm) {
        surface_button(equal_button(footer,2,0),chinese()?U"确认全部完成":U"Confirm all",true,true,false,14);
        surface_button(equal_button(footer,2,1),chinese()?U"返回":U"Back",false,true,false,14);
    } else {
        out=text;
        if(!mode) {
            copy_text(&out,chinese()?U"完成队列 · 当前可做 ":U"Finish queue · Ready ");
            copy_count(&out,list.count-(list.waived?0:list.blocked));*out=0;
        }
        surface_button(footer,!mode?text:(chinese()?U"解锁并完成全部研发…":U"Finish all research…"),false,list.ready,false,14);
    }
    return true;
}
/* Called before routing a click. Keep a pending confirmation while reviewing
   another page, never carry it to another action or reopened panel. */
static void personnel_blur(uint32_t hit) {
    if (CheatResearchUI && !(hit>=5000 && hit<=5003)) CheatResearchUI->confirm=false;
    if (CheatPersonnelUI && hit!=4053) CheatPersonnelUI->course_focus=false;
}
static bool research_ui_escape(void) {
    if (!CheatResearchUI || !CheatResearchUI->confirm || !KeysPressed[0x1b]) return false;
    CheatResearchUI->confirm=false;
    return true;
}
