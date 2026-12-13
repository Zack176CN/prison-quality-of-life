enum {
    InmateFormApply = 700, InmateFormTermMode, InmateFormTermAmount,
    InmateFormServedMode, InmateFormServedAmount, InmateFormTrait,
    InmateFormTraitMode, InmateFormGang, InmateFormRank,
    InmateEditTerm = 1, InmateEditServed = 2,
};

static const Caption inmate_term_modes[] = {
    {U"Keep", U"不变"}, {U"Set", U"设置"}, {U"Shorten", U"减刑"}, {U"Extend", U"加刑"},
};
static const Caption inmate_trait_modes[] = {{U"Keep", U"不变"}, {U"Add", U"添加"}, {U"Remove", U"移除"}};
static const Caption inmate_gangs[] = {
    {U"Keep", U"不变"}, {U"Leave", U"退出"}, {U"Red", U"红帮"}, {U"Blue", U"蓝帮"}, {U"Green", U"绿帮"},
};
static const Caption inmate_ranks[] = {
    {U"Member", U"普通成员"}, {U"Lieutenant", U"帮派副手"}, {U"Leader", U"帮派首领"},
};

static CheatRequest inmate_gang_read(uint32_t field) {
    return (CheatRequest){51, CheatRead, 0, field, -1, -1, -1, -1, CheatPanelState.inmate, 0, 0};
}

static uint32_t inmate_selection_scope(void);
static bool inmate_selection_failed(void);
static int32_t inmate_value(uint32_t action,uint32_t field) {
    const CheatRequest r={.id=action,.mode=CheatRead,.amount=field,.target=CheatPanelState.inmate};
    if(CheatPeopleCount(0)>1) return CheatApplyPeople(&r,0);
    if(r.target==UINT64_MAX) return -1;
    return action==17?RunCheat(&r):RunExtendedCheat(&r);
}
static bool inmate_catalog_release(void) { return (catalog_selected_flags() & 16u) != 0; }
static bool inmate_catalog_row(uint32_t row) {
    const uint32_t action = catalog_current_action();
    if (!action) return true;
    if (inmate_catalog_release()) return false;
    return action == 50 ? row == 3 : action == 51 ? row == 4 : row < 3;
}

static bool inmate_form_pending(void) {
    const ExtendedState *state = CheatExtendedState;
    return (inmate_catalog_row(0) && (CheatPanelState.security || state->term_mode || state->edit_served)) ||
           (inmate_catalog_row(3) && state->trait_operation) ||
           (inmate_catalog_row(4) && (state->gang_choice || state->edit_gang_rank));
}

static void inmate_form_apply(void) {
    ExtendedState *state = CheatExtendedState;
    CheatRequest pending[3];
    unsigned count = 0;
    const uint64_t target = CheatPanelState.inmate;
    const Byte *const world = current_world();
    int32_t changed = 0;
    if (!world || target == UINT64_MAX || target != state->inmate || !inmate_form_pending()) return;
    state->result = -1;
    state->wrote = true;
    if (inmate_catalog_row(4) && (state->gang_choice || state->edit_gang_rank)) {
        const bool batch=CheatPeopleCount(0)>1;
        const int32_t old_gang=inmate_value(51,0), old_rank=inmate_value(51,1);
        if(old_gang==-1 || old_rank==-1 || (batch && state->edit_gang_rank && state->gang_rank==2)) return;
        const uint32_t gang=state->gang_choice?state->gang_choice-1u:batch?UINT32_MAX:(uint32_t)old_gang;
        const uint32_t rank=state->edit_gang_rank?state->gang_rank:
            batch?UINT32_MAX:gang!=(uint32_t)old_gang?0u:(uint32_t)old_rank;
        pending[count++] = (CheatRequest){51, CheatPreview, gang, 0, -1, -1, -1, -1, target, 0, rank};
    }
    if (inmate_catalog_row(3) && state->trait_operation) {
        const uint32_t trait = ext_draft(50)->choice;
        if (!trait) return;
        pending[count++] = (CheatRequest){50, CheatPreview, trait, 0, -1, -1, -1, -1, target, 0,
                                         (uint32_t)state->trait_operation - 1};
    }
    if (inmate_catalog_row(0) && (CheatPanelState.security || state->term_mode || state->edit_served)) {
        const uint32_t category = CheatPanelState.security ? security[CheatPanelState.security - 1].value : 0;
        pending[count++] = (CheatRequest){17, CheatPreview, category, state->term_amount,
            state->term_mode, state->edit_served, -1, -1, target, state->served_amount, CheatInmateEditForm};
    }
    for (unsigned i = 0; i < count; ++i) {
        const int32_t checked = CheatPeopleCount(0)>0 ? CheatApplyPeople(&pending[i],0) : pending[i].id == 17 ? RunCheat(&pending[i]) : RunExtendedCheat(&pending[i]);
        if (checked < 0 || current_world() != world) return;
    }
    // Gang membership can involve a native join that rejects a request. Run it
    // first, before writing the already validated trait and sentence fields.
    for (unsigned i = 0; i < count; ++i) {
        pending[i].mode = CheatApply;
        const int32_t actual = CheatPeopleCount(0)>0 ? CheatApplyPeople(&pending[i],0) : pending[i].id == 17 ? RunCheat(&pending[i]) : RunExtendedCheat(&pending[i]);
        if (actual < 0) {
            refresh_extended(52);
            state->result = changed ? -2 : -1;
            return;
        }
        changed += actual;
        if (pending[i].id == 51) {
            state->gang_choice = 0;
            state->edit_gang_rank = false;
        } else if (pending[i].id == 50) state->trait_operation = 0;
        else {
            state->term_mode = 0;
            state->edit_served = false;
            CheatPanelState.security = 0;
        }
    }
    refresh_extended(52);
    state->result = changed;
}

static Rect inmate_form_row(SuiteLayout layout, uint32_t row) {
    const Rect pane = layout.detail, footer = button_row(layout);
    if (catalog_current_action() == 50 && row == 3) row = 0;
    else if (catalog_current_action() == 51 && row == 4) row = 0;
    const int32_t top = pane.y + 100;
    const int32_t pitch = dock_min(34, (footer.y - top - 26) / 3);
    return (Rect){pane.x, top + (int32_t)row * pitch, pane.width, pitch - 3};
}

static Rect inmate_form_part(SuiteLayout layout, uint32_t row, uint32_t part) {
    Rect box = inmate_form_row(layout, row);
    const int32_t title = box.width < 300 ? 68 : 88;
    if (!part) { box.width = title; return box; }
    box.x += title;
    box.width -= title;
    if (row == 2) return box;
    if (row==0) {
        const int32_t value_width=dock_min(112,box.width*2/5);
        if(part==2) { box.x+=box.width-value_width; box.width=value_width; }
        else box.width-=value_width+3;
        return box;
    }
    return equal_button(box, 2, part - 1);
}

enum { InmateScopeFirst = 730, InmateModeFirst = 740, InmateTraitFirst=750, InmateGangFirst=760, InmateRankFirst=770 };
static Rect inmate_scope_row(SuiteLayout layout) {
    return (Rect){layout.detail.x,layout.detail.y+25,layout.detail.width,24};
}
static Rect inmate_option_row(SuiteLayout l,int32_t n) {
    Rect r=inmate_form_row(l,0);
    r.y+=n*(r.height+3);
    return r;
}
static const uint32_t *inmate_issue(void) {
    const ExtendedState *state=CheatExtendedState;
    if(inmate_selection_failed()) return chinese()?U"未选中，请重新选择":U"No match. Select again.";
    if(CheatPanelState.inmate==UINT64_MAX || !CheatPeopleCount(0)) return chinese()?U"请先选择囚犯":U"Choose prisoners first.";
    if(inmate_catalog_release()) {
        const CheatRequest q=inmate_release_request(CheatPreview);
        return CheatApplyPeople(&q,0)>0?0:(chinese()?U"含无法正常释放的囚犯":U"Some cannot be released.");
    }
    if(inmate_catalog_row(3) && state->trait_operation && !ext_draft(50)->choice)
        return chinese()?U"请选择一项特质":U"Choose a trait.";
    if(inmate_catalog_row(4)) {
        if(inmate_value(51,0)==-1) return chinese()?U"帮派功能不可用":U"Gangs unavailable.";
        if(state->edit_gang_rank && state->gang_rank==2 && CheatPeopleCount(0)>1)
            return chinese()?U"只可指定一名首领":U"Select one leader.";
    }
    if(inmate_catalog_row(0) && inmate_form_pending()) {
        const uint32_t sec=CheatPanelState.security?security[CheatPanelState.security-1].value:0;
        if(sec==6 && (state->term_mode || state->edit_served)) return chinese()?U"死刑不能同时修改刑期":U"Death row has no term.";
        if(state->term_mode>=2 && !state->term_amount) return chinese()?U"请输入大于零的年数":U"Enter positive years.";
        const CheatRequest q={17,CheatPreview,sec,state->term_amount,state->term_mode,state->edit_served,-1,-1,
                              CheatPanelState.inmate,state->served_amount,CheatInmateEditForm};
        const int32_t matched=CheatApplyPeople(&q,0);
        if(matched<0) return chinese()?U"请核对已服年限和总刑期":U"Check term and time served.";
        if(!matched) return chinese()?U"与当前设置相同":U"No changes.";
    }
    return 0;
}
static uint32_t inmate_form_hit(SuiteLayout layout,int32_t x,int32_t y) {
    const ExtendedState *state=CheatExtendedState;
    const uint32_t *unit=suite_number_unit(17);
    const Rect footer=button_row(layout);
    const TextButtons scope=scope_buttons(inmate_scope_row(layout),13);
    for(uint32_t i=0;i<3;++i) if(contains(scope.boxes[i],x,y)) return InmateScopeFirst+i;
    if(inmate_catalog_release()) return contains(footer,x,y) && !inmate_issue()?ReleaseInmate:Blocked;
    if(contains(footer,x,y)) return inmate_form_pending() && !inmate_issue()?InmateFormApply:Blocked;
    if(inmate_catalog_row(0)) {
        for(uint32_t i=0;i<4;++i) if(contains(equal_button(inmate_form_part(layout,0,1),4,i),x,y)) return InmateModeFirst+i;
        if(state->term_mode && contains(inmate_form_part(layout,0,2),x,y))
            return extended_number_hit(inmate_form_part(layout,0,2),unit,x,y,InmateFormTermAmount);
        if(contains(inmate_form_part(layout,1,1),x,y)) return InmateFormServedMode;
        if(state->edit_served && contains(inmate_form_part(layout,1,2),x,y))
            return extended_number_hit(inmate_form_part(layout,1,2),unit,x,y,InmateFormServedAmount);
        if(contains(inmate_form_part(layout,2,1),x,y)) return OpenOptions;
    }
    if(inmate_catalog_row(3)) {
        if(contains(inmate_option_row(layout,0),x,y)) return InmateFormTrait;
        for(uint32_t i=0;i<3;++i) if(contains(equal_button(inmate_option_row(layout,1),3,i),x,y)) return InmateTraitFirst+i;
    }
    if(inmate_catalog_row(4) && inmate_value(51,0)!=-1) {
        for(uint32_t i=0;i<5;++i) if(contains(equal_button(inmate_option_row(layout,0),5,i),x,y)) return InmateGangFirst+i;
        if(state->gang_choice!=1 && (state->gang_choice || inmate_value(51,0)!=0))
            for(uint32_t i=0;i<4;++i) if(contains(equal_button(inmate_option_row(layout,1),4,i),x,y))
                return i==3 && CheatPeopleCount(0)>1?Blocked:InmateRankFirst+i;
    }
    return Blocked;
}

static bool activate_inmate_form(SuiteLayout layout, uint32_t hit) {
    if(hit>=InmateScopeFirst&&hit<InmateScopeFirst+3) {
        personnel_ui_begin_selection(0,0,hit-InmateScopeFirst+1);
        return true;
    }
    if(hit>=InmateModeFirst && hit<=InmateRankFirst+3) {
        ExtendedState *state=CheatExtendedState;
        if(!state || extended_current()!=52) return false;
        state->edit=0; state->wrote=false;
        if(hit<InmateModeFirst+4) {
            const uint32_t next=hit-InmateModeFirst;
            if(next!=state->term_mode) {
                const int32_t total=inmate_value(52,0);
                state->term_amount=next==1 && total>0?((uint32_t)total+99)/100:1;
                state->term_mode=(uint8_t)next;
            }
        } else if(hit>=InmateTraitFirst && hit<InmateTraitFirst+3) state->trait_operation=(uint8_t)(hit-InmateTraitFirst);
        else if(hit>=InmateGangFirst && hit<InmateGangFirst+5) {
            state->gang_choice=(uint8_t)(hit-InmateGangFirst);
            if(state->gang_choice==1) state->edit_gang_rank=false;
        } else if(hit>=InmateRankFirst) {
            state->edit_gang_rank=hit!=InmateRankFirst;
            if(state->edit_gang_rank) state->gang_rank=hit-InmateRankFirst-1;
        }
        return true;
    }
    if (hit < InmateFormApply || hit > InmateFormRank) return false;
    ExtendedState *state = CheatExtendedState;
    state->edit = 0;
    state->wrote = false;
    switch (hit) {
        case InmateFormApply: inmate_form_apply(); break;
        case InmateFormTermMode:
            state->term_mode = (uint8_t)((state->term_mode + 1u) % COUNT(inmate_term_modes));
            if (state->term_mode == InmateSetTerm && state->status[0] >= 0)
                state->term_amount = ((uint32_t)state->status[0] + 99u) / 100u;
            else if (state->term_mode) state->term_amount = 1;
            break;
        case InmateFormTermAmount: state->edit_backup=state->term_amount; state->edit = InmateEditTerm; break;
        case InmateFormServedMode:
            state->edit_served = !state->edit_served;
            if(state->edit_served) {
                const int32_t served=inmate_value(52,1);
                state->served_amount=served>0?(uint32_t)served/100u:0;
            }
            break;
        case InmateFormServedAmount: state->edit_backup=state->served_amount; state->edit = InmateEditServed; break;
        case InmateFormTrait: search_open(selector_box(layout), 50); break;
        case InmateFormTraitMode:
            state->trait_operation = (uint8_t)((state->trait_operation + 1u) % COUNT(inmate_trait_modes));
            break;
        case InmateFormGang:
            state->gang_choice = (uint8_t)((state->gang_choice + 1u) % COUNT(inmate_gangs));
            if (state->gang_choice == 1) state->edit_gang_rank = false;
            break;
        case InmateFormRank:
            if (!state->edit_gang_rank) state->gang_rank = 0;
            else if (++state->gang_rank >= COUNT(inmate_ranks)) state->gang_rank = 0;
            state->edit_gang_rank = true;
            break;
    }
    return true;
}

static bool inmate_form_keys(void) {
    ExtendedState *state = CheatExtendedState;
    uint32_t *value = (state->edit & 3u) == InmateEditTerm ? &state->term_amount : &state->served_amount;
    if (KeysPressed[0x2e]) *value = 0;
    else if (KeysPressed[0x08]) *value /= 10u;
    else {
        uint32_t digit = 0;
        while (digit < 10 && !KeysPressed['0' + digit] && !KeysPressed[0x60 + digit]) ++digit;
        if (digit == 10) return false;
        if (state->edit < 4) *value = digit;
        else if (*value <= (10000u - digit) / 10u) *value = *value * 10u + digit;
    }
    state->edit |= 4u;
    return true;
}

static void inmate_years(uint32_t **out,int32_t value) {
    if(value>=0) copy_hundredths(out,(uint32_t)value);
    else copy_text(out,value==-2?(chinese()?U"多种":U"Mixed"):U"–");
}
static void inmate_form_caption(SuiteLayout l) {
    const int32_t n=CheatPeopleCount(0);
    uint32_t text[170], *out=text;
    if(n>1) {
        copy_text(&out,chinese()?U"共用名单 · ":U"Shared list · ");
        copy_count(&out,(uint32_t)n);
        copy_text(&out,chinese()?U" 名囚犯":U" prisoners");
    } else if(n==1) {
        const uint32_t length=CheatInmateCaption(CheatPanelState.inmate,text,60);
        if(!length) { copy_text(&out,U"#"); copy_count(&out,(uint32_t)CheatPanelState.inmate); }
        else out+=length;
    } else copy_text(&out,chinese()?U"未选囚犯":U"No prisoners");
    const Rect info={l.detail.x,l.detail.y+50,l.detail.width,23};
    *out=0;
    fit_label(info,text,n?AccentInk:MutedInk,14,true);
    out=text;
    if(n && inmate_catalog_row(4)) {
        const int32_t gang=inmate_value(51,0), rank=inmate_value(51,1);
        copy_text(&out,chinese()?U"当前 ":U"Now ");
        copy_text(&out,gang>0 && gang<4?caption(&inmate_gangs[gang+1]):gang==-2?(chinese()?U"多个帮派":U"Mixed gangs"):(chinese()?U"无帮派":U"No gang"));
        if(gang && gang!=-1) {
            copy_text(&out,U" · ");
            copy_text(&out,rank>=0 && rank<3?caption(&inmate_ranks[rank]):(chinese()?U"多种职级":U"Mixed ranks"));
        }
    } else if(n) {
        const int32_t total=inmate_value(52,0), served=inmate_value(52,1), remaining=inmate_value(17,1);
        copy_text(&out,chinese()?U"总 ":U"Term "); inmate_years(&out,total);
        copy_text(&out,chinese()?U"  已服 ":U"  Served "); inmate_years(&out,served);
        copy_text(&out,chinese()?U"  余 ":U"  Left "); inmate_years(&out,remaining);
    } else copy_text(&out,chinese()?U"刑期、特质和帮派共用选择":U"Shared with traits and gang.");
    *out=0;
    fit_label((Rect){info.x,info.y+24,info.width,23},text,MutedInk,13,true);
}
static void draw_inmate_form(SuiteLayout l) {
    const ExtendedState *s=CheatExtendedState;
    const Rect pane=l.detail, footer=button_row(l);
    const Rect feedback={pane.x,footer.y-26,pane.width,24};
    const uint32_t *title=inmate_catalog_row(0)?(chinese()?U"刑期与安保等级":U"Sentence and security"):catalog_title(catalog_current_action(),caption(&actions[16].title));
    fit_label((Rect){pane.x,pane.y,pane.width,23},title,Ink,17,true);
    const TextButtons scopes=scope_buttons(inmate_scope_row(l),13);
    for(uint32_t i=0;i<3;++i) surface_button(scopes.boxes[i],caption(&scope_labels[i]),inmate_selection_scope()==i+1,true,false,scopes.font);
    inmate_form_caption(l);
    const uint32_t *issue=inmate_issue();
    if(inmate_catalog_release()) {
        fit_label(inmate_option_row(l,0),chinese()?caption(&release_explain):U"Use normal release.",Ink,14,true);
        fit_label(inmate_option_row(l,1),chinese()?U"释放前将再次确认名单":U"Confirm before release.",MutedInk,13,true);
        if(CheatPanelState.result_action==17 && CheatPanelState.outcome!=NoOutcome) draw_result(feedback);
        else if(issue) fit_label(feedback,issue,WarningInk,13,true);
        surface_button(footer,caption(&release_inmate),false,!issue,false,14);
        return;
    }
    uint32_t text[112],*out=text;
    if(inmate_catalog_row(0)) {
        const uint32_t *labels[]={chinese()?U"总刑期":U"Term",chinese()?U"已服":U"Served",chinese()?U"安保":U"Class"};
        for(uint32_t i=0;i<3;++i) fit_label(inmate_form_part(l,i,0),labels[i],MutedInk,13,true);
        const uint32_t *short_mode[]={chinese()?U"原":U"–",chinese()?U"设":U"=",U"−",U"+"};
        for(uint32_t i=0;i<4;++i) {
            const Rect b=equal_button(inmate_form_part(l,0,1),4,i);
            const uint32_t *label=caption(&inmate_term_modes[i]);
            const uint32_t *shown=b.width>=46 && chinese()?label:short_mode[i];
            const int32_t size=appearance_size(14,b.height);
            const float width=text_width(shown,text_length(shown),(float)size);
            surface_button(b,U"",s->term_mode==i,true,false,14);
            if(width<=b.width) draw_measured_line(b,shown,width,Ink,size,false);
            else fit_label(b,shown,Ink,14,false);
            offer_text_tooltip(b,label,text_length(label),appearance_size(14,b.height));
        }
        if(s->term_mode) {
            copy_count(&out,s->term_amount); *out=0;
            draw_numeric_field(inmate_form_part(l,0,2),text,suite_number_unit(17),(s->edit&3u)==InmateEditTerm,true);
        } else fit_label(inmate_form_part(l,0,2),chinese()?U"不变":U"Keep",MutedInk,13,false);
        surface_button(inmate_form_part(l,1,1),caption(&inmate_term_modes[s->edit_served]),s->edit_served,true,false,14);
        if(s->edit_served) {
            out=text; copy_count(&out,s->served_amount); *out=0;
            draw_numeric_field(inmate_form_part(l,1,2),text,suite_number_unit(17),(s->edit&3u)==InmateEditServed,true);
        }
        const int32_t category=inmate_value(17,0);
        const uint32_t *security_text=caption(fixed_choice(17,CheatPanelState.security));
        if(!CheatPanelState.security) {
            if(category==-2) security_text=chinese()?U"多种 · 保持不变":U"Mixed · Keep";
            for(uint32_t i=0;i<COUNT(security);++i) if((int32_t)security[i].value==category) security_text=caption(&security[i].title);
        }
        surface_button(inmate_form_part(l,2,1),security_text,CheatPanelState.security!=0,true,true,14);
    } else if(inmate_catalog_row(3)) {
        const uint32_t trait=ext_draft(50)->choice;
        surface_button(inmate_option_row(l,0),extended_choice_name(50,trait,text,COUNT(text))?text:(chinese()?U"搜索特质…":U"Search traits…"),false,true,true,14);
        for(uint32_t i=0;i<3;++i) surface_button(equal_button(inmate_option_row(l,1),3,i),caption(&inmate_trait_modes[i]),s->trait_operation==i,true,false,14);
    } else if(inmate_catalog_row(4)) {
        const int32_t current=inmate_value(51,0);
        const uint32_t *short_gangs[]={chinese()?U"原":U"–",chinese()?U"退":U"Out",chinese()?U"红":U"Red",chinese()?U"蓝":U"Blu",chinese()?U"绿":U"Grn"};
        for(uint32_t i=0;i<5;++i) {
            const Rect b=equal_button(inmate_option_row(l,0),5,i);
            const uint32_t *full=caption(&inmate_gangs[i]);
            const int32_t size=appearance_size(13,b.height);
            const uint32_t *name=text_width(full,text_length(full),(float)size)<=b.width-10?full:short_gangs[i];
            surface_button(b,U"",s->gang_choice==i,current!=-1,false,13);
            const float width=text_width(name,text_length(name),(float)size);
            if(width<=b.width-1) draw_measured_line(b,name,width,current!=-1?Ink:MutedInk,size,false);
            else fit_label(b,name,MutedInk,13,false);
            if(full!=name) offer_text_tooltip(b,full,text_length(full),size);
        }
        if(current!=-1 && s->gang_choice!=1 && (s->gang_choice || current!=0)) {
            const uint32_t *ranks[]={chinese()?U"不变":U"Keep",chinese()?U"成员":U"Member",chinese()?U"副手":U"Deputy",chinese()?U"首领":U"Leader"};
            for(uint32_t i=0;i<4;++i) surface_button(equal_button(inmate_option_row(l,1),4,i),ranks[i],s->edit_gang_rank?s->gang_rank+1==i:i==0,i!=3 || CheatPeopleCount(0)==1,false,13);
        }
    }
    const bool pending=inmate_form_pending();
    if(inmate_selection_failed()) fit_label(feedback,chinese()?U"未选中，原名单保留":U"No match. Prior list kept.",WarningInk,13,true);
    else if(issue) fit_label(feedback,issue,WarningInk,13,true);
    else if(s->wrote && (!pending || s->result<0)) {
        if(s->result<0) fit_label(feedback,s->result==-2?(chinese()?U"部分完成，请核对剩余项":U"Some fields failed."):(chinese()?U"名单或参数已失效":U"Check targets or values."),WarningInk,13,true);
        else {
            out=text; copy_text(&out,chinese()?U"已更新人数 ":U"People changed "); copy_count(&out,(uint32_t)s->result); *out=0;
            fit_label(feedback,text,GoodInk,13,true);
        }
    } else fit_label(feedback,pending?(chinese()?U"仅修改已设置的字段":U"Only edited fields will change."):(chinese()?U"未改动的字段逐人保留":U"Each person keeps unedited values."),MutedInk,13,true);
    surface_button(footer,CheatPeopleCount(0)>1?(chinese()?U"应用到所选囚犯":U"Update selected prisoners"):(chinese()?U"应用修改":U"Apply changes"),false,pending && !issue,false,14);
}
