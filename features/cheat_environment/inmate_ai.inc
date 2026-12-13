enum { NoFightStaff=1, NoFightInmate=2, NoDestroy=4, NoEscape=8, NoTunnel=16, KeepUniform=32, AllInmateRules=63 };
enum { InmateType=0x6d, MaxInmateSlots=1048576 };
extern bool StockFightUpdate(Byte *actor,float dt);
extern bool StockSabotageUpdate(Byte *actor,float dt);
extern bool StockDestroyUpdate(Byte *actor,float dt);
extern void StockEndMisbehavior(Byte *actor);
extern bool StockTunnelMember(Byte *manager,const uint64_t *handle);
extern bool StockTunnelDecision(Byte *needs,float dt);
extern bool StockTunnelCandidate(Byte *controller,void *tile,uint64_t *handle);

static bool real_inmate(const Byte *actor) {
    return actor && READ(uint32_t,actor,0x40)==InmateType && !actor[0x6c] && !actor[0x70];
}
static InmateRule *inmate_slot(const WaterRules *w,uint64_t handle) {
    const uint32_t index=(uint32_t)(handle>>32);
    if(!w || index>=w->inmate_capacity)return 0;
    InmateRule *s=&w->inmates[index];
    return s->uid==(uint32_t)handle?s:0;
}
static uint32_t inmate_mask(const WaterRules *w,const Byte *actor) {
    if(!w || !real_inmate(actor))return 0;
    const InmateRule *s=inmate_slot(w,READ(uint64_t,actor,0x38));
    return w->inmate_default^(s?s->difference:0);
}
static bool reserve_inmates(WaterRules *w,uint32_t count) {
    if(count<=w->inmate_capacity)return true;
    if(count>MaxInmateSlots)return false;
    uint32_t capacity=64;
    while(capacity<count)capacity*=2;
    InmateRule *rows=AllocateNative((uint64_t)capacity*sizeof(*rows));
    if(!rows)return false;
    for(uint32_t i=0;i<w->inmate_capacity;++i)rows[i]=w->inmates[i];
    for(uint32_t i=w->inmate_capacity;i<capacity;++i)rows[i]=(InmateRule){.permitted_target=UINT64_MAX,.uid=UINT32_MAX};
    if(w->inmates)FreeEventAllocation(w->inmates);
    w->inmates=rows;w->inmate_capacity=capacity;
    return true;
}
static uint32_t inmate_bit(const CheatRequest *r) {
    if(r->id==106 && r->kind<=1)return NoFightStaff<<r->kind;
    if(r->id==107 && !r->kind)return NoDestroy;
    if(r->id==108 && r->kind<=1)return NoEscape<<r->kind;
    if(r->id==118 && !r->kind)return KeepUniform;
    return 0;
}
static uint32_t fight_category(const Byte *target) {
    if(!target)return 0;
    const uint32_t kind=READ(uint32_t,target,0x40);
    if(kind==InmateType)return NoFightInmate;
    const Byte *def=KitchenDefinition(kind);
    return def && (READ(uint32_t,def,0x98)&0x102)==0x102?NoFightStaff:0;
}
bool UniformProtected(const Byte *actor) {
    return (inmate_mask(food_rules(),actor)&KeepUniform)!=0;
}

static void satisfy_clothing(Byte *actor) {
    Byte *needs=actor+0xda0;
    if(READ(Byte *,needs,0x20)!=actor || READ(int32_t,needs,0x34)<=15)return;
    Byte **list=READ(Byte **,needs,0x28);
    Byte *clothing=list?list[15]:0;
    if(clothing && READ(uint32_t,clothing,0x20)==15)WRITE(float,clothing,0x30)=0;
}

static int32_t inmate_action(Byte *world,EnvironmentState *s,const CheatRequest *r) {
    const uint32_t bit=inmate_bit(r);
    if(!bit)return -1;
    if(r->mode==6)return 1;
    if(r->mode>CheatRead)return -1;
    const bool all=r->left==-1 && r->top==-1 && r->right==-1 && r->bottom==-1;
    if(!all && (r->left<0 || r->top<0 || r->left>r->right || r->top>r->bottom ||
       r->right>=READ(int32_t,world,0x60) || r->bottom>=READ(int32_t,world,0x64)))return -1;
    const bool point=r->left==r->right && r->top==r->bottom;
    const int32_t count=READ(int32_t,world,0x44b4);
    Byte **objects=READ(Byte **,world,0x44b8);const Byte *present=READ(const Byte *,world,0x44c0);
    if(count<0 || (uint32_t)count>MaxInmateSlots || (count && (!objects || !present)))return -1;
    const bool apply=r->mode!=CheatRead && r->mode!=CheatPreview, enable=r->mode!=CheatDisable;
    WaterRules *w=s->water;
    if(apply && !w && !(w=ensure_water(s)))return -1;
    if(apply && !reserve_inmates(w,(uint32_t)count))return -1;
    int32_t matched=0;bool all_enabled=true;
    for(int32_t i=0;i<count;++i){
        Byte *actor=present[i]?objects[i]:0;
        if(!real_inmate(actor))continue;
        const uint64_t h=READ(uint64_t,actor,0x38);
        if(!CheatValidTarget(h) || (h>>32)!=(uint32_t)i ||
           (!all && !CheatObjectWithin(r,point?CheatPoint:CheatRectangle,h,READ(float,actor,0x48),READ(float,actor,0x4c))))continue;
        const bool prior=(inmate_mask(w,actor)&bit)!=0;
        ++matched;if(!prior)all_enabled=false;
        if(!apply)continue;
        if(enable && bit==KeepUniform)satisfy_clothing(actor);
        InmateRule *row=&w->inmates[i];
        if(row->uid!=(uint32_t)h)*row=(InmateRule){.uid=(uint32_t)h,.permitted_target=UINT64_MAX};
        if(!prior && enable && bit<=NoFightInmate && READ(uint32_t,actor,0xa2c)==5){
            const uint64_t target=READ(uint64_t,actor,0xa24);
            if(CheatValidTarget(target) && fight_category(ResolveObject(world,&target))==bit)row->permitted_target=target;
        }
        const bool base=all?enable:(w->inmate_default&bit)!=0;
        if(enable!=base)row->difference|=bit;else row->difference&=~bit;
    }
    if(apply && all){
        if(enable)w->inmate_default|=bit;else w->inmate_default&=~bit;
        for(uint32_t i=0;i<w->inmate_capacity;++i)w->inmates[i].difference&=~bit;
    }
    if(r->mode==CheatRead)return all?(w && (w->inmate_default&bit)!=0):(matched && all_enabled);
    if(r->mode==CheatPreview)return matched;
    return (matched || all)?enable:-1;
}
// For a state chosen by the game, 2=Escaping, 3=Destroying, 5=Fighting.
// Continuation of an existing state skips the new-intent check.
bool RejectInmateIntent(Byte *actor,uint32_t next) {
    const WaterRules *w=food_rules();
    const uint32_t flags=inmate_mask(w,actor);
    if(!flags)return false;
    const uint32_t previous=READ(uint32_t,actor,0xa2c);
    if(next==previous)return false;
    if(previous!=5 || next==5){
        InmateRule *row=inmate_slot(w,READ(uint64_t,actor,0x38));
        if(row)row->permitted_target=UINT64_MAX;
    }
    // This state transition runs before target selection and can also lead to
    // a visitor or a defensive response. Filter at the resolved opponent gates.
    return (next==2 && (flags&NoEscape)) || ((next==3 || next==9) && (flags&NoDestroy));
}
bool RejectFightCandidate(Byte *actor,Byte *target) {
    const uint32_t flags=inmate_mask(food_rules(),actor);
    return (flags&3) && target && READ(uint64_t,target,0x38)!=READ(uint64_t,actor,0x248) && (flags&fight_category(target));
}
void EndInmateTarget(Byte *actor) {
    WRITE(uint64_t,actor,0xa24)=UINT64_MAX;
    InmateRule *row=inmate_slot(food_rules(),READ(uint64_t,actor,0x38));
    if(row)row->permitted_target=UINT64_MAX;
}
bool UpdateInmateFight(Byte *actor,float dt) {
    const WaterRules *w=food_rules();const uint32_t flags=inmate_mask(w,actor);
    if(flags&3){
        const uint64_t h=READ(uint64_t,actor,0xa24);
        InmateRule *row=inmate_slot(w,READ(uint64_t,actor,0x38));
        if(row && row->permitted_target!=h)row->permitted_target=UINT64_MAX;
        if(CheatValidTarget(h) && h==READ(uint64_t,actor,0x248)){
            if(row)row->permitted_target=h;
            return StockFightUpdate(actor,dt);
        }
        if(CheatValidTarget(h) && (!row || row->permitted_target!=h) &&
           (flags&fight_category(ResolveObject(CheatEnvironmentState.world,&h)))){
            StockEndMisbehavior(actor);return true;
        }
    }
    return StockFightUpdate(actor,dt);
}
bool UpdateInmateDestruction(Byte *actor,float dt) {
    if(inmate_mask(food_rules(),actor)&NoDestroy){StockEndMisbehavior(actor);return true;}
    return StockDestroyUpdate(actor,dt);
}
bool UpdateInmateSabotage(Byte *actor,float dt) {
    if(inmate_mask(food_rules(),actor)&NoDestroy){StockEndMisbehavior(actor);return true;}
    return StockSabotageUpdate(actor,dt);
}
bool InmateTunnelDecision(Byte *needs,float dt) {
    Byte *actor=READ(Byte *,needs,0x88);
    if(inmate_mask(food_rules(),actor)&NoTunnel){
        Byte *world=CheatEnvironmentState.world;
        if(!StockTunnelMember(world+0x2118,(const uint64_t *)(actor+0x38)))return false;
    }
    return StockTunnelDecision(needs,dt);
}
bool InmateTunnelCandidate(Byte *controller,void *tile,uint64_t *handle) {
    if(!StockTunnelCandidate(controller,tile,handle))return false;
    const WaterRules *w=food_rules();
    if(!w || !CheatValidTarget(*handle))return true;
    Byte *world=CheatEnvironmentState.world;Byte *actor=ResolveObject(world,handle);
    return !(inmate_mask(w,actor)&NoTunnel) || StockTunnelMember(world+0x2118,handle);
}
extern void StockChooseEscapeVehicle(Byte *actor,float dt);
void ChooseEscapeVehicle(Byte *actor,float dt) {
    if((inmate_mask(food_rules(),actor)&NoEscape) && !CheatValidTarget(READ(uint64_t,actor,0xac8)))return;
    StockChooseEscapeVehicle(actor,dt);
}
extern bool StockMentalEligibility(Byte *actor,uint32_t behavior);
extern uintptr_t StockPrisonerBlow(Byte *actor,float dt,Byte *target);
extern uintptr_t StockPrisonerDirectedBlow(Byte *actor,float dt,Byte *target,const void *attack);

// Eligibility is tested after the chosen type was added to the native excluded
// list. A denied candidate is retried through its original bounded selection.
bool InmateMentalEligibility(Byte *actor,uint32_t behavior) {
    const uint32_t flags=inmate_mask(food_rules(),actor);
    switch(behavior){
    case 6: case 20: case 21: // punch guard, attack staff or psychiatrist
        if(flags&NoFightStaff)return false;
        break;
    case 7: case 33: // strike another insane prisoner or attack prisoners
        if(flags&NoFightInmate)return false;
        break;
    case 10: case 14: case 26: case 28: case 42: // wreck cell, showers, vandalism, doors, drains
        if(flags&NoDestroy)return false;
        break;
    case 17: // EscapeAttempt dispatches the actual surface-escape update.
        if(flags&NoEscape)return false;
        break;
    }
    return StockMentalEligibility(actor,behavior);
}
bool RejectDoorVandalism(Byte *actor) {
    return (inmate_mask(food_rules(),actor)&NoDestroy)!=0;
}
static bool reject_prisoner_blow(Byte *actor,const Byte *target) {
    const WaterRules *w=food_rules();
    const uint32_t flags=inmate_mask(w,actor);
    if(!target || !(flags&(NoDestroy|NoFightInmate|NoFightStaff)))return false;
    const uint32_t category=fight_category(target);
    if(category){
        const uint64_t h=READ(uint64_t,target,0x38);
        if(!CheatValidTarget(h) || h==READ(uint64_t,actor,0x248))return false;
        const InmateRule *row=inmate_slot(w,READ(uint64_t,actor,0x38));
        if(row && row->permitted_target==h)return false;
        return (flags&category)!=0;
    }
    const uint32_t kind=READ(uint32_t,target,0x40);
    const Byte *definition=KitchenDefinition(kind);
    // Actors, movable cargo and other loose objects retain their native handling.
    return (flags&NoDestroy) && kind>2 && target[0x1e8]==1 && definition &&
           !(READ(uint32_t,definition,0x98)&2);
}
uintptr_t InmateBlow(Byte *actor,float dt,Byte *target) {
    return reject_prisoner_blow(actor,target)?0:StockPrisonerBlow(actor,dt,target);
}
uintptr_t InmateDirectedBlow(Byte *actor,float dt,Byte *target,const void *attack) {
    return reject_prisoner_blow(actor,target)?0:StockPrisonerDirectedBlow(actor,dt,target,attack);
}
static void save_inmates(Byte *world,void *root,const WaterRules *w,bool pending) {
    uint32_t n=0;
    if(w)for(uint32_t i=0;i<w->inmate_capacity;++i){
        const InmateRule *r=&w->inmates[i];
        if(r->uid==UINT32_MAX || (!r->difference && !CheatValidTarget(r->permitted_target)))continue;
        const uint64_t handle=((uint64_t)i<<32)|r->uid;
        if(!pending && !real_inmate(ResolveObject(world,&handle)))continue;
        ++n;pf_save64(root,'E',n,32,handle);pf_save(root,'E',n,34,r->difference);
        pf_save64(root,'E',n,35,r->permitted_target);
    }
    if(n || pf_load(root,'E',0,32,0))pf_save(root,'E',0,32,n);
    const uint32_t defaults=w?w->inmate_default:0;
    if(defaults || pf_load(root,'E',0,33,0))pf_save(root,'E',0,33,defaults);
}
static void load_inmates(EnvironmentState *s,void *root) {
    const uint32_t n=pf_load(root,'E',0,32,0),d=pf_load(root,'E',0,33,0);
    if((!n && !d) || n>MaxInmateSlots || d>AllInmateRules)return;
    WaterRules *w=ensure_water(s);if(!w)return;w->inmate_default=d;
    for(uint32_t i=1;i<=n;++i){
        const uint64_t h=pf_load64(root,'E',i,32,UINT64_MAX),target=pf_load64(root,'E',i,35,UINT64_MAX);
        const uint32_t flags=pf_load(root,'E',i,34,0),index=h>>32;
        if(!CheatValidTarget(h) || index>=MaxInmateSlots || flags>AllInmateRules || (!flags && !CheatValidTarget(target)))continue;
        if(!reserve_inmates(w,index+1u))break;
        w->inmates[index]=(InmateRule){.uid=(uint32_t)h,.difference=(uint8_t)flags,.permitted_target=target};
    }
}
