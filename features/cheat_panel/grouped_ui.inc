/* Shared checkbox groups and independent numeric columns. Each backend field keeps its identity. */
enum {
    GroupFieldHit=2000, GroupAll=2010, GroupClear, GroupReserved, GroupApply, GroupCancel, GroupCancelField=2020, PowerCellHit=2030, PipeHeatJump=2037, GroupCheckHit=2040, GroupUnitHit=2050 };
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
    {{U"Waive wages", U"按岗位免除工资"},4,GroupChecks,{{68,1},{68,2},{68,3},{68,4}}},
    {{U"Laundry speeds", U"洗衣和熨烫速度"},2,GroupNumbers,{{115,0},{115,1}}},
    {{U"Keep cooked meals", U"熟食不过期"},2,GroupChecks,{{86,0},{86,1}}},
    {{U"Immunity", U"按病种免疫"},5,GroupChecks,{{94,1},{94,2},{94,3},{94,4},{94,5}}},
    {{U"Staff job speeds", U"员工工单速度倍数"},5,GroupNumbers,{{99,0},{99,1},{99,2},{99,3},{99,4}}},
    {{U"Inmate job speeds", U"囚犯劳动效率倍数"},5,GroupNumbers,{{123,0},{123,1},{123,2},{123,3},{123,4}}},
    {{U"Output by product", U"按产品设置产量"},4,GroupNumbers,{{120,1},{120,2},{120,3},{120,4}}},
    {{U"Pass parole", U"按安保等级通过假释"},4,GroupChecks,{{136,1},{136,2},{136,3},{136,5}}},
    {{U"Special parole", U"特殊类别通过假释"},3,GroupChecks,{{136,4},{136,6},{136,7}}},
    {{U"Regrow crops", U"收获后免种再生"},2,GroupChecks,{{125,0},{125,1}}},
    {{U"Pipe reach", U"水管无限距离"},2,GroupChecks,{{78,0},{78,1}}},
    {{U"Frost protection", U"管道和阀门防冻"},2,GroupChecks,{{81,0},{81,1}}},
    {{U"Fast job travel", U"员工快速到岗"},5,GroupChecks,{{100,0},{100,1},{100,2},{100,3},{100,4}}},
    {{U"Grow without water", U"缺水仍可生长"},2,GroupChecks,{{127,0},{127,1}}},
    {{U"Gang influence", U"帮派影响力（原版100%）"},3,GroupNumbers,{{134,0},{134,1},{134,2}}},
    {{U"Block takeovers", U"按帮派禁止占领"},3,GroupChecks,{{133,2},{133,3},{133,4}}},
    {{U"Remote work", U"远程施工"},3,GroupChecks,{{59,0},{59,1},{59,2}}},
    {{U"Workshop without inputs", U"工坊免原料"},4,GroupChecks,{{121,0},{121,1},{121,2},{121,3}}},
    {{U"Export workshop goods", U"工坊自动出口"},4,GroupChecks,{{124,0},{124,1},{124,2},{124,3}}},
    {{U"Unlimited meals", U"无限成品餐"},2,GroupChecks,{{82,0},{82,1}}},
    {{U"Farm utilities", U"农机独立供能"},5,GroupChecks,{{130,0},{130,2},{130,3},{130,4},{130,1}}},
    {{U"Prevent addictions", U"防止再次成瘾"},2,GroupChecks,{{96,0},{96,1}}},
    {{U"Lift restrictions", U"解除室内外限制"},2,GroupChecks,{{62,0},{62,1}}},
    {{U"Workshop speeds", U"工坊加工速度"},3,GroupNumbers,{{119,0},{119,1},{119,2}}},
    {{U"Machine range", U"农机作业范围"},5,GroupNumbers,{{128,0},{128,1},{128,2},{128,3},{128,4}}},
    {{U"No cooldown", U"农机无冷却"},5,GroupChecks,{{129,0},{129,1},{129,2},{129,3},{129,4}}},
    {{U"Operating expenses", U"免除运营费用"}, 4, GroupChecks, {{69,0},{69,1},{69,2},{69,3}}},
    {{U"Block recruiting", U"禁止帮派招募"}, 3, GroupChecks, {{132,0},{132,1},{132,2}}},
    {{U"Build speeds", U"建造与拆装速度"}, 3, GroupCheckedNumbers, {{30,0},{30,1},{30,2}}},
    {{U"Building protection", U"建筑免伤"}, 4, GroupChecks, {{29,0},{29,1},{29,2},{29,3}}},
    {{U"Block contraband", U"禁用违禁品"}, 3, GroupChecks, {{54,0},{54,1},{54,2}}},
    {{U"Unlimited use", U"无限使用"}, 5, GroupChecks, {{44,0},{44,1},{44,2},{44,3},{44,4}}},
    {{U"Income multipliers", U"收入倍数"}, 3, GroupNumbers, {{28,1},{28,2},{39,0}}},
    {{U"Growth rates", U"生长倍数"}, 3, GroupNumbers, {{46,0},{46,1},{46,2}}},
    {{U"Yield rates", U"产量倍数"}, 3, GroupNumbers, {{45,0},{45,1},{45,2}}},
};
_Static_assert(COUNT(panel_groups) <= COUNT(((CatalogUIState *)0)->groups), "group drafts");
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

/* Keep both historical navigation rows and the three existing income slots.
 * Daily grants are the fourth independent field in their shared editor. */
static bool group_income(const PanelGroup *spec) {
    return spec->fields[0].action==28;
}
static uint32_t group_editor_count(const PanelGroup *spec) {
    return group_income(spec)?4:spec->count;
}
static GroupField group_editor_field(const PanelGroup *spec,uint32_t i) {
    if(group_income(spec)&&i==3)return (GroupField){28,0};
    return spec->fields[i];
}
static int32_t group_editor_index(uint32_t index) {
    if(index<COUNT(catalog_entries)&&catalog_entries[index].action==28&&!catalog_entries[index].field)
        for(uint32_t g=0;g<COUNT(panel_groups);++g)
            if(group_income(&panel_groups[g]))return (int32_t)g;
    return grouped_index(index);
}
static int32_t grouped_current(void) {
    return CheatCatalogState?group_editor_index(CheatCatalogState->selected):-1;
}

static int32_t group_read(GroupField field) {
    const CheatRequest q={
        field.action,CheatRead,field.field,0,-1,-1,-1,-1,UINT64_MAX,0,0};
    return RunExtendedCheat(&q);
}

static uint32_t group_default(const PanelGroup *spec) {
    return spec->mode==GroupChecks?0:CheatRateUnit;
}
static uint32_t group_wanted(const PanelGroup *spec,const PanelGroupDraft *d,uint32_t i) {
    if(spec->mode!=GroupNumbers && !(d->mask & (1u<<i)))return group_default(spec);
    return spec->mode==GroupChecks?1:d->values[i];
}
static bool group_has_changes(uint32_t g,bool applied) {
    const PanelGroup *spec=&panel_groups[g];
    const PanelGroupDraft *d=&CheatCatalogState->groups[g];
    if(!d->initialized)return false;
    for(uint32_t i=0;i<group_editor_count(spec);i++)
        if(d->baseline[i]!=UINT32_MAX && d->baseline[i]!=(applied?group_default(spec):group_wanted(spec,d,i)))return true;
    return false;
}
static bool group_dirty(uint32_t index) {
    const int32_t g=group_editor_index(index);
    return CheatCatalogState && g>=0 && group_has_changes(g,false);
}
/* Refresh the applied column without overwriting edits when switching entries. */
static void group_sync(uint32_t g,PanelGroupDraft *d,uint32_t i,int32_t live) {
    const PanelGroup *spec=&panel_groups[g];
    if(live<0) {
        if(!d->initialized)d->baseline[i]=UINT32_MAX;
        return;
    }
    if(!d->initialized || d->baseline[i]==UINT32_MAX ||
       (d->baseline[i]!= (uint32_t)live && d->baseline[i]==group_wanted(spec,d,i) && (d->edit&7)!=i+1)) {
        d->values[i]=(uint32_t)live;
        if((uint32_t)live!=group_default(spec))d->mask|=1u<<i;
        else d->mask&=~(1u<<i);
    }
    d->baseline[i]=(uint32_t)live;
}
static PanelGroupDraft *group_draft(uint32_t g) {
    PanelGroupDraft *d=&CheatCatalogState->groups[g];
    if(!d->initialized){
        for(uint32_t i=0;i<group_editor_count(&panel_groups[g]);++i)
            group_sync(g,d,i,group_read(group_editor_field(&panel_groups[g],i)));
        d->initialized=1;
    }
    return d;
}
static void grouped_focus(uint32_t index) {
    const int32_t g=group_editor_index(index);
    if(g<0)return;
    PanelGroupDraft *draft=group_draft(g);
    draft->edit=0;
    const CatalogEntry *entry=&catalog_entries[index];
    for(uint32_t i=0;i<group_editor_count(&panel_groups[g]);++i) {
        const GroupField field=group_editor_field(&panel_groups[g],i);
        group_sync(g,draft,i,group_read(field));
        if(field.action==entry->action&&field.field==entry->field)draft->focus=(uint8_t)(i+1);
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
    const int32_t pitch=spec->mode!=GroupChecks?dock_min(46,available/(int32_t)group_editor_count(spec)):dock_min(27,available/(int32_t)group_editor_count(spec));
    return (Rect){
        l.detail.x,top+(int32_t)i*pitch,l.detail.width,pitch-2};
}

static int32_t group_header_height(Rect row) {
    return dock_min(18,row.height/2+2);
}

static Rect group_input(SuiteLayout l,uint32_t g,uint32_t i) {
    Rect r=group_row(l,g,i);
    const int32_t header=group_header_height(r);
    r.y+=header;
    r.height-=header;
    return (Rect){
        r.x+r.width/3,r.y,r.width*2/3,r.height};
}

/* Each row commits independently. Only move its baseline after readback.
   Failed rows remain an editable difference and are the only ones retried. */
static bool group_inherited(GroupField field) {
    return field.action==99 || field.action==123 || (field.action==120&&field.field);
}
static bool group_can_reset(GroupField field,uint32_t live,uint32_t normal) {
    if(live==UINT32_MAX)return false;
    if(field.action==120 && field.field){
        const int32_t base=group_read((GroupField){120,0});
        if(base>0 && (uint32_t)base!=live)return true;
    }
    return live!=normal;
}
static void group_submit(uint32_t g,bool cancel,uint32_t only) {
    const PanelGroup *spec=&panel_groups[g];
    PanelGroupDraft *d=group_draft(g);
    const uint32_t normal=group_default(spec);
    uint32_t written=0;
    bool failed=false;
    d->edit=0;
    for(uint32_t i=0;i<group_editor_count(spec);i++){
        d->outcomes[i]=-2;
        if(cancel && only!=UINT32_MAX && only!=i)continue;
        const GroupField f=group_editor_field(spec,i);
        const int32_t live=group_read(f);
        group_sync(g,d,i,live);
        if(cancel) {
            if(!group_can_reset(f,d->baseline[i],normal))continue;
            d->mask&=~(1u<<i);
            d->values[i]=normal;
        }
        const uint32_t amount=group_wanted(spec,d,i);
        if((!cancel && amount==d->baseline[i]) || d->baseline[i]==UINT32_MAX)continue;
        const CheatRequest capability={f.action,ExtendedCapability,f.field,0,-1,-1,-1,-1,UINT64_MAX,0,0};
        const bool valid=spec->mode==GroupChecks || (f.action==134?amount<=200:cheat_valid_rate(amount));
        if(live<0 || !valid || RunExtendedCheat(&capability)!=1) {
            failed=true;
            d->outcomes[i]=-1;
            continue;
        }
        const bool inherit=cancel && group_inherited(f);
        const bool remove=cancel || (amount==normal && !group_inherited(f));
        const CheatRequest q={f.action,remove?CheatDisable:CheatApply,f.field,amount,-1,-1,-1,-1,UINT64_MAX,0,0};
        const int32_t result=RunExtendedCheat(&q);
        const int32_t actual=group_read(f);
        if(actual<0 || (inherit?!cheat_valid_rate((uint32_t)actual):(uint32_t)actual!=amount) || result<0) {
            failed=true;
            d->outcomes[i]=-1;
            if(actual>=0)d->baseline[i]=(uint32_t)actual;
            continue;
        }
        d->baseline[i]=d->values[i]=(uint32_t)actual;
        if(amount==normal)d->mask&=~(1u<<i);
        d->outcomes[i]=0;
        ++written;
    }
    d->result=failed?UINT32_MAX:written;
    d->wrote=failed||written>0;
}
static void group_step(uint32_t g,uint32_t i,int32_t direction) {
    PanelGroupDraft *d=group_draft(g);
    const GroupField f=group_editor_field(&panel_groups[g],i);
    d->values[i]=extension_step(f.action,f.field,d->values[i],direction);
    d->mask|=1u<<i;
    d->focus=i+1;
    d->wrote=0;
}
/* Do not toggle rules when changing an editor. Use the ordinary catalogue
 * path, which saves field-specific drafts and restores the new selection. */
static Rect power_cell(SuiteLayout l,uint32_t id,uint32_t row,uint32_t col) {
    const Rect input=extended_input(l,id,0);
    const int32_t top=input.y+input.height+4;
    const int32_t pitch=dock_min(24,(button_row(l).y-top-24)/6);
    const int32_t name=l.detail.width*2/5, width=(l.detail.width-name)/2;
    return (Rect){l.detail.x+name+col*width,top+(row+1)*pitch,width-2,pitch-1};
}
static int32_t power_value(uint32_t k) {
    if(k>=7)return -1;
    const GroupField f={k<5?31:32,k<5?k:k-5};
    return extended_supported(f.action,f.field)?group_read(f):-1;
}
static Rect pipe_heat_button(SuiteLayout l,uint32_t g) {
    const Rect r=group_row(l,g,1);
    return (Rect){r.x,r.y+r.height+5,r.width,24};
}
static bool group_open_editor(uint32_t action,uint32_t field) {
    if(!CheatCatalogState || !CheatExtendedState)return false;
    for(uint32_t i=0;i<COUNT(catalog_entries);++i){
        if(catalog_entries[i].action!=action || catalog_entries[i].field!=field)continue;
        if(i==CheatCatalogState->selected)return true;
        catalog_clear_query();
        CheatCatalogState->tab=NavOrdinary;
        catalog_choose(i);
        const uint32_t count=catalog_results(NULL),rows=catalog_page_rows(suite_layout(entry_box()));
        catalog_position(CheatCatalogState->result_indices,count,rows);
        return true;
    }
    return false;
}
static uint32_t grouped_hit(SuiteLayout l,int32_t x,int32_t y) {
    const int32_t g=grouped_current();
    if(!contains(l.detail,x,y))return NoHit;
    if(g<0) {
        const uint32_t id=catalog_current_action();
        if((id!=31 && id!=32) || !CheatExtendedState || extended_current()!=id)return NoHit;
        for(uint32_t k=0;k<7;++k){
            const Rect cell=power_cell(l,id,k<5?k:k-4,k>=5);
            if(cell.height>=11 && contains(cell,x,y))return power_value(k)>=0?PowerCellHit+k:Blocked;
        }
        return NoHit;
    }
    if(panel_groups[g].fields[0].action==78 && contains(pipe_heat_button(l,g),x,y))return PipeHeatJump;
    const PanelGroup *spec=&panel_groups[g];
    PanelGroupDraft *d=group_draft(g);
    if(contains(equal_button(button_row(l),group_income(spec)?3:2,0),x,y))return group_has_changes(g,false)?GroupApply:Blocked;
    if(group_income(spec)){
        if(contains(equal_button(button_row(l),3,1),x,y))return ExtendedDailyIncome;
        if(contains(equal_button(button_row(l),3,2),x,y))return ExtendedSales;
    }
    if(spec->mode!=GroupNumbers&&contains(equal_button(button_row(l),2,1),x,y))return group_has_changes(g,true)?GroupCancel:Blocked;
    if(spec->mode!=GroupNumbers){
        Rect controls=group_controls(l);
        if(spec->mode==GroupCheckedNumbers)controls.y-=16;
        if(contains(equal_button(controls,2,0),x,y))return GroupAll;
        if(contains(equal_button(controls,2,1),x,y))return GroupClear;
    }
    for (uint32_t i = 0; i < group_editor_count(spec); ++i) {
        const Rect row = group_row(l,g,i);
        if(d->baseline[i]==UINT32_MAX)continue;
        const int32_t header=group_header_height(row);
        if (spec->mode == GroupNumbers && contains((Rect){row.x+row.width-70,row.y,70,header},x,y)) return group_can_reset(group_editor_field(spec,i),d->baseline[i],group_default(spec))?GroupCancelField+i:Blocked;
        if (spec->mode != GroupChecks && contains(group_input(l,g,i),x,y))
            return contains(numeric_field_rect(group_input(l,g,i),group_editor_field(spec,i).action==134?U"%":U"×"),x,y)?GroupFieldHit+i:GroupUnitHit;
        if (spec->mode == GroupCheckedNumbers && contains((Rect){row.x,row.y,row.width,header},x,y)) return GroupCheckHit+i;
        if (spec->mode == GroupChecks && contains(row,x,y)) return GroupFieldHit+i;
    }
    return Blocked;
}

static bool grouped_activate(uint32_t hit) {
    if(hit>=PowerCellHit && hit<PowerCellHit+7){
        const uint32_t k=hit-PowerCellHit,id=catalog_current_action();
        if((id==31||id==32)&&power_value(k)>=0)group_open_editor(k<5?31:32,k<5?k:k-5);
        return true;
    }
    if(hit==PipeHeatJump){
        if(catalog_current_action()==78)group_open_editor(76,0);
        return true;
    }
    if((hit==ExtendedDailyIncome||hit==ExtendedSales) && grouped_current()>=0 && group_income(&panel_groups[grouped_current()])) {
        for(uint32_t i=0;i<COUNT(catalog_entries);i++)if(catalog_entries[i].action==(hit==ExtendedDailyIncome?28:143) && !catalog_entries[i].field) {
            catalog_change_tab(NavOrdinary);
            catalog_choose(i);
            const uint32_t count=catalog_results(NULL),rows=catalog_page_rows(suite_layout(entry_box()));
            catalog_position(CheatCatalogState->result_indices,count,rows);
            break;
        }
        return true;
    }
    if(hit<GroupFieldHit||(hit>GroupCancel&&!(hit>=GroupCancelField&&hit<GroupCancelField+5)&&!(hit>=GroupCheckHit&&hit<GroupCheckHit+5)&&hit!=GroupUnitHit))return false;
    const int32_t g=grouped_current();
    if(g<0)return false;
    const PanelGroup *spec=&panel_groups[g];
    PanelGroupDraft *d=group_draft(g);
    d->edit=0;
    if(hit==GroupUnitHit) return true;
    if (hit >= GroupCheckHit) {
     if(hit-GroupCheckHit>=group_editor_count(spec))return true;
     d->focus=hit-GroupCheckHit+1;
     d->mask ^= 1u << (hit-GroupCheckHit);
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
    if(hit==GroupAll)d->mask=(1u<<group_editor_count(spec))-1;
    else if(hit==GroupClear)d->mask=0;
    else if(hit>=GroupFieldHit&&hit<GroupFieldHit+group_editor_count(spec)){
        const uint32_t i=hit-GroupFieldHit;
        d->focus=i+1;
        if(spec->mode!=GroupChecks){
            CheatExtendedState->group_edits[g]=d->values[i];
            d->edit=(i+1)|((d->mask&(1u<<i))?16:0);
        }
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
    const uint32_t slot=(d->edit&7)-1;
    if(slot>=group_editor_count(&panel_groups[g])){d->edit=0;return false;}
    if(KeysPressed[0x1b]||KeysPressed[0x0d]){
        if(KeysPressed[0x1b]){
            d->values[slot]=CheatExtendedState->group_edits[g];
            d->mask=(d->mask&~(1u<<slot))|((d->edit&16)?1u<<slot:0);
        }
        d->edit=0;
        return true;
    }
    if(KeysPressed[0x26]||KeysPressed[0x28]) {
        group_step(g,slot,KeysPressed[0x26]?1:-1);
        d->edit&=~8u;
        return true;
    }
    uint32_t *number=&d->values[slot];
    const uint32_t digit=extended_digit();
    const uint32_t scale=group_editor_field(&panel_groups[g],slot).action==134?1:100;
    uint32_t value=*number/scale;
    if(KeysPressed[0x2e])value=0;
    else if(KeysPressed[0x08])value/=10;
    else if(digit<10)value=(d->edit&8)?value<100?value*10+digit:value:digit;
    else return false;
    *number=value*scale;
    d->mask|=1u<<slot;
    d->edit|=8;
    d->wrote=0;
    return true;
}

/* Short labels under a shared heading. Search keeps the full action names. */
static const uint32_t *group_short_label(GroupField f) {
    const uint32_t k=f.action==133?f.field-2:f.field;
    switch(f.action) {
    case 28: {
        static const Caption row[]={{U"Daily",U"每日补助"},{U"Intake",U"接收囚犯"},{U"Exports",U"货物出口"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 30: {
        static const Caption row[]={{U"Build",U"建造"},{U"Dismantle",U"拆除"},{U"Install",U"安装"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 39: {
        static const Caption row[]={{U"Power sales",U"售电"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 44: {
        static const Caption row[]={{U"Seeds",U"种子"},{U"Compost",U"堆肥"},{U"Premium",U"优质肥料"},{U"Food",U"食材"},{U"Materials",U"建材"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 59: {
        static const Caption row[]={{U"Walls & floors",U"建墙和铺地"},{U"Dismantle",U"拆墙和拆卸"},{U"Install",U"安装设备"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 62: {
        static const Caption row[]={{U"Indoor only",U"仅限室内"},{U"Outdoor only",U"仅限室外"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 68: {
        static const Caption row[]={{U"All",U"全部"},{U"Workers",U"工人"},{U"Guards",U"警卫"},{U"Office",U"行政人员"},{U"Other staff",U"其他员工"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 69: {
        static const Caption row[]={{U"Food & meals",U"食材与员工餐"},{U"Repairs",U"维修"},{U"Materials",U"基础建材"},{U"Farm inputs",U"种苗与肥料"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 78: {
        static const Caption row[]={{U"Cold network",U"冷水管网"},{U"Hot network",U"热水管网"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 81: {
        static const Caption row[]={{U"Pipes",U"管道"},{U"Valves",U"阀门"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 82: {
        static const Caption row[]={{U"Prisoner",U"囚犯"},{U"Staff",U"员工"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 86: {
        static const Caption row[]={{U"Kitchens",U"厨房"},{U"Tables",U"供餐桌"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 96: {
        static const Caption row[]={{U"Drugs",U"药物"},{U"Alcohol",U"酒精"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 99: {
        static const Caption row[]={{U"Cooks",U"厨师"},{U"Janitors",U"清洁工"},{U"Farm & garden",U"园丁与农民"},{U"Medical",U"医生与护理员"},{U"Workers",U"工人与维修"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 100: {
        static const Caption row[]={{U"Worker",U"工人"},{U"Cook",U"厨师"},{U"Janitor",U"清洁工"},{U"Gardener",U"园丁"},{U"Farmer",U"农民"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 115: {
        static const Caption row[]={{U"Washing",U"洗衣机"},{U"Ironing",U"熨衣板"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 119: {
        static const Caption row[]={{U"Saw",U"锯床"},{U"Press",U"冲压机"},{U"Carpentry",U"木工台"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 120: {
        static const Caption row[]={{U"Output",U"产量"},{U"Plates",U"车牌"},{U"Boards",U"木板"},{U"Beds",U"高级床"},{U"Blanks",U"车牌坯"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 121: {
        static const Caption row[]={{U"Saw blanks",U"锯床制车牌坯"},{U"Saw boards",U"锯床制木板"},{U"Press plates",U"冲压机压制车牌"},{U"Make beds",U"木工台制高级床"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 123: {
        static const Caption row[]={{U"Cleaning",U"清洁"},{U"Laundry",U"洗衣"},{U"Kitchen",U"厨房"},{U"Farming",U"农业"},{U"Workshop",U"工坊"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 124: {
        static const Caption row[]={{U"Plates",U"车牌"},{U"Boards",U"木板"},{U"Beds",U"高级床"},{U"Blanks",U"车牌坯"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 125: case 127: {
        static const Caption row[]={{U"Allotments",U"菜园"},{U"Fields",U"农田"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 128: {
        static const Caption row[]={{U"Basic",U"初级收集器"},{U"Advanced",U"高级收集器"},{U"Sprinkler",U"喷洒装置"},{U"Scythe",U"自动镰刀"},{U"Rail width",U"轨道收割宽度"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 129: {
        static const Caption row[]={{U"Basic",U"初级收集器"},{U"Advanced",U"高级收集器"},{U"Scythe",U"自动镰刀"},{U"Rail",U"轨道收割机"},{U"Sprinkler",U"喷洒装置"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 130: {
        static const Caption row[]={{U"Basic",U"初级收集器供电"},{U"Sprinkler",U"喷洒装置供水"},{U"Advanced",U"高级收集器供电"},{U"Scythe",U"自动镰刀供电"},{U"Rail",U"轨道收割机供电"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 132: case 134: case 133: {
        static const Caption row[]={{U"Red",U"红帮"},{U"Blue",U"蓝帮"},{U"Green",U"绿帮"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    case 136: {
        static const Caption row[]={{U"All",U"全体"},{U"Minimum",U"轻刑犯"},{U"Medium",U"普通犯"},{U"Maximum",U"重刑犯"},{U"Protective",U"保护性拘禁"},{U"Supermax",U"超重刑犯"},{U"Death row",U"死刑犯"},{U"Insane",U"精神病犯"}};
        if(k<COUNT(row))return caption(&row[k]);
        break;
    }
    }
    return ext_text(&ext_field(f.action,f.field)->title);
}
#include "grouped_comparison.inc"
static bool grouped_draw(SuiteLayout l) {
    const int32_t g=grouped_current();
    if(g<0)return draw_linked_overview(l);
    const PanelGroup *spec=&panel_groups[g];
    PanelGroupDraft *d=group_draft(g);
    const Rect pane=l.detail;
    nav_text((Rect){pane.x,pane.y,pane.width,24},caption(&spec->title),NULL,Ink,17,true);
    const uint32_t first_action=spec->fields[0].action;
    const uint32_t *comparison=comparison_header(first_action);
    if(comparison)nav_text((Rect){pane.x,pane.y+24,pane.width,18},comparison,NULL,MutedInk,11,true);
    else if (spec->mode != GroupCheckedNumbers) fit_label((Rect){pane.x,pane.y+24,pane.width,18},spec->mode==GroupNumbers?(chinese()?U"左侧当前值，右侧可修改":U"Live → editable"):(chinese()?U"勾选开启，取消勾选关闭":U"Checked = on"),MutedInk,11,true);
    if(spec->mode!=GroupNumbers){
        Rect controls=group_controls(l);
        if(spec->mode==GroupCheckedNumbers)controls.y-=16;
        surface_button(equal_button(controls,2,0),chinese()?U"全选":U"Select all",false,true,false,12);
        surface_button(equal_button(controls,2,1),chinese()?U"清空":U"Clear",false,true,false,12);
    }
    for(uint32_t i=0;i<group_editor_count(spec);++i){
        const GroupField f=group_editor_field(spec,i);
        Rect row=group_row(l,g,i);
        const int32_t actual=group_read(f);
        group_sync(g,d,i,actual);
        const bool pending=actual>=0 && d->baseline[i]!=group_wanted(spec,d,i);
        if(d->focus==i+1 && spec->mode!=GroupChecks)quad(row,Edge);
        const uint32_t *name=group_short_label(f);
        if(spec->mode!=GroupChecks){
            const int32_t header=group_header_height(row);
            if (spec->mode == GroupCheckedNumbers) {
                draw_native_check((Rect){row.x,row.y,26,header}, (d->mask & (1u<<i)) != 0);
                fit_label((Rect){row.x+26,row.y,row.width-26,header},name,Ink,12,true);
            }
            if (spec->mode == GroupNumbers)
            comparison_label((Rect){row.x,row.y,row.width-70,header},f,name);
            uint32_t live[24];
            if (actual < 0) {
                uint32_t *out = live;
                copy_text(&out, chinese() ? U"不可用" : U"N/A");
                *out = 0;
            } else format_extended_value(live,(uint32_t)actual,f.action==134?ExtPercent:ExtRate);
            if (d->wrote && d->outcomes[i]!=-2) {
                uint32_t *tail=live+text_length(live);
                copy_text(&tail,d->outcomes[i]<0?U" !":U"");
                *tail=0;
            }

            if (spec->mode == GroupNumbers) nav_button((Rect){row.x+row.width-70,row.y,70,header},group_inherited(f)?(chinese()?U"继承":U"Inherit"):(chinese()?U"恢复默认":U"Reset"),NULL,false,group_can_reset(f,(uint32_t)actual,100),false,11);
            const Rect input=group_input(l,g,i);
            uint32_t text[24],*out=text;
            copy_extended_number(&out,d->values[i],f.action==134?ExtPercent:ExtRate);
            *out=0;
            fit_label((Rect){row.x,input.y,row.width/3,input.height},live,d->wrote&&d->outcomes[i]==-1?WarningInk:pending?AccentInk:GoodInk,11,true);
            draw_numeric_field(input,text,f.action==134?U"%":U"×",(d->edit&7)==i+1,actual>=0);
        }
        else{
            surface_button(row,U"",(d->mask&(1u<<i))!=0,actual>=0,true,12);
            draw_native_check(row,(d->mask&(1u<<i))!=0);
            comparison_label((Rect){row.x+25,row.y,row.width-90,row.height},f,name);
            const uint32_t *status=actual<0?(chinese()?U"不可用":U"N/A"):
                d->wrote&&d->outcomes[i]==-1?(chinese()?U"失败":U"Failed"):
                pending?(actual>0?(chinese()?U"待关闭":U"Off next"):(chinese()?U"待开启":U"On next")):
                actual>0?(chinese()?U"开":U"Active"):(chinese()?U"关":U"Off");
            fit_label((Rect){row.x+row.width-65,row.y,65,row.height},status,d->wrote&&d->outcomes[i]==-1?WarningInk:pending?AccentInk:actual>0?GoodInk:MutedInk,11,false);
        }
        if(d->focus==i+1)quad((Rect){row.x,row.y,2,row.height},AccentInk);
    }
    const Rect footer=button_row(l);
    const bool dirty=group_has_changes(g,false),failed=d->wrote&&d->result==UINT32_MAX;
    const bool retry=failed&&dirty;
    nav_button(equal_button(footer,group_income(spec)?3:2,0),
        retry?(chinese()?U"重试未完成":U"Retry"):(chinese()?U"应用改动":U"Apply"),
        chinese()?(retry?U"重试":U"应用"):NULL,false,dirty,false,14);
    if(spec->mode!=GroupNumbers)surface_button(equal_button(footer,2,1),chinese()?U"关闭本组":U"All off",false,group_has_changes(g,true),false,14);
    else if(group_income(spec)){
        nav_button(equal_button(footer,3,1),chinese()?U"每日补助":U"Grants",NULL,false,true,false,12);
        nav_button(equal_button(footer,3,2),chinese()?U"售电量":U"Volume",NULL,false,true,false,12);
    }
    uint32_t label[64],*out=label;
    if(d->wrote && !failed) {
        copy_text(&out,chinese()?U"已更新 ":U"Updated ");
        copy_count(&out,d->result);
        copy_text(&out,chinese()?U" 项，已核对结果":U" and verified");
        *out=0;
    }
    const uint32_t *hint=failed?(chinese()?U"未完成项已保留，请核对数值":U"Check the remaining values"):
        d->wrote?label:spec->mode==GroupCheckedNumbers?(chinese()?U"编辑选中，取消恢复 1 倍":U"Untick to reset to 1×"):
        spec->mode==GroupNumbers?(spec->fields[0].action==134?(chinese()?U"默认 100%，禁招优先（0–200%）":U"0–200%. Default 100%. Ban wins"):
        (chinese()?U"可输入 1–10 倍":U"Enter 1–10×")):NULL;
    const uint32_t id=spec->fields[0].action;
    if(id==78)nav_button(pipe_heat_button(l,g),chinese()?U"供暖 · 无限热水 >":U"Heating > Hot water",NULL,false,true,false,12);
    if(id==136){
        const Rect last=group_row(l,g,spec->count-1);
        comparison_paroles(l,last.y+last.height+2);
    }
    if(!failed && !d->wrote && id==100)hint=chinese()?U"仅限可达路线，仍需开门":U"Reachable routes only. Doors apply.";
    if(!failed && !d->wrote && id==127)hint=chinese()?U"免浇水，不改变季节限制":U"No watering. Seasons still apply.";
    if(!failed && !d->wrote && id==130)hint=chinese()?U"喷洒器独立供水，其他独立供电":U"Sprinkler water. Others power.";
    if(!failed && (id==68 || id==94 || id==133 || id==136) && group_read((GroupField){id,0})>0)
        hint=chinese()?U"全局规则仍生效":U"Global rule still on";
    if(!failed && !d->wrote && id==132)hint=chinese()?U"禁招优先于影响力":U"Ban overrides influence";
    if(!failed && !d->wrote && !hint && id==68)hint=chinese()?U"从下次发薪起生效":U"From the next payroll";
    if(!failed && !d->wrote && id==69)hint=chinese()?U"下次扣款生效，已付不退":U"Future costs only. No refunds.";
    if(!failed && !d->wrote && id==28)hint=chinese()?U"下次入账生效，倍数 1–10":U"Next payment · 1–10×";
    if(!failed && !d->wrote && id==100)hint=chinese()?U"仍需可通行路线和正常开门":U"Routes and doors still apply";
    if(!failed && !d->wrote && id==127)hint=chinese()?U"仍需满足季节条件":U"Season rules still apply";
    if(!failed && !d->wrote && id==44)hint=chinese()?U"需有库存，采购仍收费":U"Needs stock. Purchases cost money.";
    if(!failed && !d->wrote && id==121)hint=chinese()?U"锯床双配方按批轮换":U"Saw recipes alternate by batch";
    if(!failed && !d->wrote && id==136 && !hint)hint=chinese()?U"仅限有资格听证的囚犯":U"Eligible parole hearings only";
    if(!failed && !d->wrote && id==120)hint=chinese()?U"继承工坊总产量倍数":U"Inherit workshop yield";
    if(hint)nav_text((Rect){pane.x,footer.y-19,pane.width,18},hint,NULL,failed?WarningInk:d->wrote?GoodInk:MutedInk,11,true);
    return true;
}

static bool extended_number_wheel(SuiteLayout l,int32_t x,int32_t y,int32_t delta) {
    if(!CheatExtendedState || !delta || !contains(l.detail,x,y))return false;
    const int32_t g=grouped_current();
    if(g>=0) {
        if(panel_groups[g].mode==GroupChecks)return false;
        const uint32_t hit=grouped_hit(l,x,y);
        if(hit<GroupFieldHit || hit>=GroupFieldHit+group_editor_count(&panel_groups[g]))return false;
        PanelGroupDraft *d=group_draft(g);
        d->edit=0;
        group_step(g,hit-GroupFieldHit,delta);
        return true;
    }
    const uint32_t id=extended_current();
    if(!id || id==52 || id==150 || id==CheatFunds)return false;
    if(list_current())return list_scroll(l,delta);
    ExtendedDraft *d=ext_draft(id);
    if(!extended_has_amount(id,d->field))return false;
    const uint32_t type=ext_field(id,d->field)->type;
    if(!contains(numeric_field_rect(field_value(extended_input(l,id,0)),extended_number_unit(type)),x,y))return false;
    extended_clear_pending();
    CheatExtendedState->edit=0;
    CheatExtendedState->wrote=false;
    d->value[d->field]=extension_step(id,d->field,d->value[d->field],delta);
    if(ext_action(id)->flags&ExtArea)refresh_extended(id);
    return true;
}

static bool related_activate(uint32_t hit) {
    if(hit<RelatedFirst || hit>=RelatedFirst+4)return false;
    const uint32_t id=catalog_current_action();
    const RelatedStrip *strip=related_strip(id);
    const uint32_t slot=hit-RelatedFirst;
    if(!strip || slot>=strip->count)return false;
    const RelatedChoice *c=&strip->choices[slot];
    extended_clear_pending();
    if(c->action==RelatedClock){
        if(CheatExtendedState){
            CheatExtendedState->wrote=false;
            CheatExtendedState->clock_auto=true;
        }
        return true;
    }
    for(uint32_t i=0;i<COUNT(catalog_entries);i++) {
        const CatalogEntry *entry=&catalog_entries[i];
        if(entry->action!=c->action || (c->action==23?entry->flags:entry->field)!=c->field)continue;
        CatalogUIState *s=CheatCatalogState;
        const bool same_area=id==c->action && id>=ExtendedFirst &&
            (ext_action(id)->flags&ExtArea) && extended_scope(id)!=0;
        ExtendedDraft prior;
        if(same_area)prior=*extended_range_draft(id);
        if(s->length || s->tab!=NavOrdinary) {
            const uint32_t n=catalog_results(NULL);
            uint32_t row=0;
            while(row<n && s->result_indices[row]!=i)row++;
            if(row==n){catalog_clear_query();s->tab=NavOrdinary;}
        }
        catalog_choose(i);
        if(same_area && catalog_current_action()==id){
            ExtendedDraft *d=extended_range_draft(id);
            d->scope=prior.scope;
            d->point_target=prior.point_target;
            d->has_point=prior.has_point;
            d->has_rectangle=prior.has_rectangle;
            for(uint32_t axis=0;axis<2;axis++)d->point[axis]=prior.point[axis];
            for(uint32_t edge=0;edge<4;edge++)d->rectangle[edge]=prior.rectangle[edge];
            refresh_extended(id);
        }
        const uint32_t count=catalog_results(NULL),rows=catalog_page_rows(suite_layout(entry_box()));
        catalog_position(s->result_indices,count,rows);
        return true;
    }
    return true;
}

static void extended_title_line(Rect box,uint32_t id,const uint32_t *title) {
    const uint32_t *brief=CheatCatalogState && catalog_current_action()==id?catalog_short_title(CheatCatalogState->selected):NULL;
    nav_text(box,title,brief,Ink,17,true);
}
