/* The footer, mouse route and release-time validation share a single decision. */
typedef struct {
    uint32_t length,chars[32];
    float size,width;
} LabelWidth;
typedef struct {
    LabelWidth *widths;
    const void *typeface,*font;
    int32_t viewport_w,viewport_h;
    bool measuring;
    uint32_t last_hit,last_entry,retries;
    uint64_t retry_after;
    uint64_t last_click;
    uint64_t hover, confirm_deadline, last_at, receipt_end;
    uint32_t related, kind, confirm_id, confirm_option, confirm_amount, confirm_variant;
    uint32_t last_id, last_kind, last_amount, last_scope;
    uint32_t old_number, receipt, receipt_id;
    uint32_t receipt_text[112];
    int32_t base_width, base_height;
    uint32_t sale_net;
    bool number_saved, right_cancelled, sale_read;
} Interaction;
static Interaction *interactions(bool create);
static void draw_result(Rect box);
static void receipt_result(void);
static uint64_t panel_now(void) { return PanelTickCount ? PanelTickCount() : 0; }
static const uint32_t *delivery_issue(void);
static bool classic_switch(uint32_t id) {
    return id==3 || id==4 || id==5 || id==20 || id==21 ||
        ((id==23 || id==24) && (catalog_selected_flags()&64));
}
static uint32_t quantity_max(uint32_t id) {
    return id==15 || id==16 ? 100 : id==8 || id==9 ? 5000 : id==25 ? 2359 : 99999;
}
static const uint32_t *classic_problem(uint32_t id) {
    if (!id || id>26 || !has_cheat(id)) return chinese()?U"当前不可用":U"Unavailable";
    if ((id==6 && CheatPanelState.variant>=COUNT(directions)) ||
        (id==23 && (catalog_selected_flags()&32) && !make_request(id).kind) ||
        (id==22 && CheatPanelState.option>=COUNT(door_modes)) || (id==25 && CheatPanelState.option>=COUNT(time_choices)))
        return chinese()?U"请重新选择有效选项":U"Choose a valid option";
    if (id==25 && !CheatPanelState.option && (CheatPanelState.quantity>2359 || CheatPanelState.quantity%100>59))
        return chinese()?U"输入有效时刻，如 0830":U"Enter a valid time, e.g. 0830";
    if (id==8 || id==9 || id==15 || id==16) {
        if (!CheatPanelState.quantity || CheatPanelState.quantity>quantity_max(id))
            return id==15 || id==16 ? (chinese()?U"每次 1 至 100 人":U"Enter 1 to 100 people"):
                                      (chinese()?U"数量为 1 至 5000":U"Enter 1 to 5000");
    }
    if (native_picker(id) && (CheatPanelState.option==UINT32_MAX || (id==9 && !catalog_accepts(CheatPanelState.option))))
        return id==9 && !catalog_selected_kind() && CheatPanelState.option==UINT32_MAX?
            (chinese()?U"当前没有可选种子":U"No seed type available"):(chinese()?U"请先选择有效品种":U"Choose an available item");
    if(id==8) {
        const uint32_t *issue=delivery_issue();
        if(issue)return issue;
    }
    if (id==24 && (catalog_selected_flags()&32) && (!CheatPanelState.option || CheatPanelState.option>=option_count(24)))
        return chinese()?U"请先选择可触发的事件":U"Select an available event";
    if (is_inline_area(id)) {
        if (!CheatAreaHasSelection(id,CheatPanelState.scope))
            return chinese()?U"先在地图上选择目标":U"Choose a target first";
        if (!CheatPanelSession.inline_preview) return chinese()?U"预览不可用，请重新选择范围":U"Preview unavailable. Select again";
        if(id==9) {
            const uint32_t *issue=shed_issue();
            if(issue)return issue;
        }
        if (!CheatAreaCount()) return chinese()?U"当前范围没有可处理的目标":U"No eligible targets in range";
    }
    return NULL;
}
static bool selected_rule(CheatRequest *r) {
    const uint32_t id=CheatPanelState.action;
    int32_t b[4];
    if ((id!=11 && id!=22) || !CheatAreaSelectionBounds(id,CheatPanelState.scope,b)) return false;
    *r=make_request(id);
    r->mode=CheatRead;
    r->kind=0;
    r->left=b[0]; r->top=b[1]; r->right=b[2]; r->bottom=b[3];
    r->target=UINT64_MAX;
    if (CheatPanelState.scope==PointScope && id==22) {
        CheatSelectionSnapshot s;
        if (!CheatAreaExportSelection(id,&s) || !CheatValidTarget(s.target)) return false;
        r->target=s.target;
    }
    return true;
}
static int32_t classic_read(uint32_t id) {
    if (classic_switch(id)) return read_cheat(id,id==4?catalog_selected_kind():0,0,0);
    CheatRequest r;
    return selected_rule(&r)?RunCheat(&r):0;
}
static void clear_classic_confirm(void) {
    Interaction *s=interactions(false);
    if (s) s->confirm_id=0;
}
static bool classic_confirming(uint32_t id) {
    const Interaction *s=interactions(false);
    const Byte *world=CheatPanelState.world;
    return s && s->confirm_id==id && s->confirm_deadline>=panel_now() && s->confirm_option==CheatPanelState.option &&
        s->confirm_amount==CheatPanelState.quantity && s->confirm_variant==CheatPanelState.variant &&
        world && world==current_world() && s->base_width==READ(int32_t,world,0x60) && s->base_height==READ(int32_t,world,0x64);
}
static bool needs_confirmation(uint32_t id) {
    return id==6 || (id==24 && (catalog_selected_flags()&32)) ||
        (CheatPanelState.scope==WholeScope && (id==12 || id==1 || id==26)) ||
        ((id==15 || id==16) && CheatPanelState.quantity>=50);
}
static bool accept_classic(uint32_t id) {
    Interaction *s=interactions(true);
    const uint64_t now=panel_now();
    const CheatRequest request=make_request(id);
    if (s && now && s->last_id==id && s->last_kind==request.kind && s->last_amount==request.amount &&
        s->last_scope==CheatPanelState.scope && now-s->last_at<360) return false;
    if (needs_confirmation(id) && !classic_confirming(id)) {
        if (!s || !CheatPanelState.world) { record_result(id,-1,Processed); return false; }
        s->confirm_id=id; s->confirm_option=CheatPanelState.option; s->confirm_variant=CheatPanelState.variant;
        s->confirm_amount=CheatPanelState.quantity; s->confirm_deadline=now+10000;
        s->base_width=READ(int32_t,CheatPanelState.world,0x60); s->base_height=READ(int32_t,CheatPanelState.world,0x64);
        CheatPanelState.outcome=NoOutcome;
        return false;
    }
    clear_classic_confirm();
    if (s) {
        s->last_id=id;s->last_kind=request.kind;s->last_amount=request.amount;
        s->last_scope=CheatPanelState.scope;s->last_at=now;
    }
    return true;
}
static const uint32_t *classic_verb(uint32_t id) {
    switch (id) {
    case 1:return chinese()?U"完成施工":U"Finish jobs";
    case 2:return chinese()?U"修复设施":U"Repair";
    case 6:return chinese()?U"拓展一块地":U"Expand by one parcel";
    case 8:return chinese()?U"送到运载区":U"Deliver items";
    case 9:return chinese()?U"补充库存":U"Refill sheds";
    case 10:return chinese()?U"启动设备":U"Start devices";
    case 11:return chinese()?U"保护选区":U"Protect";
    case 12:return catalog_selected_kind()==30?(chinese()?U"出售货物":U"Sell exports"):(chinese()?U"清运垃圾":U"Clear garbage");
    case 15:return chinese()?U"补充员工":U"Hire staff";
    case 16:return chinese()?U"接收囚犯":U"Receive prisoners";
    case 22:return caption(&door_modes[CheatPanelState.option%4].title);
    case 23:return chinese()?U"切换天气":U"Set weather";
    case 24:return chinese()?U"触发事件":U"Trigger event";
    case 25:return chinese()?U"跳到指定时刻":U"Jump to time";
    case 26:return chinese()?U"催熟作物":U"Ripen crops";
    default:return caption(&apply_label);
    }
}
typedef struct { uint32_t first, second; const uint32_t *primary,*secondary; bool split; } ClassicFooter;
static ClassicFooter classic_footer(uint32_t id, int32_t active) {
    if (classic_switch(id))
        return (ClassicFooter){active<0?Blocked:active?SuiteDisable:SuiteExecute,Blocked,
            active?(chinese()?U"关闭":U"Turn off"):(chinese()?U"开启":U"Turn on"),NULL,false};
    if (classic_confirming(id)) return (ClassicFooter){classic_problem(id)?Blocked:SuiteExecute,ClassicCancel,
        chinese()?U"确认执行":U"Confirm",chinese()?U"返回":U"Back",true};
    bool split=id==11 || (id==22 && CheatPanelState.option<2) || id==17;
    return (ClassicFooter){classic_problem(id) || (id==11 && active>0) ||
        (id==17 && (CheatPanelState.inmate==UINT64_MAX || death_row_conflict()))?Blocked:SuiteExecute,
        id==17?(CheatPanelState.inmate==UINT64_MAX?Blocked:ReleaseInmate):active>0?SuiteDisable:Blocked,
        classic_verb(id),id==17?caption(&release_inmate):(chinese()?U"撤销规则":U"Undo"),split};
}
static bool classic_wheel(SuiteLayout l,int32_t x,int32_t y,int32_t delta) {
    const uint32_t id=catalog_current_action();
    if (id!=8 && id!=9 && id!=15 && id!=16 && id!=25) return false;
    uint32_t fields[5],count=field_list(id,fields);
    for (uint32_t i=0;i<count;++i) if (fields[i]==FieldNumber &&
          contains(suite_field_value(l,field_row(l,i),FieldNumber),x,y)) {
        clear_classic_confirm();
        int32_t v=(int32_t)CheatPanelState.quantity, step=delta>0?1:-1;
        if (id==25) {
            v=(v/100)*60+v%100+step;
            v=v<0?0:v>1439?1439:v;
            v=v/60*100+v%60;
        } else {
            v+=step;v=v<1?1:v>(int32_t)quantity_max(id)?(int32_t)quantity_max(id):v;
        }
        CheatPanelState.quantity=(uint32_t)v;
        CheatPanelState.outcome=NoOutcome;
        CheatPanelState.field=NumberIdle;
        refresh_area_preview();
        return true;
    }
    return false;
}
