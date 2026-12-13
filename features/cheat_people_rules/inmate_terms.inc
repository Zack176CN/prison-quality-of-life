/* A prisoner handle is the native pair of generation and slot. Overrides use
   the complete pair; a freed cell in the object table never transfers a rule. */
typedef struct { uint64_t id; uint32_t cash, risk; uint8_t grades[5], suppression, addictions, education; } Terms;
typedef struct { uint32_t count, capacity; Terms rows[]; } TermsList;
extern TermsList *InmateTerms;
extern float NativeReoffending(const Byte *record, void *report);

static bool reserve_terms(uint32_t want) {
    if (want>1048576) return false;
    if (!want || (InmateTerms && InmateTerms->capacity>=want)) return true;
    uint32_t n=16;
    while (n<want) n*=2;
    TermsList *s=RulesAllocate(sizeof(*s)+sizeof(Terms)*n);
    if (!s) return false;
    s->capacity=n;
    s->count=InmateTerms?InmateTerms->count:0;
    for(uint32_t i=0;i<s->count;i++) s->rows[i]=InmateTerms->rows[i];
    if (InmateTerms) RulesFree(InmateTerms);
    InmateTerms=s;
    return true;
}

static Terms *terms_for(uint64_t id) {
    if (InmateTerms) for(uint32_t i=0;i<InmateTerms->count;i++)
        if (InmateTerms->rows[i].id==id) return &InmateTerms->rows[i];
    return NULL;
}
extern void NativeComputeGrades(Byte *record);

static bool terms_active(const Terms *t) {
    if(t->cash || t->risk || t->suppression || t->addictions || t->education) return true;
    for(uint32_t n=0;n<5;n++) if(t->grades[n])return true;
    return false;
}

/* This build stores exactly five grade integers in the experience vector.
   Never replace the experience factors or rewrite course attendance. */
static int32_t *grade_vector(Byte *actor) {
    if(!actor || READ(uint32_t,actor,0x40)!=Prisoner || READ(Byte *,actor,0xe50)!=actor)return NULL;
    int32_t *base=READ(int32_t *,actor,0xea8);
    return base && READ(uintptr_t,actor,0xeb0)-(uintptr_t)base==5*sizeof(int32_t)?base:NULL;
}
static void apply_grades(Byte *actor,const Terms *t) {
    int32_t *grades=grade_vector(actor);
    // There is no sixth grade slot. The education bonus is evaluated only
    // against the freshly computed native reform score, never against itself.
    if(grades && t && t->education && !t->grades[1] && grades[1]>=0 && grades[1]<100) {
        const int32_t score=grades[1]+(int32_t)t->education-1;
        grades[1]=score>100 ? 100 : score;
    }
    if(grades && t) for(uint32_t n=0;n<5;n++)
        if(t->grades[n]) grades[n]=(int32_t)t->grades[n]-1;
}
void ComputeGradesWithRules(Byte *record) {
    NativeComputeGrades(record);
    if(!CheatRules.world || CheatRules.world!=current_world() || !InmateTerms || !InmateTerms->count)return;
    Byte *actor=READ(Byte *,record,0);
    if(!actor || record!=actor+0xe50 || READ(uint32_t,actor,0x40)!=Prisoner)return;
    apply_grades(actor,terms_for(READ(uint64_t,actor,0x38)));
}
static void maintain_suppression(Byte *actor,uint8_t value);
static void tick_terms(Byte *world) {
    if (!InmateTerms || !InmateTerms->count) return;
    uint32_t out=0;
    for(uint32_t i=0;i<InmateTerms->count;i++) {
        Terms row=InmateTerms->rows[i];
        Byte *actor=find_actor(world,row.id);
        if (!terms_active(&row) || !actor || READ(uint64_t,actor,0x38)!=row.id ||
            READ(uint32_t,actor,0x40)!=Prisoner || actor[0x30a] || actor[0x70] || actor[0x6c]) continue;
        if(row.suppression) maintain_suppression(actor,row.suppression);
        if(row.cash) WRITE(float,actor,0xaac)=(float)(row.cash-1);
        InmateTerms->rows[out++]=row;
    }
    InmateTerms->count=out;
}
float AdjustedRisk(const Byte *record,void *report) {
    const float normal=NativeReoffending(record,report);
    if (!CheatRules.world || CheatRules.world!=current_world() || !InmateTerms || !InmateTerms->count) return normal;
    const Byte *actor=READ(const Byte *,record,0);
    if (!actor || record!=actor+0xe50 || READ(uint32_t,actor,0x40)!=Prisoner) return normal;
    Terms *t=terms_for(READ(uint64_t,actor,0x38));
    return t && t->risk ? (float)(t->risk-1)*0.01f : normal;
}
float HearingRisk(const Byte *record,void *report) {
    const float risk=AdjustedRisk(record,report);
    if(!CheatRules.world || CheatRules.world!=current_world())return risk;
    if(CheatRules.parole)return 0.0f;
    const Byte *actor=READ(const Byte *,record,0);
    if(!actor || record!=actor+0xe50 || READ(uint32_t,actor,0x40)!=Prisoner)return risk;
    uint32_t security=READ(uint32_t,actor,0xa34);
    return security<8 && (CheatRules.parole_mask&(1u<<security))?0.0f:risk;
}

/* Only change an existing punishment. Leave creation and expiration to the
   original scheduler. An explicit zero expires on its next update. */
static bool set_penalty(Byte *world,uint32_t slot,uint64_t handle,const CheatRequest *q,bool write) {
    const Byte *m=world+0xed0;
    if (slot>=READ(uint32_t,m,0x3c) || !READ(const Byte *,m,0x48) ||
        !READ(const Byte *,m,0x48)[slot] || !READ(Byte **,m,0x40)) return false;
    Byte *p=READ(Byte **,m,0x40)[slot];
    if(!p || READ(uint64_t,p,0x18)!=handle) return false;
    const uint32_t offset=q->kind==0?0x3c:0x40;
    float old=READ(float,p,offset);
    if (!(old>0 && old<500000) || old==(float)q->amount) return false;
    if(write) WRITE(float,p,offset)=(float)q->amount;
    return true;
}
