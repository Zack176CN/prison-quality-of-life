/* List indices can move after the stock completion callback. Check the
   selected grant's identity again before making each native payout. */
static uint32_t grant_hash(const Byte *grant) {
    const LedgerName *name=(const LedgerName *)grant;
    if (!name || !name->length || name->length>240 || name->length>name->capacity) return 0;
    const char *key=name->capacity<16 ? name->storage.text : name->storage.pointer;
    if (!key) return 0;
    uint32_t hash=2166136261u;
    for (uint32_t i=0;i<name->length;++i) hash=(hash^(Byte)key[i])*16777619u;
    return hash ? hash : 1;
}

static bool reserve_grants(Rules *s,uint32_t count) {
    if (count<=s->pick_capacity) return true;
    if (count>32768) return false;
    uint32_t capacity=16;
    while (capacity<count) capacity*=2;
    GrantPick *next=AllocateEconomy(sizeof(*next)*capacity);
    if (!next) return false;
    for (uint32_t i=0;i<s->pick_count;++i) next[i]=s->grant_picks[i];
    if (s->grant_picks) FreeEconomy(s->grant_picks);
    s->grant_picks=next;
    s->pick_capacity=capacity;
    return true;
}

static Byte *resolve_pick(Byte *world,GrantPick *pick) {
    /* Only compare the saved pointer with live entries. Read the name from
       the verified live entry, never through a potentially stale pointer. */
    int32_t size=AT(int32_t,world,0xddc);
    Byte **entries=AT(Byte **,world,0xdd0);
    if (!entries || size<=0 || size>32768) return 0;
    if (!pick->row || pick->row>(uint32_t)size || entries[pick->row-1]!=pick->grant) {
        uint32_t row=1;
        for (;row<=(uint32_t)size;++row)
            if (entries[row-1]==pick->grant) break;
        if (row>(uint32_t)size) return 0;
        pick->row=row;
    }
    Byte *grant=active_grant(world,pick->row);
    return grant && grant_hash(grant)==pick->name_hash ? grant_objective(world,pick->row) : 0;
}

static int32_t select_grants(Rules *s,const CheatRequest *r) {
    Byte *world=s->world;
    int32_t total=AT(int32_t,world,0xddc);
    if (total<0 || total>32768) return -1;
    if (!r->amount && r->mode==CheatDisable) { s->pick_count=0; return 1; }
    if (!r->amount && r->mode==CheatEnable) {
        if (!reserve_grants(s,(uint32_t)total)) return -1;
        s->pick_count=0;
        for (uint32_t row=1;row<=(uint32_t)total;++row) {
            Byte *grant=active_grant(world,row);
            uint32_t hash=grant_hash(grant);
            if (hash && grant_objective(world,row))
                s->grant_picks[s->pick_count++]=(GrantPick){grant,row,hash};
        }
        return (int32_t)s->pick_count;
    }
    if (r->mode==CheatApply) {
        if (r->amount) return -1;
        uint32_t count=s->pick_count,completed=0;
        s->pick_count=0;
        for (uint32_t i=0;i<count;++i) {
            if (AT(Byte *,Game,0x198)!=world || EconomyWorld!=world) break;
            GrantPick pick=s->grant_picks[i];
            Byte *goal=resolve_pick(world,&pick);
            if (!goal) continue;
            NativeCompleteGrantObjective(goal);
            if (AT(Byte *,Game,0x198)!=world || EconomyWorld!=world) break;
            if (!resolve_pick(world,&pick)) ++completed;
            else s->grant_picks[s->pick_count++]=pick; /* Retain only failed, still eligible rows. */
        }
        return (int32_t)completed;
    }
    if (!r->amount && r->mode==CheatRead) {
        uint32_t live=0;
        for (uint32_t i=0;i<s->pick_count;++i) {
            GrantPick pick=s->grant_picks[i];
            if (resolve_pick(world,&pick)) s->grant_picks[live++]=pick;
        }
        s->pick_count=live;
        return (int32_t)live;
    }
    Byte *grant=active_grant(world,r->amount);
    uint32_t hash=grant_hash(grant);
    if (!hash || !grant_objective(world,r->amount)) return r->mode==CheatRead ? 0 : -1;
    uint32_t pos=0;
    while (pos<s->pick_count && (s->grant_picks[pos].grant!=grant || s->grant_picks[pos].name_hash!=hash)) ++pos;
    if (r->mode==CheatRead) return pos<s->pick_count;
    if (r->mode==CheatDisable) {
        if (pos<s->pick_count) s->grant_picks[pos]=s->grant_picks[--s->pick_count];
        return 1;
    }
    if (r->mode!=CheatEnable) return -1;
    if (pos==s->pick_count) {
        if (!reserve_grants(s,s->pick_count+1)) return -1;
        s->grant_picks[s->pick_count++]=(GrantPick){grant,r->amount,hash};
    }
    return 1;
}
