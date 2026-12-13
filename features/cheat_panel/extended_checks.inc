/* UI validation, live recheck and bounded, action-specific confirmation.
   Every native mutation is dispatched through its old CheatRequest ABI. */
static bool extension_once(uint32_t id, uint32_t field) {
    return (id > ExtendedClassicLast && (catalog_selected_flags()&32)) || (id==36 && !field);
}
static bool extension_valid_number(uint32_t id,uint32_t field,uint32_t value) {
    uint32_t type=ext_field(id,field)->type;
    if(type==ExtRate)return cheat_valid_rate(value);
    if(type==ExtTempo)return value==25||value==50||value==1||value==2||value==3||value==5||value==10||value==15||value==20;
    if(type==ExtSwitch || type==ExtNoValue)return true;
    if(value>ext_limit(id,type))return false;
    if(id==146)return desired_operating_day(value)>current_operating_day();
    if(id==104)return value>=18;
    if(id==43 || id==122 || id==90 || id==91 || id==149 || (id==103 && (field==1 || field==2)))return value!=0;
    return true;
}
static bool extended_can_apply(uint32_t id, bool restore) {
    ExtendedState *s=CheatExtendedState;
    if (!s || s->awaiting || (restore && !extended_restorable(id))) return false;
    const ExtendedDraft *draft = ext_draft(id);
    const uint32_t field=draft->field;
    if (!extended_supported(id, field)) return false;
    if(batch_kinds(id,field) && !draft->choice)return false;
    if (id==151 && field) return list_selection_visible(id) && event_lookup(draft->value[1],true)>0;
    if (id==73) return field ? s->list_picked!=0 : list_selection_visible(id);
    if (id==135 || id==151 || (id==133 && (field==1 || field>=5))) return s->matched>0;
    if ((id==144 || id==145) && s->clock_auto && !restore)return light_mode()!=0;
    if (!restore && !extension_valid_number(id,field,draft->value[field]))return false;
    if (restore && id == 36 && (!field || s->status[field] < 0)) return false;
    if ((ext_action(id)->flags & ExtInmate) && CheatPanelState.inmate == UINT64_MAX) return false;
    if (id == 43) return draft->sender!=UINT64_MAX && draft->receiver!=UINT64_MAX &&
        draft->receiver!=draft->sender && (!restore || s->status[field]>0);
    if (id == 48 && field == 2) return draft->sender != UINT64_MAX;
    if(id==137 && field==1)return draft->choice && draft->choice<64;
    if (id==61) return draft->choice!=0;
    if (id == 57) return draft->choice != UINT32_MAX;
    if (id == 52) return draft->variant != 0;
    if (extended_is_scope(id,field)) {
        if (!s->preview || !extended_scope(id))return false;
        /* An existing persistent region can still be removed after the last
           matching device/crop has gone. This never enables an empty write. */
        return s->matched>0 || (restore && s->status[field]>0);
    }
    return true;
}
static bool extension_risky(uint32_t id,uint32_t field) {
    if(id==73 || id==135 || id==151 || id==146 || (id==133 && (field==1 || field>=5)))return true;
    if(id==71 && (field==0 || field==3))return true;
    return extended_is_scope(id,field) && extension_once(id,field) && extended_scope(id)==WholeScope;
}
static bool request_equal(const CheatRequest *a,const CheatRequest *b) {
    return a->id==b->id && a->mode==b->mode && a->kind==b->kind && a->amount==b->amount &&
        a->left==b->left && a->top==b->top && a->right==b->right && a->bottom==b->bottom &&
        a->target==b->target && a->hours==b->hours && a->flags==b->flags;
}
static void extended_apply(uint32_t id, bool restore) {
    ExtendedState *s=CheatExtendedState;
    if(!s)return;
    const uint32_t field=ext_draft(id)->field;
    const bool risky=!restore && extension_risky(id,field);
    const bool scoped=extended_is_scope(id,field);
    const int32_t before=s->matched;
    s->wrote=s->changed_targets=s->no_effect=false;
    s->filter_focus=false;
    const bool territory=id==133 && (field==1 || field>=5);
    if (scoped || territory || id==135 || id==151 || id==71 || id==43)refresh_extended(id);
    if (!extended_can_apply(id,restore)) {
        s->confirmed=false;
        s->changed_targets=true;
        return;
    }
    CheatRequest request=extended_request(id,restore?CheatDisable:CheatApply,field);
    if((id==144 || id==145) && !restore && s->clock_auto){
        const uint32_t current=light_mode();
        if(!current)return;
        request.id=current;
        request.mode=CheatDisable;
        request.amount=0;
        restore=true;
    }
    if(id==43 && !restore){
        CheatRequest link=request;
        link.mode=CheatPreview;
        if(RunExtendedCheat(&link)<=0){s->wrote=true;s->result=-1;return;}
    }
    int32_t n=s->matched;
    uint64_t signature=0;
    if(id==73 || id==151) {
        signature=list_signature(id);
        if(!signature) {
            s->confirmed=false;
            s->changed_targets=true;
            if(extended_is_list(id,field))list_reload(id,false);
            return;
        }
        if(id==73) {
            n=field?grant_mark(CheatRead,0):1;
            if(field && (n<1 || (uint32_t)n!=s->list_picked)) {
                s->confirmed=false;
                s->changed_targets=true;
                list_reload(id,false);
                return;
            }
        }
        else if(field)n=1;
    }
    if(id==71 && risky)signature=(uint32_t)s->status[0];
    if(territory)signature=(uint32_t)s->territory_signature;
    if((scoped || territory || id==135 || (id==151 && !field)) && n!=before) {
        s->confirmed=false;
        s->changed_targets=true;
        return;
    }
    if (risky && (!s->confirmed || s->confirm_world!=current_world() || s->expected_count!=n ||
        s->listed_signature!=signature || !request_equal(&s->candidate,&request))) {
        s->changed_targets=s->confirmed;
        s->candidate=request;
        s->expected_count=n;
        s->confirm_world=current_world();
        s->listed_signature=signature;
        s->confirmed=true;
        return;
    }
    s->confirmed=false;
    s->result_restore=restore;
    s->previous_value=s->status[field];
    const PeopleSample previous=s->people;
    const bool cash=id==103 && field<3 && s->people_valid;
    CheatBalance prior={0},after={0};
    const bool ledger_ok=id==73 && read_cheat_balance(&prior);
    const int32_t space=id==83?s->meal_space:-1;
    s->result=RunExtendedCheat(&request);
    if(id==73) {
        s->grant_delta_known=ledger_ok && read_cheat_balance(&after);
        if(s->grant_delta_known) {
            s->grant_delta=after.current-prior.current;
            s->grant_delta_known=s->grant_delta>=-3.4028234e38f && s->grant_delta<=3.4028234e38f;
        }
    }
    if (s->result >= 0) ext_draft(id)->restore_selected=false;
    if (id==73 && !field && s->result>0) {
        /* A completed row can disappear and the next row can inherit its
           position. Never auto-arm a second payment at that position. */
        ext_draft(73)->choice=ext_draft(73)->value[0]=0;
    }
    if (id==151 && field)select_live_event(0);
    if (extended_is_list(id,field))list_reload(id,false);
    if (id==52 && s->result>=0) ext_draft(id)->variant=0;
    refresh_extended(id);
    if(id==83)s->meal_delta=s->preview && s->meal_space>=0 && space>=s->meal_space ? space-s->meal_space : -1;
    s->paid_valid=cash && s->result>0 && s->people_valid && previous.eligible==s->people.eligible &&
        previous.identity==s->people.identity;
    if(s->paid_valid)s->paid=s->people.total-previous.total;
    if (s->result>=0 && (ext_field(id,field)->type==ExtRate || (restore && id>ExtendedClassicLast)) &&
        s->status[field]>=0) {
        if(id==137 && field==1 && !s->status[field]) {
            ext_draft(id)->values_set&=(uint8_t)~2u;
            extended_init_field(id,field);
        } else if(!restore || s->status[field] || (id!=146 && id!=149 && id!=150 && id!=91))
            ext_draft(id)->value[field]=(uint32_t)s->status[field];
    }
    s->no_effect=!restore && extension_once(id,field) && s->result==0 && (scoped || id==73 || id==135 || id==151 || id==133);
    s->wrote=true;
}
