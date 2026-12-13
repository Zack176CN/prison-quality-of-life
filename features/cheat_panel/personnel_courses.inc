/* Course types have persistent rules. Course instances have one-shot grades.
   Keep the filter, checks and offset independent for each of the three pages. */
static CourseFilter *course_filter(void) {
    return &CheatPersonnelUI->filter[personnel_ui_index()-8];
}
static void people_result(PersonnelPage *page,int32_t result,uint32_t outcome) {
    page->result=result;
    CheatPersonnelUI->outcome[personnel_ui_index()]=result<0?PeopleFailed:outcome;
}
static void personnel_courses_refresh(PersonnelPage *page, bool types) {
    uint32_t count=0;
    uint32_t ids[64];
    if (types) {
        uint32_t name[160];
        for(uint32_t i=1;i<64;++i) if (extended_choice_name(57,i,name,COUNT(name))) ids[count++]=i;
    } else while(count<16384 && read_cheat(18,0,count,0)>=0) ++count;
    PeopleCourseChoice *next=count?CheatSearchAllocate((size_t)count*sizeof(*next)):0;
    if (count && !next) { people_result(page,-1,PeopleFailed); return; }
    const uint64_t active=types?CheatCourseTypeMask():0;
    for(uint32_t i=0;i<count;++i) {
        const int32_t key=types?(int32_t)ids[i]:read_cheat(18,0,i,0);
        if (key<0) { CheatSearchFree(next); people_result(page,-1,PeopleFailed); return; }
        const uint32_t id=(uint32_t)key;
        const bool initial=types && (active & (UINT64_C(1)<<id));
        bool checked=initial;
        for(uint32_t j=0;j<page->course_count;++j) if (page->courses[j].id==id) {
            const PeopleCourseChoice old=page->courses[j];
            if(!types || old.checked!=old.initial) checked=old.checked;
            break;
        }
        const int32_t attendance=types?-1:CheatPeopleCourses(&id,1,CheatPreview,1);
        next[i]=(PeopleCourseChoice){id,checked,initial,true,attendance};
    }
    if(page->courses) CheatSearchFree(page->courses);
    page->courses=next; page->course_count=count;
    CourseFilter *f=course_filter(); f->loaded=true; f->dirty=true;
}
static void personnel_filter_courses(PersonnelPage *page, uint32_t id) {
    CourseFilter *f=course_filter();
    if (!f->loaded) personnel_courses_refresh(page,id==57);
    if (!f->dirty) return;
    f->visible=0;
    uint32_t text[SearchNameCapacity];
    const WideText query={f->query,0,f->length,f->length<4?4:f->length};
    for(uint32_t i=0;i<page->course_count;++i) {
        PeopleCourseChoice *item=&page->courses[i];
        item->match=!f->length;
        if(f->length && search_choice_name(id,item->id,text)) {
            const uint32_t len=text_length(text);
            const WideText name={text,0,len,len<4?4:len};
            item->match=CheatSelectorMatches(&name,&query);
        }
        if(item->match) ++f->visible;
    }
    f->dirty=false;
}
static bool personnel_course_capture(uint32_t message,uint64_t wparam) {
    if (!CheatPersonnelUI || !CheatPersonnelUI->course_focus || !CheatPanelState.open ||
        !Game || Game[0xe4f] || CheatAppearance.open || CheatPanelSession.category_menu ||
        search_active() || CheatPanelState.field==FixedOpen || personnel_ui_index()<8) return false;
    CourseFilter *f=course_filter();
    if (message==0x100) {
        if(wparam==0x1b || wparam==0x0d) CheatPersonnelUI->course_focus=false;
        return true;
    }
    if((message!=0x102 && message!=0x109) || wparam>0x10ffff || wparam==0xffff) return false;
    uint32_t point=(uint32_t)wparam;
    if(point>=0xd800 && point<=0xdbff) { f->surrogate=point; return true; }
    uint32_t high=f->surrogate; f->surrogate=0;
    if(point>=0xdc00 && point<=0xdfff) {
        if(!high) return true;
        point=0x10000+((high-0xd800)<<10)+point-0xdc00;
    }
    if(point==8 && f->length) --f->length;
    else if(point>=32 && point!=127 && f->length+1<COUNT(f->query)) f->query[f->length++]=point;
    else return true;
    f->query[f->length]=0;
    f->dirty=true;
    personnel_page()->first=0;
    CheatPersonnelUI->outcome[personnel_ui_index()]=PeopleNone;
    return true;
}
static Rect course_search_box(SuiteLayout l, bool reset) {
    Rect b=personnel_row(l,0);
    if(reset) { b.x+=b.width-30; b.width=30; } else b.width-=33;
    return b;
}
static uint32_t course_index(const PersonnelPage *page, uint32_t offset) {
    for(uint32_t i=0;i<page->course_count;++i)
        if (page->courses[i].match && !offset--) return i;
    return page->course_count;
}
typedef struct { uint64_t add, remove; uint32_t checked, changed, step, last; } CourseSummary;
static CourseSummary course_summary(PersonnelPage *page,SuiteLayout l,uint32_t id) {
    personnel_filter_courses(page,id);
    const uint32_t n=course_filter()->visible;
    const uint32_t step=(uint32_t)personnel_visible(l,2),last=n?(n-1)/step*step:0;
    page->first=page->first>last?last:page->first/step*step;
    CourseSummary stats={.step=step,.last=last};
    const uint64_t active=id==57?CheatCourseTypeMask():0;
    for (uint32_t i=0;i<page->course_count;++i) {
        PeopleCourseChoice *item=&page->courses[i];
        if(id==57) {
            const uint64_t bit=UINT64_C(1)<<item->id;
            const bool before=(active&bit)!=0;
            if(item->initial==item->checked) item->checked=before;
            item->initial=before;
            if(item->checked!=before) {
                if(item->checked) stats.add|=bit; else stats.remove|=bit;
                ++stats.changed;
            }
        }
        if(item->checked) ++stats.checked;
    }
    return stats;
}
static bool course_apply_enabled(CourseSummary stats,uint32_t id) {
    return id==57?stats.changed!=0:stats.checked!=0;
}
static void personnel_course_submit(PersonnelPage *page,uint32_t id,CourseSummary stats) {
    if(!course_apply_enabled(stats,id)) return;
    if(id==57) {
        /* Only touch the edited course types, even with a filter or DLC differences. */
        const uint64_t old=CheatCourseTypeMask();
        const uint64_t touched=stats.add|stats.remove;
        int32_t result=-1;
        if(CheatCourseTypes(touched,CheatPreview)>=0) {
            if(stats.add) CheatCourseTypes(stats.add,CheatApply);
            if(stats.remove) CheatCourseTypes(stats.remove,CheatDisable);
            if(CheatCourseTypeMask()==((old|stats.add)&~stats.remove)) result=(int32_t)stats.changed;
        }
        people_result(page,result,PeopleUpdated);
    } else {
        uint32_t *ids=CheatSearchAllocate((size_t)stats.checked*sizeof(*ids));
        if(!ids) { people_result(page,-1,PeopleFailed); return; }
        uint32_t n=0;
        for(uint32_t i=0;i<page->course_count;++i) if(page->courses[i].checked) ids[n++]=page->courses[i].id;
        const int32_t graded=CheatPeopleCourses(ids,n,CheatApply,catalog_selected_kind());
        CheatSearchFree(ids);
        people_result(page,graded,PeopleGraded);
    }
    personnel_courses_refresh(page,id==57);
    enabled_invalidate();
}
static uint32_t course_hit(SuiteLayout l,PersonnelPage *page,uint32_t id,int32_t x,int32_t y) {
    const CourseSummary stats=course_summary(page,l,id);
    if(contains(course_search_box(l,false),x,y)) return 4053;
    if(contains(course_search_box(l,true),x,y)) return 4054;
    for(uint32_t i=0;i<3;++i) if(contains(equal_button(personnel_row(l,1),3,i),x,y)) return 4050+i;
    for(uint32_t i=0;i<stats.step && page->first+i<course_filter()->visible;++i)
        if(contains(personnel_row(l,2+(int32_t)i),x,y)) return 4000+i;
    const Rect tools=personnel_need_toolbar(l,0);
    const Rect bar={l.detail.x,tools.y,l.detail.width,tools.height};
    if(contains(equal_button(bar,3,0),x,y) && page->first) return 4060;
    if(contains(equal_button(bar,3,2),x,y) && page->first<stats.last) return 4061;
    const Rect footer=personnel_footer(l);
    if(contains(id==57?equal_button(footer,2,0):footer,x,y)) return course_apply_enabled(stats,id)?4070:Blocked;
    if(id==57 && contains(equal_button(footer,2,1),x,y)) return stats.changed?4071:Blocked;
    return Blocked;
}
static void course_activate(uint32_t hit,PersonnelPage *page,uint32_t id) {
    const CourseSummary stats=course_summary(page,suite_layout(entry_box()),id);
    CourseFilter *f=course_filter();
    if(hit==4053) { CheatPersonnelUI->course_focus=true; return; }
    if(hit==4054) { f->query[0]=f->length=f->surrogate=page->first=0; f->dirty=true; return; }
    if(hit==4052) { personnel_courses_refresh(page,id==57); return; }
    if(hit==4060 && page->first) { page->first-=stats.step; return; }
    if(hit==4061 && page->first<stats.last) { page->first+=stats.step; return; }
    if(hit==4070) { personnel_course_submit(page,id,stats); return; }
    if(hit==4050 || hit==4051 || (id==57 && hit==4071)) {
        for(uint32_t i=0;i<page->course_count;++i) {
            PeopleCourseChoice *item=&page->courses[i];
            if(hit==4071) item->checked=item->initial;
            else if(item->match) item->checked=hit==4050;
        }
    } else if(hit>=4000 && hit<4050) {
        const uint32_t index=course_index(page,page->first+hit-4000);
        if(index<page->course_count) page->courses[index].checked=!page->courses[index].checked;
    }
}
static void draw_courses(SuiteLayout l,PersonnelPage *page,uint32_t id) {
    const CourseSummary stats=course_summary(page,l,id);
    CourseFilter *f=course_filter();
    uint32_t line[160],*out=line;
    const bool types=id==57;
    surface_button(course_search_box(l,false),f->length?f->query:(chinese()?U"搜索课程或拼音":U"Search courses"),CheatPersonnelUI->course_focus,true,true,14);
    surface_button(course_search_box(l,true),U"×",false,f->length>0,false,14);
    surface_button(equal_button(personnel_row(l,1),3,0),f->length?(chinese()?U"全选结果":U"All hits"):(chinese()?U"全选":U"All"),false,f->visible>0,false,14);
    surface_button(equal_button(personnel_row(l,1),3,1),f->length?(chinese()?U"清空结果":U"Clear hits"):(chinese()?U"清空":U"Clear"),false,f->visible>0,false,14);
    surface_button(equal_button(personnel_row(l,1),3,2),chinese()?U"刷新":U"Refresh",false,true,false,14);
    for(uint32_t i=0;i<stats.step && page->first+i<f->visible;++i) {
        const uint32_t n=course_index(page,page->first+i);
        if(n>=page->course_count) break;
        const PeopleCourseChoice item=page->courses[n];
        Rect row=personnel_row(l,2+(int32_t)i);
        draw_native_check(row,item.checked);
        row.x+=24; row.width-=24;
        if(types) {
            const uint32_t *state=item.initial==item.checked?(item.initial?(chinese()?U"开":U"On"):(chinese()?U"关":U"Off")):
                item.checked?(chinese()?U"待开":U"+ On"):(chinese()?U"待关":U"− Off");
            fit_label((Rect){row.x+row.width-56,row.y,56,row.height},state,item.initial==item.checked?MutedInk:AccentInk,13,false);
            row.width-=58;
        }
        const bool live=search_choice_name(id,item.id,line);
        if(live && !types && item.attendance>=0) {
            uint32_t count[40],*p=count;
            copy_text(&p,chinese()?U"到场 ":U"Here ");copy_count(&p,(uint32_t)item.attendance);*p=0;
            const int32_t badge=row.width>240?85:66;
            fit_label((Rect){row.x+row.width-badge,row.y,badge,row.height},count,AccentInk,12,false);
            row.width-=badge+2;
        }
        fit_label(row,live?line:(chinese()?U"本场已结束，请刷新":U"Ended. Refresh."),live?Ink:WarningInk,14,true);
    }
    if(!f->visible) fit_label(personnel_row(l,2),f->length?(chinese()?U"无匹配，清除筛选后重试":U"Clear the search to retry."):
        (chinese()?U"暂无可用课程，稍后刷新":U"No courses. Refresh later."),MutedInk,14,true);
    const Rect t=personnel_need_toolbar(l,0), bar={l.detail.x,t.y,l.detail.width,t.height};
    copy_count(&out,f->visible?page->first/stats.step+1:0); *out++='/';
    copy_count(&out,f->visible?stats.last/stats.step+1:0); *out=0;
    fit_label(equal_button(bar,3,1),line,MutedInk,13,false);
    surface_button(equal_button(bar,3,0),U"<",false,page->first>0,false,14);
    surface_button(equal_button(bar,3,2),U">",false,page->first<stats.last,false,14);
    out=line;
    const uint32_t event=CheatPersonnelUI->outcome[personnel_ui_index()];
    if(event==PeopleFailed) copy_text(&out,chinese()?U"课程有变动，请刷新后重试":U"Course changed. Refresh.");
    else if(event==PeopleUpdated || event==PeopleGraded) {
        copy_text(&out,types?(chinese()?U"已更新课程 ":U"Rules updated "):(chinese()?U"已结算人次 ":U"Grades processed "));
        copy_count(&out,(uint32_t)page->result);
    } else {
        copy_text(&out,types?(chinese()?U"全部更改 ":U"Changes "):(chinese()?U"共选 ":U"Selected "));
        copy_count(&out,types?stats.changed:stats.checked);
        copy_text(&out,types?(chinese()?U" · 含所有页":U" · All pages"):(chinese()?U" · 到场人数按刷新时":U" · Here at refresh"));
    }
    *out=0;
    fit_label(personnel_feedback(l),line,event==PeopleFailed?WarningInk:MutedInk,13,true);
    const Rect footer=personnel_footer(l);
    if(types) {
        surface_button(equal_button(footer,2,0),chinese()?U"应用更改":U"Save changes",false,stats.changed>0,false,14);
        surface_button(equal_button(footer,2,1),chinese()?U"放弃更改":U"Discard",false,stats.changed>0,false,14);
    } else surface_button(footer,catalog_selected_kind()?(chinese()?U"在场学员直接通过":U"Pass attendees"):(chinese()?U"按原规则结算所选":U"Grade selected"),false,stats.checked>0,false,14);
}
