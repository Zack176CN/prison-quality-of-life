/* Diagnostics are captured only after an explicit preview/apply, never during rendering. */
static void farm_cache(const CheatRequest *base,uint32_t scope) {
    if (!CheatCatalogState) return;
    const uint32_t old_page=CheatCatalogState->farm_valid?CheatCatalogState->farm_counts[4]:0;
    CheatCatalogState->farm_valid=false;
    if (!base) return;
    CheatRequest request=*base;
    if(base->id==9 && base->mode==CheatApply && old_page)request.hours=old_page;
    int32_t bounds[4];
    if(base->id==8){
        request.mode=CheatPreview;
        CheatCatalogState->farm_valid=CheatFarmDiagnostics(&request,scope,CheatCatalogState->farm_counts)>=0;
        return;
    }
    if (!CheatAreaSelectionBounds(base->id,scope,bounds)) return;
    request.left=bounds[0];
     request.top=bounds[1];
    request.right=bounds[2];
     request.bottom=bounds[3];
    CheatSelectionSnapshot selection;
    request.target=scope==PointScope&&CheatAreaExportSelection(base->id,&selection)?selection.target:UINT64_MAX;
    request.mode=CheatPreview;
    CheatCatalogState->farm_valid=CheatFarmDiagnostics(&request,scope,CheatCatalogState->farm_counts)>=0;
}

static void farm_number(uint32_t **out,const uint32_t *label,uint32_t number) {
    copy_text(out,label);
    copy_count(out,number);
}

static const uint32_t *shed_issue(void) {
    if(!CheatCatalogState || !CheatCatalogState->farm_valid)return NULL;
    const uint32_t *c=CheatCatalogState->farm_counts;
    if(!c[0])return chinese()?U"范围内没有可用小屋":U"No eligible sheds in range";
    if(!c[2])return chinese()?U"该品种容量为零":U"Zero capacity for this type";
    if(c[0]==c[3])return chinese()?U"所选小屋均已满":U"All selected sheds are full";
    if(!CheatAreaCount())return chinese()?U"所选小屋没有可用箱位":U"No usable slots in selected sheds";
    return NULL;
}
static Rect shed_strip(SuiteLayout layout) {
    const Rect r=field_row(layout,catalog_selected_kind()?1:2);
    const int32_t y=r.y+r.height+3;
    return (Rect){r.x,y,r.width,button_row(layout).y-52-y};
}
static Rect shed_arrow(Rect strip,bool next) {
    return (Rect){strip.x+(next?strip.width-32:0),strip.y,32,22};
}
static uint32_t shed_nav_hit(SuiteLayout l,int32_t x,int32_t y) {
    if(!CheatCatalogState || !CheatCatalogState->farm_valid)return NoHit;
    const uint32_t *c=CheatCatalogState->farm_counts;
    const Rect strip=shed_strip(l);
    if(c[0]<2 || strip.height<40)return NoHit;
    if(contains(shed_arrow(strip,false),x,y))return c[4]?ShedPrevious:Blocked;
    if(contains(shed_arrow(strip,true),x,y))return c[4]+1<c[0]?ShedNext:Blocked;
    return NoHit;
}
static void shed_navigate(uint32_t hit) {
    if(!CheatCatalogState)return;
    const uint32_t *c=CheatCatalogState->farm_counts;
    const uint32_t old=CheatCatalogState->farm_valid?c[0]:0;
    uint32_t next=old?c[4]:0;
    if(hit==ShedPrevious && next)--next;
    if(hit==ShedNext && next+1<old)++next;
    set_outcome(9,NoOutcome,0);
    refresh_area_preview_at(next);
    if(old && CheatCatalogState->farm_valid && c[0]!=old)set_outcome(9,ReviewSelection,0);
}
static void draw_shed_snapshot(SuiteLayout l,const uint32_t *c) {
    const bool zh=chinese(),many=c[0]>1;
    const Rect strip=shed_strip(l);
    if(!c[0] || strip.height<40)return;
    uint32_t text[112],*out=text;
    const int pad=many?34:0;
    if(many) {
        surface_button(shed_arrow(strip,false),U"<",false,c[4]>0,false,14);
        surface_button(shed_arrow(strip,true),U">",false,c[4]+1<c[0],false,14);
    }
    farm_number(&out,zh?U"小屋 ":U"Shed ",c[4]+1);farm_number(&out,U"/",c[0]);
    if(c[5]!=UINT32_MAX) {
        farm_number(&out,U"  (",c[5]>>16);farm_number(&out,U",",c[5]&65535);*out++=')';
    }
    *out=0;
    fit_label((Rect){strip.x+pad,strip.y,strip.width-2*pad,22},text,Ink,12,false);
    out=text;
    const uint32_t space=c[6]>=c[2]?0:c[2]-c[6];
    copy_count(&out,c[6]);farm_number(&out,U"/",c[2]);
    if(!c[2])copy_text(&out,zh?U"  容量为零":U"  No capacity");
    else if(!space)copy_text(&out,zh?U"  已满":U"  Full");
    else {
        farm_number(&out,zh?U"  余 ":U"  Free ",space);
        if(c[7])farm_number(&out,zh?U"  可补 ":U"  +",c[7]);
        else if(!CheatPanelState.quantity || CheatPanelState.quantity>5000)copy_text(&out,zh?U"  检查数量":U"  Check qty");
        else copy_text(&out,zh?U"  无箱位":U"  No slot");
    }
    *out=0;
    fit_label((Rect){strip.x,strip.y+23,strip.width,strip.height<45?strip.height-23:22},text,c[7]?AccentInk:WarningInk,12,false);
    if(many && strip.height>=65) {
        out=text;
        farm_number(&out,zh?U"已满 ":U"Full ",c[3]);farm_number(&out,zh?U"  合计可补 ":U"  Total +",CheatAreaUnits());*out=0;
        fit_label((Rect){strip.x,strip.y+46,strip.width,19},text,MutedInk,12,false);
    }
}

static const uint32_t *delivery_issue(void) {
    if(!CheatCatalogState || !CheatCatalogState->farm_valid)return chinese()?U"请刷新并核对物品":U"Refresh item availability";
    const uint32_t *data=CheatCatalogState->farm_counts;
    if(!data[0])return chinese()?U"未找到可用的运载区":U"No available Deliveries zone";
    if(data[3]>512)return chinese()?U"单次最多 512 箱，请减少数量":U"Reduce quantity to 512 crates or fewer";
    return NULL;
}
static void draw_farm_diagnostics(SuiteLayout layout) {
    if (!CheatCatalogState || !CheatCatalogState->farm_valid) return;
    const uint32_t *counts=CheatCatalogState->farm_counts;
    uint32_t line[120],*out=line;
    const uint32_t id=CheatPanelState.action;
    const bool zh=chinese();
    if(id==9){draw_shed_snapshot(layout,counts);return;}
    if (id==8) {
        const Rect r=field_row(layout,1);
        const int32_t top=r.y+r.height+4;
        if(top+19>button_row(layout).y-51)return;
        if(!counts[0])return;
        farm_number(&out,zh?U"运载区 (":U"Deliveries (",counts[1]);
        farm_number(&out,U", ",counts[2]);farm_number(&out,zh?U")  箱数 ":U")   Crates ",counts[3]);
        *out=0;fit_label((Rect){r.x,top,r.width,19},line,AccentInk,12,true);
        return;
    }
    farm_number(&out,chinese()?U"匹配":U"Match",counts[0]);
    farm_number(&out,chinese()?U" 就绪":U" Ready",counts[1]);
    farm_number(&out,chinese()?U" 忙":U" Busy",counts[2]);
    farm_number(&out,chinese()?U" 满箱":U" Full",counts[5]);
    *out=0;
    const Rect row=field_row(layout,0);
    fit_label((Rect){layout.detail.x,row.y+row.height+7,layout.detail.width,20},line,MutedInk,12,true);
    out=line;
    farm_number(&out,chinese()?U"停用/断电":U"Off",counts[3]);
    farm_number(&out,chinese()?U" 缺水":U" Dry",counts[4]);
    farm_number(&out,chinese()?U" 路线不足":U" Route",counts[6]);
    farm_number(&out,chinese()?U" 无效":U" Invalid",counts[7]);
    *out=0;
    fit_label((Rect){layout.detail.x,row.y+row.height+28,layout.detail.width,20},line,MutedInk,12,true);
}
