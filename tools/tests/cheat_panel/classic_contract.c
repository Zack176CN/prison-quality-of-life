/* The actual panel dispatch, construction, weather, farm and inventory code is linked.
   The viewport, object table, area service and engine callbacks are simulated. */
#include "detail_contract.c"
#define F(T,p,k) (*(T *)((Byte *)(p)+(k)))
enum { ShedKind=377, Compost=372, Fertilizer=426, CropSeed=373, FruitSeed=378,
       Collector=419, AdvCollector=420, Sprinkler=395, Scythe=428, Harvester=427 };
static Byte map[0x5100], room[0x100], defs[480][0x198], buildings[10][0x410], table[0x180];
static Byte *objects[10], present[10], cargo[0x280], weather_instance[64];
static void *weather_methods[20];
static uint32_t weather_kind, weather_changes, preview_calls;
static uint64_t door_pool[8192];
uint64_t CheatEnvironmentState[10];
static bool real_doors, fail_door;
static unsigned chosen, scope_id, preview_count, area_writes, write_calls, read_calls, device_runs, wrong_target;
static int forced_read, forced_write, preview_rc, apply_rc;
static bool deliveries, wet, collector_full, door_active, can_insert, skip_write;
static unsigned spawned, placed, last_kind, last_units, removed;
static uint64_t map_target;
static int32_t rectangle[4];
static CheatRequest last_write, last_read, last_preview;
const Byte *const ObjectDefinitions=defs[0], *const CheatSearchDefinitions=defs[0];
const int32_t ObjectDefinitionCount=480, CheatSearchDefinitionCount=480;
const Byte NativeShedCapacityHook[]={0};
const Byte CheatTransformerVtable[]={0};
uint64_t CheatConstructionSettings[8], CheatCropProtection[36];
Byte *CheatForcedSprinkler;
int32_t CheatConstruction(const CheatRequest *), CheatLogistics(const CheatRequest *), CheatEnvironment(const CheatRequest *);
void *CopyCheatConstructionPlan(Byte *destination,const Byte *preview);
bool CheatBatchLogistics(const CheatRequest *,uint32_t,CheatBatchResult *);
void *CopyConstructionPlan(void *destination,const void *preview) {
    for(unsigned i=0;i<64;i++) ((Byte*)destination)[i]=((const Byte*)preview)[i];
    return destination;
}
static void create_actor(unsigned i,unsigned kind) {
    objects[i]=buildings[i]; present[i]=1;
    F(Byte *,objects[i],0)=table;
    F(uint64_t,objects[i],0x38)=((uint64_t)i<<32)|17;
    F(uint32_t,objects[i],0x40)=kind;
    F(float,objects[i],0x48)=4;
    F(float,objects[i],0x4c)=4;
    objects[i][0x1e8]=1; objects[i][0x239]=1;
    F(float,objects[i],0x254)=-1.0f;
}
Byte *ResolveObject(Byte *w,const uint64_t *id) {
    unsigned slot=(uint32_t)(*id>>32);
    if(slot<COUNT(objects) && present[slot] && F(uint64_t,objects[slot],0x38)==*id)return objects[slot];
    if(slot==30 && *id==F(uint64_t,cargo,0x38))return cargo;
    return NULL;
}
Byte *FindRoomAtTile(Byte *w,int32_t x,int32_t y) {return deliveries && x==3 && y==5?room:NULL;}
Byte *SpawnSupplyCrate(void *ctx,float x,float y,uint32_t kind,int32_t units) {
    ++spawned;last_kind=kind;last_units=units;
    if(!((x==3&&y==5)||(x==4&&y==4))) ++wrong_target;
    F(uint64_t,cargo,0x38)=(30ull<<32)|spawned;
    F(uint32_t,cargo,0x40)=2;
    F(uint32_t,cargo,0x238)=kind;F(int32_t,cargo,0x23c)=units;
    return cargo;
}
void RemoveSupplyCrate(Byte *w,const uint64_t *id) { ++removed; }
static int32_t find_slot(Byte *shed,uint32_t kind,uint32_t quality,uint32_t units,uint32_t start,int32_t slot) {
    if(shed==objects[3])return -1;
    return units<=5000?3:-1;
}
bool PutShedStack(Byte *shed,const uint64_t *cargo_id,int32_t slot) {
    if(!can_insert || slot!=3 || shed!=objects[0] || *cargo_id!=F(uint64_t,cargo,0x38)) return false;
    ++placed; return true;
}
bool CanSprinklerWater(Byte *w,const Byte *o) { return wet; }
bool NativeCollectorFull(const Byte *o,uint32_t kind) { return collector_full; }
static void update_device(Byte *o,float delta) {
    const unsigned kind=F(uint32_t,o,0x40);
    if(kind==Sprinkler && CheatForcedSprinkler==o)o[0x250]=1;
    else if(kind==Collector || kind==AdvCollector) F(float,o,0x254)=1;
    else ++wrong_target;
    ++device_runs;
}
bool PanelIsDoor(uint32_t kind){return kind==50;}
bool IsDoorKind(uint32_t kind){return kind==50;}
void *AllocateNative(uint64_t bytes){return bytes<=sizeof(door_pool)?door_pool:NULL;}
void CheatNativeFootprint(const Byte *o,float *left,float *top,float *w,float *h) {
    *left=F(float,o,0x48);*top=F(float,o,0x4c);*w=*h=1;
}
bool DoorAction(Byte *context,int32_t action,const uint64_t *handle) {
    Byte *door=ResolveObject(map,handle);
    if(!door || action<16 || action>17 || fail_door)return false;
    unsigned mode=action-15;
    F(uint32_t,door,0x27c)=F(uint32_t,door,0x27c)==mode?0:mode;
    return true;
}
static uint32_t old_weather(Byte *w){return weather_kind;}
static bool apply_weather(Byte *w,uint32_t next){return w==weather_instance && next<9;}
void OnWeatherChanged(Byte *w,uint32_t prior,uint32_t next) {
    if(w!=map+0x3598 || prior!=weather_kind)++wrong_target;
    weather_kind=next;++weather_changes;
}
bool CheatAreaHasSelection(uint32_t id,uint32_t scope){return id==chosen && scope==scope_id;}
bool CheatAreaSelectionBounds(uint32_t id,uint32_t scope,int32_t bounds[4]) {
    if(!CheatAreaHasSelection(id,scope))return false;
    for(unsigned i=0;i<4;++i)bounds[i]=rectangle[i];
    return true;
}
bool CheatAreaExportSelection(uint32_t id,CheatSelectionSnapshot *s) {
    if(id!=chosen)return false;
    *s=(CheatSelectionSnapshot){.target=map_target,.valid=1};
    return true;
}
uint32_t CheatAreaCount(void) { return preview_count; }
bool CheatAreaScopeAvailable(uint32_t id,uint32_t scope) {return scope>=1&&scope<=3;}
int32_t CheatAreaPreviewSaved(const CheatRequest *r,uint32_t scope) {
    ++preview_calls;
    last_preview=*r; return preview_rc<0?preview_rc:(int32_t)preview_count;
}
int32_t CheatAreaApplySaved(const CheatRequest *r,uint32_t scope) {
    ++area_writes; last_write=*r;
    if(!CheatAreaHasSelection(r->id,scope)) ++wrong_target;
    return apply_rc;
}
int32_t RunCheat(const CheatRequest *q) {
    if(q->mode==CheatRead) {
        last_read=*q; ++read_calls;
        if(forced_read<0)return -1;
    } else if(q->mode!=CheatPreview) {
        ++write_calls;last_write=*q;
        if(forced_write<0)return -1;
        if(skip_write)return 1;
    }
    if(q->id==3 || q->id==4 || q->id==5)return CheatConstruction(q);
    if(q->id==8 || q->id==9 || q->id==10 || q->id==11)return CheatLogistics(q);
    if((q->id==22 && real_doors) || q->id==23 || q->id==20 || q->id==21)return CheatEnvironment(q);
    if(q->id==22) {
        if(q->mode==CheatRead)return door_active;
        if(q->mode==CheatDisable && door_active) {door_active=false;return 1;}
        return -1;
    }
    if(q->id==24 && q->mode==CheatRead && q->kind==1)return 5;
    if(q->mode==CheatRead)return 0;
    return 1;
}
static unsigned locate(unsigned id,unsigned kind,unsigned flag) {
    for(unsigned i=0;i<COUNT(catalog_entries);i++) {
        const CatalogEntry *e=&catalog_entries[i];
        if(e->action==id && e->kind==kind && (!flag || (e->flags&flag)))return i;
    }
    return UINT32_MAX;
}
static void choose(unsigned id,unsigned kind,unsigned flag) {
    catalog.selected=locate(id,kind,flag);
    CheatPanelState.action=id;
    CheatPanelState.quantity=1;
    CheatPanelState.option=id==9?(kind?kind:CropSeed):0;
    CheatPanelState.variant=0;
    CheatPanelState.scope=RectangleScope;
    CheatPanelState.outcome=NoOutcome;
    CheatPanelState.field=NumberIdle;
    CheatPanelSession.inline_preview=false;
    clear_classic_confirm();
}
static void allow_next(void) {
    Interaction *s=interactions(true);
    s->last_at=panel_now()-400;
}
static void select_range(uint32_t scope) {
    chosen=CheatPanelState.action;
    scope_id=CheatPanelState.scope=scope;
    refresh_area_preview();
}
static void reset_classic(void) {
    interaction_fixture=true;
    CheatPanelState=(CheatPanelStateValue){.open=true,.world=map};
    CheatPanelSession=(PanelSession){0};
    CheatAppearance.loaded=CheatDock.loaded=true;
    CheatAppearance.current=default_appearance;
    F(int32_t,viewport_bytes,0x20)=800;
    F(int32_t,viewport_bytes,0x24)=600;
    F(Byte *,dummy_game,0x198)=map;
    F(Byte *,dummy_game,0xf78)=map;
    F(Byte *,map,0x48e8)=map;F(int32_t,map,0x60)=F(int32_t,map,0x64)=16;
    F(int32_t,map,0x44b4)=COUNT(objects);
    F(Byte **,map,0x44b8)=objects; F(Byte *,map,0x44c0)=present;
    F(uint32_t,room,0x38)=12;F(void *,table,0x70)=find_slot;F(void *,table,0x18)=update_device;
    for(unsigned i=0;i<COUNT(objects);++i) {
        present[i]=0;
        for(unsigned j=0;j<sizeof(buildings[i]);++j)buildings[i][j]=0;
    }
    for(unsigned i=0;i<COUNT(CheatCropProtection);++i)CheatCropProtection[i]=0;
    for(unsigned i=0;i<COUNT(CheatConstructionSettings);++i)CheatConstructionSettings[i]=0;
    deliveries=wet=can_insert=true;
    collector_full=door_active=skip_write=false;
    chosen=scope_id=area_writes=write_calls=read_calls=wrong_target=device_runs=0;
    forced_read=forced_write=preview_rc=0;preview_count=apply_rc=1;
    for(unsigned i=0;i<COUNT(CheatEnvironmentState);++i)CheatEnvironmentState[i]=0;
    weather_kind=weather_changes=preview_calls=0;
    real_doors=fail_door=false;
    F(Byte *,map,0x3598)=weather_instance;F(uint32_t,map,0x4638)=1;
    F(void **,weather_instance,0)=weather_methods;
    weather_methods[8]=old_weather;weather_methods[18]=apply_weather;
    spawned=placed=last_kind=last_units=removed=0;
    map_target=17;
    rectangle[0]=2;rectangle[1]=3;rectangle[2]=7;rectangle[3]=9;
    catalog.choose_result=false;catalog.tab=0;catalog.length=0;catalog.query_focus=false;
    *interactions(true)=(Interaction){.hover=UINT64_MAX};
}

static int switches(void) {
    choose(3,0,0);
    VERIFY(classic_footer(3,classic_read(3)).first==SuiteExecute);
    suite_activate(SuiteExecute);
    VERIFY(write_calls==1 && last_write.mode==CheatEnable && classic_read(3)==1 && CheatPanelState.outcome==Enabled);
    Byte order[64]={0}, plan[64]={0};
    F(int32_t,order,0)=3;F(int32_t,order,0x2c)=-200;
    CopyCheatConstructionPlan(plan,order);
    VERIFY(F(int32_t,plan,0x2c)==0 && F(int32_t,order,0x2c)==-200);
    F(int32_t,order,0)=5;F(int32_t,order,4)=Fertilizer;
    CopyCheatConstructionPlan(plan,order);VERIFY(F(int32_t,plan,0x2c)==-200);
    suite_activate(SuiteDisable);
    VERIFY(!classic_read(3) && CheatPanelState.outcome==Disabled);
    F(int32_t,order,0)=3;CopyCheatConstructionPlan(plan,order);VERIFY(F(int32_t,plan,0x2c)==-200);
    choose(4,1,0); suite_activate(SuiteExecute);
    VERIFY(classic_read(4)==1 && !read_cheat(4,2,0,0));
    choose(4,2,0); suite_activate(SuiteExecute);
    VERIFY(classic_read(4)==1 && read_cheat(4,1,0,0)==1);
    suite_activate(SuiteDisable);
    VERIFY(!classic_read(4) && read_cheat(4,1,0,0)==1);
    choose(4,1,0); suite_activate(SuiteDisable); VERIFY(!classic_read(4));
    choose(5,0,0); suite_activate(SuiteExecute); VERIFY(classic_read(5)==1);
    suite_activate(SuiteDisable); VERIFY(!classic_read(5));
    return 0;
}
static int failures(void) {
    choose(3,0,0);
    forced_read=-1;
    VERIFY(classic_footer(3,classic_read(3)).first==Blocked);
    suite_activate(SuiteExecute);VERIFY(!write_calls);
    forced_read=0;forced_write=-1;suite_activate(SuiteExecute);
    VERIFY(write_calls==1 && CheatPanelState.outcome==Invalid && !classic_read(3));
    allow_next();forced_write=0;skip_write=true;suite_activate(SuiteExecute);
    VERIFY(write_calls==2 && CheatPanelState.outcome==Invalid && !classic_read(3));
    allow_next();skip_write=false;suite_activate(SuiteExecute);
    VERIFY(classic_read(3)==1 && CheatPanelState.outcome==Enabled);
    skip_write=true;suite_activate(SuiteDisable);
    VERIFY(classic_read(3)==1 && CheatPanelState.outcome==Invalid);
    return 0;
}
static int guards(void) {
    choose(1,0,0);
    VERIFY(classic_problem(1)!=NULL && classic_footer(1,0).first==Blocked);
    suite_activate(SuiteExecute);VERIFY(!area_writes);
    preview_count=0;select_range(RectangleScope);
    VERIFY(classic_problem(1)!=NULL);suite_activate(SuiteExecute);VERIFY(!area_writes);
    preview_count=2; preview_rc=-1;refresh_area_preview();
    VERIFY(classic_problem(1)!=NULL);suite_activate(SuiteExecute);VERIFY(!area_writes);
    preview_rc=0;refresh_area_preview();VERIFY(!classic_problem(1));
    apply_rc=-2;suite_activate(SuiteExecute);
    VERIFY(area_writes==1 && CheatPanelState.outcome==ReviewSelection);
    allow_next();apply_rc=-3;suite_activate(SuiteExecute);
    VERIFY(area_writes==2 && CheatPanelState.outcome==SelectionBusy);
    choose(15,0,0);CheatPanelState.option=0x68;select_range(PointScope);
    CheatPanelState.quantity=101;VERIFY(classic_problem(15)!=NULL);
    CheatPanelState.quantity=0;VERIFY(classic_problem(15)!=NULL);
    CheatPanelState.quantity=100;VERIFY(!classic_problem(15) && needs_confirmation(15));
    choose(16,0,0);CheatPanelState.quantity=101;VERIFY(classic_problem(16)!=NULL);
    choose(22,0,0);select_range(PointScope);CheatPanelState.option=4;VERIFY(classic_problem(22)!=NULL);
    return 0;
}
static int undo(void) {
    choose(22,0,0); door_active=true;select_range(PointScope);
    VERIFY(classic_footer(22,classic_read(22)).second==SuiteDisable);
    suite_activate(SuiteDisable);
    VERIFY(!door_active && !area_writes && CheatPanelState.outcome==Disabled && last_write.target==17);
    door_active=true;map_target=UINT64_MAX; suite_activate(SuiteDisable);
    VERIFY(door_active && write_calls==1);
    select_range(RectangleScope);suite_activate(SuiteDisable);
    VERIFY(!door_active && !area_writes && last_write.target==UINT64_MAX && last_write.left==2 &&
           last_write.top==3 && last_write.right==7 && last_write.bottom==9);
    CheatPanelState.option=2; VERIFY(!classic_footer(22,1).split && make_request(22).kind==4 && make_request(22).mode==CheatApply);
    CheatPanelState.option=3; VERIFY(!classic_footer(22,1).split && make_request(22).kind==3);
    choose(11,0,0);select_range(RectangleScope);
    CheatRequest first={11,CheatEnable,0,0,2,3,7,9,UINT64_MAX},second={11,CheatEnable,0,0,8,8,10,10,UINT64_MAX};
    VERIFY(CheatLogistics(&first)==1 && CheatLogistics(&second)==1 && classic_read(11)==1);
    VERIFY(classic_footer(11,1).first==Blocked && classic_footer(11,1).second==SuiteDisable);
    suite_activate(SuiteExecute);VERIFY(!area_writes && classic_read(11)==1);
    preview_count=0;suite_activate(SuiteDisable);
    first.mode=second.mode=CheatRead;
    VERIFY(CheatLogistics(&first)==0 && CheatLogistics(&second)==1 && !area_writes && CheatPanelState.outcome==Disabled);
    return 0;
}
static int confirmation(void) {
    choose(6,0,0);
    for(unsigned i=0;i<4;++i){CheatPanelState.variant=i;VERIFY(make_request(6).kind==directions[i].value);}
    CheatPanelState.variant=4;VERIFY(classic_problem(6)!=NULL);CheatPanelState.variant=0;
    suite_activate(SuiteExecute);
    VERIFY(classic_confirming(6) && !write_calls && classic_footer(6,0).second==ClassicCancel);
    CheatPanelState.left=true;CheatPanelState.pressed=SuiteExecute;
    interrupt_panel_click(false);
    VERIFY(!classic_confirming(6) && !CheatPanelState.left && CheatPanelState.pressed==NoHit && !write_calls);
    suite_activate(SuiteExecute);VERIFY(classic_confirming(6) && !write_calls);
    suite_activate(ClassicCancel);VERIFY(!classic_confirming(6) && !write_calls && CheatPanelState.outcome==Cancelled);
    suite_activate(SuiteExecute); F(int32_t,map,0x60)++;
    VERIFY(!classic_confirming(6));suite_activate(SuiteExecute);VERIFY(!write_calls && classic_confirming(6));
    interactions(false)->confirm_deadline=panel_now()-1;VERIFY(!classic_confirming(6));
    suite_activate(SuiteExecute);inject_key(0x1b,1);VERIFY(suite_keys());inject_key(0x1b,0);
    VERIFY(!classic_confirming(6) && !write_calls);
    choose(24,0,32); VERIFY(classic_problem(24)!=NULL);
    CheatPanelState.option=6;VERIFY(classic_problem(24)!=NULL);
    CheatPanelState.option=2;suite_activate(SuiteExecute);VERIFY(classic_confirming(24) && !write_calls);
    CheatPanelState.option=3; suite_activate(SuiteExecute);VERIFY(!write_calls && classic_confirming(24));
    suite_activate(SuiteExecute);VERIFY(write_calls==1 && last_write.kind==3 && last_write.mode==CheatApply);
    choose(16,0,0);CheatPanelState.quantity=49;VERIFY(!needs_confirmation(16));
    CheatPanelState.quantity=50; suite_activate(SuiteExecute);VERIFY(classic_confirming(16) && write_calls==1);
    suite_activate(ClassicCancel);VERIFY(write_calls==1);
    for(unsigned i=0;i<3;++i){
        unsigned id=i==0?1:i==1?12:26;
        choose(id,id==12?13:0,0);select_range(WholeScope);
        suite_activate(SuiteExecute);VERIFY(!area_writes && classic_confirming(id));
        suite_activate(ClassicCancel);VERIFY(!area_writes && !classic_confirming(id));
    }
    return 0;
}
static int replay(void) {
    choose(16,0,0); CheatPanelState.quantity=2;
    suite_activate(SuiteExecute);suite_activate(SuiteExecute);
    VERIFY(write_calls==1 && last_write.amount==2);
    allow_next();suite_activate(SuiteExecute);VERIFY(write_calls==2);
    choose(12,30,0);select_range(WholeScope);
    suite_activate(SuiteExecute);suite_activate(SuiteExecute);
    VERIFY(area_writes==1 && last_write.kind==30);
    suite_activate(SuiteExecute);suite_activate(SuiteExecute); VERIFY(area_writes==1);
    return 0;
}
static int time_edit(void) {
    choose(25,0,0);
    SuiteLayout l=suite_layout(entry_box());
    const Rect box=suite_field_value(l,field_row(l,1),FieldNumber);
    const unsigned bad[]={1260,2360,2400,99999};
    for(unsigned i=0;i<COUNT(bad);++i){
        CheatPanelState.quantity=bad[i];VERIFY(classic_problem(25)!=NULL);
        suite_activate(SuiteExecute);VERIFY(!write_calls);
    }
    CheatPanelState.quantity=759;
    VERIFY(classic_wheel(l,cx(box),cy(box),1) && CheatPanelState.quantity==800);
    VERIFY(classic_wheel(l,cx(box),cy(box),-1) && CheatPanelState.quantity==759);
    CheatPanelState.quantity=0;VERIFY(classic_wheel(l,cx(box),cy(box),-1) && !CheatPanelState.quantity);
    CheatPanelState.quantity=2359;VERIFY(classic_wheel(l,cx(box),cy(box),1) && CheatPanelState.quantity==2359);
    CheatPanelState.quantity=830; suite_activate(SetNumber);
    inject_key('9',1);VERIFY(suite_keys());inject_key('9',0);
    VERIFY(CheatPanelState.quantity==9 && CheatPanelState.field==NumberEditing);
    inject_key(0x1b,1);VERIFY(suite_keys());inject_key(0x1b,0);
    VERIFY(CheatPanelState.quantity==830 && CheatPanelState.field==NumberIdle && !write_calls);
    suite_activate(SuiteExecute);VERIFY(write_calls==1 && last_write.amount==510 && !last_write.kind);
    CheatPanelState.option=1;VERIFY(!classic_wheel(l,cx(box),cy(box),1) && make_request(25).kind==1);
    return 0;
}
static Byte territory_rooms[4][0x100];
Byte *FindNativeRoom(Byte *w,const uint64_t *id) {
    return w==map && *id>>32<4 && (uint32_t)*id==7 ? territory_rooms[*id>>32]:NULL;
}
uint16_t StockTileTemperature(Byte *m,int32_t x,int32_t y) {return m==map+0x3520?x+y:UINT16_MAX;}
static int weather_link(void) {
    choose(23,0,64);suite_activate(SuiteExecute);
    VERIFY(classic_switch(23) && classic_read(23)==1);
    choose(23,0,32);VERIFY(!classic_switch(23) && make_request(23).kind==1);
    CheatPanelState.option=9;VERIFY(classic_problem(23)!=NULL);
    CheatPanelState.option=1;suite_activate(SuiteExecute);
    VERIFY(last_write.kind==2 && last_write.mode==CheatApply && read_cheat(23,0,0,0)==1);
    VERIFY(weather_kind==1 && weather_changes==1 && !wrong_target);
    forced_read=-1;allow_next();const unsigned n=write_calls;suite_activate(SuiteExecute);
    VERIFY(n==write_calls && CheatPanelState.outcome==Invalid);
    forced_read=0;choose(23,0,64);suite_activate(SuiteDisable);VERIFY(!read_cheat(23,0,0,0));
    choose(23,0,32);suite_activate(SuiteExecute);
    VERIFY(!read_cheat(23,0,0,0) && last_write.kind==1 && !last_write.flags);
    VERIFY(weather_kind==0 && weather_changes==2 && !wrong_target);
    map[0x45fb]=1;F(int32_t,map,0x3520)=16;F(int32_t,map,0x3524)=16;
    CheatRequest zone={80,CheatRead,0,UINT32_MAX,2,4,6,8,UINT64_MAX};
    VERIFY(CheatEnvironment(&zone)==10);
    zone.amount=0;VERIFY(CheatEnvironment(&zone)==-1);
    zone.mode=CheatApply; zone.amount=21; VERIFY(CheatEnvironment(&zone)>0);
    zone.mode=CheatRead;zone.amount=UINT32_MAX; VERIFY(CheatEnvironment(&zone)==21);
    zone.left=zone.right=4;zone.top=zone.bottom=6;zone.mode=CheatApply;zone.amount=0;VERIFY(CheatEnvironment(&zone)>0);
    zone=(CheatRequest){80,CheatRead,0,UINT32_MAX,2,4,6,8,UINT64_MAX};
    VERIFY(CheatEnvironment(&zone)==0);zone.amount=0;VERIFY(CheatEnvironment(&zone)==21);
    zone=(CheatRequest){80,CheatRead,0,UINT32_MAX,-1,-1,-1,-1,UINT64_MAX}; VERIFY(CheatEnvironment(&zone)==14);
    map[0x45fb]=0;VERIFY(CheatEnvironment(&zone)<0);
    drafts.preview=true;drafts.matched=1;drafts.awaiting=0;drafts.status_extra=drafts.sample_minute=-1;
    F(double,map,0x80)=501.75;backend[80][0]=22;
    capture_scope_sample(&drafts,zone); VERIFY(has_scope_sample(&drafts) && drafts.status_extra==22 && drafts.sample_minute==501);
    drafts.awaiting=1;VERIFY(!has_scope_sample(&drafts));drafts.awaiting=0;
    drafts.status_extra=drafts.sample_minute=-1;
    zone.id=112;zone.kind=5;zone.flags=0;backend[112][5]=2;
    capture_scope_sample(&drafts,zone); VERIFY(!has_scope_sample(&drafts));
    zone.flags=3;capture_scope_sample(&drafts,zone); VERIFY(has_scope_sample(&drafts) && drafts.status_extra==0);
    drafts.status_extra=drafts.sample_minute=-1;
    CheatPanelState.world=NULL;capture_scope_sample(&drafts,zone);VERIFY(!has_scope_sample(&drafts));CheatPanelState.world=map;
    Byte records[4][0x90]={0},present_rooms[4]={1,1,1,1};
    F(unsigned,map,0x4644)=1; F(int,map,0x449c)=F(int,map,0x11d4)=4;
    F(Byte*,map,0x11d8)=records[0]; F(Byte*,map,0x11e0)=present_rooms;
    for(unsigned i=0;i<4;i++){
        F(uint64_t,territory_rooms[i],0x30)=F(uint64_t,records[i],0)=((uint64_t)i<<32)|7;
        F(unsigned,records[i],0x1c)=i?i+1:1; F(unsigned,territory_rooms[i],0x38)=10+i;
    }
    CheatRequest land={133,CheatPreview,1,0,-1,-1,-1,-1,UINT64_MAX};
    VERIFY(CheatLogistics(&land)==3);
    land.mode=CheatRead;land.amount=UINT32_MAX;
    VERIFY(CheatLogistics(&land)==(1<<12)+11);
    land.hours=1; VERIFY(CheatLogistics(&land)==(2<<12)+(2<<9)+12);
    land.hours=2; VERIFY(CheatLogistics(&land)==(3<<12)+(1<<9)+13);
    land.flags=1; const int stamp=CheatLogistics(&land);
    F(unsigned,records[3],0x1c)=2; VERIFY(CheatLogistics(&land)!=stamp);
    land.flags=0; F(uint64_t,territory_rooms[3],0x30)=8; VERIFY(CheatLogistics(&land)<0);
    land.mode=CheatPreview;land.kind=5;land.amount=0;VERIFY(CheatLogistics(&land)==2);
    F(int,map,0x449c)=F(int,map,0x11d4)=0;F(unsigned,map,0x4644)=0;
    return 0;
}

static int items(void) {
    choose(8,0,0);
    F(int32_t,defs[45],0x5c)=10;
    F(int32_t,defs[46],0x5c)=1; defs[46][0x98]=1;
    F(int32_t,defs[47],0x5c)=1; defs[47][0x98]=2;
    F(int32_t,defs[0x13c],0x5c)=5;
    CheatPanelState.quantity=5000;CheatPanelState.option=45;
    deliveries=false;refresh_area_preview();VERIFY(classic_problem(8)!=NULL);
    deliveries=true;refresh_area_preview();VERIFY(!classic_problem(8));
    VERIFY(catalog.farm_counts[3]==500 && catalog.farm_counts[1]==3 && catalog.farm_counts[2]==5);
    suite_activate(SuiteExecute);VERIFY(spawned==500 && last_units==10 && last_kind==45 && CheatPanelState.result==5000 && !wrong_target);
    CheatPanelState.quantity=5001;refresh_area_preview();VERIFY(classic_problem(8)!=NULL);
    CheatPanelState.option=46;CheatPanelState.quantity=513;refresh_area_preview();VERIFY(classic_problem(8)!=NULL);
    CheatPanelState.quantity=512;refresh_area_preview();VERIFY(!classic_problem(8));
    CheatPanelState.option=47;refresh_area_preview();VERIFY(classic_problem(8)!=NULL);
    CheatPanelState.option=0x13c;refresh_area_preview();VERIFY(classic_problem(8)!=NULL);
    CheatPanelState.option=UINT32_MAX;refresh_area_preview();VERIFY(classic_problem(8)!=NULL);
    return 0;
}
static int sheds(void) {
    create_actor(0,ShedKind);
    F(uint32_t,defs[ShedKind],0x7c)=4;
    F(uint32_t,defs[CropSeed],0x5c)=500;
    F(uint32_t,defs[FruitSeed],0x5c)=200;
    F(uint32_t,defs[Compost],0x5c)=2000;
    F(uint32_t,defs[Fertilizer],0x5c)=2000;
    create_actor(1,2);F(uint64_t,objects[1],0x98)=17;
    F(uint32_t,objects[1],0x238)=Compost; F(int32_t,objects[1],0x23c)=1900;
    F(uint64_t,objects[0],0xd8)=F(uint64_t,objects[0],0xe0)=F(uint64_t,objects[1],0x38);
    F(uint64_t,objects[0],0xe8)=F(uint64_t,objects[0],0xf0)=UINT64_MAX;
    choose(9,0,0);select_range(RectangleScope);
    VERIFY(catalog_accepts(CropSeed) && catalog_accepts(FruitSeed) && !catalog_accepts(Compost) && !catalog_accepts(Fertilizer));
    CheatPanelState.option=Compost;VERIFY(classic_problem(9)!=NULL);
    const unsigned kinds[]={CropSeed,FruitSeed,Compost,Fertilizer}, limits[]={500,200,2000,2000};
    for(unsigned i=0;i<COUNT(kinds);++i) {
        choose(9,i<2?0:kinds[i],0);CheatPanelState.option=kinds[i];CheatPanelState.quantity=5000;select_range(RectangleScope);
        VERIFY(!classic_problem(9) && last_preview.kind==kinds[i] && catalog.farm_valid);
        VERIFY(catalog.farm_counts[0]==1 && catalog.farm_counts[1]==(i==2?1900:0) && catalog.farm_counts[2]==limits[i]);
        CheatRequest q=make_request(9);
        q.left=2;q.top=3;q.right=7;q.bottom=9;
        CheatBatchResult b={0};q.mode=CheatPreview;
        VERIFY(CheatBatchLogistics(&q,RectangleScope,&b) && b.targets==1 && b.units==(i==2?100:limits[i]));
        b=(CheatBatchResult){0};q.mode=CheatApply;
        VERIFY(CheatBatchLogistics(&q,RectangleScope,&b) && b.targets==1 && b.units==(i==2?100:limits[i]));
        VERIFY(last_kind==kinds[i] && last_units==b.units && placed==i+1 && !wrong_target);
    }
    CheatPanelState.quantity=5001;VERIFY(classic_problem(9)!=NULL);
    F(int32_t,objects[1],0x23c)=2000;choose(9,Compost,0);
    select_range(PointScope);VERIFY(catalog.farm_counts[3]==1);
    CheatRequest q={9,CheatApply,Compost,20,2,3,7,9,17};
    VERIFY(!CheatLogistics(&q) && spawned==4);
    q.kind=Fertilizer;can_insert=false;
    VERIFY(!CheatLogistics(&q) && removed==1 && placed==4);
    q.kind=ShedKind;VERIFY(CheatLogistics(&q)<0);
    create_actor(2,ShedKind);create_actor(3,ShedKind);
    F(float,objects[2],0x48)=5;F(float,objects[3],0x48)=6;
    F(int32_t,objects[1],0x23c)=1900;
    choose(9,Compost,0);CheatPanelState.quantity=250;select_range(RectangleScope);
    const uint32_t *c=catalog.farm_counts;
    VERIFY(catalog.farm_valid && c[0]==3 && c[4]==0 && c[5]==(4<<16|4) && c[6]==1900 && c[7]==100);
    const unsigned writes_before=area_writes;
    for(unsigned size=0;size<3;size++){
        F(int32_t,viewport_bytes,0x20)=size==0?400:size==1?480:960;
        F(int32_t,viewport_bytes,0x24)=size==2?540:420;
        choose(9,0,0);CheatPanelState.quantity=250;select_range(RectangleScope);
        const SuiteLayout layout=suite_layout(entry_box());
        const Rect bar=shed_strip(layout),prev=shed_arrow(bar,false),next=shed_arrow(bar,true);
        VERIFY(bar.height>=40 && bar.y>field_row(layout,2).y+field_row(layout,2).height);
        VERIFY(bar.y+bar.height<=button_row(layout).y-51);
        VERIFY(shed_nav_hit(layout,cx(prev),cy(prev))==Blocked && shed_nav_hit(layout,cx(next),cy(next))==ShedNext);
        suite_activate(ShedNext);VERIFY(c[4]==1 && c[7]==250 && c[2]==500 && c[5]==(5<<16|4));
        suite_activate(ShedNext);VERIFY(c[4]==2 && !c[7] && !c[6] && !c[3] && c[2]==500);
        VERIFY(shed_nav_hit(layout,cx(next),cy(next))==Blocked && !classic_problem(9));
        suite_activate(ClassicRefresh);VERIFY(c[4]==2 && !c[7]);
        suite_activate(ShedPrevious);VERIFY(c[4]==1 && c[7]==250);
    }
    present[2]=present[3]=0;suite_activate(ClassicRefresh);
    VERIFY(c[0]==1 && !c[4] && CheatPanelState.outcome==ReviewSelection);
    F(uint32_t,defs[CropSeed],0x5c)=0;refresh_area_preview();
    VERIFY(catalog.farm_valid && !c[2] && !c[3] && !c[7] && classic_problem(9)!=NULL);
    CheatPanelState.option=UINT32_MAX;refresh_area_preview();
    VERIFY(!catalog.farm_valid && classic_problem(9)!=NULL && area_writes==writes_before);
    return 0;
}
static int devices(void) {
    create_actor(0,Collector);create_actor(1,AdvCollector);create_actor(2,Sprinkler);
    create_actor(3,Scythe);create_actor(4,Harvester);
    const uint32_t devices[]={Collector,Sprinkler,Scythe,Harvester};
    for(unsigned i=0;i<COUNT(devices);++i) {
        choose(10,devices[i],0);select_range(WholeScope);
        VERIFY(last_preview.kind==devices[i] && catalog.farm_valid && catalog.farm_counts[0]==(i?1:2));
    }
    CheatRequest r={10,CheatApply,Collector,1,0,0,15,15,UINT64_MAX};
    CheatBatchResult b={0};
    VERIFY(CheatBatchLogistics(&r,WholeScope,&b) && b.targets==2 && device_runs==2);
    choose(10,Collector,0);select_range(WholeScope);VERIFY(catalog.farm_counts[2]==2);
    F(float,objects[0],0x254)=F(float,objects[1],0x254)=-1.0f;
    objects[0][0x258]=objects[1][0x258]=1;
    refresh_area_preview();VERIFY(catalog.farm_counts[1]==2 && catalog.farm_counts[2]==0);
    b=(CheatBatchResult){0};VERIFY(CheatBatchLogistics(&r,WholeScope,&b) && b.targets==2 && device_runs==4);
    r.kind=Sprinkler;wet=false;b=(CheatBatchResult){0};VERIFY(CheatBatchLogistics(&r,WholeScope,&b) && !b.targets && b.skipped==1);
    wet=true;b=(CheatBatchResult){0};VERIFY(CheatBatchLogistics(&r,WholeScope,&b) && b.targets==1 && device_runs==5 && !CheatForcedSprinkler);
    r.kind=55;VERIFY(!CheatBatchLogistics(&r,WholeScope,&b) && device_runs==5 && !wrong_target);
    return 0;
}
static int context_target(void) {
    choose(1,0,0);select_range(RectangleScope);
    Interaction *ctx=interactions(true);
    const uint32_t kinds[]={ShedKind,AdvCollector,Collector,Sprinkler,0x6d,50,CropSeed};
    const uint32_t recs[]={9,10,10,10,17,22,26};
    const uint32_t options[]={0,Collector,Collector,Sprinkler,0,0,0};
    for(unsigned i=0;i<COUNT(kinds);i++) {
        create_actor(0,kinds[i]);ctx->hover=17;context_refresh();
        VERIFY(context_rank(locate(recs[i],options[i],0))>0);
        if(kinds[i]==AdvCollector) VERIFY(!context_rank(locate(10,Sprinkler,0)));
        VERIFY(CheatPanelState.scope==RectangleScope && CheatPanelState.action==1 &&
               catalog.selected==locate(1,0,0) && !area_writes && !write_calls);
    }
    F(uint64_t,objects[0],0x38)=18;context_refresh();
    VERIFY(!ctx->related && ctx->hover==UINT64_MAX && !area_writes);
    return 0;
}
static int door_restore(void) {
    real_doors=true;
    create_actor(0,50); create_actor(1,50); create_actor(2,50);
    F(uint32_t,objects[1],0x27c)=1;
    F(float,objects[2],0x48)=12;
    CheatRequest all={22,CheatEnable,2,0,0,0,15,15,UINT64_MAX};
    VERIFY(CheatEnvironment(&all)==3);
    choose(22,0,0);select_range(PointScope);
    VERIFY(classic_read(22)==1);
    suite_activate(SuiteDisable);
    VERIFY(CheatPanelState.outcome==Disabled && !classic_read(22));
    VERIFY(!F(uint32_t,objects[0],0x27c) && F(uint32_t,objects[1],0x27c)==2 && F(uint32_t,objects[2],0x27c)==2);
    select_range(RectangleScope);VERIFY(classic_read(22)==1);
    fail_door=true;suite_activate(SuiteDisable);
    VERIFY(CheatPanelState.outcome==Invalid && classic_read(22)==1);
    fail_door=false;suite_activate(SuiteDisable);
    VERIFY(CheatPanelState.outcome==Disabled && !classic_read(22));
    VERIFY(F(uint32_t,objects[1],0x27c)==1 && F(uint32_t,objects[2],0x27c)==2);
    rectangle[0]=rectangle[1]=0;rectangle[2]=rectangle[3]=15;
    select_range(WholeScope);VERIFY(classic_read(22)==1);
    suite_activate(SuiteDisable);VERIFY(!classic_read(22) && !F(uint32_t,objects[2],0x27c) && !area_writes);
    return 0;
}
static int retry(void) {
    choose(2,0,0);preview_rc=-3;select_range(RectangleScope);
    Interaction *s=interactions(true);
    VERIFY(preview_calls==1 && s->retries==1 && CheatPanelState.outcome==SelectionBusy);
    input_bytes[0x148]=0;s->retry_after=panel_now()-1;refresh_on_resume();VERIFY(preview_calls==1);
    input_bytes[0x148]=1;refresh_on_resume();VERIFY(preview_calls==2 && !area_writes && s->retries==2);
    preview_rc=0;s->retry_after=panel_now()-1;refresh_on_resume();
    VERIFY(!s->retries && !s->retry_after && preview_calls==3 && !area_writes && CheatPanelState.outcome==NoOutcome);
    preview_rc=-3;refresh_area_preview();
    for(unsigned i=0;i<8 && s->retry_after;i++) {
        s->retry_after=panel_now()-1;refresh_on_resume();
    }
    VERIFY(!s->retry_after && s->retries<=4 && !write_calls && !area_writes && preview_calls<=8);
    reset_entry_transients();VERIFY(!s->retries);
    VERIFY(owns_cancel_gesture(true,true) && owns_cancel_gesture(true,false));
    VERIFY(!owns_cancel_gesture(false,false) && !owns_cancel_gesture(true,false));
    return 0;
}
static int controls(void) {
    choose(3,0,0);
    VERIFY(!repeated_submission(SuiteExecute) && repeated_submission(SuiteExecute));
    VERIFY(repeated_submission(SuiteDisable));
    interactions(true)->last_click=panel_now()-400;
    VERIFY(!repeated_submission(SuiteDisable));
    choose(4,1,0);VERIFY(!repeated_submission(SuiteExecute));
    choose(4,2,0);VERIFY(!repeated_submission(SuiteExecute));
    VERIFY(!repeated_submission(SetNumber) && !repeated_submission(SuiteExecute));
    choose(23,0,32);
    SuiteLayout l=suite_layout(entry_box());
    const Rect strip=weather_links(l);
    for(unsigned i=0;i<4;++i) {
        const Rect b=equal_button(strip,4,i);
        VERIFY(related_hit(strip,23,cx(b),cy(b))==RelatedFirst+i);
    }
    VERIFY(related_activate(RelatedFirst+1) && catalog_selected_flags()==64 && !write_calls);
    VERIFY(related_activate(RelatedFirst) && catalog_selected_flags()==32 && !write_calls);
    for(unsigned size=0;size<3;size++) {
        F(int32_t,viewport_bytes,0x20)=size==0?400:size==1?480:960;
        F(int32_t,viewport_bytes,0x24)=size==2?540:420;
        l=suite_layout(entry_box());
        live_preview=3;catalog_select(rowid(133,1));
        VERIFY(territory_count()==3 && !drafts.territory_page[1]);
        const Rect nav=territory_line(l,3),first=equal_button(nav,3,0),last=equal_button(nav,3,2);
        VERIFY(nav.height>=14 && nav.y+nav.height<=button_row(l).y-24);
        VERIFY(extended_hit(l,cx(first),cy(first))==Blocked && extended_hit(l,cx(last),cy(last))==TerritoryNext);
        VERIFY(activate_extended(l,TerritoryNext) && drafts.territory_page[1]==1);
        VERIFY(extended_hit(l,cx(last),cy(last))==Blocked && extended_hit(l,cx(first),cy(first))==TerritoryBack);
        live_preview=1;
        VERIFY(activate_extended(l,TerritoryRefresh) && drafts.territory_page[1]==0 && territory_count()==1);
    }
    live_preview=3;catalog_select(rowid(112,2)); catalog_select(rowid(112,5));
    VERIFY(ext_draft(112)->choice==4);ext_draft(112)->choice=3;
    catalog_select(rowid(112,1));catalog_select(rowid(112,5));VERIFY(ext_draft(112)->choice==3);
    return 0;
}
__declspec(dllexport) int verify_classic(unsigned index) {
    reset_classic();
    switch(index) {
    case 0:return switches(); case 1:return failures(); case 2:return guards(); case 3:return undo();
    case 4:return confirmation(); case 5:return replay(); case 6:return time_edit(); case 7:return weather_link();
    case 8:return items(); case 9:return sheds(); case 10:return devices(); case 11:return context_target();
    case 12:return door_restore();case 13:return retry();case 14:return controls();
    default:return -1;
    }
}
