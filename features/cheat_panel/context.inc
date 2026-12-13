/* The panel owns only a handle and presentation data. A map click is never a command. */
extern bool PanelIsDoor(uint32_t kind);
enum { ContextNone,ContextInmate,ContextStaff,ContextDoor,ContextShed,ContextDevice,
       ContextCrop,ContextTransformer,ContextFixture };
static Interaction *interactions(bool create) {
    if (!CheatCatalogState) return NULL;
    if (create && !CheatCatalogState->interaction) {
        const size_t bytes=sizeof(Interaction)+256*sizeof(LabelWidth);
        Interaction *s=CheatSearchAllocate(bytes);
        const bool cache=s!=NULL;
        if (!s)s=CheatSearchAllocate(sizeof(*s));
        if (!s)return NULL;
        for (uint32_t i=0;i<(cache?bytes:sizeof(*s));++i) ((Byte *)s)[i]=0;
        if(cache)s->widths=(LabelWidth *)(s+1);
        s->hover=UINT64_MAX;
        CheatCatalogState->interaction=s;
    }
    return CheatCatalogState->interaction;
}
/* Compare every code point. Dynamic counters and repeated stack addresses cannot
 * alias a cached width. Skip caching between draws when input routes measure text. */
static void begin_widths(void) {
    if(!catalog_ensure())return;
    Interaction *s=interactions(true);
    if(!s || !s->widths)return;
    const void *face=panel_typeface();
    int32_t w=READ(int32_t,Viewport,0x20),h=READ(int32_t,Viewport,0x24);
    if(s->font!=Font || s->typeface!=face || s->viewport_w!=w || s->viewport_h!=h) {
        for(uint32_t i=0;i<256;++i)s->widths[i].length=0;
        s->font=Font;s->typeface=face;s->viewport_w=w;s->viewport_h=h;
    }
    s->measuring=true;
}
static float cached_width(const WideText *text,float size) {
    Interaction *s=interactions(false);
    if(!s || !s->measuring || !s->widths || text->length>32)return MeasureNativeLabel(Font,text,size);
    uint32_t hash=(uint32_t)size*403u;
    for (uint32_t i=0;i<text->length;++i)hash=(hash^text->characters[i])*16777619u;
    LabelWidth *row=s->widths+((hash^(hash>>16))&255u);
    if(row->length==text->length && row->size==size) {
        uint32_t n=0;
        while(n<row->length && row->chars[n]==text->characters[n])++n;
        if(n==row->length)return row->width;
    }
    const float width=MeasureNativeLabel(Font,text,size);
    if(width>0) {
        row->length=(uint32_t)text->length;row->size=size;row->width=width;
        for(uint32_t i=0;i<text->length;++i)row->chars[i]=text->characters[i];
    }
    return width;
}
static bool owns_cancel_gesture(bool down,bool selecting) {
    Interaction *s=interactions(selecting);
    if(!s)return selecting;
    if(!down) {s->right_cancelled=false;return false;}
    if(selecting)s->right_cancelled=true;
    return s->right_cancelled;
}
static bool repeated_submission(uint32_t hit) {
    if (!CheatCatalogState || !CheatPanelState.open)return false;
    Interaction *s=interactions(true);
    if(!s)return false;
    const bool commits=hit==AddTen || hit==SubtractTen || hit==SuiteExecute || hit==SuiteDisable ||
        hit==ExtendedApply || hit==ExtendedRestore || hit==GroupApply || hit==GroupCancel ||
        hit==InmateFormApply || hit==ConfirmRelease || hit==5000 || hit==5001 ||
        (hit>=4070 && hit<=4072) || (hit>=ExtendedFundsHit && hit<ExtendedFundsAmount);
    if(!commits){if(hit!=Blocked)s->last_hit=0;return false;}
    const uint64_t now=panel_now();
    const uint32_t id=CheatCatalogState->selected;
    if(now && s->last_entry==id && s->last_hit && now-s->last_click<360 &&
       (s->last_hit==hit || ((s->last_hit==SuiteExecute||s->last_hit==SuiteDisable)&&
                             (hit==SuiteExecute||hit==SuiteDisable)))) return true;
    s->last_hit=hit; s->last_entry=id; s->last_click=now;
    return false;
}
static void draw_classic_title(Rect title,const uint32_t *name) {
    if (!CheatCatalogState)return;
    nav_text(title,name,catalog_short_title(CheatCatalogState->selected),Ink,17,true);
}
/* Only transient native input locks may schedule a retry. No queued write or
 * implicit Apply is possible. Preview requests are re-created for this row. */
static void preview_retry(bool busy) {
    Interaction *s=interactions(busy);
    if (!s)return;
    if(!busy){s->retry_after=0;s->retries=0;return;}
    if(s->retries<4){s->retry_after=panel_now()+250u*(1u+s->retries);++s->retries;}
}
static void refresh_on_resume(void) {
    Interaction *s=interactions(false);
    if (!s || !s->retry_after || panel_now()<s->retry_after || !Input[0x148])return;
    s->retry_after=0;
    if (CheatPanelState.outcome==SelectionBusy && catalog_detail_ready() && !search_active() &&
            !CheatAppearance.open && !CheatPanelSession.category_menu && CheatPanelState.action<=26 &&
            CheatPanelState.action==catalog_current_action() && is_inline_area(CheatPanelState.action))
        refresh_area_preview();
}
/* A native dialog or focus change ends the click. A later button-up must
 * not submit the action that was under the cursor before the interruption. */
static void interrupt_panel_click(bool left) {
    CheatPanelState.left=left;
    CheatPanelState.pressed=NoHit;
    if(!CheatCatalogState)return;
    clear_classic_confirm();
    CheatPanelState.release_confirm=false;
    if (CheatExtendedState && CheatExtendedState->confirmed)extended_clear_pending();
    if (CheatResearchUI && CheatResearchUI->confirm)CheatResearchUI->confirm=false;
    Interaction *s=interactions(false);
    if(s)s->right_cancelled=false;
}
static void reset_entry_transients(void) {
    preview_retry(false);
    clear_classic_confirm();
    personnel_blur(0);
    extended_clear_pending();
    CheatPanelState.release_confirm=false;
    CheatPanelSession.restore_selected=false;
    CheatPanelState.field=NumberIdle;
    CheatPanelState.outcome=NoOutcome;
    CheatPanelState.pressed=NoHit;
    Interaction *s=interactions(false);
    if (s) s->number_saved=false;
}
static const Byte *context_object(uint64_t h) {
    const Byte *w=CheatPanelState.world;
    if (!CheatValidTarget(h) || !w || w!=current_world() || Game[0xe4f] || Game[0x3b80]) return NULL;
    const uint32_t slot=(uint32_t)(h>>32);
    const int32_t count=READ(int32_t,w,0x44b4);
    if (count<1 || count>0x400000 || slot>=(uint32_t)count) return NULL;
    const Byte *present=READ(const Byte *,w,0x44c0);
    const Byte *const *objects=READ(const Byte *const *,w,0x44b8);
    const Byte *o=objects && present && present[slot]?objects[slot]:NULL;
    return o && READ(uint64_t,o,0x38)==h && !o[0x6c] && !o[0x70]?o:NULL;
}
static uint32_t related_kind(const Byte *object,uint32_t kind) {
    if (!object || CheatSearchDefinitionCount<=0 || kind>=(uint32_t)CheatSearchDefinitionCount || !CheatSearchDefinitions)
        return ContextNone;
    const uint32_t flags=READ(uint32_t,CheatSearchDefinitions+(size_t)kind*0x198,0x98);
    if (kind==0x6d) return ContextInmate;
    if ((flags&0x102)==0x102) return ContextStaff;
    if (object[0x1e8]!=1) return ContextNone;
    if (kind==0x179) return ContextShed;
    if (kind==395 || kind==427 || kind==428 || kind==419 || kind==420) return ContextDevice;
    if (kind-0x175u<=3 || kind-0x17au<=6 || kind-0x19eu<=4) return ContextCrop;
    if (READ(const void *,object,0)==CheatTransformerVtable) return ContextTransformer;
    if (PanelIsDoor(kind)) return ContextDoor;
    return (flags&2)?ContextNone:ContextFixture;
}
static void context_refresh(void) {
    if (!catalog_ensure())return;
    Interaction *s=interactions(false);
    if (!s)return;
    if (Game && Game[0x3b80] && CheatValidTarget(s->hover)) WaitForExtendedUpdate(Game);
    const Byte *object=context_object(s->hover);
    s->kind=object?READ(uint32_t,object,0x40):0;
    s->related=related_kind(object,s->kind);
    if (!object) s->hover=UINT64_MAX;
    if (CheatCatalogState->tab==NavContext) CheatCatalogState->cache_valid=false;
}
static void context_track(void *tool) {
    if (!tool || CheatPanelSession.awaiting_selection || extended_selecting() || !catalog_ensure())return;
    int32_t at[2];
    if ((CheatCatalogState->profile.flags&NavHideContext) || !extended_map_tile(tool,1,at))return;
    Interaction *s=interactions(true);
    if (!s)return;
    const uint64_t next=extended_hover(tool);
    if(next!=s->hover && CheatCatalogState->tab==NavContext && !CheatCatalogState->length) {
        reset_entry_transients();
        CheatCatalogState->choose_result=true;
    }
    s->hover=next;
    context_refresh();
}
static int32_t context_rank(uint32_t index) {
    const Interaction *s=interactions(false);
    if (!s || index>=COUNT(catalog_entries))return 0;
    const CatalogEntry *e=&catalog_entries[index];
    const uint32_t id=e->action;
    switch (s->related) {
    case ContextInmate:
        return id==17?6:id==14?5:id==50||id==51||id==52?4:
            (id==19&&!e->kind)||(id==48 && e->field==2)?3:0;
    case ContextStaff:return id==13?5:(id==19&&e->kind)?4:id==48&&e->field==2?3:0;
    case ContextDoor:return id==22?5:id==2?4:0;
    case ContextShed:return id==9?5:id==2?1:0;
    case ContextDevice:return id==10 && (s->kind==420?419:s->kind)==e->kind?6:id==2?2:id==4?1:0;
    case ContextCrop:return id==26?5:id==11?4:id==46||id==47?3:0;
    case ContextTransformer:return id>=40&&id<=43?5:id==2?3:0;
    case ContextFixture:return id==2?3:id==4?1:0;
    default:return 0;
    }
}
static const uint32_t *context_caption(void) {
    static const Caption items[]={
        {U"Click a map object",U"先点击地图物件"},{U"Prisoner",U"囚犯"},{U"Staff",U"员工"},
        {U"Door",U"门禁"},{U"Shed",U"小屋"},{U"Farm device",U"农业装置"},
        {U"Plant",U"植株"},{U"Transformer",U"变压器"},{U"Fixture",U"设施"}
    };
    const Interaction *s=interactions(false);
    return caption(&items[s && s->related<COUNT(items)?s->related:0]);
}
static void receipt_result(void) {
    Interaction *s=interactions(true);
    const uint32_t result=CheatPanelState.outcome,id=CheatPanelState.result_action;
    if (!s || !result || id>26)return;
    s->receipt=result;s->receipt_id=id;
    s->receipt_end=panel_now()+2400;
    uint32_t *out=s->receipt_text;
    if (result==FundsAdded || result==FundsRemoved) {
        copy_text(&out,result==FundsAdded?U"+10,000":U"−10,000");
        CheatBalance balance;
        if(read_cheat_balance(&balance) && balance.current>=0 && balance.current<4294967295.0f) {
            copy_text(&out,chinese()?U"   余额 ":U"   Balance ");
            copy_count(&out,(uint32_t)balance.current);
        }
    } else if (result==Invalid || result==SelectionBusy) copy_text(&out,chinese()?U"未执行，请检查目标和参数":U"Not applied. Check target and values");
    else if(result==ReviewSelection) copy_text(&out,chinese()?U"目标有变化，请重新核对":U"Targets changed. Review again");
    else if(result==Nothing) copy_text(&out,chinese()?U"没有可执行的更改":U"No eligible changes");
    else if(id) {
        const uint32_t *name=catalog_title(id,caption(&actions[id-1].title));
        for (uint32_t j=0;j<54 && name[j];++j)*out++=name[j];
        copy_text(&out,U"  ·  ");
        if (result==Disabled) copy_text(&out,chinese()?U"已关闭":U"Off");
        else if (result==Enabled) copy_text(&out,chinese()?U"已开启":U"On");
        else if (id==6 || id==23 || id==24 || id==25) copy_text(&out,chinese()?U"已执行":U"Done");
        else {
            copy_text(&out,id==10?(chinese()?U"已启动 ":U"Started "):(chinese()?U"已处理 ":U"Processed "));
            copy_count(&out,CheatPanelState.result);
        }
    }
    *out=0;
}
static void draw_receipt(Rect entry) {
    Interaction *s=interactions(false);
    if (!s || !s->receipt_end || !s->receipt_text[0])return;
    const uint64_t now=panel_now();
    if(now>=s->receipt_end) {s->receipt_end=0;return;}
    const int32_t w=READ(int32_t,Viewport,0x20), h=READ(int32_t,Viewport,0x24);
    const int32_t width=w>450?424:w-16;
    Rect box={(w-width)/2,8,width,27};
    if(CheatPanelState.open) {
        const Rect panel=suite_layout(entry).panel;
        if(panel.y>=38) box.y=panel.y-33;
        else if(panel.y+panel.height+34<=h) box.y=panel.y+panel.height+5;
        else return;
    }
    if (entry.y<box.y+box.height && entry.y+entry.height>box.y && entry.x<box.x+box.width && entry.x+entry.width>box.x)
        return;
    uint32_t tint=(s->receipt==Invalid || s->receipt==SelectionBusy || s->receipt==ReviewSelection)?WarningInk:
        s->receipt==Nothing?MutedInk:GoodInk;
    const uint32_t left=(uint32_t)(s->receipt_end-now);
    const int32_t bar=(int32_t)((left>2400?2400:left)*width/2400);
    quad(box,0xed29262a);quad((Rect){box.x,box.y+25,bar,2},tint);
    box.height-=2;box.x+=6;box.width-=12;fit_label(box,s->receipt_text,tint,13,false);
}
static void preview_box(const int32_t bounds[4],uint32_t ink,bool marker) {
    const Byte *tool=CheatPanelState.map_tool;
    if (!tool || !Viewport || !Font)return;
    const float scale=READ(float,tool,0x2c), cx=READ(float,tool,0x24), cy=READ(float,tool,0x28);
    if (!(scale>0.0001f && scale<100 && cx==cx && cy==cy))return;
    const int32_t w=READ(int32_t,Viewport,0x20),h=READ(int32_t,Viewport,0x24);
    const float ox=(float)w*0.5f-cx/scale,oy=(float)h*0.5f-cy/scale;
    int32_t x=extended_clip(ox+bounds[0]/scale,w),y=extended_clip(oy+bounds[1]/scale,h);
    int32_t dx=extended_clip(ox+((float)bounds[2]+1)/scale,w)-x,dy=extended_clip(oy+((float)bounds[3]+1)/scale,h)-y;
    if (dx<=0 || dy<=0)return;
    if(marker && dx<=6 && dy<=6) {quad((Rect){x,y,3,3},ink);return;}
    if(dx<3 || dy<3)return;
    const uint32_t alpha=(panel_now()/350)%2?0x30000000:0x1b000000;
    quad((Rect){x,y,dx,dy},(ink&0xffffffu)|alpha);
    quad((Rect){x,y,dx,2},ink);quad((Rect){x,y+dy-2,dx,2},ink);
    quad((Rect){x,y,2,dy},ink);quad((Rect){x+dx-2,y,2,dy},ink);
}
static void highlight_handle(uint64_t h,uint32_t ink) {
    const Byte *o=context_object(h);
    if (!o)return;
    const float x=READ(float,o,0x48),y=READ(float,o,0x4c);
    if (!(x>=0 && x<32768 && y>=0 && y<32768))return;
    const int32_t b[4]={(int32_t)x,(int32_t)y,(int32_t)x,(int32_t)y};
    preview_box(b,ink,true);
}
extern float CheatFarmDeviceRadius(uint32_t kind);
static void preview_irrigation(void) {
    CheatSelectionSnapshot point;
    if (!CheatCatalogState->farm_valid || !CheatCatalogState->farm_counts[0] ||
        !CheatAreaExportSelection(10,&point) || !(point.valid&1)) return;
    const Byte *o=context_object(point.target);
    if(!o || READ(uint32_t,o,0x40)!=395 || o[0x1e8]!=1) return;
    const Byte *w=CheatPanelState.world;
    const int32_t width=READ(int32_t,w,0x60), height=READ(int32_t,w,0x64);
    const float x=READ(float,o,0x48),y=READ(float,o,0x4c);
    const float radius=CheatFarmDeviceRadius(395);
    if(!(radius>=1 && radius<=20 && x>=0 && x<width && y>=0 && y<height))return;
    /* Match sprinkler_has_work's inclusive start and strict upper bound. */
    const int32_t end_x=(int32_t)(x+radius),end_y=(int32_t)(y+radius);
    int32_t b[4]={(int32_t)x-(int32_t)radius,(int32_t)y-(int32_t)radius,
                  end_x-(end_x==x+radius),end_y-(end_y==y+radius)};
    if(b[0]<0)b[0]=0;
    if(b[1]<0)b[1]=0;
    if(b[2]>=width)b[2]=width-1;
    if(b[3]>=height)b[3]=height-1;
    preview_box(b,CheatCatalogState->farm_counts[1]?AccentInk:WarningInk,false);
}
static void draw_map_context(void) {
    if (!CheatPanelState.open || !catalog_detail_ready() || !CheatPanelState.map_tool ||
        CheatAppearance.open || CheatPanelSession.category_menu || search_active() || CheatPanelState.release_confirm)return;
    const Interaction *s=interactions(false);
    if (s && CheatCatalogState->tab==NavContext && !CheatCatalogState->length && s->related)
        highlight_handle(s->hover,AccentInk);
    const uint32_t id=catalog_current_action();
    if (!id)return;
    int32_t b[4];uint64_t h=UINT64_MAX;
    if (id==6 && CheatPanelState.world) {
        const uint32_t side=make_request(6).kind;
        const Byte *w=CheatPanelState.world;
        const int32_t width=READ(int32_t,w,0x60),height=READ(int32_t,w,0x64);
        const int32_t delta=READ(int32_t,w,side<=2?0x70:0x74)/2;
        if (delta<=0 || delta>32768 || width>32768 || height>32768)return;
        const int32_t land[4]={side==1?-delta:side==2?width:0,side==3?-delta:side==4?height:0,
             side==1?-1:side==2?width+delta-1:width-1,side==3?-1:side==4?height+delta-1:height-1};
        preview_box(land,AccentInk,false);
    } else if (id==13 || id==14 || id==19 || id==17 || (id>=50 && id<=52) || (id==48 && catalog_current_field(48)==2)) {
        const uint32_t slot=personnel_ui_selection_slot();
        uint64_t handles[32];
        const int32_t count=CheatSelectedPeople(slot,handles,COUNT(handles));
        for (int32_t i=0;i<count && i<32;++i)highlight_handle(handles[i],GoodInk);
    } else if (id<=26 && is_inline_area(id) && CheatPanelState.scope!=WholeScope &&
               CheatAreaSelectionBounds(id,CheatPanelState.scope,b)) {
        if(id==10 && CheatPanelState.scope==PointScope)preview_irrigation();
        preview_box(b,CheatPanelSession.inline_preview && CheatAreaCount()?GoodInk:WarningInk,false);
    } else if (id==43 && CheatExtendedState) {
        highlight_handle(ext_draft(43)->sender,AccentInk);highlight_handle(ext_draft(43)->receiver,GoodInk);
    } else if (id>=ExtendedFirst && extended_bounds(b,&h)) {
        preview_box(b,CheatExtendedState->matched>0?GoodInk:WarningInk,false);
    }
}
