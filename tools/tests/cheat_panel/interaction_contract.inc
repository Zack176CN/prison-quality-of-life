/* Use normal hit testing, mouse activation and WM_CHAR input. Only native services
   outside the panel are supplied by detail_contract.c. */
static bool click_control(Rect entry, Rect control, unsigned expected) {
    const unsigned hit=suite_hit(entry,cx(control),cy(control));
    if (hit!=expected) return false;
    suite_activate(hit);
    return true;
}

static bool type_number(Rect entry, SuiteLayout layout, unsigned action, const char *digits) {
    const ExtendedDraft *draft=ext_draft(action);
    const unsigned type=ext_field(action,draft->field)->type;
    const Rect field=field_value(extended_input(layout,action,0));
    if (!click_control(entry,numeric_field_rect(field,extended_number_unit(type)),ExtendedNumber)) return false;
    for (;*digits;++digits) {
        inject_key(*digits,1);
        const bool accepted=extended_keys();
        inject_key(*digits,0);
        if (!accepted) return false;
    }
    inject_key(0x0d,1);
    const bool finished=extended_keys();
    inject_key(0x0d,0);
    return finished;
}

static int pick_course(Rect entry,SuiteLayout layout,const uint32_t *query,unsigned row,
                       unsigned matches,unsigned expected) {
    const Rect opener=extended_input(layout,137,1);
    VERIFY(click_control(entry,opener,ExtendedSourceList));
    VERIFY(search_active() && CheatSelectorSearch->action==137);
    const Rect popup=selector_box(layout);
    if (CheatSelectorSearch->length) VERIFY(click_control(entry,search_clear_box(popup),SearchClear));
    for (const uint32_t *ch=query;*ch;++ch) VERIFY(CheatSearchCapture(0x102,*ch));
    search_refresh();
    VERIFY(CheatSelectorSearch->count==matches && !CheatSelectorSearch->incomplete);
    if (!matches) {
        VERIFY(suite_hit(entry,cx(search_row_box(popup,0)),cy(search_row_box(popup,0)))==SearchBackground);
        VERIFY(click_control(entry,search_close_box(popup),SearchClose));
    } else {
        VERIFY(CheatSelectorSearch->results[row]==expected);
        const Rect result=search_row_box(popup,row);
        VERIFY(fits(popup,result) && click_control(entry,result,SearchRowFirst+row));
        VERIFY(!search_active() && ext_draft(137)->choice==expected);
        ++course_choices;
    }
    return 0;
}

static bool list_click(Rect entry,SuiteLayout layout,uint32_t key) {
    for(unsigned pass=0;pass<10;pass++){
        for(uint32_t row=0;row<list_rows(layout)&&row<drafts.list_count;row++) {
            if(drafts.list_entries[row]==key)return click_control(entry,list_row(layout,row),ExtendedListFirst+row);
        }
        if(drafts.list_first+list_rows(layout)>=drafts.list_total)return false;
        if(!click_control(entry,list_tools(layout,3),GrantNext))return false;
    }
    return false;
}
static bool irreversible(Rect entry,Rect submit) {
    submitted.id=0;
    if(!click_control(entry,submit,ExtendedApply)||!drafts.confirmed||submitted.id)return false;
    return click_control(entry,submit,ExtendedApply)&&!drafts.confirmed&&submitted.id;
}
/* Exercise confirmations through actual controls, not by fabricating the
   confirmation flag. Change the live result between the two clicks. */
static int check_commit_boundaries(Rect entry,SuiteLayout layout) {
    const Rect footer=button_row(layout), apply=equal_button(footer,2,0), cancel=equal_button(footer,2,1);
    catalog_select(rowid(65,0));
    const TextButtons scopes=scope_buttons(extended_input(layout,65,1),12);
    VERIFY(click_control(entry,scopes.boxes[2],ExtendedScopeHit+2));
    VERIFY(extended_scope(65)==WholeScope);
    VERIFY(click_control(entry,scopes.boxes[1],ExtendedScopeHit+1));
    VERIFY(extended_selecting()&&!CheatPanelState.open);
    inject_key(27,1);VERIFY(route_extended_map(NULL,0,false,false));inject_key(27,0);
    VERIFY(CheatPanelState.open && !extended_selecting() && extended_scope(65)==WholeScope);
    submitted.id=0;
    VERIFY(click_control(entry,footer,ExtendedApply) && drafts.confirmed && !submitted.id);
    inject_key(27,1);VERIFY(extended_cancel_confirmation());inject_key(27,0);
    VERIFY(!drafts.confirmed&&!submitted.id);
    VERIFY(click_control(entry,footer,ExtendedApply) && drafts.confirmed && !submitted.id);
    live_preview=0;
    VERIFY(click_control(entry,footer,ExtendedApply) && !drafts.confirmed && !submitted.id);
    VERIFY(!extended_can_apply(65,false) && suite_hit(entry,cx(footer),cy(footer))==Blocked);
    live_preview=3;
    VERIFY(click_control(entry,scopes.boxes[2],ExtendedScopeHit+2));
    VERIFY(click_control(entry,footer,ExtendedApply) && drafts.confirmed);
    live_preview=4;
    VERIFY(click_control(entry,footer,ExtendedApply) && !drafts.confirmed && !submitted.id && drafts.changed_targets);
    VERIFY(click_control(entry,footer,ExtendedApply) && drafts.confirmed);
    catalog_select(rowid(135,1));
    VERIFY(!drafts.confirmed && !submitted.id);
    VERIFY(irreversible(entry,footer) && submitted.id==135 && submitted.kind==1);
    live_preview=3;
    const uint32_t index=rowid(29,1);
    backend[29][0]=1;
    catalog_select(index);
    const uint32_t g=grouped_current();
    PanelGroupDraft *d=group_draft(g);
    VERIFY(d->mask==1 && !group_dirty(index) && d->focus==2);
    VERIFY(suite_hit(entry,cx(apply),cy(apply))==Blocked);
    const uint32_t a=writes[29][0],b=writes[29][1],c=writes[29][2];
    VERIFY(click_control(entry,group_row(layout,g,0),GroupFieldHit));
    VERIFY(click_control(entry,group_row(layout,g,1),GroupFieldHit+1));
    VERIFY(click_control(entry,group_row(layout,g,2),GroupFieldHit+2));
    fail_action=29;fail_kind=1;
    VERIFY(group_dirty(index)&&click_control(entry,apply,GroupApply));
    VERIFY(d->result==UINT32_MAX && d->outcomes[1]==-1 && d->outcomes[2]==0);
    VERIFY(writes[29][0]==a+1 && writes[29][1]==b && writes[29][2]==c+1 && group_dirty(index));
    fail_action=0;
    VERIFY(click_control(entry,apply,GroupApply) && d->result==1 && !group_dirty(index));
    VERIFY(writes[29][0]==a+1 && writes[29][1]==b+1 && writes[29][2]==c+1);
    VERIFY(click_control(entry,cancel,GroupCancel));
    VERIFY(!backend[29][0]&&!backend[29][1]&&!backend[29][2]);
    VERIFY(suite_hit(entry,cx(cancel),cy(cancel))==Blocked);
    catalog_select(rowid(30,0));
    const unsigned build=grouped_current();
    PanelGroupDraft *speeds=group_draft(build);
    const Rect cell=group_input(layout,build,1), input=numeric_field_rect(cell,U"×");
    VERIFY(extended_number_wheel(layout,cx(input),cy(input),120) && speeds->values[1]==200 && speeds->mask==2);
    VERIFY(!extended_number_wheel(layout,cell.x+cell.width-1,cy(cell),120));
    VERIFY(click_control(entry,input,GroupFieldHit+1));
    inject_key(0x26,1);VERIFY(suite_keys());inject_key(0x26,0);
    VERIFY(speeds->values[1]==300);
    inject_key(27,1);VERIFY(suite_keys());inject_key(27,0);
    VERIFY(speeds->values[1]==200 && speeds->mask==2);
    for(unsigned i=0;i<12;i++)VERIFY(extended_number_wheel(layout,cx(input),cy(input),120));
    VERIFY(speeds->values[1]==1000 && click_control(entry,apply,GroupApply) && backend[30][1]==1000);
    VERIFY(click_control(entry,cancel,GroupCancel) && backend[30][1]==100);
    /* The expansion fixture only initializes IDs >=58. Provide the actual
     * one-times daily grant baseline for this legacy ID before editing. */
    backend[28][0]=100;
    catalog_select(rowid(28,1));
    VERIFY(click_control(entry,equal_button(footer,3,1),ExtendedDailyIncome) && catalog_current_action()==28 && catalog_current_field(28)==0);
    {
        const int money=grouped_current();
        VERIFY(money>=0 && money==grouped_index(rowid(28,1)));
        VERIFY(group_editor_count(&panel_groups[money])==4 && group_draft(money)->focus==4);
        const uint32_t income_ids[4]={28,28,39,28},income_fields[4]={1,2,0,0};
        for(uint32_t j=0;j<4;++j){
            const GroupField field=group_editor_field(&panel_groups[money],j);
            VERIFY(field.action==income_ids[j] && field.field==income_fields[j]);
            Rect box=numeric_field_rect(group_input(layout,money,j),U"×");
            VERIFY(click_control(entry,box,GroupFieldHit+j));
            inject_key('2'+j,1);VERIFY(suite_keys());inject_key('2'+j,0);
            inject_key(13,1);VERIFY(suite_keys());inject_key(13,0);
        }
        VERIFY(group_dirty(rowid(28,0)) && group_dirty(rowid(39,0)));
        catalog_select(rowid(39,0));
        VERIFY(grouped_current()==money && group_draft(money)->focus==3);
        fail_action=28;fail_kind=0;
        VERIFY(click_control(entry,equal_button(footer,3,0),GroupApply));
        VERIFY(backend[28][1]==200 && backend[28][2]==300 && backend[39][0]==400 && backend[28][0]==100);
        VERIFY(group_draft(money)->outcomes[3]==-1);
        fail_action=0;
        VERIFY(click_control(entry,equal_button(footer,3,0),GroupApply));
        VERIFY(group_draft(money)->result==1 && backend[28][0]==500);
        for(int j=3;j>=0;--j) {
            const Rect row=group_row(layout,money,j),box={row.x+row.width-70,row.y,70,group_header_height(row)};
            VERIFY(click_control(entry,box,GroupCancelField+j));
            for(int k=0;k<4;++k) VERIFY(backend[income_ids[k]][income_fields[k]]==(k<j?100*(k+2):100));
        }
        for(uint32_t a=128;a<=130;++a)for(uint32_t b=128;b<=130;++b)
            for(uint32_t k=0;k<5;++k){
                const GroupField target=comparison_machine((GroupField){a,k},b);
                VERIFY(target.action==b && target.field<5 && comparison_machine(target,a).field==k);
            }
        VERIFY(comparison_machine((GroupField){128,2},129).field==4);
        VERIFY(comparison_machine((GroupField){128,2},130).field==1);
        VERIFY(comparison_machine((GroupField){128,4},129).field==3);
        VERIFY(comparison_machine((GroupField){128,4},130).field==4);
        VERIFY(comparison_parole(4,1)==1 && comparison_parole(4,0)==0 && comparison_parole(4,-1)==-1);
    }
    catalog_select(rowid(28,1));
    VERIFY(click_control(entry,equal_button(footer,3,2),ExtendedSales) && catalog_current_action()==143);

    {
        for(unsigned i=0;i<5;++i)backend[31][i]=100;
        submitted.id=0;
        catalog_select(rowid(31,0));
        for(unsigned k=0;k<7;++k){
            const Rect cell=power_cell(layout,catalog_current_action(),k<5?k:k-4,k>=5);
            VERIFY(fits(layout.detail,cell) && cell.height>=11 && click_control(entry,cell,PowerCellHit+k));
            VERIFY(catalog_current_action()==(k<5?31:32) && catalog_current_field(catalog_current_action())==(k<5?k:k-5));
            if(k<5)VERIFY(type_number(entry,layout,31,"3"));
            VERIFY(!submitted.id);
        }
        for(unsigned i=0;i<5;i++){
            const Rect cell=power_cell(layout,catalog_current_action(),i,0);
            VERIFY(click_control(entry,cell,PowerCellHit+i) && ext_draft(31)->value[i]==300);
            if(i!=1&&i!=2){
                const Rect no=power_cell(layout,31,i,1);
                VERIFY(suite_hit(entry,cx(no),cy(no))==Blocked);
            }
        }
        VERIFY(!submitted.id && click_control(entry,power_cell(layout,31,1,1),PowerCellHit+5));
        VERIFY(!submitted.id && click_control(entry,apply,ExtendedApply) && backend[32][0]==1 && backend[32][1]==0);
        VERIFY(click_control(entry,cancel,ExtendedRestore) && !backend[32][0]);
        VERIFY(click_control(entry,power_cell(layout,32,1,0),PowerCellHit+1) && ext_draft(31)->value[1]==300);
        VERIFY(click_control(entry,apply,ExtendedApply) && backend[31][1]==300 && backend[31][2]==100);
        VERIFY(click_control(entry,cancel,ExtendedRestore) && backend[31][1]==100);
        catalog_select(rowid(78,1));
        const int water=grouped_current();
        submitted.id=0;
        VERIFY(water>=0 && click_control(entry,group_row(layout,water,1),GroupFieldHit+1));
        VERIFY(click_control(entry,pipe_heat_button(layout,water),PipeHeatJump));
        VERIFY(!submitted.id && catalog_current_action()==76 && catalog_current_field(76)==0);
        catalog_select(rowid(78,1));
        VERIFY(group_draft(water)->mask==2 && click_control(entry,group_row(layout,water,1),GroupFieldHit+1));
    }
    ledger=(CheatBalance){200000,0,BalanceFree};
    const unsigned deposit=rowid(27,UINT32_MAX);
    for(unsigned i=0;i<2;i++) {
        catalog_select(deposit+i);
        VERIFY(catalog_selected_kind()==i);
        const float before=ledger.current;
        for(unsigned j=0;j<4;j++) {
            const Rect preset=funds_preset_rect(layout,j);
            VERIFY(fits(layout.detail,preset) && preset.y+preset.height<=funds_row(layout,FundsFloorRow).y);
            VERIFY(click_control(entry,preset,FundsPresetFirst+j) && ledger.current==before);
            VERIFY(drafts.funds[0].magnitude==funds_presets[j] && !drafts.wrote);
        }
        VERIFY(click_control(entry,footer,ExtendedFundsHit+i));
        VERIFY(drafts.wrote && drafts.balance_readback && drafts.result==1 && drafts.balance_before==before);
        VERIFY(drafts.balance_after==ledger.current && ledger.current==before+(i?-100000:100000));
    }
    catalog_select(deposit+FundsLock);
    VERIFY(click_control(entry,apply,ExtendedFundsHit+FundsLock) && ledger.mode==BalanceLocked);
    catalog_select(deposit+FundsWithdraw);
    const Rect disabled=funds_preset_rect(layout,2);
    VERIFY(suite_hit(entry,cx(disabled),cy(disabled))==Blocked && !funds_enabled(&ledger,FundsWithdraw));
    catalog_select(deposit+FundsLock);
    VERIFY(click_control(entry,cancel,FundsRestoreLock) && ledger.mode==BalanceFree);
    catalog_select(deposit+FundsMinimum);
    drafts.funds[1]=(FundsDraft){185000,false,true};
    VERIFY(click_control(entry,apply,ExtendedFundsHit+FundsMinimum) && ledger.target==185000);
    catalog_select(deposit+FundsWithdraw);
    VERIFY(click_control(entry,funds_preset_rect(layout,2),FundsPresetFirst+2));
    VERIFY(!funds_enabled(&ledger,FundsWithdraw) && suite_hit(entry,cx(footer),cy(footer))==Blocked);
    catalog_select(deposit+FundsMinimum);
    VERIFY(click_control(entry,cancel,ExtendedFundsStopFloor) && ledger.mode==BalanceFree);
    return 0;
}

static int check_related_controls(Rect entry,SuiteLayout l) {
    const Rect footer=button_row(l);
    const Rect apply=equal_button(footer,2,0),reset=equal_button(footer,2,1);
    catalog_select(rowid(65,0));
    const TextButtons scopes=scope_buttons(extended_input(l,65,1),12);
    VERIFY(click_control(entry,scopes.boxes[2],ExtendedScopeHit+2));
    submitted.id=0;
    VERIFY(click_control(entry,footer,ExtendedApply) && !submitted.id && drafts.confirmed);
    for(unsigned i=0;i<4;i++){
        VERIFY(click_control(entry,equal_button(extended_switch_row(l,65),4,i),RelatedFirst+i));
        VERIFY(!submitted.id && !drafts.confirmed && catalog_current_field(65)==i && extended_scope(65)==WholeScope);
        VERIFY(!catalog.reveal_entry && !catalog.choose_result);
    }
    VERIFY(irreversible(entry,footer) && submitted.id==65 && submitted.kind==3);
    catalog_select(rowid(36,0));
    for(unsigned i=0;i<3;i++) {
        VERIFY(click_control(entry,equal_button(extended_switch_row(l,36),3,i),RelatedFirst+i));
        VERIFY(catalog_current_field(36)==i && extended_restorable(36)==(i>0));
    }
    catalog_select(rowid(147,0));
    VERIFY(click_control(entry,equal_button(extended_switch_row(l,147),4,3),RelatedFirst+3));
    VERIFY(catalog_current_action()==148);
    VERIFY(click_control(entry,equal_button(extended_switch_row(l,148),4,0),RelatedFirst));
    VERIFY(catalog_current_action()==23 && catalog_selected_flags()==CatalogOnce);
    VERIFY(click_control(entry,equal_button(weather_links(l),4,1),RelatedFirst+1));
    VERIFY(catalog_current_action()==23 && catalog_selected_flags()==CatalogHold);
    VERIFY(click_control(entry,equal_button(weather_links(l),4,2),RelatedFirst+2));
    VERIFY(catalog_current_action()==147);
    catalog_select(rowid(144,0));
    VERIFY(click_control(entry,footer,ExtendedApply) && light_mode()==144);
    VERIFY(click_control(entry,equal_button(extended_switch_row(l,144),3,2),RelatedFirst+2) && light_mode()==144);
    VERIFY(click_control(entry,footer,ExtendedApply) && light_mode()==145);
    VERIFY(click_control(entry,equal_button(extended_switch_row(l,145),3,0),RelatedFirst));
    VERIFY(drafts.clock_auto && light_mode()==145 && click_control(entry,footer,ExtendedApply));
    VERIFY(!light_mode() && !extended_can_apply(145,false));
    backend[120][0]=300;
    backend[120][1]=300;
    catalog_select(rowid(120,1));
    const unsigned g=grouped_current();
    const Rect field=numeric_field_rect(group_input(l,g,0),U"×");
    VERIFY(click_control(entry,field,GroupFieldHit));
    inject_key('1',1);VERIFY(suite_keys());inject_key('1',0);
    VERIFY(click_control(entry,apply,GroupApply));
    VERIFY(submitted.id==120 && submitted.mode==CheatApply && backend[120][1]==100);
    VERIFY(grouped_activate(GroupCancelField));
    VERIFY(submitted.mode==CheatDisable && backend[120][1]==300 && !group_dirty(rowid(120,1)));
    backend[120][0]=backend[120][1]=100;
    static Byte clock_world[0x5000];
    *(Byte**)(dummy_game+0x198)=clock_world;
    *(double*)(clock_world+0x80)=9.5*1440.0;
    catalog_select(rowid(146,0));
    VERIFY(current_operating_day()==10 && type_number(entry,l,146,"17"));
    const Rect days=extended_input(l,146,1);
    VERIFY(click_control(entry,equal_button(days,2,1),ExtendedDayRelative));
    VERIFY(ext_draft(146)->value[0]==7 && extended_request(146,CheatApply,0).amount==17);
    VERIFY(click_control(entry,equal_button(days,2,0),ExtendedDayAbsolute));
    VERIFY(ext_draft(146)->value[0]==17 && click_control(entry,equal_button(days,2,1),ExtendedDayRelative));
    submitted.id=0;
    VERIFY(click_control(entry,apply,ExtendedApply) && drafts.confirmed && !submitted.id);
    *(double*)(clock_world+0x80)=10.25*1440.0;
    VERIFY(click_control(entry,apply,ExtendedApply) && drafts.confirmed && drafts.changed_targets && !submitted.id);
    VERIFY(click_control(entry,apply,ExtendedApply) && submitted.id==146 && submitted.amount==18);
    VERIFY(click_control(entry,reset,ExtendedRestore));
    VERIFY(type_number(entry,l,146,"9999") && !extended_can_apply(146,false));
    *(Byte**)(dummy_game+0x198)=NULL;
    return 0;
}
static int check_interactions(void) {
    interaction_fixture=true;
    search_reset_memory();
    course_choices=0;
    for (unsigned i=0;i<COUNT(course_rates);++i) course_rates[i]=0;
    suppression_lock=-1;
    catalog.query_focus=false;
    CheatPanelState.open=true;
    Rect entry=entry_box();
    SuiteLayout layout=suite_layout(entry);
    const Rect apply=equal_button(button_row(layout),2,0);
    const Rect cancel=equal_button(button_row(layout),2,1);

    const int boundary=check_commit_boundaries(entry,layout);
    if(boundary)return boundary;
    const int related=check_related_controls(entry,layout);
    if(related)return related;
    catalog_select(rowid(137,0));
    VERIFY(type_number(entry,layout,137,"3") && click_control(entry,apply,ExtendedApply));
    VERIFY(backend[137][0]==300);
    catalog_select(rowid(137,1));
    VERIFY(!extended_can_apply(137,false));
    int result=pick_course(entry,layout,U"不存在",0,0,0);
    if (result) return result;
    // Two captions share a suffix. Choosing the second result must target its course ID.
    result=pick_course(entry,layout,U"教育",1,2,17);
    if (result) return result;
    VERIFY(type_number(entry,layout,137,"4") && click_control(entry,apply,ExtendedApply));
    VERIFY(submitted.flags==17 && course_rates[17]==400 && backend[137][0]==300 && drafts.status[1]==400);
    result=pick_course(entry,layout,U"gongfang",0,1,37);
    if (result) return result;
    VERIFY(type_number(entry,layout,137,"6") && click_control(entry,apply,ExtendedApply));
    VERIFY(submitted.flags==37 && course_rates[37]==600 && course_rates[17]==400);
    result=pick_course(entry,layout,U"通识",0,1,17);
    if (result) return result;
    VERIFY(drafts.status[1]==400 && ext_draft(137)->value[1]==400);
    VERIFY(click_control(entry,cancel,ExtendedRestore) && submitted.flags==17 && submitted.mode==CheatDisable);
    VERIFY(!course_rates[17] && course_rates[37]==600 && backend[137][0]==300 && catalog_entry_active(rowid(137,1)));
    VERIFY(ext_draft(137)->value[1]==300 && extended_can_apply(137,false));
    result=pick_course(entry,layout,U"工坊",0,1,37);
    if (result) return result;
    VERIFY(drafts.status[1]==600 && click_control(entry,cancel,ExtendedRestore));
    VERIFY(!course_rates[37] && !catalog_entry_active(rowid(137,1)) && backend[137][0]==300);
    catalog_select(rowid(137,0));
    VERIFY(click_control(entry,cancel,ExtendedRestore) && backend[137][0]==100);

    // Pick a strict subset in each parole group and preserve the other group on submission.
    const unsigned selected=(1u<<1)|(1u<<5)|(1u<<6);
    for (unsigned first=1;first<=4;first+=3) {
        catalog_select(rowid(136,first));
        const int group=grouped_current();
        VERIFY(group>=0);
        const PanelGroup *spec=&panel_groups[group];
        for (unsigned i=0;i<spec->count;++i) {
            const unsigned kind=spec->fields[i].field;
            const bool wanted=(selected&(1u<<kind))!=0;
            if (((group_draft(group)->mask&(1u<<i))!=0)!=wanted)
                VERIFY(click_control(entry,group_row(layout,group,i),GroupFieldHit+i));
        }
        VERIFY(click_control(entry,apply,GroupApply));
    }
    for (unsigned kind=0;kind<8;++kind) VERIFY(backend[136][kind]==((selected>>kind)&1));
    VERIFY(click_control(entry,cancel,GroupCancel));
    VERIFY(!backend[136][6] && backend[136][1] && backend[136][5]);
    catalog_select(rowid(136,1));
    VERIFY(click_control(entry,cancel,GroupCancel));
    for (unsigned kind=0;kind<8;++kind) VERIFY(!backend[136][kind]);

    for (unsigned field=0;field<2;++field) {
        catalog_select(rowid(105,field));
        const Rect scope_row=extended_input(layout,105,1);
        const TextButtons scopes=scope_buttons(scope_row,12);
        VERIFY(click_control(entry,scopes.boxes[2],ExtendedScopeHit+2));
        VERIFY(type_number(entry,layout,105,field?"0":"42"));
        VERIFY(field?click_control(entry,apply,ExtendedApply):irreversible(entry,button_row(layout)));
        VERIFY(submitted.id==105 && submitted.kind==field && submitted.amount==(field?0:42));
        VERIFY(submitted.mode==CheatApply && submitted.left==-1 && submitted.right==-1);
        VERIFY(catalog_entry_active(rowid(105,field))==(field!=0));
        if (!field) VERIFY(!extended_restorable(105) && suppression_lock==-1);
        else {
            VERIFY(suppression_lock==0 && click_control(entry,cancel,ExtendedRestore));
            VERIFY(suppression_lock==-1 && !catalog_entry_active(rowid(105,1)));
        }
    }
    ledger=(CheatBalance){1000,0,BalanceFree};
    grant_available=7; grant_selected=0;
    catalog_select(rowid(73,1));
    const Rect submit=button_row(layout);
    VERIFY(ext_draft(73)->value[0]==11 && !extended_can_apply(73,false));
    VERIFY(list_click(entry,layout,27) && grant_selected==2 && submitted.amount==27);
    VERIFY(list_click(entry,layout,27) && !grant_selected);
    VERIFY(click_control(entry,list_tools(layout,1),GrantAll) && grant_selected==7);
    VERIFY(click_control(entry,list_tools(layout,2),GrantClear) && !grant_selected);
    VERIFY(click_control(entry,list_row(layout,-1),ExtendedListSearch));
    for(const uint32_t *p=U"jiaoyu";*p;p++)VERIFY(CheatSearchCapture(0x102,*p));
    VERIFY(drafts.list_total==1 && drafts.list_entries[0]==27);
    VERIFY(click_control(entry,list_tools(layout,1),GrantAll) && grant_selected==2);
    VERIFY(click_control(entry,list_tools(layout,2),GrantClear) && !grant_selected);
    VERIFY(list_click(entry,layout,27) && grant_selected==2);
    VERIFY(click_control(entry,list_row(layout,-1),ExtendedListSearch));
    VERIFY(CheatSearchCapture(0x100,27) && !drafts.filter_focus && drafts.list_total==3);
    VERIFY(list_click(entry,layout,55) && grant_selected==6);
    VERIFY(drafts.grant_estimate==3500);
    submitted.id=0;
    VERIFY(click_control(entry,submit,ExtendedApply) && drafts.confirmed && !submitted.id);
    sample_awards[2]=3000;
    VERIFY(click_control(entry,submit,ExtendedApply) && !drafts.confirmed && !submitted.id);
    VERIFY(drafts.grant_estimate==3250 && grant_selected==6 && ledger.current==1000);
    sample_awards[2]=3250;
    VERIFY(click_control(entry,list_row(layout,-1),ExtendedListSearch));
    VERIFY(CheatSearchCapture(0x100,27));
    VERIFY(drafts.grant_estimate==3500);
    while(drafts.list_first)VERIFY(click_control(entry,list_tools(layout,0),GrantPrev));
    VERIFY(list_selector_hit(layout,73,cx(list_tools(layout,0)),cy(list_tools(layout,0)))==Blocked);
    VERIFY(irreversible(entry,submit));
    VERIFY(submitted.id==73 && submitted.kind==1 && submitted.mode==CheatApply && submitted.amount==0);
    VERIFY(grant_available==1 && !grant_selected && !extended_can_apply(73,false));
    VERIFY(drafts.grant_delta_known && drafts.grant_delta==3500 && ledger.current==4500);
    grant_available=3;
    catalog_select(rowid(73,0));
    ledger.mode=BalanceLocked;
    VERIFY(list_click(entry,layout,11) && drafts.grant_estimate==100);
    VERIFY(irreversible(entry,submit) && grant_available==2);
    VERIFY(drafts.grant_delta_known && drafts.grant_delta==0 && ledger.current==4500);
    VERIFY(!extended_can_apply(73,false) && !ext_draft(73)->value[0]);
    ledger.mode=BalanceFree;

    static const unsigned batches[][3]={{112,5,5},{95,2,2},{66,1,4}};
    batch_submits=0;
    for (unsigned b=0;b<COUNT(batches);++b) {
        const unsigned id=batches[b][0],field=batches[b][1],choices=batches[b][2],all=(1u<<choices)-1;
        catalog_select(rowid(id,field));
        const TextButtons scopes=scope_buttons(extended_input(layout,id,1),12);
        VERIFY(click_control(entry,scopes.boxes[2],ExtendedScopeHit+2));
        const Rect options=extended_input(layout,id,0);
        VERIFY(click_control(entry,equal_button(options,2,0),SelectAllKinds));
        VERIFY(ext_draft(id)->choice==all && last_batch_preview.flags==all && drafts.matched==3);
        VERIFY(click_control(entry,equal_button(options,2,1),ClearAllKinds));
        VERIFY(!ext_draft(id)->choice && !extended_can_apply(id,false));
        for (unsigned k=0;k<choices;++k) {
            const Rect option=kind_box(layout,id,k);
            VERIFY(fits(layout.detail,option) && click_control(entry,option,BatchKindHit+k));
            VERIFY(ext_draft(id)->choice==(1u<<k));
            VERIFY(click_control(entry,option,BatchKindHit+k) && !ext_draft(id)->choice);
        }
        VERIFY(click_control(entry,kind_box(layout,id,0),BatchKindHit));
        VERIFY(click_control(entry,kind_box(layout,id,choices-1),BatchKindHit+choices-1));
        unsigned mask=1u|(1u<<(choices-1));
        VERIFY(last_batch_preview.id==id && last_batch_preview.flags==mask && last_batch_preview.left==-1);
        VERIFY(irreversible(entry,submit));
        VERIFY(submitted.id==id && submitted.kind==field && submitted.flags==mask && submitted.mode==CheatApply);
        VERIFY(!catalog_entry_active(rowid(id,field)));
    }
    for (unsigned colour=0;colour<3;++colour) {
        const unsigned index=rowid(133,5+colour);
        catalog_select(index);
        VERIFY(!extended_restorable(133) && irreversible(entry,submit));
        VERIFY(submitted.id==133 && submitted.kind==5+colour && submitted.mode==CheatApply);
        VERIFY(!catalog_entry_active(index));
    }
    live_events=7; finished_event=0;
    catalog_select(rowid(151,1));
    VERIFY(ext_draft(151)->value[1]==201 && event_lookup(201,true)==5);
    VERIFY(list_click(entry,layout,307) && ext_draft(151)->value[1]==307);
    VERIFY(list_click(entry,layout,411) && ext_draft(151)->value[1]==411);
    while(drafts.list_first)VERIFY(click_control(entry,list_tools(layout,0),GrantPrev));
    VERIFY(list_click(entry,layout,307) && ext_draft(151)->value[1]==307);
    // Two instances have the same name. The older instance ends before the click.
    VERIFY(event_lookup(307,true)==event_lookup(411,true));
    live_events&=~2u;
    VERIFY(!extended_can_apply(151,false) && suite_hit(entry,cx(submit),cy(submit))==Blocked);
    VERIFY(list_click(entry,layout,411) && !finished_event && drafts.changed_targets);
    while(drafts.list_first)VERIFY(click_control(entry,list_tools(layout,0),GrantPrev));
    VERIFY(list_click(entry,layout,411) && ext_draft(151)->value[1]==411);
    VERIFY(irreversible(entry,submit));
    VERIFY(submitted.id==151 && submitted.kind==1 && submitted.amount==411 && finished_event==411);
    VERIFY(live_events==1 && ext_draft(151)->value[1]==201);
    VERIFY(irreversible(entry,submit) && finished_event==201);
    VERIFY(!live_events && !ext_draft(151)->value[1] && !extended_can_apply(151,false));
    search_reset_memory();
    interaction_fixture=false;
    return 0;
}
