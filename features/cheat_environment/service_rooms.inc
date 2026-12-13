enum { RemoteKitchen=1, StockLaundry=2, MaxServiceRooms=1<<20 };

static unsigned room_service(const Byte *room) {
    if(!room || room[0xc2])return 0;
    switch(READ(uint32_t,room,0x38)){case 8:return RemoteKitchen;case 21:return StockLaundry;default:return 0;}
}
static bool reserve_rooms(WaterRules *w,uint32_t count) {
    if(count<=w->room_capacity)return true;
    if(count>MaxServiceRooms)return false;
    uint32_t cap=16;
    while(cap<count)cap*=2;
    ServiceRoom *next=AllocateNative((uint64_t)cap*sizeof(*next));
    if(!next)return false;
    for(uint32_t i=0;i<cap;++i)next[i]=i<w->room_capacity?w->rooms[i]:(ServiceRoom){0,0};
    if(w->rooms)FreeEventAllocation(w->rooms);
    w->rooms=next;w->room_capacity=cap;return true;
}
static void set_room_exception(WaterRules *w,uint32_t slot,uint32_t uid,uint32_t service) {
    const uint32_t old=w->rooms[slot].service;
    if(old)--w->room_exceptions[old-1];
    w->rooms[slot]=(ServiceRoom){uid,service};
    if(service)++w->room_exceptions[service-1];
}
static bool service_default(const WaterRules *w,unsigned service) {
    return w && (service==RemoteKitchen?w->remote_meals:w->fresh_clothes);
}
static bool service_active(const WaterRules *w,unsigned service) {
    return w && (service_default(w,service) || w->room_exceptions[service-1]);
}
static bool service_room_enabled(const WaterRules *w,const Byte *room,unsigned service) {
    if(room_service(room)!=service)return false;
    const uint32_t slot=READ(uint32_t,room,0x34);
    const bool exception=w && slot<w->room_capacity && w->rooms[slot].service==service &&
        w->rooms[slot].uid==READ(uint32_t,room,0x30);
    return service_default(w,service)!=exception;
}
static Byte *service_room_at(const Byte *world,uint32_t slot) {
    const int32_t count=READ(int32_t,world,0x449c);
    if(count<0 || count>MaxServiceRooms || slot>=(uint32_t)count)return 0;
    Byte *const *rooms=READ(Byte **,world,0x44a0);const Byte *present=READ(Byte *,world,0x44a8);
    Byte *room=rooms && present && present[slot]?rooms[slot]:0;
    return room && READ(uint32_t,room,0x34)==slot && READ(uint32_t,room,0x30)!=UINT32_MAX?room:0;
}
static bool room_intersects(const Byte *room,const CheatRequest *r) {
    const int32_t *tiles=READ(const int32_t *,room,0x98);
    const int32_t count=READ(int32_t,room,0xa4);
    for(int32_t i=0;tiles && i<count;++i,tiles+=2)
        if(tiles[0]>=r->left && tiles[0]<=r->right && tiles[1]>=r->top && tiles[1]<=r->bottom)return true;
    return false;
}
static int32_t service_room_action(Byte *world,EnvironmentState *s,const CheatRequest *r) {
    if(r->kind || (r->mode>CheatRead && r->mode!=6))return -1;
    if(r->mode==6)return 1;
    const unsigned service=r->id==88?RemoteKitchen:StockLaundry;
    const bool all=r->left==-1 && r->top==-1 && r->right==-1 && r->bottom==-1;
    if(!all && (r->left<0 || r->top<0 || r->right<r->left || r->bottom<r->top ||
       r->right>=READ(int32_t,world,0x60) || r->bottom>=READ(int32_t,world,0x64)))return -1;
    const bool write=r->mode!=CheatRead && r->mode!=CheatPreview, enable=r->mode!=CheatDisable;
    WaterRules *w=s->water;
    if(all && r->mode==CheatRead)return service_default(w,service);
    if(all && write){
        if(!w && enable && !(w=ensure_water(s)))return -1;
        if(w){
            if(service==RemoteKitchen)w->remote_meals=enable;else w->fresh_clothes=enable;
            if(w->room_exceptions[service-1])for(uint32_t i=0;i<w->room_capacity;++i)
                if(w->rooms[i].service==service)set_room_exception(w,i,0,0);
        }
        return enable;
    }
    const int32_t count=READ(int32_t,world,0x449c);
    if(count<0 || count>MaxServiceRooms)return -1;
    int32_t matched=0;bool every=true;
    for(int32_t i=0;i<count;++i){
        const Byte *room=service_room_at(world,(uint32_t)i);
        if(room_service(room)!=service || (!all && !room_intersects(room,r)))continue;
        ++matched;
        const bool on=service_room_enabled(w,room,service);
        if(!on)every=false;
        if(!write || enable==on)continue;
        if(!w && !(w=ensure_water(s)))return -1;
        if(!reserve_rooms(w,(uint32_t)count))return -1;
        set_room_exception(w,i,READ(uint32_t,room,0x30),enable==service_default(w,service)?0:service);
    }
    if(r->mode==CheatPreview)return matched;
    if(r->mode==CheatRead)return matched && every;
    return matched?enable:-1;
}
static void save_service_rooms(Byte *world,void *root,const WaterRules *w,bool pending) {
    uint32_t rows=0;
    if(w && (w->room_exceptions[0] || w->room_exceptions[1]))for(uint32_t i=0;i<w->room_capacity;++i){
        const ServiceRoom row=w->rooms[i];
        if(!row.service)continue;
        if(!pending){
            const Byte *room=service_room_at(world,i);
            if(room_service(room)!=row.service || READ(uint32_t,room,0x30)!=row.uid)continue;
        }
        pf_save64(root,'E',++rows,37,((uint64_t)i<<32)|row.uid);pf_save(root,'E',rows,39,row.service);
    }
    if(rows || pf_load(root,'E',0,31,0))pf_save(root,'E',0,31,rows);
}
static void load_service_rooms(EnvironmentState *s,void *root) {
    const uint32_t rows=pf_load(root,'E',0,31,0);
    if(!rows || rows>MaxServiceRooms)return;
    WaterRules *w=ensure_water(s);if(!w)return;
    for(uint32_t i=1;i<=rows;++i){
        const uint64_t h=pf_load64(root,'E',i,37,UINT64_MAX);
        const uint32_t service=pf_load(root,'E',i,39,0),slot=(uint32_t)(h>>32);
        if(!CheatValidTarget(h) || slot>=MaxServiceRooms || (service!=RemoteKitchen && service!=StockLaundry))continue;
        if(!reserve_rooms(w,slot+1))return;
        set_room_exception(w,slot,(uint32_t)h,service);
    }
}
