/* Dedicated people/program detail controls. Included after shared suite helpers. */
#include "../cheat_personnel/people.h"
extern int32_t CheatPersonalHealth(const uint64_t *, uint32_t, uint32_t, uint32_t);
extern int32_t CheatProtectionActive(uint32_t);
extern uint64_t CheatCourseTypeMask(void);
extern int32_t CheatCourseTypes(uint64_t, uint32_t);
typedef struct { uint32_t id; bool checked, initial, match; int32_t attendance; } PeopleCourseChoice;
typedef struct {
    uint32_t query[48], length, surrogate, visible;
    bool loaded, dirty;
} CourseFilter;
enum { PeopleNone, PeopleOnce, PeopleTimed, PeopleFrozen, PeopleStopped, PeopleLegacyOff,
       PeopleProtected, PeopleFollowing, PeopleGraded, PeopleUpdated, PeopleMissing, PeopleFailed };
static bool research_ui_escape(void);
typedef struct {
    uint64_t needs;
    uint32_t scope, first, hours, protection;
    bool hold, initialized, edit_hours, replace_hours;
    int32_t result;
    PeopleCourseChoice *courses;
    uint32_t course_count;
    bool hours_empty, hours_error;
} PersonnelPage;
_Static_assert(sizeof(PersonnelPage)==48, "personnel page ABI");
typedef struct {
    PersonnelPage pages[12];
    uint32_t pending_slot, pending_id, pending_scope, pending_group;
    uint32_t current_index;
    bool current_valid;
    bool pending;
    uint32_t outcome[12];
    CourseFilter filter[3];
    bool course_focus;
} PersonnelUI;
extern PersonnelUI *CheatPersonnelUI;
static bool personnel_ui_ensure(void) {
    if (CheatPersonnelUI) return true;
    CheatPersonnelUI = CheatSearchAllocate(sizeof(*CheatPersonnelUI));
    if (!CheatPersonnelUI) return false;
    Byte *bytes = (Byte *)CheatPersonnelUI;
    for (size_t i = 0; i < sizeof(*CheatPersonnelUI); ++i) bytes[i] = 0;
    return true;
}
static void personnel_ui_reset(void) {
    if (!CheatPersonnelUI) return;
    for (uint32_t i = 0; i < COUNT(CheatPersonnelUI->pages); ++i)
        if (CheatPersonnelUI->pages[i].courses) CheatSearchFree(CheatPersonnelUI->pages[i].courses);
    CheatSearchFree(CheatPersonnelUI); CheatPersonnelUI = 0;
}
static uint32_t personnel_ui_index(void) {
    const uint32_t id = catalog_current_action();
    if (id == 13) return 1;
    if (id == 14) return 2;
    if (id == 19) return catalog_selected_kind() ? 3 : 4;
    if (id == 48) return 5 + catalog_current_field(48);
    if (id == 18) return 8 + catalog_selected_kind();
    if (id == 57) return 10;
    return 0;
}
static uint32_t personnel_ui_selection_slot(void) {
    const uint32_t index = personnel_ui_index();
    return index == 7 ? 5 : index <= 4 ? index : 0;
}
static uint32_t personnel_ui_group(void) {
    const uint32_t index = personnel_ui_index();
    return index == 1 || index == 3 || index == 5 ? 1 : index == 7 ? 2 : 0;
}
static PersonnelPage *personnel_page(void) {
    if (!personnel_ui_ensure()) return 0;
    const uint32_t index = personnel_ui_index();
    if (CheatPersonnelUI->current_valid && CheatPersonnelUI->current_index != index) {
        const uint32_t previous=CheatPersonnelUI->current_index;
        CheatPersonnelUI->pages[previous].edit_hours = false;
        CheatPersonnelUI->course_focus=false;
    }
    CheatPersonnelUI->current_valid = true; CheatPersonnelUI->current_index = index;
    PersonnelPage *page = &CheatPersonnelUI->pages[index];
    if (!page->initialized) { page->initialized = true; page->scope = 0; page->protection = 1; page->hours=1; }
    return page;
}
static bool personnel_ui_handles(uint32_t id) { return id == 13 || id == 14 || id == 19 || id == 18 || id == 57 || id == 48; }
static Rect personnel_row(SuiteLayout layout, int32_t row) {
    return (Rect){layout.detail.x, layout.detail.y + 27 + row * 26, layout.detail.width, 24};
}
static Rect personnel_footer(SuiteLayout layout) { return (Rect){layout.detail.x, layout.detail.y + layout.detail.height - 29, layout.detail.width, 26}; }
static int32_t personnel_visible(SuiteLayout layout, int32_t start) {
    const int32_t room = personnel_footer(layout).y - 53 - personnel_row(layout,start).y;
    return room > 26 ? room / 26 : 1;
}
typedef struct { uint32_t rows, columns, first, last; } PersonnelNeedGrid;
static PersonnelNeedGrid personnel_need_grid_count(uint32_t count,uint32_t available,uint32_t first) {
    uint32_t rows=(count+2)/3;if(!rows)rows=1;if(!available)available=1;if(rows>available)rows=available;
    const uint32_t columns=(count+rows-1)/rows,last=columns>3?columns-3:0;
    if(first>last)first=last;
    return (PersonnelNeedGrid){rows,columns,first,last};
}
static PersonnelNeedGrid personnel_need_grid(SuiteLayout layout,PersonnelPage *page,uint32_t count,int start) {
    const PersonnelNeedGrid grid=personnel_need_grid_count(count,(uint32_t)personnel_visible(layout,start),page->first);
    page->first=grid.first;return grid;
}
static Rect personnel_need_cell(SuiteLayout layout,int start,uint32_t column,uint32_t row) {
    Rect cell=personnel_row(layout,start+(int)row);const int32_t pitch=(layout.detail.width+2)/3;
    cell.x+=pitch*(int32_t)column;cell.width=column==2?layout.detail.x+layout.detail.width-cell.x:pitch-2;
    return cell;
}
static Rect personnel_need_toolbar(SuiteLayout layout,uint32_t part) {
    const Rect base={layout.detail.x,personnel_footer(layout).y-53,layout.detail.width,24};
    const int32_t edge=30,middle=(base.width-2*edge-8)/2;
    if(part==0)return (Rect){base.x,base.y,edge,24};
    if(part==3)return (Rect){base.x+base.width-edge,base.y,edge,24};
    return (Rect){base.x+edge+4+(int32_t)(part-1)*middle,base.y,middle-2,24};
}
static Rect personnel_feedback(SuiteLayout layout) {
    Rect r=personnel_footer(layout); r.y-=27; r.height=24; return r;
}
static void personnel_need_draw(SuiteLayout layout,Rect cell,const Choice *choice,bool checked,int32_t active,int32_t selected) {
    draw_native_check(cell,checked);
    uint32_t tip[120], *out=tip;
    copy_text(&out,caption(&choice->title));
    if(active>=0) {
        copy_text(&out,catalog_current_action()==19?(chinese()?U" · 已冻结 ":U" · Frozen "):(chinese()?U" · 持续满足 ":U" · Held "));
        copy_count(&out,(uint32_t)active); *out++='/'; copy_count(&out,selected>0?(uint32_t)selected:0);
    }
    *out=0;
    Rect title={cell.x+22,cell.y,cell.width-22,cell.height};
    if(active>0) {
        uint32_t count[16]; out=count; copy_count(&out,(uint32_t)active); *out=0;
        const float size=(float)appearance_size(14,title.height);
        const int32_t width=(int32_t)text_width(count,text_length(count),size)+11;
        const uint32_t *name=caption(&choice->title);
        if(title.width-width>(int32_t)text_width(name,text_length(name),size)+10) {
            title.width-=width;
            fit_label((Rect){title.x+title.width,title.y,width,title.height},count,GoodInk,14,false);
        }
    }
    const uint32_t *label_text=caption(&choice->title);
    const int32_t size=appearance_size(14,title.height);
    if(text_width(label_text,text_length(label_text),(float)size)>title.width-10) {
        /* Compact names only when measured text is wider than this column.
           The cell tooltip always carries the game's full need name. */
        static const uint32_t narrow[][6]={
            [1]=U"Pee",[2]=U"Poo",[3]=U"Rest",[4]=U"Food",[5]=U"Safe",[6]=U"Wash",
            [7]=U"Gym",[8]=U"Kin",[9]=U"Fun",[10]=U"Cozy",[11]=U"Env.",[12]=U"Heat",
            [13]=U"Priv.",[14]=U"Free",[15]=U"Wear",[16]=U"Drug",[17]=U"Alc.",
            [18]=U"Faith",[19]=U"Read",[22]=U"Lux.",[24]=U"Pee",[25]=U"Poo",
            [26]=U"Food",[27]=U"Safe",[28]=U"Fun",[29]=U"Cozy",[30]=U"Env.",
            [31]=U"Rest",[32]=U"Heat"
        };
        if(!chinese() && choice->value<COUNT(narrow) && narrow[choice->value][0]) label_text=narrow[choice->value];
        if(chinese() && choice->value==18) label_text=U"信仰";
    }
    const uint32_t length=text_length(label_text);
    const float width=text_width(label_text,length,(float)size);
    if(width>title.width-10 && width<=title.width-1) draw_measured_line(title,label_text,width,active>0?GoodInk:Ink,size,false);
    else fit_label(title,label_text,active>0?GoodInk:Ink,14,true);
    offer_text_tooltip(cell,tip,text_length(tip),appearance_size(14,cell.height));
}
static Rect personnel_duration_toggle(SuiteLayout layout) {
    Rect row=personnel_row(layout,2);row.width=row.width*55/100;return row;
}
static Rect personnel_duration_number(SuiteLayout layout) {
    const Rect toggle=personnel_duration_toggle(layout);
    return (Rect){toggle.x+toggle.width,toggle.y,layout.detail.width-toggle.width,24};
}
static const uint32_t *personnel_hours_unit(void) {return chinese()?U"时":U"h";}
static Rect personnel_duration_input(SuiteLayout layout) {
    return numeric_field_rect(personnel_duration_number(layout),personnel_hours_unit());
}

static void personnel_ui_sync_primary(uint32_t slot) {
    if (slot != 0) return;
    CheatPanelState.inmate = CheatPanelSession.inmate = CheatSelectedPerson(0,0);
    refresh_extended_inmate();
}
static bool personnel_ui_begin_selection(uint32_t slot, uint32_t group, uint32_t scope) {
    if (!personnel_ui_ensure()) return false;
    const uint32_t id = group == 1 ? 13 : group == 0 ? 14 : 48;
    if (slot>=PeopleSelectionSlots || scope<1 || scope>3) return false;
    const uint32_t index=personnel_ui_index();
    if (scope == 3) {
        const Byte *world = current_world();
        if (!world) return false;
        const PeopleSelectionRequest request = {slot,scope,group,CheatApply,0,0,*(const int32_t *)(world+0x60)-1,*(const int32_t *)(world+0x64)-1,UINT64_MAX};
        const int32_t count=CheatSelectPeople(&request);
        CheatPersonnelUI->outcome[index]=count>0?PeopleNone:PeopleMissing;
        if (count<=0) return false;
        CheatPersonnelUI->pages[index].scope=scope;
        personnel_ui_sync_primary(slot);
        return true;
    }
    const CheatRequest request = {.id=id,.mode=CheatPreview,.kind=group,.amount=slot,.target=UINT64_MAX,.flags=UINT32_C(0x80000000)};
    if (!CheatAreaStartSelection(&request,scope)) return false;
    CheatPersonnelUI->pending = true; CheatPersonnelUI->pending_slot = slot; CheatPersonnelUI->pending_id = id;
    CheatPersonnelUI->pending_scope = scope; CheatPersonnelUI->pending_group = group;
    CheatPanelSession.awaiting_selection = true; CheatPanelState.pending_scope = scope;
    CheatPanelState.pending_pick = false; CheatPanelState.open = false;
    return true;
}
static bool personnel_ui_selection_complete(uint32_t outcome) {
    if (!CheatPersonnelUI || !CheatPersonnelUI->pending) return false;
    CheatPersonnelUI->pending = false; CheatPanelSession.awaiting_selection = false;
    CheatPanelState.pending_scope = 0; CheatPanelState.open = true;
    if (outcome == 4) return true;
    /* The map handler committed full handles at mouse-up. Never re-query a moving rectangle here. */
    const uint32_t index=personnel_ui_index();
    if (outcome!=1 || CheatPeopleCount(CheatPersonnelUI->pending_slot)<=0) {
        CheatPersonnelUI->outcome[index]=PeopleMissing;
        return true;
    }
    CheatPersonnelUI->pages[index].scope=CheatPersonnelUI->pending_scope;
    CheatPersonnelUI->outcome[index]=PeopleNone;
    personnel_ui_sync_primary(CheatPersonnelUI->pending_slot);
    return true;
}
#include "personnel_courses.inc"

typedef struct {
    int32_t selected, removable, minutes, live, legacy;
    bool global, protection, duration_valid, apply, remove;
} PersonnelStatus;
/* Old saves may apply a group rule to everyone, including future arrivals.
   Never silently convert that rule into a snapshot of today's selection. */
static int32_t legacy_needs(uint32_t id,uint32_t mode) {
    if(id!=13 && id!=14 && id!=19) return 0;
    const CheatRequest r={.id=id,.mode=mode,.kind=id==19?0:1,.flags=id==19?4+personnel_ui_group():0};
    const int32_t value=RunCheat(&r);
    return value>0 || (id!=19 && value==-2)?value:0;
}
static PersonnelStatus personnel_status(const PersonnelPage *page,uint32_t id) {
    PersonnelStatus s={.protection=id==48,.duration_valid=true};
    const uint32_t slot=personnel_ui_selection_slot();
    const uint32_t field=catalog_current_field(48);
    s.global=s.protection && field<2;
    s.selected=s.global?0:CheatPeopleCount(slot);
    if(s.protection) {
        if(s.global) {
            const CheatRequest query={.id=48,.mode=CheatRead,.kind=field};
            s.live=RunExtendedCheat(&query);
            s.removable=s.live;
        } else if(s.selected==1) {
            const uint64_t target=CheatSelectedPerson(slot,0);
            s.live=CheatPersonalHealth(&target,1,CheatRead,0);
            s.removable=CheatPersonalHealth(&target,1,CheatRead,1);
        } else if(s.selected>1) {
            const CheatRequest query={.id=48,.kind=2,.mode=CheatRead};
            s.removable=CheatApplyPeople(&query,slot);
        }
        s.apply=(s.global || s.selected>0) && s.live>=0 && s.removable>=0 && page->protection>=1 && page->protection<=3;
    } else {
        s.legacy=legacy_needs(id,CheatRead);
        s.duration_valid=id==19 || !page->hold || (!page->hours_empty && page->hours>=1 && page->hours<=720);
        if(s.selected>0 && page->needs) {
            PeopleNeedRequest query={slot,CheatRead,personnel_ui_group(),0,page->needs,1,id==19};
            s.removable=CheatPeopleNeeds(&query);
            if(id!=19 && s.removable>0) { query.hours=1; s.minutes=CheatPeopleNeeds(&query); }
        }
        s.apply=s.selected>0 && s.duration_valid && page->needs && s.removable>=0;
    }
    s.remove=s.removable>0;
    if(CheatPersonnelUI->outcome[personnel_ui_index()]==PeopleMissing) s.apply=s.remove=false;
    return s;
}
static uint32_t personnel_ui_hit(SuiteLayout l,int32_t x,int32_t y) {
    const uint32_t id=catalog_current_action();
    if (!personnel_ui_handles(id) || !contains(l.detail,x,y)) return 0;
    PersonnelPage *page=personnel_page();
    if (!page) return Blocked;
    if(id==18 || id==57) return course_hit(l,page,id,x,y);
    const PersonnelStatus s=personnel_status(page,id);
    if(!s.global) for(uint32_t i=0;i<3;++i)
        if(contains(equal_button(personnel_row(l,0),3,i),x,y)) return 4080+i;
    if(s.protection) {
        for(uint32_t i=0;i<3;++i)
            if(contains(equal_button(personnel_row(l,2),3,i),x,y)) return 4095+i;
    } else {
        if(s.legacy && contains(equal_button(personnel_row(l,1),2,1),x,y)) return 4072;
        const int start=id==19?2:3;
        const uint32_t count=options(19,personnel_ui_group()).count;
        const PersonnelNeedGrid grid=personnel_need_grid(l,page,count,start);
        for(uint32_t c=0;c<3;++c) for(uint32_t r=0;r<grid.rows;++r) {
            const uint32_t n=(grid.first+c)*grid.rows+r;
            if(n<count && contains(personnel_need_cell(l,start,c,r),x,y)) return 4000+n;
        }
        if(contains(personnel_need_toolbar(l,1),x,y)) return 4050;
        if(contains(personnel_need_toolbar(l,2),x,y)) return 4051;
        if(contains(personnel_need_toolbar(l,0),x,y)) return grid.first?4060:Blocked;
        if(contains(personnel_need_toolbar(l,3),x,y)) return grid.first<grid.last?4061:Blocked;
        if(id!=19) {
            if(contains(personnel_duration_toggle(l),x,y)) return 4092;
            if(contains(personnel_duration_input(l),x,y)) return page->hold?4091:Blocked;
        }
    }
    if(contains(equal_button(personnel_footer(l),2,0),x,y)) return s.apply?4070:Blocked;
    if(contains(equal_button(personnel_footer(l),2,1),x,y)) return s.remove?4071:Blocked;
    return Blocked;
}

static void personnel_submit(PersonnelPage *page,uint32_t id,bool remove) {
    const PersonnelStatus s=personnel_status(page,id);
    if(!(remove?s.remove:s.apply)) return;
    const uint32_t slot=personnel_ui_selection_slot(), mode=remove?CheatDisable:CheatApply;
    if(s.protection) {
        int32_t result=-1;
        if(s.global) {
            const CheatRequest request={.id=48,.mode=mode,.kind=catalog_current_field(48),.flags=page->protection};
            result=RunExtendedCheat(&request);
        } else {
            const CheatRequest request={.id=48,.kind=2,.mode=mode,.flags=page->protection};
            result=CheatApplyPeople(&request,slot);
        }
        people_result(page,result,remove?PeopleFollowing:PeopleProtected);
    } else {
        const bool timed=id!=19 && page->hold && !remove;
        const PeopleNeedRequest request={slot,mode,personnel_ui_group(),timed?page->hours:0,page->needs,0,id==19};
        const int32_t result=CheatPeopleNeeds(&request);
        people_result(page,result,remove?PeopleStopped:id==19?PeopleFrozen:timed?PeopleTimed:PeopleOnce);
    }
    enabled_invalidate();
}
static bool personnel_ui_activate(uint32_t hit) {
    if(hit<4000 || hit>=4100) return false;
    const uint32_t id=catalog_current_action();
    if(!personnel_ui_handles(id)) return false;
    PersonnelPage *page=personnel_page(); if(!page) return true;
    CheatPanelState.field=NumberIdle;
    if(CheatExtendedState) CheatExtendedState->edit=0;
    if(hit!=4060 && hit!=4061 && CheatPersonnelUI->outcome[personnel_ui_index()]!=PeopleMissing)
        CheatPersonnelUI->outcome[personnel_ui_index()]=PeopleNone;
    if(id==18 || id==57) { course_activate(hit,page,id); return true; }
    const uint32_t slot=personnel_ui_selection_slot(),group=personnel_ui_group();
    page->edit_hours=false;
    if(hit==4072) {
        if(legacy_needs(id,CheatRead)) {
            legacy_needs(id,CheatDisable);
            if(CheatPersonnelUI->outcome[personnel_ui_index()]!=PeopleMissing)
                people_result(page,legacy_needs(id,CheatRead)?-1:0,PeopleLegacyOff);
            enabled_invalidate();
        }
        return true;
    }
    if(hit==4091) { page->edit_hours=page->hold; page->replace_hours=true; return true; }
    if(hit==4092) { page->hold=!page->hold; return true; }
    if(hit>=4080 && hit<=4082) { personnel_ui_begin_selection(slot,group,hit-4080+1); return true; }
    if(hit>=4095 && hit<=4097) { page->protection=hit-4095+1; return true; }
    if(hit==4070 || hit==4071) { personnel_submit(page,id,hit==4071); return true; }
    const Choices choices=options(19,group);
    if(hit<4050) {
        const uint32_t index=hit-4000;
        if(index<choices.count) page->needs^=UINT64_C(1)<<choices.entries[index].value;
    } else if(hit==4050 || hit==4051) {
        page->needs=0;
        if(hit==4050) for(uint32_t i=0;i<choices.count;++i) page->needs|=UINT64_C(1)<<choices.entries[i].value;
    } else if(hit==4060 || hit==4061) {
        const PersonnelNeedGrid grid=personnel_need_grid(suite_layout(entry_box()),page,choices.count,id==19?2:3);
        if(hit==4060 && grid.first) --page->first;
        if(hit==4061 && grid.first<grid.last) ++page->first;
    }
    return true;
}
static bool personnel_ui_keys(void) {
    const uint32_t id=catalog_current_action();
    if(id==7) return research_ui_escape();
    if(!personnel_ui_handles(id) || id==48) return false;
    PersonnelPage *page=personnel_page(); if(!page) return false;
    if((id==18 || id==57) && CheatPersonnelUI->course_focus) return true;
    if(!page->edit_hours && (KeysPressed[0x25] || KeysPressed[0x27])) {
        personnel_ui_activate(KeysPressed[0x25]?4060:4061);
        return true;
    }
    if(id==19 || !page->hold || !page->edit_hours) return false;
    if(KeysPressed[0x1b] || KeysPressed[0x0d]) { page->edit_hours=false; return true; }
    uint32_t next=page->hours;
    if(KeysPressed[0x2e]) { next=0; page->hours_empty=true; }
    else if(KeysPressed[0x08]) { next/=10; page->hours_empty=!next; }
    else {
        const uint32_t digit=extended_digit();
        if(digit==10) return false;
        if(!page->replace_hours && next>99999) return true;
        next=page->replace_hours?digit:next*10+digit;
        page->hours_empty=false;
    }
    page->hours=next;
    page->replace_hours=false;
    return true;
}
static void draw_personnel_feedback(SuiteLayout l,const PersonnelPage *page,PersonnelStatus s,uint32_t id) {
    uint32_t text[140],*out=text;
    uint32_t ink=MutedInk;
    const uint32_t event=CheatPersonnelUI->outcome[personnel_ui_index()];
    if(event==PeopleMissing) { copy_text(&out,chinese()?U"未选中，原名单保留":U"No match. Prior list kept."); ink=WarningInk; }
    else if(event==PeopleFailed) { copy_text(&out,chinese()?U"目标已失效，请重选":U"Select valid targets."); ink=WarningInk; }
    else if(event==PeopleLegacyOff) { copy_text(&out,chinese()?U"已解除全体，个人设置保留":U"Group off. Personal rules kept."); ink=GoodInk; }
    else if(s.legacy && event==PeopleNone && s.duration_valid) {
        if(id==19) {
            copy_text(&out,chinese()?U"旧档全体冻结 ":U"Legacy group freeze ");
            copy_count(&out,(uint32_t)s.legacy);
            if(chinese()) copy_text(&out,U" 项");
        } else if(s.legacy==-2) copy_text(&out,chinese()?U"旧档全体持续满足":U"Legacy group hold");
        else {
            copy_text(&out,chinese()?U"旧档全体剩 ":U"Group hold ");
            copy_count(&out,(uint32_t)s.legacy); copy_text(&out,chinese()?U" 分":U"m");
        }
        ink=AccentInk;
    }
    else if(!s.global && !s.selected) copy_text(&out,chinese()?U"先在地图上选择人员":U"Pick people first.");
    else if(!s.duration_valid) { copy_text(&out,chinese()?U"请输入 1–720 游戏小时":U"Enter 1–720 game hours."); ink=WarningInk; }
    else if(!s.protection && !page->needs) copy_text(&out,chinese()?U"请勾选需求":U"Pick a need.");
    else if(event==PeopleProtected || event==PeopleFollowing) {
        copy_text(&out,event==PeopleProtected?(chinese()?U"已设置保护":U"Protection set"):
            s.global?(chinese()?U"已关闭全体保护":U"Group rule off"):(chinese()?U"已恢复跟随全体":U"Uses group rules"));
        if(!s.global) { *out++=' '; copy_count(&out,(uint32_t)page->result); if(chinese()) copy_text(&out,U" 人"); }
        ink=GoodInk;
    } else if(event==PeopleOnce || event==PeopleTimed || event==PeopleFrozen || event==PeopleStopped) {
        copy_text(&out,event==PeopleOnce?(chinese()?U"本次满足 ":U"Satisfied "):event==PeopleTimed?(chinese()?U"已定时 ":U"Hold set "):
            event==PeopleFrozen?(chinese()?U"已冻结 ":U"Frozen "):(chinese()?U"已解除 ":U"Released "));
        copy_count(&out,(uint32_t)page->result);
        if(chinese()) copy_text(&out,U" 人");
        ink=GoodInk;
    } else if(s.protection) copy_text(&out,chinese()?U"个人设置优先于全体":U"Personal rules override groups.");
    else if(id==19) copy_text(&out,chinese()?U"保持满足，直到解除":U"Kept full until ended.");
    else copy_text(&out,page->hold?(chinese()?U"所选需求共用时长":U"One timer for all checks."):(chinese()?U"单次满足保留已有计时":U"Keeps existing timers."));
    *out=0;
    fit_label(personnel_feedback(l),text,ink,13,true);
}
static void draw_people_protection(SuiteLayout l,const PersonnelPage *page,PersonnelStatus s) {
    const uint32_t *modes[]={chinese()?U"关":U"Off",chinese()?U"免伤":U"Shield",chinese()?U"免死":U"Alive",chinese()?U"无敌":U"God"};
    if(s.global) {
        const bool staff=catalog_current_field(48)==0;
        fit_label(personnel_row(l,0),staff?(chinese()?U"全体员工":U"All staff"):(chinese()?U"全体囚犯":U"All prisoners"),AccentInk,14,true);
    }
    uint32_t line[100],*out=line;
    if(!s.global && s.selected!=1) {
        copy_text(&out,chinese()?U"已选 ":U"Selected "); copy_count(&out,(uint32_t)s.selected);
        copy_text(&out,chinese()?U" · 个人覆盖 ":U" · Overrides ");
        if(s.removable>=0) copy_count(&out,(uint32_t)s.removable);
        else copy_text(&out,U"–");
    } else {
        copy_text(&out,s.global?(chinese()?U"全体规则 · ":U"Group · "):s.removable?(chinese()?U"个人覆盖 · ":U"Personal · "):(chinese()?U"跟随全体 · ":U"Inherited · "));
        copy_text(&out,s.live>=0 && s.live<=3?modes[s.live]:U"–");
    }
    *out=0;
    fit_label(personnel_row(l,1),line,AccentInk,14,true);
    for(uint32_t i=1;i<4;++i) surface_button(equal_button(personnel_row(l,2),3,i-1),modes[i],page->protection==i,true,false,14);
    fit_label(personnel_row(l,3),page->protection==2?(chinese()?U"可受伤，但不会死亡":U"Can be hurt, cannot die."):
        (chinese()?U"免伤与无敌均防伤防死":U"Both block harm and death."),Ink,13,true);
    fit_label(personnel_row(l,4),s.global?(chinese()?U"已指定个体保留自身规则":U"Personal overrides stay active."):
        (chinese()?U"解除个人覆盖后跟随全体":U"Reset to inherit group rules."),MutedInk,13,true);
}
static void draw_people_needs(SuiteLayout l,PersonnelPage *page,PersonnelStatus s,uint32_t id) {
    const uint32_t group=personnel_ui_group(), slot=personnel_ui_selection_slot();
    const Choices choices=options(19,group);
    const int start=id==19?2:3;
    const PersonnelNeedGrid grid=personnel_need_grid(l,page,choices.count,start);
    uint32_t line[100],*out=line;
    copy_text(&out,chinese()?U"已选 ":U"Selected "); copy_count(&out,(uint32_t)s.selected);
    if(s.legacy) {
        surface_button(equal_button(personnel_row(l,1),2,1),chinese()?U"解除全体":U"Group off",false,true,false,14);
    } else if(s.minutes>0) {
        copy_text(&out,chinese()?U" · 最早到期 ":U" · Ends in "); copy_count(&out,(uint32_t)s.minutes);
        copy_text(&out,chinese()?U"分":U"m");
    } else if(s.removable>0) {
        copy_text(&out,id==19?(chinese()?U" · 已冻结 ":U" · Frozen "):(chinese()?U" · 持续中 ":U" · Held "));
        copy_count(&out,(uint32_t)s.removable);
    } else copy_text(&out,id==19?(chinese()?U" · 长期冻结":U" · Freeze"):page->hold?(chinese()?U" · 定时":U" · Timed"):(chinese()?U" · 仅一次":U" · Once"));
    *out=0;
    fit_label(s.legacy?equal_button(personnel_row(l,1),2,0):personnel_row(l,1),line,AccentInk,14,true);
    if(id!=19) {
        Rect toggle=personnel_duration_toggle(l); draw_native_check(toggle,page->hold); toggle.x+=24; toggle.width-=24;
        fit_label(toggle,chinese()?U"持续满足":U"Hold",page->hold?Ink:MutedInk,14,true);
        if(page->hold) {
            out=line; if(!page->hours_empty) copy_count(&out,page->hours); *out=0;
            draw_numeric_field(personnel_duration_number(l),line,personnel_hours_unit(),page->edit_hours,true);
        }
    }
    for(uint32_t c=0;c<3;++c) for(uint32_t r=0;r<grid.rows;++r) {
        const uint32_t index=(grid.first+c)*grid.rows+r;
        if(index>=choices.count) continue;
        const uint64_t bit=UINT64_C(1)<<choices.entries[index].value;
        const PeopleNeedRequest read={slot,CheatRead,group,0,bit,0,id==19};
        const int32_t active=(id==19 || page->hold) && s.selected?CheatPeopleNeeds(&read):-1;
        personnel_need_draw(l,personnel_need_cell(l,start,c,r),&choices.entries[index],(page->needs&bit)!=0,active,s.selected);
    }
    surface_button(personnel_need_toolbar(l,0),U"←",false,grid.first>0,false,14);
    surface_button(personnel_need_toolbar(l,1),chinese()?U"全选":U"All",false,true,false,14);
    surface_button(personnel_need_toolbar(l,2),chinese()?U"清空":U"Clear",false,true,false,14);
    surface_button(personnel_need_toolbar(l,3),U"→",false,grid.first<grid.last,false,14);
}
static bool personnel_ui_draw(SuiteLayout l) {
    const uint32_t id=catalog_current_action();
    if(!personnel_ui_handles(id)) return false;
    PersonnelPage *page=personnel_page(); if(!page) return true;
    fit_label((Rect){l.detail.x,l.detail.y,l.detail.width,24},catalog_title(id,U""),Ink,17,true);
    if(id==18 || id==57) { draw_courses(l,page,id); return true; }
    const PersonnelStatus s=personnel_status(page,id);
    if(!s.global) for(uint32_t i=0;i<3;++i) surface_button(equal_button(personnel_row(l,0),3,i),i==2 && !chinese()?U"All":caption(&scope_labels[i]),page->scope==i+1,true,false,14);
    if(s.protection) draw_people_protection(l,page,s);
    else draw_people_needs(l,page,s,id);
    draw_personnel_feedback(l,page,s,id);
    const uint32_t *apply=s.protection?(chinese()?U"设置保护":U"Protect"):id==19?(chinese()?U"冻结所选":U"Freeze"):
        page->hold?(chinese()?U"定时满足":U"Set timer"):(chinese()?U"满足一次":U"Fill now");
    const uint32_t *cancel=s.protection?(s.global?(chinese()?U"关闭全体":U"Group off"):(chinese()?U"跟随全体":U"Inherit")):
        id==19?(chinese()?U"解冻所选":U"Unfreeze"):(chinese()?U"解除持续":U"End hold");
    surface_button(equal_button(personnel_footer(l),2,0),apply,false,s.apply,false,14);
    surface_button(equal_button(personnel_footer(l),2,1),cancel,false,s.remove,false,14);
    return true;
}
static int32_t personnel_entry_active(uint32_t action,uint32_t kind,uint32_t field) {
    if(action==13) return CheatPeopleNeedActive(1,0)>0;
    if(action==14) return CheatPeopleNeedActive(0,0)>0;
    if(action==19) return CheatPeopleNeedActive(kind,1)>0;
    if(action==48) return CheatProtectionActive(field)>0;
    if(action==57) return CheatCourseTypeMask()!=0;
    return -1;
}
static uint32_t inmate_selection_scope(void) {
    return CheatPersonnelUI?CheatPersonnelUI->pages[0].scope:0;
}
static bool inmate_selection_failed(void) {
    return CheatPersonnelUI && CheatPersonnelUI->outcome[0]==PeopleMissing;
}
