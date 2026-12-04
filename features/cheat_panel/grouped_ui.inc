/* Shared checkbox groups and independent numeric columns. Each backend field keeps its identity. */
enum {
    GroupFieldHit=2000, GroupAll=2010, GroupClear, GroupReserved, GroupApply, GroupCancel, GroupCancelField=2020, GroupCheckHit=2040, GroupUnitHit=2050 };
typedef struct {
    uint8_t action,field;
}
GroupField;
typedef struct {
    Caption title;
    uint8_t count,mode;
    GroupField fields[5];
}
PanelGroup;
enum {
    GroupChecks, GroupCheckedNumbers, GroupNumbers };
static const PanelGroup panel_groups[] = {
    {{U"Construction and dismantling speeds", U"建造与拆装速度"}, 3, GroupCheckedNumbers, {{30,0},{30,1},{30,2}}},
    {{U"Building protection", U"建筑免伤"}, 4, GroupChecks, {{29,0},{29,1},{29,2},{29,3}}},
    {{U"Block contraband", U"禁用违禁品"}, 3, GroupChecks, {{54,0},{54,1},{54,2}}},
    {{U"Unlimited use", U"无限使用"}, 5, GroupChecks, {{44,0},{44,1},{44,2},{44,3},{44,4}}},
    {{U"Income multipliers", U"收入倍数"}, 3, GroupNumbers, {{28,1},{28,2},{39,0}}},
    {{U"Growth multipliers", U"生长倍数"}, 3, GroupNumbers, {{46,0},{46,1},{46,2}}},
    {{U"Yield multipliers", U"产量倍数"}, 3, GroupNumbers, {{45,0},{45,1},{45,2}}},
};
static int32_t grouped_index(uint32_t index) {
    if(index>=COUNT(catalog_entries))return -1;
    const CatalogEntry *entry=&catalog_entries[index];
    for(uint32_t g=0;g<COUNT(panel_groups);++g)
    for(uint32_t i=0;i<panel_groups[g].count;++i)
    if(entry->action==panel_groups[g].fields[i].action && entry->field==panel_groups[g].fields[i].field)return (int32_t)g;
    return -1;
}

static bool grouped_same(uint32_t a,uint32_t b) {
    const int32_t g=grouped_index(a);
    return g>=0&&g==grouped_index(b);
}

static const uint32_t *grouped_title(uint32_t index) {
    const int32_t g=grouped_index(index);
    return g>=0?caption(&panel_groups[g].title):caption(&catalog_entries[index].title);
}

static int32_t grouped_current(void) {
    return CheatCatalogState?grouped_index(CheatCatalogState->selected):-1;
}

static int32_t group_read(GroupField field) {
    const CheatRequest q={
        field.action,CheatRead,field.field,0,-1,-1,-1,-1,UINT64_MAX,0,0};
    return RunExtendedCheat(&q);
}

static PanelGroupDraft *group_draft(uint32_t g) {
    PanelGroupDraft *d=&CheatCatalogState->groups[g];
    if(!d->initialized){
        for(uint32_t i=0;i<panel_groups[g].count;++i){
            const int32_t v=group_read(panel_groups[g].fields[i]);
            d->values[i]=d->baseline[i]=v<0?100:(uint32_t)v;
        }
        d->initialized=1;
    }
    return d;
}

static void grouped_focus(uint32_t index) {
    const int32_t g=grouped_index(index);
    if(g<0)return;
    PanelGroupDraft *draft=group_draft(g);
    const CatalogEntry *entry=&catalog_entries[index];
    for(uint32_t i=0;i<panel_groups[g].count;++i) {
        const GroupField field=panel_groups[g].fields[i];
        if(field.action==entry->action&&field.field==entry->field) {
            draft->focus=(uint8_t)(i+1);
            if(panel_groups[g].mode!=GroupChecks)draft->edit=i+1;
        }
    }
}

static bool grouped_matches(uint32_t index,const WideText *query) {
    const int32_t g=grouped_index(index);
    if(g<0)return false;
    const Caption *title=&panel_groups[g].title;
    const uint32_t a=text_length(title->english),b=text_length(title->chinese);
    const WideText en={title->english,0,a,a<4?4:a};
    const WideText zh={title->chinese,0,b,b<4?4:b};
    return CheatSelectorMatches(&en,query)||CheatSelectorMatches(&zh,query);
}

static Rect group_controls(SuiteLayout l) {
    return (Rect){
        l.detail.x,l.detail.y+44,l.detail.width,23};
}

static Rect group_row(SuiteLayout l,uint32_t g,uint32_t i) {
    const PanelGroup *spec=&panel_groups[g];
    const int32_t top=l.detail.y+(spec->mode==GroupNumbers?43:spec->mode==GroupCheckedNumbers?57:74);
    const int32_t available=button_row(l).y-top-20;
    const int32_t pitch=spec->mode!=GroupChecks?dock_min(46,available/(int32_t)spec->count):dock_min(27,available/(int32_t)spec->count);
    return (Rect){
        l.detail.x,top+(int32_t)i*pitch,l.detail.width,pitch-2};
}

static Rect group_input(SuiteLayout l,uint32_t g,uint32_t i) {
    Rect r=group_row(l,g,i);
    r.y+=18;
    r.height-=18;
    return (Rect){
        r.x+r.width/3,r.y,r.width*2/3,r.height};
}

static void group_submit(uint32_t g,bool cancel,uint32_t only) {
    const PanelGroup *spec=&panel_groups[g];
    PanelGroupDraft *d=group_draft(g);
    CheatRequest requests[5];
    uint32_t slots[5],n=0;
    d->wrote=1;
    d->result=0;
    for (uint32_t i=0;i<spec->count;++i) d->outcomes[i]=-2;
    for(uint32_t i=0;i<spec->count;++i){
        const bool selected=spec->mode==GroupNumbers?(cancel?i==only:d->values[i]!=d->baseline[i]):(d->mask&(1u<<i))!=0;
        if(!selected)continue;
        const uint32_t amount=spec->mode==GroupChecks?1:d->values[i];
        if(!cancel&&spec->mode!=GroupChecks&&!cheat_valid_rate(amount)){
            d->result=UINT32_MAX;
            d->outcomes[i]=-1;
            return;
        }
        const GroupField f=spec->fields[i];
        const CheatRequest capability={
            f.action,ExtendedCapability,f.field,0,-1,-1,-1,-1,UINT64_MAX,0,0};
        if(group_read(f)<0 || RunExtendedCheat(&capability)!=1){
            d->result=UINT32_MAX;
            d->outcomes[i]=-1;
            return;
        }
        requests[n]=(CheatRequest){
            f.action,cancel?CheatDisable:CheatApply,f.field,amount,-1,-1,-1,-1,UINT64_MAX,0,0};
        slots[n++]=i;
    }
    for(uint32_t j=0;j<n;++j){
        const int32_t result=RunExtendedCheat(&requests[j]);
        if(result<0){
            d->result=UINT32_MAX;
            d->outcomes[slots[j]]=-1;
            return;
        }
        ++d->result;
        d->outcomes[slots[j]]=0;
        const uint32_t i=slots[j];
        const int32_t actual=group_read(spec->fields[i]);
        if(actual<0){
            d->result=UINT32_MAX;
            d->outcomes[i]=-1;
            return;
        }
        d->values[i]=d->baseline[i]=(uint32_t)actual;
    }
}

static uint32_t grouped_hit(SuiteLayout l,int32_t x,int32_t y) {
    const int32_t g=grouped_current();
    if(g<0||!contains(l.detail,x,y))return NoHit;
    const PanelGroup *spec=&panel_groups[g];
    if(contains(equal_button(button_row(l),2,0),x,y))return GroupApply;
    if(spec->mode!=GroupNumbers&&contains(equal_button(button_row(l),2,1),x,y))return GroupCancel;
    if(spec->mode!=GroupNumbers){
        Rect controls=group_controls(l);
        if(spec->mode==GroupCheckedNumbers)controls.y-=16;
        if(contains(equal_button(controls,2,0),x,y))return GroupAll;
        if(contains(equal_button(controls,2,1),x,y))return GroupClear;
    }
    for(uint32_t i=0;i<spec->count;++i)if(spec->mode==GroupNumbers&&contains((Rect){l.detail.x+l.detail.width-70,group_row(l,g,i).y,70,18},x,y))return GroupCancelField+i;
    for (uint32_t i = 0; i < spec->count; ++i) {
        if (spec->mode != GroupChecks && contains(group_input(l,g,i),x,y))
            return contains(numeric_field_rect(group_input(l,g,i),U"×"),x,y)?GroupFieldHit+i:GroupUnitHit;
        const Rect row = group_row(l,g,i);
        if (spec->mode == GroupCheckedNumbers && contains((Rect){row.x,row.y,row.width,18},x,y)) return GroupCheckHit+i;
        if (spec->mode == GroupChecks && contains(row,x,y)) return GroupFieldHit+i;
    }
    return Blocked;
}

static bool grouped_activate(uint32_t hit) {
    if(hit<GroupFieldHit||(hit>GroupCancel&&!(hit>=GroupCancelField&&hit<GroupCancelField+5)&&!(hit>=GroupCheckHit&&hit<GroupCheckHit+5)&&hit!=GroupUnitHit))return false;
    const int32_t g=grouped_current();
    if(g<0)return false;
    const PanelGroup *spec=&panel_groups[g];
    PanelGroupDraft *d=group_draft(g);
    d->edit=0;
    if(hit==GroupUnitHit) return true;
    if (hit >= GroupCheckHit) { d->mask ^= 1u << (hit-GroupCheckHit);
     d->wrote=0;
     return true;
     }
    if(hit>=GroupCancelField){
        group_submit(g,true,hit-GroupCancelField);
        return true;
    }
    if(hit==GroupApply||hit==GroupCancel){
        group_submit(g,hit==GroupCancel,UINT32_MAX);
        return true;
    }
    if(hit==GroupAll)d->mask=(1u<<spec->count)-1;
    else if(hit==GroupClear)d->mask=0;
    else if(hit>=GroupFieldHit&&hit<GroupFieldHit+spec->count){
        const uint32_t i=hit-GroupFieldHit;
        if(spec->mode!=GroupChecks)d->edit=i+1;
        else d->mask^=1u<<i;
    }
    d->wrote=0;
    return true;
}

static bool grouped_keys(void) {
    const int32_t g=grouped_current();
    if(g<0)return false;
    PanelGroupDraft *d=group_draft(g);
    if(!d->edit)return false;
    if(KeysPressed[0x1b]||KeysPressed[0x0d]){
        d->edit=0;
        return true;
    }
    const uint32_t slot=(d->edit&7)-1;
    uint32_t *number=&d->values[slot];
    const uint32_t digit=extended_digit();
    uint32_t value=*number/100;
    if(KeysPressed[0x2e])value=0;
    else if(KeysPressed[0x08])value/=10;
    else if(digit<10)value=(d->edit&8)?value<100?value*10+digit:value:digit;
    else return false;
    *number=value*100;
    d->edit|=8;
    d->wrote=0;
    return true;
}

static bool grouped_draw(SuiteLayout l) {
    const int32_t g=grouped_current();
    if(g<0)return false;
    const PanelGroup *spec=&panel_groups[g];
    PanelGroupDraft *d=group_draft(g);
    const Rect pane=l.detail;
    fit_label((Rect){pane.x,pane.y,pane.width,24},caption(&spec->title),Ink,17,true);
    if (spec->mode != GroupCheckedNumbers) fit_label((Rect){pane.x,pane.y+24,pane.width,18},spec->mode==GroupNumbers?(chinese()?U"各栏独立，只提交改动值":U"Independent values; apply changed fields"):(chinese()?U"勾选本次对象，未勾选保持不变":U"Select targets; other settings stay unchanged"),MutedInk,11,true);
    if(spec->mode!=GroupNumbers){
        Rect controls=group_controls(l);
        if(spec->mode==GroupCheckedNumbers)controls.y-=16;
        surface_button(equal_button(controls,2,0),chinese()?U"全选":U"Select all",false,true,false,12);
        surface_button(equal_button(controls,2,1),chinese()?U"清空":U"Clear",false,true,false,12);
    }
    for(uint32_t i=0;i<spec->count;++i){
        const GroupField f=spec->fields[i];
        Rect row=group_row(l,g,i);
        const int32_t actual=group_read(f);
        const uint32_t *name=ext_text(&ext_field(f.action,f.field)->title);
        if(spec->mode!=GroupChecks){
            if (spec->mode == GroupCheckedNumbers) {
                draw_native_check((Rect){row.x,row.y,26,20}, (d->mask & (1u<<i)) != 0);
                fit_label((Rect){row.x+26,row.y,row.width-110,18},name,Ink,12,true);
            }
            if (spec->mode == GroupNumbers)
            fit_label((Rect){row.x,row.y,row.width-150,18},name,Ink,12,true);
            uint32_t live[24];
            if (actual < 0) {
                uint32_t *out = live;
                copy_text(&out, chinese() ? U"不可用" : U"N/A");
                *out = 0;
            } else format_extended_value(live,(uint32_t)actual,ExtRate);
            if (d->wrote && d->outcomes[i]!=-2) {
                uint32_t *tail=live+text_length(live);
                copy_text(&tail,d->outcomes[i]<0?(chinese()?U" 失败":U" Fail"):U" OK");
                *tail=0;
            }
            fit_label((Rect){row.x+row.width-(spec->mode==GroupNumbers?150:80),row.y,80,18},live,d->wrote&&d->outcomes[i]<0&&d->outcomes[i]!=-2?WarningInk:GoodInk,11,false);
            if (spec->mode == GroupNumbers) surface_button((Rect){row.x+row.width-70,row.y,70,18},chinese()?U"取消应用":U"Cancel",false,true,false,11);
            const Rect input=group_input(l,g,i);
            uint32_t text[24],*out=text;
            copy_extended_number(&out,d->values[i],ExtRate);
            *out=0;
            fit_label((Rect){row.x,input.y,row.width/3,input.height},chinese()?U"待应用":U"Draft",MutedInk,11,true);
            draw_numeric_field(input,text,U"×",(d->edit&7)==i+1,true);
        }
        else{
            surface_button(row,U"",(d->mask&(1u<<i))!=0,true,true,12);
            draw_native_check(row,(d->mask&(1u<<i))!=0);
            fit_label((Rect){row.x+25,row.y,row.width-90,row.height},name,Ink,12,true);
            uint32_t text[24];
            const uint32_t *status;
            if(spec->mode==GroupCheckedNumbers){
                format_extended_value(text,actual<0?0:(uint32_t)actual,ExtRate);
                status=text;
            }
            else status=actual<0?(chinese()?U"不可用":U"N/A"):d->wrote&&d->outcomes[i]==-1?(chinese()?U"失败":U"Fail"):actual>0?(chinese()?U"开":U"Active"):(chinese()?U"关":U"Off");
            fit_label((Rect){row.x+row.width-65,row.y,65,row.height},status,d->wrote&&d->outcomes[i]==-1?WarningInk:actual>0?GoodInk:MutedInk,11,false);
        }
    }
    const Rect footer=button_row(l);
    const bool selected=spec->mode==GroupNumbers||d->mask!=0;
    surface_button(equal_button(footer,2,0),caption(&apply_label),false,selected,false,14);
    if(spec->mode!=GroupNumbers)surface_button(equal_button(footer,2,1),chinese()?U"取消应用":U"Cancel applied",false,selected,false,14);
    if(d->wrote)fit_label((Rect){pane.x,footer.y-19,pane.width,18},d->result==UINT32_MAX?(chinese()?U"部分未应用，保留草稿":U"Not all applied; draft retained"):(chinese()?U"已处理所选设置":U"Selected settings processed"),d->result==UINT32_MAX?WarningInk:GoodInk,11,true);
    return true;
}
