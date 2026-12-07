/* Dedicated people/program detail controls. Included after shared suite helpers. */
#include "../cheat_personnel/people.h"
extern int32_t CheatPersonalHealth(const uint64_t *, uint32_t, uint32_t, uint32_t);
extern int32_t CheatProtectionActive(uint32_t);
extern uint64_t CheatCourseTypeMask(void);
extern int32_t CheatCourseTypes(uint64_t, uint32_t);
typedef struct { uint32_t id; bool checked; } PeopleCourseChoice;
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
    }
    CheatPersonnelUI->current_valid = true; CheatPersonnelUI->current_index = index;
    PersonnelPage *page = &CheatPersonnelUI->pages[index];
    if (!page->initialized) { page->initialized = true; page->scope = 1; page->protection = 1; }
    return page;
}
static bool personnel_ui_handles(uint32_t id) { return id == 13 || id == 14 || id == 19 || id == 18 || id == 57 || id == 48; }
static Rect personnel_row(SuiteLayout layout, int32_t row) {
    return (Rect){layout.detail.x, layout.detail.y + 27 + row * 26, layout.detail.width, 24};
}
static Rect personnel_footer(SuiteLayout layout) { return (Rect){layout.detail.x, layout.detail.y + layout.detail.height - 29, layout.detail.width, 26}; }
static int32_t personnel_visible(SuiteLayout layout, int32_t start) {
    const int32_t room = personnel_footer(layout).y - 28 - personnel_row(layout,start).y;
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
    const Rect base={layout.detail.x,personnel_footer(layout).y-28,layout.detail.width,24};
    const int32_t edge=30,middle=(base.width-2*edge-8)/2;
    if(part==0)return (Rect){base.x,base.y,edge,24};
    if(part==3)return (Rect){base.x+base.width-edge,base.y,edge,24};
    return (Rect){base.x+edge+4+(int32_t)(part-1)*middle,base.y,middle-2,24};
}
static void personnel_need_draw(SuiteLayout layout,Rect cell,const Choice *choice,bool checked,int32_t active,int32_t selected) {
    draw_native_check(cell,checked);
    uint32_t full[40],compact[24],tip[220],*out=full;copy_count(&out,active>0?(uint32_t)active:0);*out++='/';copy_count(&out,selected>0?(uint32_t)selected:0);*out=0;
    const int32_t size=appearance_size(14,cell.height),maximum=cell.width-24-38;
    const uint32_t *status=full;int32_t width=(int32_t)text_width(full,text_length(full),(float)size)+4;
    if(width>maximum){out=compact;copy_count(&out,active>0?(uint32_t)active:0);*out=0;status=compact;width=(int32_t)text_width(status,text_length(status),(float)size)+4;}
    if(width>maximum){status=active>0?(chinese()?U"开":U"On"):U"0";width=(int32_t)text_width(status,text_length(status),(float)size)+4;}
    const Rect value={cell.x+cell.width-width,cell.y,width,cell.height};
    draw_measured_line(value,status,text_width(status,text_length(status),(float)size),active>0?GoodInk:MutedInk,size,false);
    fit_label((Rect){cell.x+24,cell.y,cell.width-24-width,cell.height},caption(&choice->title),Ink,14,true);
    out=tip;copy_text(&out,caption(&choice->title));copy_text(&out,chinese()?U" · 生效人数 ":U" · Active people ");copy_text(&out,full);*out=0;
    offer_text_tooltip(cell,tip,text_length(tip),size);
}
static Rect personnel_duration_toggle(SuiteLayout layout) {
    Rect row=personnel_row(layout,2);row.width=row.width*55/100;return row;
}
static Rect personnel_duration_number(SuiteLayout layout) {
    const Rect toggle=personnel_duration_toggle(layout);
    return (Rect){toggle.x+toggle.width,toggle.y,layout.detail.width-toggle.width,24};
}
static const uint32_t *personnel_hours_unit(void) {return chinese()?U"游戏小时":U"game hours";}
static Rect personnel_duration_input(SuiteLayout layout) {
    Rect input=personnel_duration_number(layout);const uint32_t *unit=personnel_hours_unit();
    const int32_t suffix=(int32_t)text_width(unit,text_length(unit),(float)appearance_size(12,input.height))+14;
    input.width-=dock_min(suffix,input.width-36);return input;
}

static void personnel_ui_sync_primary(uint32_t slot) {
    if (slot != 0) return;
    CheatPanelState.inmate = CheatPanelSession.inmate = CheatSelectedPerson(0,0);
    refresh_extended_inmate();
}
static bool personnel_ui_begin_selection(uint32_t slot, uint32_t group, uint32_t scope) {
    if (!personnel_ui_ensure()) return false;
    const uint32_t id = group == 1 ? 13 : group == 0 ? 14 : 48;
    if (scope == 3) {
        const Byte *world = current_world();
        if (!world) return false;
        const PeopleSelectionRequest request = {slot,scope,group,CheatApply,0,0,*(const int32_t *)(world+0x60)-1,*(const int32_t *)(world+0x64)-1,UINT64_MAX};
        CheatPersonnelUI->pages[personnel_ui_index()].result = CheatSelectPeople(&request);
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
    personnel_page()->result = outcome==5?-1:CheatPeopleCount(CheatPersonnelUI->pending_slot);
    personnel_ui_sync_primary(CheatPersonnelUI->pending_slot);
    return true;
}
static void personnel_courses_refresh(PersonnelPage *page, bool types) {
    uint32_t count = 0;
    if (types) { uint32_t name[160]; for (uint32_t i=1;i<64;++i) if (extended_choice_name(57,i,name,COUNT(name))) ++count; }
    else while (count < 16384 && read_cheat(18,0,count,0) >= 0) ++count;
    PeopleCourseChoice *next = count ? CheatSearchAllocate((size_t)count * sizeof(*next)) : 0;
    if (count && !next) { page->result = -1; return; }
    const uint64_t active = types ? CheatCourseTypeMask() : 0;
    uint32_t type_id=1;
    for (uint32_t i = 0; i < count; ++i) {
        if(types){uint32_t name[160];while(type_id<64&&!extended_choice_name(57,type_id,name,COUNT(name)))++type_id;}
        const uint32_t id = types ? type_id++ : (uint32_t)read_cheat(18,0,i,0);
        bool checked = types && id < 64 && (active & (UINT64_C(1)<<id));
        for (uint32_t j = 0; j < page->course_count; ++j) if (page->courses[j].id == id) checked = page->courses[j].checked;
        next[i] = (PeopleCourseChoice){id,checked};
    }
    if (page->courses) CheatSearchFree(page->courses);
    page->courses=next;page->course_count=count;page->first=0;
}
static uint32_t personnel_ui_hit(SuiteLayout layout, int32_t x, int32_t y) {
    const uint32_t id = catalog_current_action(); if (!personnel_ui_handles(id)) return 0;
    PersonnelPage *page=personnel_page();if(!page)return 0;
    const bool courses=id==18||id==57, protection=id==48;
    if (!courses && (!protection || catalog_current_field(48)==2)) for(uint32_t i=0;i<3;++i)if(contains(equal_button(personnel_row(layout,0),3,i),x,y))return 4080+i;
    const int start=courses?1:id==19?2:3;
    if(!protection){
        const uint32_t count=courses?page->course_count:options(19,personnel_ui_group()).count;
        if(courses){
            if(contains(equal_button(personnel_row(layout,0),3,0),x,y))return 4050;
            if(contains(equal_button(personnel_row(layout,0),3,1),x,y))return 4051;
            if(contains(equal_button(personnel_row(layout,0),3,2),x,y))return 4052;
            for(int i=0;i<personnel_visible(layout,start)&&page->first+(uint32_t)i<count;++i)
                if(contains(personnel_row(layout,start+i),x,y))return 4000+i;
        }else{
            const PersonnelNeedGrid grid=personnel_need_grid(layout,page,count,start);
            for(uint32_t column=0;column<3;++column)for(uint32_t row=0;row<grid.rows;++row){
                const uint32_t index=(grid.first+column)*grid.rows+row;
                if(index<count&&contains(personnel_need_cell(layout,start,column,row),x,y))return 4000+index;
            }
            if(contains(personnel_need_toolbar(layout,1),x,y))return 4050;
            if(contains(personnel_need_toolbar(layout,2),x,y))return 4051;
            if(contains(personnel_need_toolbar(layout,0),x,y))return grid.first?4060:4094;
            if(contains(personnel_need_toolbar(layout,3),x,y))return grid.first<grid.last?4061:4094;
        }
    }else for(uint32_t i=0;i<3;++i)if(contains(equal_button(personnel_row(layout,2),3,i),x,y))return 4095+i;

    if(!courses&&!protection&&id!=19){
        if(contains(personnel_duration_toggle(layout),x,y))return 4092;
        if(contains(personnel_duration_input(layout),x,y))return page->hold?4091:4094;
    }

    const Rect paging={layout.detail.x,personnel_footer(layout).y-28,layout.detail.width,24};
    if((courses||protection)&&contains(equal_button(paging,3,0),x,y))return 4060;
    if((courses||protection)&&contains(equal_button(paging,3,2),x,y))return 4061;
    if(contains(equal_button(personnel_footer(layout),2,0),x,y))return 4070;
    if(contains(equal_button(personnel_footer(layout),2,1),x,y))return 4071;
    return !courses&&!protection&&contains(layout.detail,x,y)?Blocked:0;
}
static bool personnel_ui_activate(uint32_t hit) {
    if(hit<4000||hit>=4100)return false;
    PersonnelPage *page=personnel_page();if(!page)return true;
    CheatPanelState.field=NumberIdle;
    if(CheatExtendedState)CheatExtendedState->edit=0;
    const uint32_t id=catalog_current_action(),group=personnel_ui_group(),slot=personnel_ui_selection_slot();
    const bool courses=id==18||id==57,protection=id==48;
    if(courses&&!page->courses)personnel_courses_refresh(page,id==57);
    if(hit!=4091)page->edit_hours=false;
    if(hit==4091){page->edit_hours=page->hold;page->replace_hours=true;page->hours_error=false;return true;}
    if(hit==4092){page->hold=!page->hold;page->edit_hours=false;page->hours_error=false;return true;}
    if(hit==4094)return true;
    if(hit>=4080&&hit<=4082){page->scope=hit-4080+1;personnel_ui_begin_selection(slot,group,page->scope);return true;}
    if(hit>=4095&&hit<=4097){page->protection=hit-4095+1;return true;}
    const Choices choices=options(19,group);
    if(hit>=4000&&hit<4050){const uint32_t index=(courses?page->first:0)+hit-4000;if(courses){if(index<page->course_count)page->courses[index].checked=!page->courses[index].checked;}else if(index<choices.count)page->needs^=UINT64_C(1)<<choices.entries[index].value;return true;}
    if(hit==4050||hit==4051){if(courses){for(uint32_t i=0;i<page->course_count;++i)page->courses[i].checked=hit==4050;}else{page->needs=0;if(hit==4050)for(uint32_t i=0;i<choices.count;++i)page->needs|=UINT64_C(1)<<choices.entries[i].value;}return true;}
    if(hit==4052){personnel_courses_refresh(page,id==57);return true;}
    if(hit==4060||hit==4061){
        if(courses||protection){if(hit==4060){if(page->first)--page->first;}else {const uint32_t count=courses?page->course_count:choices.count;if(page->first+1<count)++page->first;}}
        else {const SuiteLayout layout=suite_layout(entry_box());const PersonnelNeedGrid grid=personnel_need_grid(layout,page,choices.count,id==19?2:3);if(hit==4060&&grid.first) --page->first;else if(hit==4061&&grid.first<grid.last)++page->first;}
        return true;
    }
    if(hit==4070||hit==4071){
        const uint32_t mode=hit==4071?CheatDisable:CheatApply;
        if(courses){uint32_t count=0;uint64_t mask=0;for(uint32_t i=0;i<page->course_count;++i)if(page->courses[i].checked){++count;if(page->courses[i].id<64)mask|=UINT64_C(1)<<page->courses[i].id;}
            if(id==57)page->result=CheatCourseTypes(mask,mode);
            else if(mode==CheatDisable)page->result=0;
            else {uint32_t *ids=count?CheatSearchAllocate(count*sizeof(*ids)):0;if(!ids){page->result=-1;return true;}uint32_t n=0;for(uint32_t i=0;i<page->course_count;++i)if(page->courses[i].checked)ids[n++]=page->courses[i].id;page->result=CheatPeopleCourses(ids,count,CheatApply,catalog_selected_kind());CheatSearchFree(ids);personnel_courses_refresh(page,false);}
        }else if(protection){const uint32_t which=catalog_current_field(48);if(which<2){const CheatRequest request={.id=48,.mode=mode,.kind=which,.flags=page->protection};page->result=RunExtendedCheat(&request);}else {const int32_t count=CheatPeopleCount(slot);uint64_t *handles=count>0?CheatSearchAllocate((size_t)count*sizeof(*handles)):0;if(!handles){page->result=-1;return true;}for(int32_t i=0;i<count;++i)handles[i]=CheatSelectedPerson(slot,(uint32_t)i);page->result=CheatPersonalHealth(handles,(uint32_t)count,mode,page->protection);CheatSearchFree(handles);}}
        else {if(!page->needs){page->result=-1;return true;}if(mode!=CheatDisable&&id!=19&&page->hold&&(page->hours_empty||page->hours<1||page->hours>720)){page->hours_error=true;page->result=-1;return true;}
            const PeopleNeedRequest request={slot,mode,group,id!=19&&page->hold&&mode!=CheatDisable?page->hours:0,page->needs,0,id==19};page->hours_error=false;page->result=CheatPeopleNeeds(&request);}
        enabled_invalidate();return true;
    }
    return true;
}
static bool personnel_ui_keys(void) {
    const uint32_t id=catalog_current_action();
    if(id!=13&&id!=14&&id!=19)return false;
    PersonnelPage *page=personnel_page();if(!page)return false;
    if(!page->edit_hours&&(KeysPressed[0x25]||KeysPressed[0x27])){personnel_ui_activate(KeysPressed[0x25]?4060:4061);return true;}
    if(id==19||!page->hold||!page->edit_hours)return false;
    if(KeysPressed[0x1b]||KeysPressed[0x0d]){page->edit_hours=false;return true;}
    uint32_t next=page->hours;
    if(KeysPressed[0x2e]){next=0;page->hours_empty=true;}
    else if(KeysPressed[0x08]){next/=10;page->hours_empty=next==0;}
    else {uint32_t digit=0;while(digit<10&&!KeysPressed['0'+digit]&&!KeysPressed[0x60+digit])++digit;if(digit==10)return false;
        if(!page->replace_hours&&!page->hours_empty&&next>99999)return true;
        next=page->replace_hours||page->hours_empty?digit:next*10+digit;page->hours_empty=false;}
    page->hours=next;page->replace_hours=false;page->hours_error=false;return true;
}
static bool personnel_ui_draw(SuiteLayout layout) {
    const uint32_t id=catalog_current_action();if(!personnel_ui_handles(id))return false;
    PersonnelPage *page=personnel_page();if(!page)return true;
    const bool courses=id==18||id==57,protection=id==48;
    fit_label((Rect){layout.detail.x,layout.detail.y,layout.detail.width,24},catalog_title(id,U""),Ink,17,true);
    if(courses&&!page->courses)personnel_courses_refresh(page,id==57);
    if(!courses&&(!protection||catalog_current_field(48)==2)){const uint32_t *scopes[]={chinese()?U"点选":U"Point",chinese()?U"框选":U"Area",chinese()?U"全地图":U"Whole map"};for(uint32_t i=0;i<3;++i)surface_button(equal_button(personnel_row(layout,0),3,i),scopes[i],page->scope==i+1,true,false,14);
        uint32_t status[80],*out=status;const bool hours_error=(id==13||id==14)&&page->hours_error;
        if(hours_error)copy_text(&out,chinese()?U"请输入1–720游戏小时":U"Enter 1–720 game hours");
        else {copy_text(&out,chinese()?U"已选人数：":U"Selected people: ");copy_count(&out,(uint32_t)CheatPeopleCount(personnel_ui_selection_slot()));if((id==13||id==14)&&!page->hold)copy_text(&out,chinese()?U" · 立即满足一次":U" · Apply once");}
        *out=0;fit_label(personnel_row(layout,1),status,hours_error?WarningInk:Ink,14,false);}
    if(protection){const uint32_t *modes[]={chinese()?U"免伤":U"No damage",chinese()?U"旧免死":U"Survival",chinese()?U"无敌":U"Invincible"};for(uint32_t i=0;i<3;++i)surface_button(equal_button(personnel_row(layout,2),3,i),modes[i],page->protection==i+1,true,false,14);}
    else{
        const int control=0,start=courses?1:id==19?2:3;
        if(courses){
            surface_button(equal_button(personnel_row(layout,control),3,0),chinese()?U"全选":U"Select all",false,true,false,14);
            surface_button(equal_button(personnel_row(layout,control),3,1),chinese()?U"清空":U"Clear",false,true,false,14);
            surface_button(equal_button(personnel_row(layout,0),3,2),chinese()?U"刷新":U"Refresh",false,true,false,14);
        }
        if(!courses&&id!=19){
            Rect toggle=personnel_duration_toggle(layout);draw_native_check(toggle,page->hold);toggle.x+=26;toggle.width-=26;
            fit_label(toggle,chinese()?U"持续满足":U"Keep satisfied",page->hold?Ink:MutedInk,14,true);
            uint32_t text[20],*out=text;if(!page->hours_empty)copy_count(&out,page->hours);*out=0;
            const Rect input=personnel_duration_input(layout),base=personnel_duration_number(layout);
            draw_numeric_field(input,text,U"",page->edit_hours,page->hold);
            fit_label((Rect){input.x+input.width,base.y,base.width-input.width,base.height},personnel_hours_unit(),MutedInk,12,true);
        }

        const Choices choices=options(19,personnel_ui_group());const uint32_t count=courses?page->course_count:choices.count;
        if(courses){
            for(int i=0;i<personnel_visible(layout,start)&&page->first+(uint32_t)i<count;++i){const uint32_t index=page->first+(uint32_t)i;Rect row=personnel_row(layout,start+i);draw_native_check(row,page->courses[index].checked);row.x+=26;row.width-=26;uint32_t name[160];search_choice_name(id,page->courses[index].id,name);fit_label(row,name,Ink,14,true);}
            const Rect paging={layout.detail.x,personnel_footer(layout).y-28,layout.detail.width,24};surface_button(equal_button(paging,3,0),U"<",false,page->first>0,false,14);surface_button(equal_button(paging,3,2),U">",false,page->first+1<count,false,14);
        }else{
            const PersonnelNeedGrid grid=personnel_need_grid(layout,page,count,start);const int32_t selected=CheatPeopleCount(personnel_ui_selection_slot());
            for(uint32_t column=0;column<3;++column)for(uint32_t row=0;row<grid.rows;++row){const uint32_t index=(grid.first+column)*grid.rows+row;if(index>=count)continue;
                const PeopleNeedRequest read={personnel_ui_selection_slot(),CheatRead,personnel_ui_group(),0,UINT64_C(1)<<choices.entries[index].value,0,id==19};
                personnel_need_draw(layout,personnel_need_cell(layout,start,column,row),&choices.entries[index],(page->needs&(UINT64_C(1)<<choices.entries[index].value))!=0,CheatPeopleNeeds(&read),selected);
            }
            surface_button(personnel_need_toolbar(layout,0),U"←",false,grid.first>0,false,14);
            surface_button(personnel_need_toolbar(layout,1),chinese()?U"全选":U"Select all",false,true,false,14);
            surface_button(personnel_need_toolbar(layout,2),chinese()?U"清空":U"Clear",false,true,false,14);
            surface_button(personnel_need_toolbar(layout,3),U"→",false,grid.first<grid.last,false,14);
            const uint32_t *help=chinese()?U"左右每次移动一列，末端保留最后一组。全选/清空只改勾选。":U"Arrows move one column at a time and keep the last group in view. Select all/Clear edit checks only.";
            for(uint32_t part=0;part<4;++part)offer_text_tooltip(personnel_need_toolbar(layout,part),help,text_length(help),appearance_size(14,24));
        }
    }
    if(protection&&catalog_current_field(48)<2)fit_label(personnel_row(layout,0),catalog_current_field(48)==0?(chinese()?U"作用于全体员工":U"All staff"):(chinese()?U"作用于全体囚犯":U"All prisoners"),Ink,14,false);
    surface_button(equal_button(personnel_footer(layout),2,0),chinese()?U"应用":U"Apply",false,true,false,14);
    if(id!=18)surface_button(equal_button(personnel_footer(layout),2,1),protection?(chinese()?U"取消应用":U"Cancel applied"):(chinese()?U"取消所选":U"Cancel selected"),false,true,false,14);
    return true;
}
static int32_t personnel_entry_active(uint32_t action,uint32_t kind,uint32_t field){if(action==13)return CheatPeopleNeedActive(1,0)>0;if(action==14)return CheatPeopleNeedActive(0,0)>0;if(action==19)return CheatPeopleNeedActive(kind,1)>0;if(action==48)return CheatProtectionActive(field)>0;if(action==57)return CheatCourseTypeMask()!=0;return -1;}



