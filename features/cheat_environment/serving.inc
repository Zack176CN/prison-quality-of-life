enum { CookerObject=0x44, ServingObject=0x48, StaffFood=0x51, CookedFood=0x55, CleanTray=0x58, CanteenRoom=7, KitchenRoomType=8 };

static Byte *serving_table_at(Byte *world,int32_t index) {
    const Byte *present=READ(const Byte *,world,0x44c0);
    Byte **objects=READ(Byte **,world,0x44b8);
    Byte *object=objects && present && present[index]?objects[index]:0;
    return object && !object[0x6c] && !object[0x70] && object[0x1e8]==1 &&
        READ(uint32_t,object,0x40)==ServingObject ? object:0;
}

static Byte *table_slot(Byte *world,const Byte *table,unsigned slot) {
    const uint64_t handle=READ(uint64_t,table,0xd8+slot*8);
    return CheatValidTarget(handle)?ResolveObject(world,&handle):0;
}

static int32_t stack_capacity(uint32_t contents) {
    const Byte *definition=KitchenDefinition(contents);
    int32_t max=definition?READ(int32_t,definition,0x5c):0;
    return max>0 && max<=1048576?max:0;
}

static bool refill_table(Byte *world,Byte *table,bool apply,int64_t *missing) {
    const Byte *room=KitchenRoom(table);
    if(!room || room[0xc2])return false;
    const bool staff=table[0x239]!=0;
    if(!staff && READ(uint32_t,room,0x38)!=CanteenRoom)return false;
    // The room update resolves security-specific quantity and variety before
    // writing these two values. The native meal factory applies its portion size.
    const uint32_t quantity=staff?3:READ(uint32_t,room,0xd4);
    const uint32_t variety=staff?0:READ(uint32_t,room,0xd8);
    if(quantity<1 || quantity>3 || variety>3)return false;
    const uint32_t food=staff?StaffFood:CookedFood;
    const int32_t food_cap=stack_capacity(food),tray_cap=stack_capacity(CleanTray);
    if(!food_cap || !tray_cap)return false;
    bool changed=false;
    for(unsigned slot=0;slot<5;++slot){
        const uint32_t contents=slot?food:CleanTray;
        const int32_t max=slot?food_cap:tray_cap;
        Byte *stack=table_slot(world,table,slot);
        if(!stack){
            // Base ingredients 0..3 are admitted at variety levels 0..3.
            const uint32_t type=slot?(slot-1)%(variety+1):0;
            if(missing){ if(slot)*missing+=max; changed=true; continue; }
            if(!apply)return true;
            if(place_food_stack(world,table,slot,contents,max,type))changed=true;
        }else if(!stack[0x6c] && !stack[0x70] && READ(uint32_t,stack,0x40)==2 &&
                 READ(uint32_t,stack,0x238)==contents && READ(int32_t,stack,0x23c)>=0 &&
                 READ(int32_t,stack,0x23c)<max){
            const uint32_t subtype=READ(uint32_t,stack,0x44);
            if(slot && !staff && subtype>variety && !(subtype>=4 && subtype<=11 && variety>=1))continue;
            if(missing){ if(slot)*missing+=max-READ(int32_t,stack,0x23c); changed=true; continue; }
            if(!apply)return true;
            WRITE(int32_t,stack,0x23c)=max;
            changed=true;
        }
    }
    return changed;
}

static int32_t refill_serving_tables(Byte *world,const CheatRequest *r) {
    if(r->kind || (r->mode>CheatRead && r->mode!=6) || r->mode==CheatDisable)return -1;
    if(r->mode==6)return 1;
    const bool global=r->left==-1 && r->top==-1 && r->right==-1 && r->bottom==-1;
    if(!global && (r->left<0 || r->top<0 || r->right<r->left || r->bottom<r->top ||
       r->right>=READ(int32_t,world,0x60) || r->bottom>=READ(int32_t,world,0x64)))return -1;
    const uint32_t scope=global?CheatWholeMap:(r->left==r->right && r->top==r->bottom?CheatPoint:CheatRectangle);
    const int32_t count=READ(int32_t,world,0x44b4);
    if(count<0 || count>0x400000)return -1;
    const bool apply=r->mode==CheatApply || r->mode==CheatEnable;
    /* Food only. Slot zero holds trays. The before/after difference measures
       filled stack units, including partial stacks, without guessing portions. */
    const bool measure=r->mode==CheatRead && r->amount==UINT32_MAX;
    int64_t missing=0;
    int32_t filled=0;
    for(int32_t i=0;i<count;++i){
        // Object registration may grow the native pointer and presence arrays.
        Byte *table=serving_table_at(world,i);
        if(table && (global || CheatPlacedWithin(r,scope,READ(uint64_t,table,0x38),table)) &&
           refill_table(world,table,apply,measure?&missing:0))++filled;
    }
    return measure?(missing>INT32_MAX?-1:(int32_t)missing):filled;
}

static bool assigned_room(const DiningRooms *rooms,const Byte *room) {
    if(!room || room[0xc2])return false;
    for(int32_t i=0;i<rooms->count;++i)if(rooms->items[i]==room)return true;
    return false;
}

static bool can_merge_food(Byte *world,Byte *source,Byte *dest,Byte *table) {
    return dest && dest!=source && !dest[0x6c] && !dest[0x70] &&
           READ(uint32_t,dest,0x40)==2 && READ(uint32_t,dest,0x238)==READ(uint32_t,source,0x238) &&
           READ(uint32_t,dest,0x44)==READ(uint32_t,source,0x44) && dest[0x248]==source[0x248] &&
           READ(uint64_t,dest,0x98)==READ(uint64_t,table,0x38) &&
           !READ(int32_t,dest,0xa8) && StockFoodReservation(world+0xe8,dest)==-1;
}

int32_t DeliverCookedStack(Byte *stack) {
    const int32_t count=READ(int32_t,stack,0x23c);
    const WaterRules *rules=food_rules();
    const uint32_t contents=READ(uint32_t,stack,0x238);
    const bool staff=contents==StaffFood;
    if(!service_active(rules,RemoteKitchen) || count<=0 || stack[0x6c] || stack[0x70] ||
       READ(uint32_t,stack,0x40)!=2 || (!staff && contents!=CookedFood))return count;
    const uint64_t destination=READ(uint64_t,stack,0x24c),handle=READ(uint64_t,stack,0x38);
    if((!staff && !CheatValidTarget(destination)) || !CheatValidTarget(handle))return count;
    Byte *world=READ(Byte *,Game,0x198);
    const uint64_t owner=READ(uint64_t,stack,0x98);
    const Byte *origin=stack;
    if(CheatValidTarget(owner)){
        origin=ResolveObject(world,&owner);
        if(!origin || READ(uint32_t,origin,0x40)!=CookerObject)return count;
    }else if(stack[0x6e])return count;
    if(!service_room_enabled(rules,KitchenRoom(origin),RemoteKitchen) ||
       READ(int32_t,stack,0xa8) || StockFoodReservation(world+0xe8,stack)!=-1)return count;
    const int32_t n=READ(int32_t,world,0x44b4), capacity=stack_capacity(contents);
    if(n<1 || n>0x400000 || !capacity || stack!=ResolveObject(world,&handle))return count;
    Byte *sector=KitchenSector(world+0x1d10,(int32_t)READ(float,origin,0x48),(int32_t)READ(float,origin,0x4c));
    if(!sector)return count;
    DiningRooms rooms={0};
    AssignedDiningRooms(sector,&rooms,staff?UINT32_MAX:CanteenRoom);
    int32_t remaining=count;
    if(rooms.items && rooms.count>0 && rooms.count<=rooms.capacity && rooms.count<=65536){
        // Prefer moving one actual object intact. Only consolidate when every
        // suitable table is occupied. Reserved or carried stock stays with its job.
        for(unsigned pass=0;pass<2 && remaining;++pass)for(int32_t i=0;i<n && remaining;++i){
            Byte *table=serving_table_at(world,i);
            if(!table || (table[0x239]!=0)!=staff)continue;
            Byte *room=KitchenRoom(table);
            if(!assigned_room(&rooms,room) ||
               (CheatValidTarget(destination) && READ(uint64_t,room,0x30)!=destination))continue;
            for(unsigned slot=1;slot<=4 && remaining;++slot){
                Byte *dest=table_slot(world,table,slot);
                if(!pass){
                    if(!dest && PutKitchenObject(table,&handle,(int32_t)slot))remaining=0;
                    continue;
                }
                if(!can_merge_food(world,stack,dest,table))continue;
                const int32_t qty=READ(int32_t,dest,0x23c);
                if(qty<=0 || qty>=capacity)continue;
                const int32_t move=remaining<capacity-qty?remaining:capacity-qty;
                ChangeFoodQuantity(dest,move);
                ChangeFoodQuantity(stack,-move);
                // The ordinary Stack::Update retires an empty donor. Never
                // invalidate the native assignment iterator during its callback.
                remaining-=move;
            }
        }
    }
    if(rooms.items)FreeEventAllocation(rooms.items);
    return count; // Cooker's original completion branch uses the produced batch size.
}

void AssignCookedStack(Byte *stack,uint64_t room) {
    WRITE(uint64_t,stack,0x24c)=room;
    DeliverCookedStack(stack);
}


/* Inspect the same sector assignments used for prisoner meals. The read is
   issued only from an explicit selection/refresh, after the simulation fence.
   Count each destination once, including kitchens split across sectors. */
static int32_t kitchen_assignments(Byte *world,const CheatRequest *r) {
    const int32_t n=READ(int32_t,world,0x449c),w=READ(int32_t,world,0x60),h=READ(int32_t,world,0x64);
    const bool all=r->left==-1 && r->top==-1 && r->right==-1 && r->bottom==-1;
    if(n<1 || n>MaxServiceRooms || w<1 || w>32768 || h<1 || h>32768 ||
       (!all && (r->left<0 || r->top<0 || r->left>r->right || r->top>r->bottom ||
                 r->right>=w || r->bottom>=h)))return -1;
    const uint32_t which=UINT32_MAX-r->amount;
    Byte *seen=AllocateNative((uint32_t)n);
    if(!seen)return -1;
    for(int32_t k=0;k<n;++k)seen[k]=0;
    int32_t count=0,location=-1;
    bool valid=true;
    for(int32_t i=0;i<n && valid && location<0;++i) {
        const Byte *kitchen=service_room_at(world,(uint32_t)i);
        if(room_service(kitchen)!=RemoteKitchen)continue;
        const int32_t *tiles=READ(const int32_t *,kitchen,0x98);
        const int32_t size=READ(int32_t,kitchen,0xa4);
        if(!tiles || size<=0 || size>w*h || (!all && !room_intersects(kitchen,r)))continue;
        Byte *previous=0;
        for(int32_t t=0;t<size && valid && location<0;++t){
            const int32_t x=tiles[2*t],y=tiles[2*t+1];
            if(x<0 || y<0 || x>=w || y>=h)continue;
            Byte *sector=KitchenSector(world+0x1d10,x,y);
            if(!sector || sector==previous)continue;
            previous=sector;
            DiningRooms rooms={0};
            AssignedDiningRooms(sector,&rooms,CanteenRoom);
            valid=rooms.count>=0 && rooms.count<=rooms.capacity && rooms.count<=65536 &&
                  (!rooms.count || rooms.items);
            for(int32_t j=0;valid && j<rooms.count;++j){
                const Byte *dest=rooms.items[j];
                if(!dest || dest[0xc2] || READ(uint32_t,dest,0x38)!=CanteenRoom)continue;
                const uint32_t slot=READ(uint32_t,dest,0x34);
                if(slot>=(uint32_t)n || seen[slot] || dest!=service_room_at(world,slot))continue;
                const int32_t *at=READ(const int32_t *,dest,0x98);
                const int32_t length=READ(int32_t,dest,0xa4);
                if(!at || length<=0 || length>w*h || at[0]<0 || at[1]<0 || at[0]>=w || at[1]>=h)continue;
                seen[slot]=1;
                if((uint32_t)++count==which){location=at[0]*65536+at[1];break;}
            }
            if(rooms.items)FreeEventAllocation(rooms.items);
        }
    }
    FreeEventAllocation(seen);
    return !valid?-1:which?location:count;
}
