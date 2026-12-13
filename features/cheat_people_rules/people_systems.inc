/* Keep one-shot operations on the same synchronized game thread as the existing
   prisoner editor. Native object IDs are rechecked even when a slot was reused. */
#include "../cheat_area/batch.h"
enum { RepairHealth = 90, Regenerate = 91, TreatmentRate = 92, MoraleLock = 97, InmateFunds = 103,
       InmateAge = 104, Treat=95, AddictionBlock=96, Grade=111, Qualify=112, Learning=137, Cure = 93, Resist = 94, StrikeBlock = 98, Suppress = 105, Penalty = 109, Risk = 110, PassParole = 136, PreventRecruitment = 132, DissolveGang = 135 };
extern void NativeUpdateBio(Byte *bio);
extern void NativeUpdateClimate(Byte *manager, float step);

#include "inmate_terms.inc"
static void forget_terms(void) { if (InmateTerms) InmateTerms->count=0; }
extern void NativeRemoveDrugNeed(Byte *needs,uint32_t kind);
extern void NativeResetAlcohol(Byte *need,const Byte *definition);
extern Byte *const NativeNeedDefs;
extern const int32_t NativeNeedCount;
extern float NativeLearning(Byte *manager,Byte *program,const uint64_t *handle);
extern void NativePassedCourse(Byte *experience,uint32_t kind,bool passed);
float LearningFactor(Byte *manager, Byte *program,const uint64_t *handle) {
    const float value=NativeLearning(manager,program,handle);
    if(!CheatRules.world || CheatRules.world!=current_world())return value;
    const uint32_t course=program ? READ(uint32_t,program,0x34):0;
    uint32_t specific=valid_course(course)?CheatRules.course_rates[course]:0;
    return value*(specific?(float)specific:(float)CheatRules.learning/100.0f);
}
static bool treat_addiction(Byte *a,uint32_t kind,bool write) {
    Byte *needs=a+0xda0;
    uint32_t index=kind+16;
    Byte **list=READ(Byte **,needs,0x28);
    if(!list || READ(Byte *,needs,0x20)!=a || READ(int32_t,needs,0x34)<=(int32_t)index ||
       READ(int32_t,needs,0x34)>256 || !list[index] || READ(uint32_t,list[index],0x20)!=index)return false;
    /* Same per-treatment operations as native successful Methadone and AA. */
    if(kind==0) {
        if(write) NativeRemoveDrugNeed(needs,index);
    } else {
        if(!NativeNeedDefs || NativeNeedCount<=17 || !(READ(float,list[index],0x30)>0))return false;
        if(write) NativeResetAlcohol(list[index],NativeNeedDefs+0x770);
    }
    return true;
}

static uint32_t qualification_course(uint32_t kind) {
    /* Whitelist the stock labour programs. Never grade parole or DLC hearings. */
    return kind==0?1:kind==1?2:kind==2?3:kind==3?5:kind==4?20:0;
}
static int32_t qualification_state(Byte *actor,uint32_t kind) {
    const uint32_t course=qualification_course(kind);
    if(!course)return -1;
    const uint32_t *passed=READ(const uint32_t *,actor,0xe90);
    uintptr_t end=READ(uintptr_t,actor,0xe98);
    if (!passed || end<(uintptr_t)passed || end-(uintptr_t)passed<4*(course+1) || CourseDefinitionCount<=(int32_t)course ||
         READ(Byte *,actor,0xe50)!=actor || !READ(Byte *,actor,0xe60))return -1;
    return passed[course]!=0;
}
static bool qualify(Byte *actor,uint32_t kind,bool write) {
    if(qualification_state(actor,kind)!=0)return false;
    if(write) NativePassedCourse(actor+0xe50,qualification_course(kind),true);
    return !write || qualification_state(actor,kind)==1;
}
extern void NativeBeginStrike(Byte *manager, uint32_t reason);
void BeginStrikeIfAllowed(Byte *manager, uint32_t reason) {
    if(reason==0x15 && CheatRules.prevent_strikes && CheatRules.world && CheatRules.world==current_world()) return;
    NativeBeginStrike(manager,reason);
}
/* The shipped status table contains separate flags for infection (zombies),
   wounds, temperature, and illness. Never change the former three. */
enum { Ailments=(1u<<12)|(1u<<13)|(1u<<16)|(1u<<23)|(1u<<25) };
extern void NativeGiveStatus(Byte *effects,uint32_t kind,float amount);
extern void NativeRaiseStatus(Byte *effects,uint32_t kind,float amount);
static bool resisted(uint32_t kind) {
    if(kind>=28 || !(Ailments&(1u<<kind)))return false;
    const uint32_t bit=kind==12?1:kind==13?2:kind==16?4:kind==23?8:16;
    return (CheatRules.avoid_illness || (CheatRules.illness_mask&bit)) &&
           CheatRules.world && CheatRules.world==current_world();
}
void GiveStatusIfAllowed(Byte *effects,uint32_t kind,float amount) {
    if(!resisted(kind)) NativeGiveStatus(effects,kind,amount);
}
void RaiseStatusIfAllowed(Byte *effects,uint32_t kind,float amount) {
    if(!resisted(kind)) NativeRaiseStatus(effects,kind,amount);
}
static bool clear_effects(Byte *actor,uint32_t mask,bool write) {
    Byte *effects=actor+0x3c8;
    const uint32_t bits=READ(uint32_t,effects,0x620)&mask;
    if (!bits) return false;
    if (write) {
        for(uint32_t n=1;n<28;n++) if(bits&(1u<<n)) {
            Byte *entry=effects+n*0x38;
            WRITE(float,entry,0)=0;
            WRITE(float,entry,4)=0;
            WRITE(uint32_t,entry,0x34)=0;
        }
        WRITE(uint32_t,effects,0x620)&=~bits;
        WRITE(uint32_t,effects,0x628)&=~bits;
    }
    return true;
}

static void maintain_suppression(Byte *actor,uint8_t value) {
    if(value==1) {clear_effects(actor,2,true);return;}
    Byte *status=actor+0x3c8;
    const float goal=(float)(value-1)*0.01f;
    /* The stock routine scales normalized strength by the status definition,
       stamps the time and sets the mask. The stored float is not a ratio. */
    NativeGiveStatus(status,1,goal);
}

static bool active_member(const Byte *actor, uint32_t slot) {
    return actor && READ(uint32_t,actor,0x3c) == slot && READ(uint32_t,actor,0x38) != UINT32_MAX &&
           !actor[0x6c] && !actor[0x70];
}

static bool valid_area(Byte *world,const CheatRequest *q) {
    if (q->left == -1 && q->top == -1 && q->right == -1 && q->bottom == -1)
        return q->target == UINT64_MAX;
    return q->left >= 0 && q->top >= 0 && q->left <= q->right && q->top <= q->bottom &&
        q->right < READ(int32_t,world,0x60) && q->bottom < READ(int32_t,world,0x64);
}

static bool person_in_scope(const Byte *actor,const CheatRequest *q) {
    if (q->left == -1) return true;
    if (q->target != UINT64_MAX)
        return CheatValidTarget(q->target) && READ(uint64_t,actor,0x38) == q->target;
    return CheatWithin(q,READ(float,actor,0x48),READ(float,actor,0x4c));
}

bool BlockNewAddiction(const Byte *actor,uint32_t kind) {
    if(kind>1 || !CheatRules.world || CheatRules.world!=current_world())return false;
    if(CheatRules.no_addiction[kind])return true;
    if(!actor || READ(uint32_t,actor,0x40)!=Prisoner)return false;
    const Terms *t=terms_for(READ(uint64_t,actor,0x38));
    return t && (t->addictions&(1u<<kind));
}
static uint32_t term_field(const Terms *t,const CheatRequest *q) {
    if(q->id==AddictionBlock)return (t->addictions&(1u<<(q->kind-2)))?2:0;
    if(q->id==Grade)return q->kind==5?t->education:t->grades[q->kind];
    if(q->id==Suppress)return t->suppression;
    return q->id==Risk?t->risk:t->cash;
}

#include "live_read.h"
static int32_t change_people(Byte *world,const CheatRequest *q,PeopleSample *sample) {
    const bool batch=(q->id==Qualify && q->kind==5) || (q->id==Treat && q->kind==2);
    const bool held=q->id==Qualify && q->mode==CheatRead && q->amount==UINT32_MAX;
    if(batch && !sample && (held || q->mode!=CheatRead) && (!q->flags || q->flags>=(1u<<q->kind)))return -1;
    const bool full = q->id == DissolveGang;
    const uint32_t gang_mode = READ(uint32_t,world,0x4644);
    if (full && (gang_mode == 0 || gang_mode > 4 || q->kind > 2)) return -1;
    const bool lock=q->id==AddictionBlock || q->id==Grade || (q->id==Suppress && q->kind==1) || q->id==Risk || (q->id==InmateFunds && q->kind==3);
    if (lock && q->mode==CheatRead) {
        if (CheatRules.world==world && InmateTerms) for(uint32_t j=0;j<InmateTerms->count;j++) {
            const Terms t=InmateTerms->rows[j]; const uint32_t v=term_field(&t,q);
            const Byte *a=v?find_actor(world,t.id):NULL;
            if(a && READ(uint64_t,a,0x38)==t.id && person_in_scope(a,q)) return (int32_t)(v-1);
        }
        return q->id==AddictionBlock?0:-1;
    }
    if (q->mode == CheatRead && !held) return q->id == RepairHealth ? 100 : q->id == InmateAge ? 25 : 0;
    if ((!held && q->mode != CheatApply && q->mode != CheatPreview && !(lock && q->mode==CheatDisable)) || !valid_area(world,q)) return -1;
    if ((q->id == RepairHealth && (q->amount > 100 || !q->amount)) ||
        (q->id == InmateAge && (q->amount < 18 || q->amount > 120)) ||
        (q->id == InmateFunds && (q->kind > 3 || q->amount > FundsAmountLimit))) return -1;
    if (((q->id==Grade || q->id==Risk || q->id==Suppress) && q->amount>100) || (q->id==Penalty && q->amount>1440)) return -1;
    const bool write = q->mode == CheatApply || q->mode == CheatDisable;
    const int32_t count=READ(int32_t,world,0x44b4);
    Byte *const *objects=READ(Byte **,world,0x44b8);
    const Byte *present=READ(const Byte *,world,0x44c0);
    if(!objects || !present || count<0 || count>0x400000) return -1;
    if (lock && write) bind_world(world);
    const uint32_t gang=gang_number(q->kind+1,gang_mode==1?2:5);
    int32_t changed=0;
    bool measured=false;
    for (int32_t i=0;i<count;++i) {
        Byte *actor=present[i]?objects[i]:0;
        if (!active_member(actor,(uint32_t)i)) continue;
        const uint32_t type=READ(uint32_t,actor,0x40);
        if (type==Prisoner ? actor[0x30a] : ((q->id!=RepairHealth && q->id!=Cure) || !staff_kind(type))) continue;
        if (!person_in_scope(actor,q)) continue;
        // Being temporarily unavailable for work does not imply death.
        const float injury=READ(float,actor,0x68);
        if (!(injury>=0.0f && injury<1.0f)) continue;
        if (!full && q->id!=RepairHealth && q->id!=Cure && q->mode!=CheatDisable && ActorUnavailable(actor)) continue;
        const uint64_t handle=READ(uint64_t,actor,0x38);
        if (find_actor(world,handle)!=actor) continue;
        if(sample) {
            if(q->id==RepairHealth) {
                const uint32_t hp=(uint32_t)(100.0-100.0*(double)injury+0.5);
                if(!sample->eligible || sample->low>hp) sample->low=hp;
                if(sample->high<hp) sample->high=hp;
            } else if(q->id==AddictionBlock) {
                const Terms *t=CheatRules.world==world?terms_for(handle):NULL;
                if(t && term_field(t,q))++sample->personal;
                sample->global=CheatRules.world==world && CheatRules.no_addiction[q->kind-2];
            } else if(q->id==Qualify) {
                for(uint32_t k=0;k<5;k++) {
                    const int32_t owned=qualification_state(actor,k);
                    if(owned<0)return -1;
                    sample->held[k]+=(uint32_t)owned;
                }
            } else {
                const float money=READ(float,actor,0xaac);
                if(!(money>=0 && money<=FundsAmountLimit))continue;
                sample->identity=(sample->identity^handle)*UINT64_C(1099511628211);
                sample->total+=(double)money;
            }
            ++sample->eligible;
            if(q->id!=InmateFunds)continue;
        }
        if(held) {
            const uint32_t selected=batch?q->flags:1u<<q->kind;
            bool complete=true;
            for(uint32_t k=0;k<5;++k) if(selected&(1u<<k)) {
                const int32_t has=qualification_state(actor,k);
                if(has<0)return -1;
                if(!has)complete=false;
            }
            measured=true;
            if(!complete)continue;
        } else if (full) {
            if (READ(uint32_t,actor,0xef8)!=gang) continue;
            const CheatRequest leave = {.id=Gang,.mode=q->mode,.target=handle};
            if (gang_membership(world,&leave,actor) != 1) continue;
        } else if (q->id==RepairHealth) {
            const float damage=READ(float,actor,0x68), goal=(float)(100-q->amount)*0.01f;
            if (!(damage>goal && damage<1.0f)) continue;
            if (write) WRITE(float,actor,0x68)=goal;
        } else if(batch) {
            bool any=false;
            for(uint32_t k=0;k<q->kind;k++) if(q->flags&(1u<<k)) {
                const bool matched=q->id==Qualify?qualify(actor,k,write):treat_addiction(actor,k,write);
                if(matched)any=true;
            }
            if(!any)continue;
        } else if(q->id==Qualify) {
            if(!qualify(actor,q->kind,write))continue;
        } else if(q->id==Treat) {
            if(!treat_addiction(actor,q->kind,write))continue;
        } else if(q->id==Cure) {
            if(!clear_effects(actor,Ailments,write))continue;
        } else if(q->id==Suppress && !lock) {
            if(!q->amount) { if(!clear_effects(actor,2,write))continue; }
            else if (write) NativeGiveStatus(actor+0x3c8,1,(float)q->amount*0.01f);
        } else if (q->id==Penalty) {
            if (!set_penalty(world,(uint32_t)i,handle,q,write)) continue;
        } else if (lock) {
            if(q->id==Grade && !grade_vector(actor))continue;
            Terms *t=terms_for(handle);
            if (q->mode==CheatDisable && (!t || !term_field(t,q))) continue;
            if (write) {
                if(!t) {
                    uint32_t n=InmateTerms?InmateTerms->count:0;
                    if (n>=65536 || !reserve_terms(n+1)) return -1;
                    t=&InmateTerms->rows[InmateTerms->count++];
                    *t=(Terms){handle,0,0};
                }
                uint32_t value=q->mode==CheatDisable?0:q->amount+1;
                if(q->id==AddictionBlock) {
                    const uint8_t bit=(uint8_t)(1u<<(q->kind-2));
                    if(value)t->addictions|=bit;
                    else t->addictions&=(uint8_t)~bit;
                } else if (q->id==Grade) {
                    if(q->kind==5)t->education=(uint8_t)value;
                    else t->grades[q->kind]=(uint8_t)value;
                    ComputeGradesWithRules(actor+0xe50);
                } else if(q->id==Suppress) {
                    t->suppression=(uint8_t)value;
                    if(value)maintain_suppression(actor,(uint8_t)value);
                } else if (q->id==Risk) t->risk=value;
                else { t->cash=value; if(value) WRITE(float,actor,0xaac)=(float)q->amount; }
            }
        } else if (q->id==InmateFunds) {
            Terms *t=CheatRules.world==world?terms_for(handle):NULL;
            if (t && t->cash) continue;
            const float cash=READ(float,actor,0xaac);
            if (!(cash>=0.0f && cash<=FundsAmountLimit)) continue;
            const double delta=(double)q->amount;
            const double next=q->kind==1 ? cash+delta : q->kind==2 ? cash-delta : delta;
            if (next<0 || next>FundsAmountLimit || cash==(float)next) continue;
            if(sample)sample->change+=(double)(float)next-(double)cash;
            if (write) WRITE(float,actor,0xaac)=(float)next;
        } else if (q->id==InmateAge) {
            const float age=READ(float,actor,0xd08);
            if (!(age>0 && age<=150) || age==(float)q->amount) continue;
            if (write) {
                WRITE(float,actor,0xd08)=(float)q->amount;
                NativeUpdateBio(actor+0xcb0);
            }
        } else return -1;
        ++changed;
        if (q->target!=UINT64_MAX) break;
    }
    return held && !measured?-1:changed;
}

/* This companion to the normal preview collects totals while applying exactly
   the same eligibility predicates, and never invokes a mutating mode. */
int32_t CheatPeopleSnapshot(const CheatRequest *q,PeopleSample *out) {
    Byte *world=current_world();
    if(!q || !out || !world || q->mode!=CheatPreview)return -1;
    *out=(PeopleSample){0};
    if(q->id==MoraleLock && !q->kind) {
        const float value=READ(float,world,0x2064);
        if(!(value>=0 && value<=100))return -1;
        out->low=out->high=(uint32_t)(value+0.5f);
        return 1;
    }
    if(!((q->id==InmateFunds && q->kind<3) || (q->id==RepairHealth && !q->kind) ||
         (q->id==AddictionBlock && q->kind>=2 && q->kind<=3) || (q->id==Qualify && q->kind==5)))return -1;
    if(Game[0x3b80])WaitForPrisonUpdate(Game);
    if(current_world()!=world || change_people(world,q,out)<0 || !out->eligible)return -1;
    return 1;
}

/* The initial intake and explicit rank editor keep the native join routine.
   Only the two in-prison recruitment call sites pass through this wrapper. */
bool CheckGangRecruitment(Byte *manager,Byte *actor,uint32_t gang,bool initial) {
    const Byte *world=current_world();
    if (world && !initial && manager==world+0x11a0 && CheatRules.world==world && CheatRules.recruitment) {
        const uint32_t mode=READ(uint32_t,world,0x4644);
        if (mode && mode<=4)
            for (uint32_t i=0;i<3;i++)
                if ((CheatRules.recruitment&(1u<<i)) && gang==gang_number(i+1,mode==1?2:5)) return false;
    }
    return NativeJoinGang(manager,actor,gang,initial);
}

static int32_t people_options(Byte *world,const CheatRequest *q) {
    const bool usable=world==CheatRules.world;
    if(q->id==Learning && q->kind==1) {
        if(q->mode==CheatRead && q->flags==UINT32_MAX) {
            if(usable)for(uint32_t c=1;c<64;c++)if(CheatRules.course_rates[c])return 1;
            return 0;
        }
        if(!valid_course(q->flags))return -1;
        if(q->mode==CheatRead)return usable?CheatRules.course_rates[q->flags]*100:0;
        if(q->mode!=CheatDisable && ((q->mode!=CheatApply && q->mode!=CheatEnable) || !cheat_valid_rate(q->amount)))return -1;
        bind_world(world);
        CheatRules.course_rates[q->flags]=q->mode==CheatDisable?0:(uint8_t)(q->amount/100);
        return 1;
    }
    if (q->mode==CheatRead) {
        if(q->id==AddictionBlock) return usable && CheatRules.no_addiction[q->kind];
        if(q->id==TreatmentRate) return usable?CheatRules.treatment_rate:100;
        if(q->id==Learning) return usable?CheatRules.learning:100;
        if (q->id==StrikeBlock) return usable && CheatRules.prevent_strikes;
        if (q->id==Resist) return usable && (q->kind?!!(CheatRules.illness_mask&(1u<<(q->kind-1))):CheatRules.avoid_illness);
        if (q->id==PassParole) return usable && (q->kind?!!(CheatRules.parole_mask&(1u<<q->kind)):CheatRules.parole);
        if (q->id==MoraleLock) return usable && CheatRules.morale ? (int32_t)CheatRules.morale-1 : -1;
        if (q->id==Regenerate) return usable ? CheatRules.recovery[q->kind] : 0;
        return usable && (CheatRules.recruitment&(1u<<q->kind));
    }
    if (q->mode!=CheatApply && q->mode!=CheatEnable && q->mode!=CheatDisable) return -1;
    const bool off=q->mode==CheatDisable;
    if (q->id==Learning || q->id==TreatmentRate) {
        if (!off && !cheat_valid_rate(q->amount))return -1;
        bind_world(world);
        if (q->id==TreatmentRate) {
            CheatRules.treatment_rate=off?100:(uint16_t)q->amount;
            CheatRules.treatment=(float)CheatRules.treatment_rate/100.0f;
            return CheatRules.treatment_rate;
        }
        CheatRules.learning=off?100:(uint16_t)q->amount;
        return CheatRules.learning;
    }
    if (!off && q->id!=PreventRecruitment && q->amount>100) return -1;
    bind_world(world);
    if(q->id==AddictionBlock) CheatRules.no_addiction[q->kind]=!off;
    else if (q->id==StrikeBlock) CheatRules.prevent_strikes=!off;
    else if (q->id==Resist) {
        if(!q->kind)CheatRules.avoid_illness=!off;
        else if(off)CheatRules.illness_mask&=(uint8_t)~(1u<<(q->kind-1));
        else CheatRules.illness_mask|=(uint8_t)(1u<<(q->kind-1));
    }
    else if (q->id==PassParole) {
        if(!q->kind)CheatRules.parole=!off;
        else if(off)CheatRules.parole_mask&=(uint8_t)~(1u<<q->kind);
        else CheatRules.parole_mask|=(uint8_t)(1u<<q->kind);
    }
    else if (q->id==MoraleLock) {
        CheatRules.morale=off ? 0 : (uint8_t)(q->amount+1);
        if (!off) WRITE(float,world,0x2064)=(float)q->amount;
    } else if (q->id==Regenerate) {
        if (!CheatRules.recovery[0] && !CheatRules.recovery[1]) CheatRules.next_heal=READ(double,world,0x80)+5;
        CheatRules.recovery[q->kind]=off ? 0 : (uint8_t)q->amount;
    } else {
        const uint8_t bit=(uint8_t)(1u<<q->kind);
        if (off) CheatRules.recruitment&=(uint8_t)~bit;
        else CheatRules.recruitment|=bit;
    }
    return off?0:1;
}

void UpdatePeopleClimate(Byte *manager,float step) {
    NativeUpdateClimate(manager,step);
    Byte *world=current_world();
    if (!world || CheatRules.world!=world || manager!=world+0x2028) return;
    tick_terms(world);
    if (CheatRules.morale) WRITE(float,world,0x2064)=(float)(CheatRules.morale-1);
    if (!CheatRules.recovery[0] && !CheatRules.recovery[1]) return;
    const double now=READ(double,world,0x80);
    if (!(now>=CheatRules.next_heal)) return;
    CheatRules.next_heal=now+5;
    const int32_t count=READ(int32_t,world,0x44b4);
    Byte *const *objects=READ(Byte **,world,0x44b8);
    const Byte *present=READ(const Byte *,world,0x44c0);
    if (!objects || !present || count<0 || count>0x400000) return;
    for (int32_t i=0;i<count;i++) {
        Byte *actor=present[i]?objects[i]:0;
        if (!active_member(actor,(uint32_t)i)) continue;
        const float damage=READ(float,actor,0x68);
        if (!(damage>0 && damage<1.0f)) continue;
        const uint32_t type=READ(uint32_t,actor,0x40);
        if (type==Prisoner ? actor[0x30a] : !staff_kind(type)) continue;
        const uint8_t amount=CheatRules.recovery[type==Prisoner];
        if (amount && !ActorUnavailable(actor)) {
            const float heal=(float)amount*0.01f;
            WRITE(float,actor,0x68)=damage>heal?damage-heal:0;
        }
    }
}
