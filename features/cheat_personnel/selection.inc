/* Per-entry stable handle snapshots. Never retain actor pointers across frames. */
extern PeopleBatchState *CheatPeopleState;
#define PeopleState (*CheatPeopleState)
extern void *PeopleAllocate(size_t bytes);
extern void PeopleFree(void *memory);
static bool people_same_world(const Byte *world) {
    return CheatPeopleState && PeopleState.epoch == CheatPeopleEpoch && world && PeopleState.world == world && PeopleState.tiles == GET(const void *, world, 0x48e8) &&
        GET(double, world, 0x80) >= PeopleState.clock;
}
static void people_bind(Byte *world) {
    if (people_same_world(world)) return;
    if (!CheatPeopleState) {
        CheatPeopleState = PeopleAllocate(sizeof(*CheatPeopleState));
        if (!CheatPeopleState) return;
        Byte *bytes = (Byte *)CheatPeopleState;
        for (size_t i = 0; i < sizeof(*CheatPeopleState); ++i) bytes[i] = 0;
    }
    PeopleState.epoch = CheatPeopleEpoch;
    PeopleState.world = world;
    PeopleState.tiles = GET(const void *, world, 0x48e8);
    PeopleState.clock = GET(double, world, 0x80);
    PeopleState.policy_count = 0;
    if (PeopleState.policies) {for(uint32_t i=0;i<PeopleState.capacity;++i)if(PeopleState.policies[i].until)PeopleFree(PeopleState.policies[i].until);PeopleFree(PeopleState.policies);}
    PeopleState.policies = 0; PeopleState.capacity = 0;
    for (uint32_t i = 0; i < PeopleSelectionSlots; ++i) {
        if (PeopleState.selection[i].handles) PeopleFree(PeopleState.selection[i].handles);
        PeopleState.selection[i] = (PeopleSelection){0};
    }
}
static Byte *people_resolve(Byte *world, uint64_t handle, uint32_t group) {
    if ((uint32_t)handle == UINT32_MAX || (uint32_t)(handle >> 32) == UINT32_MAX) return 0;
    const uint32_t slot = (uint32_t)(handle >> 32);
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0 || slot >= (uint32_t)count || !present[slot]) return 0;
    Byte *actor = objects[slot];
    if (!actor || GET(uint64_t, actor, 0x38) != handle || actor[0x6c] || actor[0x70]) return 0;
    const float x = GET(float, actor, 0x48), y = GET(float, actor, 0x4c);
    if (!(x >= 0 && y >= 0 && x < GET(int32_t, world, 0x60) && y < GET(int32_t, world, 0x64))) return 0;
    const uint32_t kind = GET(uint32_t, actor, 0x40);
    if (kind == Prisoner) return group != 1 && !actor[0x30a] ? actor : 0;
    return group != 0 && is_staff(kind) ? actor : 0;
}
static Byte *people_needs(Byte *actor) {
    if (!actor) return 0;
    typedef Byte *(*GetNeeds)(Byte *);
    const Byte *vtable=GET(const Byte *,actor,0);
    if(!vtable)return 0;
    GetNeeds get=GET(GetNeeds,vtable,0x158);
    if(!get)return 0;
    Byte *needs=get(actor);
    const int32_t count=needs?GET(int32_t,needs,0x34):0;
    return needs&&GET(const Byte *,needs,0x20)==actor&&count>1&&count<=NeedLimit&&GET(const void *,needs,0x28)?needs:0;
}
static bool people_eligible(uint32_t slot,Byte *actor) {
    if(!actor)return false;
    if(slot==0)return !IsActorIncapacitated(actor);
    return slot>=1&&slot<=4?people_needs(actor)!=0:true;
}
uint64_t CheatPickPerson(const CheatRequest *request) {
    Byte *world=current_world();
    if(!world||!request||request->kind>2||request->amount>=PeopleSelectionSlots)return UINT64_MAX;
    if(people_eligible(request->amount,people_resolve(world,request->target,request->kind)))return request->target;
    const int32_t count=GET(int32_t,world,0x44b4);
    Byte *const *objects=GET(Byte **,world,0x44b8);
    const Byte *present=GET(const Byte *,world,0x44c0);
    if(!objects||!present||count<=0||count>1048576)return UINT64_MAX;
    uint64_t found=UINT64_MAX;
    for(int32_t i=0;i<count;++i){
        Byte *actor=present[i]?objects[i]:0;if(!actor)continue;
        const uint64_t handle=GET(uint64_t,actor,0x38);
        if(!people_eligible(request->amount,people_resolve(world,handle,request->kind)))continue;
        const float x=GET(float,actor,0x48),y=GET(float,actor,0x4c);
        if(!(x>=request->left&&x<(float)request->right+1&&y>=request->top&&y<(float)request->bottom+1))continue;
        if(found!=UINT64_MAX)return UINT64_MAX;
        found=handle;
    }
    return found;
}
int32_t CheatCommitPeopleSelection(const CheatRequest *request,uint32_t scope) {
    if(!request)return -1;
    const PeopleSelectionRequest selection={request->amount,scope,request->kind,CheatApply,
        request->left,request->top,request->right,request->bottom,request->target};
    const int32_t selected = CheatSelectPeople(&selection);
    return selected > 0 ? selected : -1;
}
int32_t CheatSelectPeople(const PeopleSelectionRequest *request) {
    Byte *world = current_world();
    if (!request || !world || request->slot >= PeopleSelectionSlots || request->group > 2 || request->scope < 1 || request->scope > 3) return -1;
    if ((request->slot == 0 && request->group != 0) ||
        ((request->slot == 1 || request->slot == 3) && request->group != 1) ||
        ((request->slot == 2 || request->slot == 4) && request->group != 0) ||
        (request->slot == 5 && request->group != 2)) return -1;
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    if (current_world() != world) return -1;
    people_bind(world);
    if (!CheatPeopleState) return -1;
    PeopleSelection *selection = &PeopleState.selection[request->slot];
    if (request->mode == CheatRead) return CheatPeopleCount(request->slot);
    if (request->mode == CheatDisable) { if (selection->handles) PeopleFree(selection->handles); *selection = (PeopleSelection){0}; return 0; }
    if (request->mode != CheatApply && request->mode != CheatPreview) return -1;
    if (request->scope != 3 && (request->left < 0 || request->top < 0 || request->right < request->left || request->bottom < request->top ||
        request->right >= GET(int32_t, world, 0x60) || request->bottom >= GET(int32_t, world, 0x64))) return -1;
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count < 0 || count > 1048576) return -1;
    uint32_t found = 0, capacity = 0;
    uint64_t *next = 0;
    /* Validate capacity before replacing the previous snapshot. */
    for (uint32_t pass = 0; pass < (request->mode == CheatApply ? 2u : 1u); ++pass) {
        found = 0;
        for (int32_t i = 0; i < count; ++i) {
            Byte *actor = present[i] ? objects[i] : 0;
            if (!actor) continue;
            const uint64_t handle = GET(uint64_t, actor, 0x38);
            if (!people_resolve(world, handle, request->group)) continue;
            if (!people_eligible(request->slot,actor)) continue;
            if (request->scope == 1 && request->target != UINT64_MAX) {
                if (handle != request->target) continue;
            } else if (request->scope != 3) {
                const float x = GET(float, actor, 0x48), y = GET(float, actor, 0x4c);
                if (!(x >= request->left && x < (float)request->right + 1 && y >= request->top && y < (float)request->bottom + 1)) continue;
            }
            if (pass) {
                /* A changed population must not overflow or replace the prior selection. */
                if (found >= capacity) { if (next) PeopleFree(next); return -1; }
                next[found] = handle;
            }
            ++found;
        }
        /* A point must identify exactly one eligible actor, never silently pick a stacked actor. */
        if (request->scope == 1 && found != 1) {
            if (next) PeopleFree(next);
            return found || pass ? -1 : 0;
        }
        if (!pass && !found) return 0;
        if (pass && found != capacity) { PeopleFree(next); return -1; }
        if (!pass && request->mode == CheatApply && found) {
            capacity = found;
            next = PeopleAllocate((size_t)found * sizeof(*next));
            if (!next) return -1;
        }
    }
    if (request->mode == CheatApply) { if (selection->handles) PeopleFree(selection->handles); selection->handles = next; selection->count = found; selection->group = request->group; }
    return (int32_t)found;
}
int32_t CheatPeopleCount(uint32_t slot) {
    Byte *world = current_world();
    if (slot >= PeopleSelectionSlots || !people_same_world(world)) return 0;
    const PeopleSelection *selection = &PeopleState.selection[slot];
    int32_t count = 0;
    for (uint32_t i = 0; i < selection->count; ++i) if (people_eligible(slot,people_resolve(world, selection->handles[i], selection->group))) ++count;
    return count;
}
uint64_t CheatSelectedPerson(uint32_t slot, uint32_t index) {
    Byte *world = current_world();
    if (slot >= PeopleSelectionSlots || !people_same_world(world)) return UINT64_MAX;
    const PeopleSelection *selection = &PeopleState.selection[slot];
    for (uint32_t i = 0; i < selection->count; ++i) if (people_eligible(slot,people_resolve(world, selection->handles[i], selection->group)) && !index--) return selection->handles[i];
    return UINT64_MAX;
}
int32_t CheatSelectedPeople(uint32_t slot, uint64_t *handles, uint32_t limit) {
    if (slot >= PeopleSelectionSlots || (limit && !handles)) return -1;
    Byte *world=current_world();
    if (!limit || !people_same_world(world)) return 0;
    const PeopleSelection *selection=&PeopleState.selection[slot];
    uint32_t written=0;
    for(uint32_t i=0;i<selection->count && written<limit;++i) {
        const uint64_t handle=selection->handles[i];
        if(people_eligible(slot,people_resolve(world,handle,selection->group))) handles[written++]=handle;
    }
    return (int32_t)written;
}
/* Direct native object-slot index with full generation/handle verification: O(1), including misses. */
static bool ensure_person_policies(Byte *world) {
    const int32_t count = GET(int32_t, world, 0x44b4);
    if (count < 0 || count > 1048576) return false;
    if ((uint32_t)count <= PeopleState.capacity) return true;
    PersonNeedPolicy *next = PeopleAllocate((size_t)count * sizeof(*next));
    if (!next) return false;
    for (uint32_t i = 0; i < (uint32_t)count; ++i) next[i] = i < PeopleState.capacity ? PeopleState.policies[i] : (PersonNeedPolicy){0};
    if (PeopleState.policies) PeopleFree(PeopleState.policies);
    PeopleState.policies = next; PeopleState.capacity = (uint32_t)count;
    return true;
}
static PersonNeedPolicy *find_person_policy(uint64_t handle, bool create) {
    const uint32_t slot = (uint32_t)(handle >> 32);
    if (slot >= PeopleState.capacity) return 0;
    PersonNeedPolicy *policy = &PeopleState.policies[slot];
    if (policy->reserved == 1 && policy->handle == handle) return policy;
    if (!create) return 0;
    if (policy->reserved != 1) ++PeopleState.policy_count;
    *policy = (PersonNeedPolicy){.handle = handle, .reserved = 1};
    return policy;
}
static uint64_t active_person_satisfied(const PersonNeedPolicy *policy, double clock) {
    uint64_t active = policy->satisfied & policy->held;
    uint64_t timed = policy->satisfied & ~policy->held;
    while (timed && policy->until) {
        const uint32_t need = (uint32_t)__builtin_ctzll(timed);
        if (clock < policy->until[need]) active |= UINT64_C(1)<<need;
        timed &= timed - 1;
    }
    return active;
}
static void prune_person_policies(Byte *world) {
    const double clock = GET(double, world, 0x80);
    for (uint32_t i = 0; i < PeopleState.capacity; ++i) {
        PersonNeedPolicy *policy = &PeopleState.policies[i];
        if (policy->reserved != 1) continue;
        policy->satisfied = active_person_satisfied(policy,clock);
        policy->held &= policy->satisfied;
        if (!people_resolve(world, policy->handle, 2) || (!policy->frozen && !policy->satisfied)) {
            if(policy->until)PeopleFree(policy->until);
            *policy=(PersonNeedPolicy){0};--PeopleState.policy_count;
        }
    }
}
static uint64_t person_need_mask(const Byte *actor, double clock) {
    if (!people_same_world(current_world()) || !PeopleState.policy_count || !people_resolve((Byte *)current_world(),GET(uint64_t,actor,0x38),2)) return 0;
    const PersonNeedPolicy *policy=find_person_policy(GET(uint64_t,actor,0x38),false);
    return policy ? policy->frozen | active_person_satisfied(policy,clock) : 0;
}
static int32_t people_needs_apply(const PeopleNeedRequest *request, const uint32_t *hours, uint64_t held) {
    Byte *world = current_world();
    if (!request || !world || request->slot >= PeopleSelectionSlots || request->group > 1 || request->hours > HoursLimit || request->freeze > 1 || request->hold > 1) return -1;
    if(held & ~request->needs) return -1;
    uint64_t timed=0;
    for(uint32_t i=0;i<64;++i)if(request->needs&(UINT64_C(1)<<i)){
        const uint32_t duration=hours?hours[i]:request->hours;
        if(duration>HoursLimit)return -1;
        if(duration && !(held&(UINT64_C(1)<<i)))timed|=UINT64_C(1)<<i;
    }
    const uint64_t persistent=held|timed;
    uint64_t allowed = request->group ? UINT64_C(0x1ff000000) : UINT64_C(0x4ffffe);
    if (NeedDefinitionCount > 0 && NeedDefinitionCount < 64) allowed &= (UINT64_C(1) << NeedDefinitionCount) - 1;
    if ((request->needs & ~allowed) || (!request->needs && !request->freeze && request->mode != CheatDisable)) return -1;
    if (request->mode != CheatApply && request->mode != CheatDisable && request->mode != CheatPreview && request->mode != CheatRead) return -1;
    if (!people_same_world(world)) return 0;
    if (request->mode == CheatRead) {
        if (!request->needs) return 0;
        const PeopleSelection *selection=&PeopleState.selection[request->slot];
        int32_t active=0;
        /* Read + hold queries personal assignments only, so that a group policy
           cannot be mistaken for a removable personal policy. A nonzero hours
           requests the shortest remaining timed duration in whole minutes. */
        int32_t minutes=0;
        for(uint32_t n=0;n<selection->count;++n){
            if(!people_needs(people_resolve(world,selection->handles[n],request->group)))continue;
            const PersonNeedPolicy *policy=find_person_policy(selection->handles[n],false);
            uint64_t mask=policy?(request->freeze?policy->frozen:active_person_satisfied(policy,GET(double,world,0x80))):0;
            if(request->hold){
                if(mask & request->needs)++active;
                if(request->hours && policy && policy->until && !request->freeze){
                    const double now=GET(double,world,0x80);
                    uint64_t remaining = mask & request->needs & ~policy->held;
                    while (remaining) {
                        const double dt = policy->until[__builtin_ctzll(remaining)] - now;
                        if(dt>0 && dt<=HoursLimit*60){
                            const int32_t whole=(int32_t)dt;
                            const int32_t rounded=whole+(dt>whole);
                            if(!minutes || rounded<minutes)minutes=rounded;
                        }
                        remaining &= remaining-1;
                    }
                }
            } else {
                if(same_world(world)){const NeedPolicy *group=&CheatPersonnelState.group[request->group];mask|=request->freeze?group->kinds:group->hold_all||GET(double,world,0x80)<group->until?UINT64_MAX:0;}
                if((mask&request->needs)==request->needs)++active;
            }
        }
        return request->hold && request->hours ? minutes : active;
    }
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    if (!people_same_world(current_world())) return -1;
    const PeopleSelection *selection = &PeopleState.selection[request->slot];
    /* One-shot satisfaction changes need values only. It must never release a
       previous timer, an indefinite hold or a freeze, nor allocate a policy. */
    if (!persistent && !request->freeze && request->mode != CheatDisable) {
        int32_t affected = 0;
        for (uint32_t i = 0; i < selection->count; ++i) {
            Byte *needs = people_needs(people_resolve(world,selection->handles[i],request->group));
            if (!needs) continue;
            if (request->mode == CheatApply) satisfy(needs,request->needs);
            ++affected;
        }
        return affected;
    }
    if (!ensure_person_policies(world)) return -1;
    prune_person_policies(world);
    uint32_t additions = 0, targets = 0;
    for (uint32_t n = 0; n < selection->count; ++n) {
        if (!people_needs(people_resolve(world, selection->handles[n], request->group))) continue;
        ++targets;
        if (!find_person_policy(selection->handles[n], false)) ++additions;
    }
    if (request->mode == CheatPreview) return (int32_t)targets;
    (void)additions;
    double **deadlines=0;
    if(request->mode!=CheatDisable&&!request->freeze&&timed&&selection->count){
        deadlines=PeopleAllocate((size_t)selection->count*sizeof(*deadlines));
        if(!deadlines)return -1;
        for(uint32_t n=0;n<selection->count;++n)deadlines[n]=0;
        for(uint32_t n=0;n<selection->count;++n){
            if(!people_needs(people_resolve(world,selection->handles[n],request->group)))continue;
            const PersonNeedPolicy *old=find_person_policy(selection->handles[n],false);
            if(old&&old->until)continue;
            deadlines[n]=PeopleAllocate(64*sizeof(double));
            if(!deadlines[n]){for(uint32_t j=0;j<n;++j)if(deadlines[j])PeopleFree(deadlines[j]);PeopleFree(deadlines);return -1;}
            for(uint32_t need=0;need<64;++need)deadlines[n][need]=0;
        }
    }
    uint32_t released=0;
    for (uint32_t n = 0; n < selection->count; ++n) {
        Byte *actor = people_resolve(world, selection->handles[n], request->group);
        if (!people_needs(actor)) continue;
        PersonNeedPolicy *policy = find_person_policy(selection->handles[n], request->mode != CheatDisable && request->needs && (request->freeze || persistent));
        if (policy) {
            if(request->mode==CheatDisable &&
               ((request->freeze?policy->frozen:policy->satisfied)&request->needs)) ++released;
            if (request->freeze) {
                if (request->mode == CheatDisable) policy->frozen &= ~request->needs;
                else policy->frozen |= request->needs;
            } else if (request->mode == CheatDisable) {
                policy->satisfied &= ~request->needs;policy->held &= ~request->needs;
                if(!policy->satisfied&&policy->until){PeopleFree(policy->until);policy->until=0;}
            } else {
                if(deadlines&&deadlines[n]){policy->until=deadlines[n];deadlines[n]=0;}
                policy->satisfied |= persistent;
                policy->held = (policy->held & ~persistent) | held;
                for(uint32_t need=1;need<64;++need)if(timed&(UINT64_C(1)<<need))
                    policy->until[need]=GET(double,world,0x80)+(hours?hours[need]:request->hours)*60.0;
                if(!policy->satisfied&&policy->until){PeopleFree(policy->until);policy->until=0;}
            }
        }
        if (request->mode != CheatDisable) {
            Byte *needs = people_needs(actor);
            if (needs) satisfy(needs, request->needs);
        }
    }
    if(deadlines){for(uint32_t n=0;n<selection->count;++n)if(deadlines[n])PeopleFree(deadlines[n]);PeopleFree(deadlines);}
    return (int32_t)(request->mode==CheatDisable?released:targets);
}

int32_t CheatPeopleNeeds(const PeopleNeedRequest *request) {
    return people_needs_apply(request,0,request&&request->hold?request->needs:0);
}
int32_t CheatPeopleNeedsBatch(const PeopleNeedBatchRequest *batch) {
    if(!batch || (!batch->freeze && !batch->hours))return -1;
    const PeopleNeedRequest request={batch->slot,batch->mode,batch->group,0,batch->needs,0,batch->freeze};
    return people_needs_apply(&request,batch->hours,batch->held);
}

int32_t CheatPeopleNeedActive(uint32_t group, uint32_t freeze) {
    Byte *world = current_world();
    if (!world || group > 1 || freeze > 1) return -1;
    int32_t count = 0;
    if (same_world(world)) {
        const NeedPolicy *policy = &CheatPersonnelState.group[group];
        if (freeze ? policy->kinds != 0 : policy->hold_all || GET(double, world, 0x80) < policy->until) ++count;
    }
    if (!people_same_world(world) || !PeopleState.policy_count) return count;
    for (uint32_t i = 0; i < PeopleState.capacity; ++i) {
        const PersonNeedPolicy *policy = &PeopleState.policies[i];
        if (!policy->reserved || !people_needs(people_resolve(world, policy->handle, group))) continue;
        if (freeze ? policy->frozen != 0 : active_person_satisfied(policy,GET(double,world,0x80)) != 0) ++count;
    }
    return count;
}

