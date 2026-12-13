static bool selected_export(const Rules *s,const Byte *machine,const Byte *object) {
    if (!s || !s->workshop_exports || !object || AT(uint32_t,machine,0x40)-0x119u>=3) return false;
    uint32_t kind=AT(uint32_t,object,0x40);
    uint32_t product=(kind==1 || kind==2) ? AT(uint32_t,object,0x238) : kind;
    /* Native object names in definition order are blank plate, plate, log,
       then wood. SuperiorBed is a packed native object. */
    uint32_t bit=product==0x61 ? 1 : product==0x63 ? 2 : product==0x132 ? 4 : product==0x60 ? 8 : 0;
    if (!(s->workshop_exports&bit) || product>=(uint32_t)ObjectDefinitionCount) return false;
    const Byte *definition=NativeCookerDefinition((int32_t)product);
    return definition && (product==0x60 || (AT(uint32_t,definition,0x98)&(1u<<11))!=0);
}

static int32_t export_quote(const Byte *object) {
    uint32_t kind=AT(uint32_t,object,0x40);
    uint32_t product=kind==2 || kind==1 ? AT(uint32_t,object,0x238) : kind;
    const Byte *definition=NativeCookerDefinition((int32_t)product);
    if (product!=0x60 || (AT(uint32_t,definition,0x98)&(1u<<11))) return NativeWorkshopExportPrice(object);
    /* A stock blank has no sale price. Allocate the real steel purchase
       cost among the number of blanks made by the stock saw recipe. */
    if (!EconomyWorkshopRecipes || EconomyWorkshopRecipeCount<1 || EconomyWorkshopRecipeCount>65536) return 0;
    const Byte *metal=NativeCookerDefinition(0x5f);
    int32_t quantity=kind==2 ? AT(int32_t,object,0x23c) : 1;
    if (!metal || quantity<=0 || AT(int32_t,metal,0x68)>=0) return 0;
    for (int32_t i=0;i<EconomyWorkshopRecipeCount;++i) {
        const Byte *recipe=EconomyWorkshopRecipes+(uint32_t)i*0x50;
        if (AT(uint32_t,recipe,0)!=0x119 || AT(uint32_t,recipe,4)!=0x5f || AT(uint32_t,recipe,12)!=product) continue;
        int32_t used=AT(int32_t,recipe,8),made=AT(int32_t,recipe,16);
        if (used<=0 || made<=0) return 0;
        int64_t price=(-(int64_t)AT(int32_t,metal,0x68)*used)/made;
        if (price<=0 || price>INT32_MAX/quantity) return 0;
        return (int32_t)price*quantity;
    }
    return 0;
}

static void book_workshop_export(const Rules *s,int32_t amount) {
    volatile LedgerName key;
    key.storage.pointer="finance_cost_exports";
    key.length=key.capacity=sizeof("finance_cost_exports")-1;
    AddTransaction(s->world+0x7c0,amount,(const LedgerName *)&key);
}

static bool sell_new_workshop_goods(const Rules *s,Byte *machine,Byte *object) {
    if (!selected_export(s,machine,object) || object[0x6c] || object[0x70]) return false;
    uint64_t handle=AT(uint64_t,object,0x38);
    if (ResolveEconomyObject(s->world,&handle)!=object) return false;
    int32_t price=export_quote(object);
    if (price<=0) return false;
    NativeRemoveStock(s->world,&handle);
    if (ResolveEconomyObject(s->world,&handle)) return false;
    book_workshop_export(s,price);
    return true;
}

void EconomySellLooseOutput(Byte *world,Byte *object,int32_t flags,Byte *machine) {
    NativeRegisterProductionObject(world,object,flags);
    sell_new_workshop_goods(active(),machine,object);
}

void EconomySellStackOutput(Byte *machine,const uint64_t *handle,int32_t slot) {
    const Rules *s=active();
    if (s && s->workshop_exports && sell_new_workshop_goods(s,machine,ResolveEconomyObject(s->world,handle))) return;
    void **table=AT(void **,machine,0);
    ((void (*)(Byte *,const uint64_t *,int32_t))table[0x80/8])(machine,handle,slot);
}

void EconomyMergeWorkshopOutput(Byte *stack,int32_t quantity,Byte *machine) {
    const Rules *s=active();
    if (!selected_export(s,machine,stack) || quantity<=0 || AT(int32_t,stack,0x23c)<=0 ||
        AT(int32_t,stack,0x23c)>INT32_MAX-quantity) {
        NativeChangeStack(stack,quantity);
        return;
    }
    /* Price the exact delta at native export rates. Earlier output already on
       the machine (including any stock present when the switch was enabled)
       never enters this sale. */
    int32_t original=AT(int32_t,stack,0x23c), before=export_quote(stack);
    NativeChangeStack(stack,quantity);
    int32_t after=export_quote(stack);
    if (before<0 || after<=before || AT(int32_t,stack,0x23c)!=original+quantity) return;
    NativeChangeStack(stack,-quantity);
    if (AT(int32_t,stack,0x23c)==original) book_workshop_export(s,after-before);
}
