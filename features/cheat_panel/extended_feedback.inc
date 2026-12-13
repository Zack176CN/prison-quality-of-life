/* Explain a result separately from the rule's readback. A zero return from
   Disable is valid in several services. Only count one-shot targets as work. */
static const uint32_t *extension_action_text(uint32_t id,uint32_t field) {
    const bool zh=chinese();
    switch(id) {
        case 36: if(!field)return zh?U"调整一次":U"Set once";break;
        case 43:return zh?U"连接并设额":U"Link";
        case 65:return field==0?(zh?U"改为泥地":U"Set mud"):field==1?(zh?U"改为草地":U"Set grass"):
            field==2?(zh?U"改为沙地":U"Set sand"):(zh?U"改为浅水":U"Set water");
        case 66:return zh?U"清除植被":U"Clear vegetation";
        case 71:if(!field || field==3)return field?(zh?U"清零本金":U"Clear debt"):(zh?U"修改本金":U"Set principal");break;
        case 73:return zh?U"结算补助":U"Settle grants";
        case 75:if(field)return zh?U"设置并解锁":U"Set and unlock";break;
        case 83:return zh?U"补满供餐桌":U"Refill tables";
        case 90:return zh?U"恢复生命":U"Heal now";
        case 93:return zh?U"治疗疾病":U"Treat illness";
        case 95:return zh?U"戒除成瘾":U"Treat addiction";
        case 103:if(field<3)return !field?(zh?U"设定个人资金":U"Set balances"):field==1?(zh?U"增加个人资金":U"Give cash"):(zh?U"减少个人资金":U"Deduct cash");break;
        case 104:return zh?U"设置年龄":U"Set age";
        case 105:if(!field)return zh?U"调整压制度":U"Set suppression";break;
        case 109:return zh?U"修改剩余时间":U"Set time left";
        case 112:return zh?U"授予资格":U"Qualify";
        case 113:return zh?U"立即清扫":U"Clean now";
        case 133:if(field)return zh?U"清除占领":U"Clear control";break;
        case 135:return field==0?(zh?U"解散红帮":U"Disband red gang"):field==1?(zh?U"解散蓝帮":U"Disband blue gang"):(zh?U"解散绿帮":U"Disband green gang");
        case 146:return zh?U"快进":U"Skip";
        case 148:return zh?U"调整天气时长":U"Set weather time";
        case 151:return field?(zh?U"结束所选事件":U"End selected event"):(zh?U"结束全部事件":U"End all events");
    }
    switch(ext_field(id,field)->type) {
        case ExtRate:return zh?U"应用倍数":U"Set rate";
        case ExtSwitch:return zh?U"启用":U"Enable";
        case ExtDegrees:return zh?U"锁定温度":U"Lock";
        case ExtTempo:return zh?U"设置倍速":U"Set";
        default:return zh?U"应用设置":U"Apply";
    }
}
static const uint32_t *extension_counter(uint32_t id) {
    if(!chinese())return U"";
    switch(id) {
        case 65:case 67:case 80:case 114:case 131:return U" 格";
        case 73:return U" 项";
        case 83:return U" 张";
        case 133:case 63:case 88:case 116:return U" 间";
        case 33:case 36:case 40:case 41:case 42:case 142:return U" 台";
        case 90:case 93:case 95:case 96:case 103:case 104:case 105:case 106:case 107:case 108:case 109:case 110:case 111:case 112:case 118:case 135:return U" 人";
        default:return U" 个";
    }
}
static void extension_feedback(SuiteLayout l,uint32_t id,uint32_t field,bool supported) {
    const ExtendedState *s=CheatExtendedState;
    const ExtendedDraft *d=ext_draft(id);
    const bool zh=chinese(),once=extension_once(id,field),scoped=extended_is_scope(id,field);
    const bool ready=extended_can_apply(id,false), restore=extended_restorable(id) && id!=144 && id!=145;
    const Rect footer=button_row(l),feedback={footer.x,footer.y-24,footer.width,21};
    uint32_t text[132], *out=text,ink=MutedInk;
    const uint32_t *message=NULL;
    const uint32_t type=ext_field(id,field)->type;
    int32_t count=extended_is_list(id,field)?(id==73&&field?(int32_t)s->list_picked:(ready?1:0)):s->matched;
    if(!supported) {ink=WarningInk;message=id==140?(zh?U"本局没有需缴维护费的设备":U"No eligible upkeep charges"):(zh?U"本局未满足启用条件":U"Unavailable in this prison");}
    else if (s->confirmed) {
        ink=WarningInk;
        if(id==73) {
            copy_text(&out,zh?U"奖励金额以实际结算为准":U"Final award at settlement");
        }else {
            if(id==65)copy_text(&out,zh?U"不可撤销 · ":U"Permanent · ");
            copy_text(&out,s->changed_targets?(zh?U"目标变化，请复核":U"Review changed targets"):(zh?U"再次点击确认":U"Confirm again"));
            copy_text(&out,zh?U"  ·  Esc 取消":U"  ·  Esc back");
        }
    } else if(s->changed_targets){message=caption(&changed_hint);ink=WarningInk;}
    else if((id==144||id==145) && (!s->wrote||s->result>=0)) {
        const uint32_t light=light_mode();
        copy_text(&out,light==144?(zh?U"当前常昼":U"Daylight"):light==145?(zh?U"当前常夜":U"Night"):(zh?U"当前随时间":U"Follow clock"));
        const Byte *world=current_world();
        if(world) {
            const double minute=READ(double,world,0x80);
            if(minute>=0 && minute<14400000.0) {
                const uint32_t hour=(uint32_t)minute/60%24,min=(uint32_t)minute%60;
                copy_text(&out,U" · ");
                *out++='0'+hour/10;*out++='0'+hour%10;*out++=':';*out++='0'+min/10;*out++='0'+min%10;
            }
        }
        if(s->wrote)ink=GoodInk;
    }
    else if(s->wrote) {
        ink=s->result<0 || s->no_effect?WarningInk:GoodInk;
        if(s->result<0) {
            message=id==43?(s->result==-2?(zh?U"不能连接同一个变压器":U"Choose different transformers"):(zh?U"请检查两端连接或供电回路":U"Check both endpoints and loops")):
                (zh?U"未能执行，检查所选目标和参数":U"Check targets and values");
        } else if (s->no_effect) message=zh?U"未修改任何目标":U"No targets changed";
        else if(once && (scoped || id==73 || id==135 || id==151 || id==133)) {
            copy_text(&out,id==73?(zh?U"已结算 ":U"Settled "):(zh?U"已处理 ":U"Processed "));
            copy_count(&out,(uint32_t)s->result);copy_text(&out,extension_counter(id));
            if(id==103 && field<3 && s->paid_valid) {
                copy_text(&out,zh?U" · 实际 ":U" · Net ");copy_people_change(&out,s->paid);
            }
            if(id==83 && s->meal_delta>=0){
                copy_text(&out,zh?U" · 熟食 +":U" · Food +");copy_count(&out,(uint32_t)s->meal_delta);
                copy_text(&out,zh?U" 份":U" units");
            }
            if(id==73 && !s->grant_delta_known)copy_text(&out,zh?U" · 余额未能读取":U" · Net unknown");
            else if(id==73 && s->grant_delta==0)copy_text(&out,zh?U" · 余额未增加":U" · No credit");
            else if(id==73 && s->grant_delta_known) {
                copy_text(&out,zh?U" · 余额差 ":U" · Net ");
                if(s->grant_delta>0)*out++='+';
                write_funds_money(&out,s->grant_delta);
            }
            if(s->expected_count>s->result && extension_risky(id,field)){
                copy_text(&out,zh?U" · 跳过 ":U" · Skipped ");
                copy_count(&out,(uint32_t)(s->expected_count-s->result));ink=WarningInk;
            }
        } else if(once)message=zh?U"本次操作已完成":U"Action completed";
        else if(s->result_restore) {
            const int32_t live=s->status[field];
            if(id==43)message=live>0?(zh?U"仍有连接":U"Still linked"):(zh?U"已解除此连接":U"Link disconnected");
            else if(id==137 && field && !live)message=zh?U"已恢复继承默认值":U"Inheriting default";
            else if(type==ExtRate && live>0){
                copy_text(&out,zh?U"当前 ":U"Now ");copy_extended_number(&out,(uint32_t)live,ExtRate);*out++=0x00d7;
            } else if(type==ExtSwitch && live>0){
                message=zh?U"仍有规则生效，请检查范围":U"Some rules remain active";
                ink=WarningInk;
            } else if(scoped && s->result>0) {
                copy_text(&out,zh?U"已处理 ":U"Processed ");copy_count(&out,(uint32_t)s->result);copy_text(&out,extension_counter(id));
            } else if(scoped && (id==96 || id==103 || id==105 || id==110 || id==111)) {
                message=zh?U"选区内没有可解除的规则":U"No matching rule in range";ink=WarningInk;
            } else message=zh?U"已解除，见当前值":U"Reset. Check live value.";
        }
        else if(type==ExtSwitch && s->status[field]==0) {message=zh?U"尚未全部启用，检查当前选区":U"Not fully active. Check the area.";ink=WarningInk;}
        else if(type==ExtRate && s->status[field]>=0) {
            copy_text(&out,zh?U"当前倍数 ":U"Now ");
            copy_extended_number(&out,(uint32_t)s->status[field],ExtRate);*out++=0x00d7;
        } else message=zh?U"已更新，当前值见上方":U"Updated. Current value above.";
    } else if(!extension_valid_number(id,field,d->value[field])) {
        ink=WarningInk;
        if(id==146)message=zh?U"请选择未来日期，最晚第 9,999 天":U"Choose a future day up to 9,999";
        else if(id==104)message=zh?U"年龄范围为 18–120 岁":U"Age must be 18–120";
        else {
            copy_text(&out,zh?U"有效范围 ":U"Range ");
            copy_text(&out,type==ExtRate || id==43 || id==122 || id==90 || id==91 || id==149 || (id==103&&(field==1||field==2)) ? U"1–":U"0–");
            copy_count(&out,ext_limit(id,type));
            if(extended_number_unit(type))copy_text(&out,extended_number_unit(type));
        }
    } else if(id==71 && s->status[0]>=0) {
        copy_text(&out,zh?U"未偿还本金 ":U"Outstanding ");
        write_funds_money(&out,(float)s->status[0]);
    } else if(id==75 && s->status[1]>=0) {
        copy_text(&out,s->status[0]>=0?(zh?U"已锁定 ":U"Locked "):(zh?U"自然累计 ":U"Counting "));
        copy_count(&out,(uint32_t)s->status[1]);
        copy_text(&out,zh?U" 天":U" days");
    } else if (id==43)message=d->sender==UINT64_MAX?(zh?U"先选发送变压器":U"Choose sender"):d->receiver==UINT64_MAX?(zh?U"再选接收变压器":U"Choose receiver"):(zh?U"仅修改所选连接":U"Only this link will change");
    else if(id==151 && s->event_block>0 && (s->event_block&0x7000)){
        const uint32_t mask=(uint32_t)s->event_block;
        copy_count(&out,mask&4095);
        copy_text(&out,zh?U" 项需保留":U" held");
        if(mask&4096)copy_text(&out,zh?U" · 重复引用":U" · alias");
        if(mask&8192)copy_text(&out,zh?U" · 房间任务":U" · room");
        if(mask&16384)copy_text(&out,zh?U" · 原版流程":U" · script");
    }
    else if ((id==149 || id==150) && !s->edit)message=id==149?
        (zh?U"按 1 倍速计算，非实测耗时":U"At 1×. Target, not measured."):
        (zh?U"恢复运行后生效，实际速度受负载影响":U"Resume. Speed varies by load.");
    else if (id==151 && !field && s->matched<0)message=zh?U"含无法直接结束的事件，请选单项":U"Mixed event types. Choose one event.";
    else if (id==73 && (field || ready)) {
        const uint32_t n=field?s->list_picked:1;
        if(!n)message=zh?U"奖励金额以实际结算为准":U"Final award at settlement";
        else {
            copy_text(&out,zh?U"已选 ":U"Selected ");copy_count(&out,n);
            if(s->grant_estimate<0)copy_text(&out,zh?U" · 金额待结算":U" · At settlement");
            else {
                copy_text(&out,zh?U" · 预估 $":U" · Est. $");
                uint32_t digits[22],used=0;
                uint64_t sum=(uint64_t)s->grant_estimate;
                do{digits[used++]='0'+sum%10;sum/=10;}while(sum);
                while(used)*out++=digits[--used];
            }
        }
    } else if(extended_is_list(id,field) && !ready)message=zh?U"未选择有效项目，请刷新":U"No valid selection. Refresh.";
    else if (batch_kinds(id,field) && !d->choice)message=zh?U"请勾选至少一种":U"Select at least one type";
    else if(id==36 && s->preview && count>0 && (s->status[0]>=0 || s->status[1]>=0 || s->status[2]>=0)) {
        copy_count(&out,(uint32_t)count);
        copy_text(&out,zh?U" 台":U" batteries");
        if(s->status[0]>=0) {
            copy_text(&out,U" · ");copy_count(&out,(uint32_t)s->status[0]);*out++='%';
        }
        if(s->status[1]>=0 || s->status[2]>=0) {
            copy_text(&out,s->status[1]>=0?(zh?U" · 锁定 ":U" · Lock "):(zh?U" · 保底 ":U" · Floor "));
            copy_count(&out,(uint32_t)s->status[s->status[1]>=0?1:2]);*out++='%';
        }
    }
    else if (id==83 && s->preview && count>0 && s->meal_space>=0){
        copy_count(&out,(uint32_t)count);
        copy_text(&out,zh?U" 张桌 · 可补熟食 ":U" tables · Food +");
        copy_count(&out,(uint32_t)s->meal_space);
        copy_text(&out,zh?U" 份":U" units");
    }
    else if (scoped && !s->preview)message=zh?U"先选范围":U"Choose a target area";
    else if(scoped || id==135 || id==151 || (id==133 && s->matched>=0)) {
        if(count<=0)message=caption(&nothing_hint);
        else{
            copy_text(&out,scoped && extended_scope(id)==WholeScope?(zh?U"全地图 · ":U"Whole map · "):(zh?U"匹配 ":U"Matched "));
            copy_count(&out,(uint32_t)count);copy_text(&out,extension_counter(id));
            if(id==103 && (field==1 || field==2)) {
                uint64_t total=(uint64_t)d->value[field]*(uint32_t)count;
                copy_text(&out,zh?U" · 名义 ":U" · Nominal ");
                copy_text(&out,field==1?U"+$":U"-$");
                uint32_t digits[21],n=0;
                do{digits[n++]='0'+total%10;total/=10;}while(total);
                while(n)*out++=digits[--n];
            }
        }
    } else if(id==53)message=s->status_extra>0?(zh?U"当前危险度已锁定":U"Danger locked"):(zh?U"按原版规则变化":U"Normal danger rules");
    else if(s->edit)message=caption(&edit);
    if(out!=text){*out=0;message=text;}
    if(message)fit_label(feedback,message,ink,12,true);
    uint32_t button_text[95],*label=button_text;
    if(s->confirmed)copy_text(&label,zh?U"确认":U"Confirm ");
    if(id==144||id==145)copy_text(&label,s->clock_auto?(zh?U"跟随时钟":U"Follow clock"):id==144?(zh?U"保持白天光照":U"Keep daylight"):(zh?U"保持夜间光照":U"Keep night"));
    else copy_text(&label,extension_action_text(id,field));
    if(count>0 && ready && (once || scoped) && footer.width>330) {
        copy_text(&label,U" · ");copy_count(&label,(uint32_t)count);copy_text(&label,extension_counter(id));
    }
    if(id==146 && ready && footer.width>355){copy_text(&label,zh?U"至第 ":U" → ");copy_count(&label,desired_operating_day(d->value[0]));if(zh)*label++=0x5929;}
    *label=0;
    surface_button(restore?equal_button(footer,2,0):footer,button_text,s->confirmed,ready,false,13);
    if(restore)surface_button(equal_button(footer,2,1),id==43?(zh?U"断开此连接":U"Unlink"):
        id==146?(zh?U"停止快进":U"Stop"):scoped?(zh?U"解除选区规则":U"Remove"):(zh?U"取消应用":U"Disable"),
        false,extended_can_apply(id,true),false,13);
}
