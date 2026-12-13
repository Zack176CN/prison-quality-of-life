enum { Uniform=0x5b, DirtyUniform=0x5c, LaundryBasket=0x114, LaundryRoom=21 };

void DispatchCleanBasket(Byte *basket,int32_t x,int32_t y,bool outbound) {
    const WaterRules *w=food_rules();
    if(w && w->remote_clothes && outbound){
        Byte *world=CheatEnvironmentState.world;
        if(x>=0 && y>=0 && x<READ(int32_t,world,0x60) && y<READ(int32_t,world,0x64)){
            Byte *sector=KitchenSector(world+0x1d10,x,y);
            if(sector && StockIssueUniformsInSector(basket,sector))return;
        }
    }
    StockDispatchBasket(basket,x,y,outbound);
}

Byte *DiscardWornUniform(uint32_t kind,const Byte *actor) {
    return CreateKitchenObject(kind==DirtyUniform && UniformProtected(actor)?Uniform:kind);
}

float AdjustUniformNeed(Byte *needs,int32_t kind,float delta) {
    if(kind==15 && UniformProtected(READ(const Byte *,needs,0x20)))return 0;
    return StockAdjustEatingNeed(needs,kind,delta);
}

void DebitLaundrySource(Byte *stock) {
    const WaterRules *w=food_rules();
    if(service_active(w,StockLaundry)){
        Byte *world=CheatEnvironmentState.world;
        const uint64_t h=READ(uint64_t,stock,0x98);
        const Byte *basket=CheatValidTarget(h)?ResolveObject(world,&h):0;
        if(basket && !basket[0x6c] && !basket[0x70] && READ(uint32_t,basket,0x40)==LaundryBasket &&
           READ(uint64_t,basket,0xd8)==READ(uint64_t,stock,0x38)){
            // Basket::Update records the originating laundry room handle at
            // +244 before it leaves to deliver clean uniforms to cells.
            const uint64_t home=READ(uint64_t,basket,0x244);
            const Byte *room=CheatValidTarget(home)?service_room_at(world,(uint32_t)(home>>32)):0;
            if(!room || READ(uint64_t,room,0x30)!=home)room=KitchenRoom(basket);
            if(service_room_enabled(w,room,StockLaundry))return;
        }
    }
    --WRITE(int32_t,stock,0x23c);
}

bool DeliverUniformToBed(Byte *stock,int32_t x,int32_t y) {
    const WaterRules *w=food_rules();
    if(!w || !w->remote_clothes || READ(uint32_t,stock,0x40)!=2 || READ(uint32_t,stock,0x238)!=Uniform ||
       READ(int32_t,stock,0x23c)<=0)return false;
    Byte *world=CheatEnvironmentState.world;
    if(x<0 || y<0 || x>=READ(int32_t,world,0x60) || y>=READ(int32_t,world,0x64))return false;
    // Native bed demand has already passed its eligible room, duplicate uniform
    // and outstanding job checks. Register the item on its actual target tile.
    const Byte *def=KitchenDefinition(Uniform);
    if(!def)return false;
    const bool object=READ(uint32_t,def,0x98)&1;
    Byte *issued=CreateKitchenObject(object?Uniform:1);
    if(!issued)return false;
    if(!object){WRITE(uint32_t,issued,0x238)=Uniform;issued[0x23c]=1;}
    WRITE(uint32_t,issued,0x44)=READ(uint32_t,stock,0x44);
    WRITE(float,issued,0x48)=(float)x+0.5f;WRITE(float,issued,0x4c)=(float)y+0.5f;
    RegisterKitchenObject(world,issued,-1);
    if(!CheatValidTarget(READ(uint64_t,issued,0x38)))return false;
    DebitLaundrySource(stock);
    WRITE(float,stock,0x240)=(float)READ(double,world,0x80);
    return true;
}
