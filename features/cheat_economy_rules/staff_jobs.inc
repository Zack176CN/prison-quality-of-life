extern bool NativeStaffJobWalk(Byte *worker,float dt,float speed,const void *preferred,void *context);
extern bool NativeStaffCanOccupy(Byte *worker,float destination[2],bool check,void *context);
extern void NativeTakeJobCargo(Byte *worker,const uint64_t *handle,bool claimed);
extern int32_t NativeStockReservation(Byte *queue,Byte *stock);
extern void NativeMoveStockReferences(Byte *manager,const uint64_t *old,const uint64_t *replacement);
extern void NativeMoveJobReferences(Byte *queue,const uint64_t *old,const uint64_t *replacement);
extern Byte *NativeStockTile(Byte *world,int32_t x,int32_t y);

void EconomyVoluntaryResignation(Byte *worker) {
    const Rules *s=active();
    /* This particular LeavingMap write follows a failed wage strike and
       the native random roll. Dismissal uses a separate virtual method. */
    if (!s || !s->prevent_resignation) worker[0x365]=1;
}

static uint32_t job_role(uint32_t type) {
    switch (type) {
        case 0x68: return 1;  /* workman */
        case 0x71: return 2;  /* cook */
        case 0x73: return 4;  /* janitor */
        case 0x72: return 8;  /* gardener */
        case 0x173:return 16; /* farmer */
        default: return 0;
    }
}

bool EconomyStaffJobWalk(Byte *worker,float dt,float speed,const void *preferred,void *context) {
    const Rules *s=active();
    /* PerformJob has already resolved the assigned job, picked up any needed
       input, computed its final destination and accepted the native movement
       gate. Only the final walk is accelerated. */
    if (!s || !(s->arrival_roles & job_role(AT(uint32_t,worker,0x40))) || !(dt>0) ||
        worker[0x6c] || worker[0x6e] || AT(int32_t,worker,0x320)<0)
        return NativeStaffJobWalk(worker,dt,speed,preferred,context);
    uint64_t target=AT(uint64_t,worker,0x2ec);
    int32_t job=AT(int32_t,worker,0x320);
    float destination[2]={AT(float,worker,0x2ec),AT(float,worker,0x2f0)};
    int32_t width=AT(int32_t,s->world,0x60),height=AT(int32_t,s->world,0x64);
    if (destination[0]>=0 && destination[1]>=0 && destination[0]<width && destination[1]<height &&
        NativeStaffCanOccupy(worker,destination,false,context) &&
        target==AT(uint64_t,worker,0x2ec) && job==AT(int32_t,worker,0x320) && !worker[0x6c] && !worker[0x6e] &&
        destination[0]==AT(float,worker,0x2ec) && destination[1]==AT(float,worker,0x2f0)) {
        /* Same authoritative position pair written by Entity::MoveTo.
           Its caller handles the normal arrival transition and carried cargo. */
        AT(uint64_t,worker,0x48)=target;
        return true;
    }
    return NativeStaffJobWalk(worker,dt,speed,preferred,context);
}

static bool bulk_good(const LedgerName *name) {
    return name_matches(name,"Brick",5) || name_matches(name,"Concrete",8) ||
           name_matches(name,"Steel",5) || name_matches(name,"SheetMetal",9) ||
           name_matches(name,"Log",3) || name_matches(name,"Wood",4) ||
           name_matches(name,"GrassTurf",9) || name_matches(name,"EbonyLog",8) || name_matches(name,"EbonyWood",9) ||
           name_matches(name,"LicensePlate",12) || name_matches(name,"LicensePlateBlank",17);
}

static bool can_consolidate(Byte *world,Byte *held,Byte *other) {
    return other && other!=held && !other[0x6c] && !other[0x6e] && !other[0x70] &&
        AT(uint32_t,other,0x40)==2 && AT(uint32_t,other,0x238)==AT(uint32_t,held,0x238) &&
        AT(uint32_t,other,0x44)==AT(uint32_t,held,0x44) && other[0x248]==held[0x248] &&
        AT(uint64_t,other,0x98)==UINT64_MAX && !AT(int32_t,other,0xa8) &&
        AT(int32_t,other,0x23c)>0 && NativeStockReservation(world+0xe8,other)==-1;
}

void EconomyTakeJobCargo(Byte *worker,const uint64_t *handle,bool claimed,Byte *job) {
    Rules *s=active();
    uint32_t task=job ? AT(uint32_t,job,0x20) : 0;
    if (!s || s->haul_rate<=100 || (task!=3 && task!=5) ||
        !job_role(AT(uint32_t,worker,0x40)) || AT(int32_t,worker,0x320)<0 ||
        AT(uint64_t,worker,0x318)!=UINT64_MAX) {
        NativeTakeJobCargo(worker,handle,claimed);
        return;
    }
    Byte *world=s->world;
    uint64_t cargo=*handle;
    Byte *held=ResolveEconomyObject(world,&cargo);
    int32_t x=0,y=0;
    if (held) { x=(int32_t)AT(float,held,0x48); y=(int32_t)AT(float,held,0x4c); }
    NativeTakeJobCargo(worker,&cargo,claimed);
    if (!held || held!=ResolveEconomyObject(world,&cargo) || held[0x6c] || held[0x70] ||
        AT(uint32_t,held,0x40)!=2 || AT(uint64_t,worker,0x318)!=cargo ||
        AT(uint64_t,held,0x98)!=AT(uint64_t,worker,0x38) || AT(int32_t,held,0x23c)<=0) return;
    uint32_t kind=AT(uint32_t,held,0x238);
    if (kind>=(uint32_t)ObjectDefinitionCount || x<0 || y<0 ||
        x>=AT(int32_t,world,0x60) || y>=AT(int32_t,world,0x64)) return;
    const Byte *def=NativeCookerDefinition((int32_t)kind);
    if (!def || !bulk_good((const LedgerName *)def)) return;
    int32_t base=AT(int32_t,def,0x5c);
    if (base<1 || base>INT32_MAX/10) return;
    int32_t cap=base*(int32_t)(s->haul_rate/100);
    Byte *tile=NativeStockTile(world,x,y);
    if (!tile) return;
    for (int32_t slot=0;slot<AT(int32_t,tile,0x5c);++slot) {
        int32_t room=cap-AT(int32_t,held,0x23c);
        if (room<=0) break;
        const Byte *occupied=AT(const Byte *,tile,0x68);
        const uint64_t *handles=AT(const uint64_t *,tile,0x60);
        if (!occupied || !handles || !occupied[slot]) continue;
        uint64_t source=handles[slot];
        Byte *other=ResolveEconomyObject(world,&source);
        if (!can_consolidate(world,held,other) ||
            (int32_t)AT(float,other,0x48)!=x || (int32_t)AT(float,other,0x4c)!=y) continue;
        int32_t qty=AT(int32_t,other,0x23c);
        if (qty>room) {
            NativeChangeStack(other,-room);
            NativeChangeStack(held,room);
            break;
        }
        /* The native storage-stack merge retargets both dependency indexes
           and removes the exhausted original object after updating the survivor. */
        NativeChangeStack(held,qty);
        NativeMoveStockReferences(world+0x21a0,&source,&cargo);
        NativeMoveJobReferences(world+0xe8,&source,&cargo);
        NativeRemoveStock(world,&source);
    }
}
