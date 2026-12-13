/* Read only the backing rule for each comparison. Never submit a draft by
 * navigating, and never treat an unavailable service as an off switch. */
static const uint32_t *comparison_toggle(int32_t value) {
    return value<0?U"–":value?(chinese()?U"开":U"On"):(chinese()?U"关":U"Off");
}
static void comparison_rate(Rect cell,int32_t value,bool percent) {
    uint32_t text[24],*out=text;
    if(value<0)copy_text(&out,U"–");
    else {
        copy_extended_number(&out,(uint32_t)value,percent?ExtPercent:ExtRate);
        *out++=percent?'%':0xd7;
    }
    *out=0;
    nav_text(cell,text,NULL,AccentInk,11,false);
}
static const uint32_t *comparison_header(uint32_t id) {
    const bool z=chinese();
    switch(id){
    case 78:return z?U"按冷热管网设置，不区分管径":U"Cold / hot networks, any size";
    case 128:return z?U"设备 · 无冷却 · 独立供能":U"Device · No wait · Utilities";
    case 129:return z?U"设备 · 范围 · 供能 · 无冷却":U"Device · Range · Supply · No wait";
    case 130:return z?U"设备 · 范围 · 无冷却 · 供能":U"Device · Range · No wait · Supply";
    case 99:return z?U"岗位 · 移速（园农仅农民）":U"Role · Move (farmer only in farm)";
    case 100:return z?U"岗位 · 移速 · 工单 · 到岗":U"Role · Move · Work · Travel";
    case 132:return z?U"帮派 · 影响力 · 禁止招募":U"Gang · Influence · Ban";
    case 134:return z?U"帮派 · 招募禁令优先":U"Gang · Recruitment ban wins";
    case 136:return z?U"仅对符合听证条件者生效":U"Eligible hearings only";
    case 127:return z?U"仍受季节限制":U"Season rules still apply";
    default:return NULL;
    }
}
/* The field order differs for the three farm services. Map by machine. */
static GroupField comparison_machine(GroupField f,uint32_t target) {
    static const uint8_t to_device[][5]={{0,1,2,3,4},{0,1,3,4,2},{0,2,1,3,4}};
    static const uint8_t to_field[][5]={{0,1,2,3,4},{0,1,4,2,3},{0,2,1,3,4}};
    if(f.action<128||f.action>130||f.field>=5||target<128||target>130)return (GroupField){0,0};
    return (GroupField){(uint8_t)target,to_field[target-128][to_device[f.action-128][f.field]]};
}
static int32_t comparison_move(uint32_t job) {
    if(job==4)return group_read((GroupField){49,0});
    if(job==2)return group_read((GroupField){49,1});
    return -1;
}
static void comparison_label(Rect r,GroupField field,const uint32_t *name) {
    const uint32_t id=field.action,k=field.field;
    const bool farm=id>=128&&id<=130;
    const bool dual=farm||id==100;
    if(!dual&&id!=99&&id!=132&&id!=134){fit_label(r,name,Ink,12,true);return;}
    const int32_t span=dock_min(58,r.width/(dual?4:3));
    Rect first={r.x+r.width-(dual?2:1)*span,r.y,span,r.height},second={first.x+span,r.y,span,r.height};
    r.width=first.x-r.x;
    const uint32_t *brief=NULL;
    if(farm){
        static const Caption machines[]={{U"Basic",U"初级"},{U"Adv.",U"高级"},{U"Spray",U"喷洒"},{U"Scythe",U"镰刀"},{U"Rail",U"轨道宽度"}};
        const GroupField device=comparison_machine(field,128);
        if(device.field<COUNT(machines))brief=caption(&machines[device.field]);
        if(id==128)nav_text(first,comparison_toggle(group_read(comparison_machine(field,129))),NULL,AccentInk,11,false);
        else comparison_rate(first,group_read(device),false);
        nav_text(second,comparison_toggle(group_read(comparison_machine(field,id==130?129:130))),NULL,AccentInk,11,false);
    }else if(id==100){
        static const uint8_t job[]={4,0,1,2,2};
        if(k<COUNT(job)){
            comparison_rate(first,k==3?-1:comparison_move(job[k]),false);
            comparison_rate(second,group_read((GroupField){99,job[k]}),false);
        }
    }else if(id==99)comparison_rate(first,comparison_move(k),false);
    else if(id==132)comparison_rate(first,group_read((GroupField){134,(uint8_t)k}),true);
    else nav_text(first,comparison_toggle(group_read((GroupField){132,(uint8_t)k})),NULL,AccentInk,11,false);
    nav_text(r,name,brief,Ink,12,true);
}
static int32_t comparison_parole(uint32_t k,int32_t global) {
    if(global>0)return 1;
    const int32_t local=group_read((GroupField){136,(uint8_t)k});
    return local>0?1:global<0||local<0?-1:0;
}
static void comparison_paroles(SuiteLayout l,int32_t y) {
    const int32_t end=button_row(l).y-21;
    const int32_t pitch=dock_min(22,(end-y)/3);
    if(pitch<13)return;
    const bool z=chinese();
    const int32_t global=group_read((GroupField){136,0});
    static const Caption labels[]={{U"Minimum",U"轻刑"},{U"Medium",U"普通"},{U"Max",U"重刑"},{U"Protected",U"保护"},{U"Supermax",U"超重"},{U"Death row",U"死刑"},{U"Insane",U"精神病"}};
    Rect row={l.detail.x,y,l.detail.width,pitch};
    nav_text(row,global<0?(z?U"全体未知 · 当前必过":U"Global unknown · Effective"):
        global?(z?U"全体开启 · 所有类别必过":U"Global on · All pass"):(z?U"全体关闭 · 各类必过状态":U"Global off · Effective pass"),NULL,AccentInk,11,true);
    for(uint32_t i=0;i<7;++i){
        const uint32_t field=i==3?5:i==4?4:i+1;
        const int32_t active=comparison_parole(field,global);
        uint32_t value[28],*out=value;
        copy_text(&out,caption(&labels[field-1]));
        *out++=' ';
        copy_text(&out,active<0?U"–":active?(z?U"开":U"On"):(z?U"关":U"Off"));
        *out=0;
        static const uint32_t codes[][7]={U"Min",U"Med",U"Max",U"Prot",U"SM",U"Death",U"Psych"};
        uint32_t short_value[18];out=short_value;
        copy_text(&out,codes[field-1]);
        copy_text(&out,active<0?U" –":active?U" On":U" Off");
        *out=0;
        Rect line={row.x,y+(i<4?1:2)*pitch,row.width,pitch};
        nav_text(equal_button(line,i<4?4:3,i%4),value,z?NULL:short_value,active>0?GoodInk:MutedInk,11,false);
    }
}
static bool draw_linked_overview(SuiteLayout l) {
    const uint32_t id=catalog_current_action(),field=catalog_current_field(id);
    if(!(id==31||id==32||(id==49&&field<3)||(id==136&&!field)))return false;
    if(!CheatExtendedState || extended_current()!=id)return false;
    draw_extended_detail(l,id);
    const Rect input=extended_input(l,id,0);
    const int32_t y=input.y+input.height+4;
    if(id==136){comparison_paroles(l,y);return true;}
    const bool power=id!=49,zh=chinese();
    const uint32_t n=power?5:3;
    const int32_t pitch=power?power_cell(l,id,0,0).height+1:dock_min(22,(button_row(l).y-y-24)/(int32_t)(n+1));
    if(pitch<12)return true;
    Rect line={l.detail.x,y,l.detail.width,pitch};
    if(power){
        const Rect r=power_cell(l,id,0,0),p=power_cell(l,id,0,1);
        nav_text((Rect){line.x,line.y,r.x-line.x,pitch},zh?U"点击编辑":U"Edit",NULL,AccentInk,11,true);
        nav_text((Rect){r.x,line.y,r.width,pitch},zh?U"当前倍率":U"Live rate",zh?U"倍率":U"Rate",AccentInk,11,false);
        nav_text((Rect){p.x,line.y,p.width,pitch},zh?U"恒满功率":U"Full power",zh?U"恒满":U"Full",AccentInk,11,false);
    }else nav_text(line,zh?U"岗位 · 当前移速 · 工单":U"Role · Movement · Work",NULL,AccentInk,11,true);
    static const Caption generators[]={{U"Generator",U"普通发电机"},{U"Solar",U"太阳能"},{U"Wind",U"风力"},{U"Hybrid",U"风光互补"},{U"Backup",U"备用"}};
    static const Caption staff[]={{U"Worker",U"工人"},{U"Farmer",U"农民"},{U"Guard",U"警卫"}};
    for(uint32_t i=0;i<n;++i){
        line.y+=pitch;
        const bool target=(id==32?field+1:field)==i;
        Rect name={line.x,line.y,line.width*2/5,line.height};
        Rect value={name.x+name.width,line.y,(line.width-name.width)/2,line.height};
        Rect peer={value.x+value.width,line.y,value.width,line.height};
        if(target)quad(line,Shade);
        nav_text(name,caption(power?&generators[i]:&staff[i]),NULL,target?AccentInk:Ink,11,true);
        if(power){
            value=power_cell(l,id,i,0);
            peer=power_cell(l,id,i,1);
            const int32_t rate=power_value(i);
            const int32_t active=i==1||i==2?power_value(4+i):-1;
            if(rate>=0)surface_button(value,U"",target&&id==31,true,false,11);
            comparison_rate(value,rate,false);
            if(active>=0)surface_button(peer,U"",target&&id==32,true,false,11);
            nav_text(peer,comparison_toggle(active),NULL,active>0?GoodInk:active==0?Ink:MutedInk,11,false);
        }else {
            comparison_rate(value,group_read((GroupField){49,(uint8_t)i}),false);
            comparison_rate(peer,i==2?-1:group_read((GroupField){99,i?2:4}),false);
        }
    }
    return true;
}
