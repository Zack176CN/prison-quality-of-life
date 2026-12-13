#include <stdbool.h>
#include <stdint.h>
#include "../cheat_panel/request.h"

typedef uint8_t Byte;
#define AT(t, p, n) (*(t *)((Byte *)(p) + (n)))
typedef struct { int32_t left, top, right, bottom; } Bounds;
typedef struct { Bounds bounds; uint32_t grade; } Dressing;
typedef struct { uint32_t uid, value; } CellGrade;
typedef struct { Byte *grant; uint32_t row,name_hash; } GrantPick;
enum { MaxDressings=128 };
typedef struct SawBatch { uint64_t handle; uint32_t next_wood; struct SawBatch *next; } SawBatch;
typedef struct {
    Byte *world;
    enum CheatBalanceMode balance_mode;
    float balance_target;
    uint32_t income[3], protection[4], work[3], infinite[5];
    uint32_t yield[3], growth[3], dressing_count;
    Dressing dressings[MaxDressings];
    uint32_t free_wages, free_tax, free_repairs, free_food, free_materials,wage_groups,free_farm;
    int32_t loan_interest, incident_days, loan_limit;
    uint32_t cook_speed, cook_yield, staff_work, prisoner_work, unlimited_grants, valuation;
    uint32_t workshop_speed[3],workshop_yield,room_job_limit,workshop_exports,free_recipes;
    uint32_t room_objects[16],room_indoor,room_outdoor,free_land;
    uint32_t arrival_roles,haul_rate,prevent_resignation;
    uint32_t staff_roles[5],labor_roles[5],product_yield[4];
    uint32_t grant_caption[256];
    CellGrade *cells;
    uint32_t cell_capacity;
    GrantPick *grant_picks;
    uint32_t pick_count,pick_capacity;
    SawBatch *saws[64];
    struct ProtectedJobRoom *job_floors;
    uint32_t job_floor_capacity;
} Rules;
typedef struct {
    union { char text[16]; const char *pointer; } storage;
    uint64_t length, capacity;
} LedgerName;
typedef struct {
    union { uint32_t text[4]; const uint32_t *pointer; } storage;
    uint64_t length, capacity;
} GrantWideText;
extern Rules *EconomyRules;
extern Byte *EconomyWorld;
extern float EconomyTreeFactor;
extern Byte EconomyClockLocked,EconomyIndoorPlacement,EconomyOutdoorPlacement,EconomyFreeLand;
extern double EconomyInterestFactor;
extern Byte *const Game;
extern void *AllocateEconomy(uint64_t bytes);
extern void FreeEconomy(void *memory);
extern void AddTransaction(Byte *, int32_t, const LedgerName *);
extern float NativeGrowth(Byte *);
extern const float NativeCompostFactor, NativePremiumFactor;
extern bool IsDoorKind(uint32_t);
extern bool IsWallMaterial(int32_t);
extern void NativeChangeTerrain(void *, int32_t, int32_t, int32_t, int32_t, bool);
extern bool IsUtilityBuildItem(uint32_t);
extern bool IsObjectMenuItem(const Byte *, uint32_t);
extern bool CanRepair(uint32_t);
extern Byte *ResolveEconomyObject(Byte *,const uint64_t *);
extern float NativeWorkRate(Byte *,Byte *);
extern void NativeChangeStack(Byte *,int32_t);
extern void NativeRemoveStock(Byte *,const uint64_t *);
extern const Byte *NativeCookerDefinition(int32_t);
extern const int32_t ObjectDefinitionCount;
extern const Byte *NativeCookerRoom(Byte *);
extern void NativeCookKitchenSlot(Byte *,int32_t);
extern void NativeCookRestaurantSlot(Byte *,int32_t);
extern int32_t NativeGrantLimit(void);
extern void NativeRevaluePrison(Byte *ledger);
extern Byte *NativeGrantObjective(Byte *manager,const LedgerName *name);
extern void NativeCompleteGrantObjective(Byte *objective);
extern const void *const EconomyLanguageLibrary;
extern const GrantWideText *EconomyTranslate(void *unused,const LedgerName *key);
extern void WaitForEconomyUpdate(Byte *game);
extern void NativeProcessorWork(Byte *,float,bool);
extern Byte *NativeNewProductionObject(uint32_t);
extern void NativeRegisterProductionObject(Byte *,Byte *,int32_t);
extern const Byte *const EconomyRoomDefinitions;
extern const int32_t EconomyRoomCount;
extern bool NativeRoomHasRequiredObject(Byte *room,int32_t object,void *alternatives);
extern bool NativeRoomIsIndoor(Byte *room);
extern bool NativeRoomIsOutdoor(Byte *room);
extern int32_t NativeRoomGrade(Byte *room,int32_t *details);
extern int32_t NativeMaxRoomGrade(Byte *room);
extern void NativeRefreshRoomGrade(Byte *room);
extern int32_t NativeWorkshopExportPrice(const Byte *object);
extern const Byte *const EconomyWorkshopRecipes;
extern const int32_t EconomyWorkshopRecipeCount;
extern void NativeManufactured(Byte *statistics,int32_t kind,int32_t quantity);

static Rules *active(void) {
    return EconomyRules && Game && EconomyWorld && EconomyWorld == AT(Byte *,Game,0x198)
            && !Game[0xe4f] ? EconomyRules : 0;
}
static Rules *begin_rules(Byte *world) {
    Rules *s = EconomyRules;
    if (!s) {
        s = AllocateEconomy(sizeof(*s));
        if (!s) return 0;
        s->cells=0;
        s->grant_picks=0;
        for (unsigned h=0;h<64;++h) s->saws[h]=0;
        s->job_floors=0;
        EconomyRules = s;
    }
    if (EconomyWorld != world) {
        if (s->cells) FreeEconomy(s->cells);
        if (s->grant_picks) FreeEconomy(s->grant_picks);
        if (s->job_floors) FreeEconomy(s->job_floors);
        for (unsigned h=0;h<64;++h) while (s->saws[h]) {
            SawBatch *next=s->saws[h]->next;
            FreeEconomy(s->saws[h]);
            s->saws[h]=next;
        }
        for (unsigned i = 0; i < sizeof(*s); ++i) ((Byte *)s)[i] = 0;
        for (int i = 0; i < 3; ++i)
            s->income[i] = s->work[i] = s->yield[i] = s->growth[i] = 100;
        s->world = EconomyWorld = world;
        EconomyTreeFactor=1.0f;
        EconomyClockLocked=EconomyIndoorPlacement=EconomyOutdoorPlacement=EconomyFreeLand=0;
        EconomyInterestFactor=0.0;
        s->loan_interest=s->incident_days=s->loan_limit=-1;
        s->cook_speed=s->cook_yield=s->staff_work=s->prisoner_work=s->valuation=s->workshop_yield=CheatRateUnit;
        s->haul_rate=CheatRateUnit;
        for (unsigned i=0;i<3;++i) s->workshop_speed[i]=CheatRateUnit;
    }
    return s;
}
static bool name_matches(const LedgerName *name, const char *key, unsigned length) {
    if (!name || name->length != length) return false;
    const char *text = name->capacity > 15 ? name->storage.pointer : name->storage.text;
    for (unsigned i=0; i<length; ++i) if (text[i]!=key[i]) return false;
    return true;
}
static int32_t scaled(int value, uint32_t rate) {
    int64_t result = ((int64_t)value * rate + 50) / 100;
    return result > INT32_MAX ? INT32_MAX : (int32_t)result;
}
#include "staff_jobs.inc"
/* Object purchases are booked using "object_" plus a definition's original
   name. Definitions use title case, while localized keys are lowercase. */
static bool object_charge(const LedgerName *name,const char *key,unsigned length) {
    if (!name || name->length!=length) return false;
    const char *text=name->capacity>15 ? name->storage.pointer : name->storage.text;
    for (unsigned i=0;i<length;++i) {
        char c=text[i];
        if (c>='A' && c<='Z') c=(char)(c+('a'-'A'));
        if (c!=key[i]) return false;
    }
    return true;
}
#define OBJECT_CHARGE(name,key) object_charge(name,"object_" key,sizeof("object_" key)-1)
static bool farm_supply_charge(const LedgerName *name) {
    if (!name || name->length<=7 || name->length>96 || name->length>name->capacity) return false;
    const char *text=name->capacity>15 ? name->storage.pointer : name->storage.text;
    if (!text) return false;
    for (unsigned i=0;i<7;++i) if (text[i]!="object_"[i]) return false;
    /* These are the actual inputs allowed in agricultural shed orders. Read
       their names from the loaded definitions to match the native ledger. */
    for (uint32_t item=0x174;item<=0x1aa && item<(uint32_t)ObjectDefinitionCount;++item) {
        if (!(item<=0x178 || (item>=0x17a && item<=0x180) || (item>=0x19e && item<=0x1a2) || item==0x1aa)) continue;
        const LedgerName *def=(const LedgerName *)NativeCookerDefinition((int32_t)item);
        if (!def || def->length!=name->length-7 || def->length>def->capacity) continue;
        const char *part=def->capacity>15 ? def->storage.pointer : def->storage.text;
        if (!part) continue;
        unsigned n=0;
        for (;n<def->length;++n) {
            unsigned char a=part[n],b=text[7+n];
            if (a>='A' && a<='Z') a+='a'-'A';
            if (b>='A' && b<='Z') b+='a'-'A';
            if (a!=b) break;
        }
        if (n==def->length) return true;
    }
    return false;
}
static bool waived_purchase(const Rules *s,const LedgerName *name) {
    if (s->free_farm && farm_supply_charge(name)) return true;
    if (s->free_repairs && name_matches(name,"finance_cost_repair",sizeof("finance_cost_repair")-1)) return true;
    if (s->free_food && (OBJECT_CHARGE(name,"ingredients") || OBJECT_CHARGE(name,"stafffood") ||
                        OBJECT_CHARGE(name,"stafffoodboxed"))) return true;
    return s->free_materials && (OBJECT_CHARGE(name,"brick") || OBJECT_CHARGE(name,"concrete") ||
        OBJECT_CHARGE(name,"steel") || OBJECT_CHARGE(name,"sheetmetal") || OBJECT_CHARGE(name,"wood"));
}
int32_t EconomyTransaction(Byte *ledger, int32_t delta, const LedgerName *name) {
    Rules *s = active();
    if (s && ledger == s->world + 0x7c0 && delta > 0) {
        if (s->income[1] != 100 && name_matches(name,"finance_cost_prisonerintake",sizeof("finance_cost_prisonerintake")-1))
            delta = scaled(delta,s->income[1]);
        else if (s->income[2] != 100 && name_matches(name,"finance_cost_exports",sizeof("finance_cost_exports")-1))
            delta = scaled(delta,s->income[2]);
    }
    if (s && ledger == s->world + 0x7c0 && delta < 0 && waived_purchase(s,name)) delta=0;
    float balance = AT(float,ledger,0x30) + (float)delta;
    if (s && ledger == s->world + 0x7c0 &&
        (s->balance_mode == BalanceLocked || (s->balance_mode == BalanceMinimum && balance < s->balance_target)))
        balance = s->balance_target;
    AT(float,ledger,0x30) = balance;
    return delta;
}

/* These four categories contain the prison's daily share of staff pay.
   The per-employee salaries and pay modifier have already been calculated. */
void EconomyDailyExpenses(Byte *ledger) {
    Rules *s=active();
    if (!s || ledger!=s->world+0x7c0) return;
    int32_t *category=(int32_t *)(ledger+0xf8);
    uint32_t wages=s->free_wages ? 15u : s->wage_groups;
    for (unsigned group=0;group<4;++group)
        if (wages&(1u<<group)) category[6+group]=0;
    if (s->loan_interest>=0) {
        int32_t principal=AT(int32_t,ledger,0x6c);
        if (principal>=0) category[15]=-(int32_t)(((int64_t)principal*s->loan_interest)/100);
    }
}
void EconomyFinalTax(Byte *ledger) {
    Rules *s=active();
    if (!s || ledger!=s->world+0x7c0 || !s->free_tax) return;
    /* The native tax is a negative category and has just increased total expenses. */
    AT(int32_t,ledger,0x170)+=AT(int32_t,ledger,0x14c);
    AT(int32_t,ledger,0x14c)=0;
}
int32_t EconomyLoanLimit(Byte *ledger,int32_t squared_rating) {
    Rules *s=active();
    return s && ledger==s->world+0x7c0 && s->loan_limit>=0 ? s->loan_limit : squared_rating*2500;
}

int32_t EconomyGrantLimit(void) {
    const Rules *s=active();
    return s && s->unlimited_grants ? INT32_MAX : NativeGrantLimit();
}

static Byte *active_grant(Byte *world,uint32_t row) {
    const int32_t count=AT(int32_t,world,0xddc);
    Byte **grants=AT(Byte **,world,0xdd0);
    if (!row || count<=0 || count>32768 || row>(uint32_t)count || !grants) return 0;
    Byte *grant=grants[row-1];
    /* The stock grant counter excludes special targets and counts status 1. */
    return grant && AT(int32_t,grant,0x20)==1 && !grant[0x34] ? grant : 0;
}

static const uint32_t *choice_name(Byte *world,const LedgerName *name,const char *prefix,uint32_t prefix_len) {
    if (!world || !name || !name->length || name->length>240 || name->length>name->capacity) return 0;
    Rules *rules=begin_rules(world);
    if (!rules) return 0;
    uint32_t *caption=rules->grant_caption;
    const char *raw=name->capacity<16 ? name->storage.text : name->storage.pointer;
    if (!raw) return 0;
    if (EconomyLanguageLibrary) {
        char bytes[256];
        for (uint32_t i=0;i<prefix_len;++i) bytes[i]=prefix[i];
        for (uint32_t i=0;i<name->length;++i) bytes[prefix_len+i]=raw[i];
        const uint32_t len=prefix_len+(uint32_t)name->length;
        bytes[len]=0;
        LedgerName key={.length=len,.capacity=len<16 ? 15 : len};
        if (len<16) for (uint32_t i=0;i<=len;++i) key.storage.text[i]=bytes[i];
        else key.storage.pointer=bytes;
        const GrantWideText *translated=EconomyTranslate(0,&key);
        if (translated && translated->length && translated->length<=translated->capacity) {
            const uint32_t *text=translated->capacity<4 ? translated->storage.text : translated->storage.pointer;
            if (text) {
                uint32_t n=translated->length<255 ? (uint32_t)translated->length : 255;
                for (uint32_t i=0;i<n;++i) caption[i]=text[i];
                caption[n]=0;
                return caption;
            }
        }
    }
    for (uint32_t i=0;i<name->length;++i) caption[i]=(unsigned char)raw[i];
    caption[name->length]=0;
    return caption;
}

const uint32_t *CheatGrantName(uint32_t row) {
    Byte *world=Game && !Game[0xe4f] ? AT(Byte *,Game,0x198) : 0;
    return choice_name(world, world ? (const LedgerName *)active_grant(world,row) : 0,"objective_",10);
}

static uint32_t room_type_count(void) {
    if (!EconomyRoomDefinitions || EconomyRoomCount<=1) return 0;
    return EconomyRoomCount>512 ? 511 : (uint32_t)EconomyRoomCount-1;
}
static const LedgerName *room_definition(uint32_t kind) {
    return kind && kind<=room_type_count() ? (const LedgerName *)(EconomyRoomDefinitions+kind*0x668) : 0;
}
#include "cell_grades.inc"
const uint32_t *CheatRoomName(uint32_t kind) {
    Byte *world=Game && !Game[0xe4f] ? AT(Byte *,Game,0x198) : 0;
    return choice_name(world,room_definition(kind),"room_",5);
}
bool EconomyRoomHasObject(Byte *room,int32_t object,void *alternatives) {
    /* Stock consumes the by-value list of allowed alternatives. Always let it
       release that list and record the actual equipment it found. */
    const bool found=NativeRoomHasRequiredObject(room,object,alternatives);
    const Rules *s=active();
    uint32_t kind=AT(uint32_t,room,0x38);
    return found || (s && kind && kind<512 && (s->room_objects[kind/32]&(1u<<(kind%32))));
}
bool EconomyRoomIsIndoor(Byte *room) {
    bool native=NativeRoomIsIndoor(room);
    const Rules *s=active();
    return native || (s && s->room_indoor);
}
bool EconomyRoomIsOutdoor(Byte *room) {
    bool native=NativeRoomIsOutdoor(room);
    const Rules *s=active();
    return native || (s && s->room_outdoor);
}
static int32_t room_rule(Rules *s,const CheatRequest *r) {
    uint32_t kind=r->amount,n=room_type_count();
    if (r->mode==CheatRead && !kind) return (int32_t)n;
    if (r->mode==CheatRead && kind==UINT32_MAX) {
        int32_t count=0;
        for (uint32_t i=1;i<=n;++i) if (s->room_objects[i/32]&(1u<<(i%32))) ++count;
        return count;
    }
    if (!kind || kind>n) return -1;
    uint32_t *word=&s->room_objects[kind/32],bit=1u<<(kind%32);
    if (r->mode==CheatRead) return (*word&bit)!=0;
    if (r->mode==CheatDisable) *word&=~bit;
    else if (r->mode==CheatApply || r->mode==CheatEnable) *word|=bit;
    else return -1;
    return 1;
}

static Byte *grant_objective(Byte *world,uint32_t row) {
    Byte *grant=active_grant(world,row);
    if (!grant) return 0;
    Byte *goal=NativeGrantObjective(world+0xc88,(const LedgerName *)grant);
    /* Native CompleteObjective checks completion and only reports a root grant
       to the grant manager when the objective's parent name is empty. */
    return goal && !goal[0x104] && AT(uint64_t,goal,0x30)==0 ? goal : 0;
}
#include "grant_selection.inc"

/* CompleteObjective computes the remaining base award before the scenario,
   balance and ledger rules run. Do not treat this estimate as a deposit. */
static int32_t grant_quote(const Byte *goal) {
    if(!goal)return -1;
    const int64_t remaining=(int64_t)AT(int32_t,goal,0xf4)+AT(int32_t,goal,0xf8)-AT(int32_t,goal,0xfc);
    return remaining>=0 && remaining<=INT32_MAX?(int32_t)remaining:-1;
}
static int32_t complete_grant(Byte *world,const CheatRequest *r) {
    if (r->mode!=CheatRead && r->mode!=CheatApply && r->mode!=CheatEnable &&
        !(r->kind==1 && r->mode==CheatDisable)) return -1;
    if (Game[0x3b80]) WaitForEconomyUpdate(Game);
    if (world!=AT(Byte *,Game,0x198)) return -1;
    if (r->mode==CheatRead && !r->kind && r->flags==0x4752414eu)
        return grant_quote(grant_objective(world,r->amount));
    if (r->kind==1) {
        Rules *s=begin_rules(world);
        return s ? select_grants(s,r) : -1;
    }
    if (r->mode==CheatRead) {
        const int32_t total=AT(int32_t,world,0xddc);
        if (total<0 || total>32768) return -1;
        uint32_t n=0;
        for (uint32_t row=1;row<=(uint32_t)total;++row) {
            if (grant_objective(world,row) && ++n==r->amount) return (int32_t)row;
        }
        return !r->amount ? (int32_t)n : -1;
    }
    Byte *goal=grant_objective(world,r->amount);
    if (!goal) return -1;
    Byte *grant=active_grant(world,r->amount);
    GrantPick pick={grant,r->amount,grant_hash(grant)};
    if(!pick.name_hash)return -1;
    NativeCompleteGrantObjective(goal);
    if(AT(Byte *,Game,0x198)!=world)return -1;
    return resolve_pick(world,&pick)?0:1;
}

void EconomyValuation(Byte *ledger,int32_t native_total) {
    const Rules *s=active();
    if (s && s->valuation!=100 && ledger==s->world+0x7c0) {
        /* Native valuations are rounded to $10,000 and capped at $2.1 billion. */
        int64_t amount=(int64_t)native_total*(s->valuation/100);
        native_total=amount>2100000000 ? 2100000000 : amount<INT32_MIN ? INT32_MIN : (int32_t)amount;
    }
    AT(int32_t,ledger,0x64)=native_total;
}

int32_t EconomySaleQuote(Byte *world) {
    const int32_t value=AT(int32_t,world,0x824), share=AT(int32_t,world,0x834);
    const int64_t gross=(int64_t)value*share;
    const Rules *s=active();
    if (s && s->world==world && s->valuation!=100)
        return (int32_t)(((float)share*0.01f)*(float)value);
    return (int32_t)((float)(int32_t)(uint32_t)gross*0.01f);
}

static void set_interest(Rules *s,int32_t percent) {
    s->loan_interest=percent;
    /* Positive zero selects stock. Negative zero requests a real 0% rate. */
    EconomyInterestFactor=percent<0 ? 0.0 : percent==0 ? -0.0 : (double)percent/100.0;
}

/* Only the cooker's powered, operable cooking-slot tick reaches this hook.
   Split into at most ten stock updates so a large delta never skips every
   other burner. The furniture update and all raw-input checks stay native. */
bool EconomyCookTick(Byte *cooker,float dt) {
    Rules *s=active();
    if (!s || s->cook_speed==100 || !(dt>0.0f)) return false;
    const Byte *definition=NativeCookerDefinition(AT(int32_t,cooker,0x40));
    int32_t slots=definition ? AT(int32_t,definition,0x7c) : 0;
    if (slots<=0) return false;
    float elapsed=AT(float,cooker,0x250);
    if (!(elapsed>=0 && elapsed+dt*(s->cook_speed/100)<2147483000.0f)) return false;
    for (unsigned i=0;i<s->cook_speed/100;++i) {
        int32_t before=(int32_t)(elapsed*0.5f);
        elapsed+=dt;
        AT(float,cooker,0x250)=elapsed;
        int32_t after=(int32_t)(elapsed*0.5f);
        if (after>before) {
            const Byte *room=NativeCookerRoom(cooker);
            if (room && AT(int32_t,room,0x38)==0x32) NativeCookRestaurantSlot(cooker,after%slots);
            else NativeCookKitchenSlot(cooker,after%slots);
        }
    }
    return true;
}

int32_t EconomyFinishMeal(Byte *stack) {
    int32_t count=AT(int32_t,stack,0x23c);
    Rules *s=active();
    if (s && s->cook_yield!=100 && count>0 && AT(uint32_t,stack,0x40)==2 &&
        AT(uint32_t,stack,0x238)==0x54)
        AT(int32_t,stack,0x23c)=count=scaled(count,s->cook_yield);
    AT(uint32_t,stack,0x238)=0x55;
    return count;
}

/* The object definitions register Saw, Press and CarpenterTable consecutively. */
static bool inmate_operates(const Rules *s,Byte *machine,Byte *job) {
    if (!job || AT(uint32_t,job,0x20)!=9 || AT(int32_t,job,0x18)!=AT(int32_t,machine,0x250) ||
        ResolveEconomyObject(s->world,(const uint64_t *)(job+0x70))!=machine) return false;
    for (unsigned offset=0x78;offset<=0x80;offset+=8) {
        Byte *actor=ResolveEconomyObject(s->world,(const uint64_t *)(job+offset));
        if (actor && AT(uint32_t,actor,0x40)==0x6d && !actor[0x30a] &&
            AT(int32_t,actor,0x320)==AT(int32_t,job,0x18)) return true;
    }
    return false;
}

void EconomyWorkshopWork(Byte *machine,float dt,bool staffed,Byte *job) {
    const uint32_t type=AT(uint32_t,machine,0x40)-0x119u;
    const Rules *s=active();
    if (staffed && type<3 && s) {
        dt*=s->workshop_speed[type]/100;
        uint32_t labor=s->labor_roles[4] ? s->labor_roles[4] : s->prisoner_work;
        if (labor!=100 && inmate_operates(s,machine,job)) dt*=labor/100;
    }
    NativeProcessorWork(machine,dt,staffed);
}

static uint32_t product_rate(const Rules *s,uint32_t product) {
    unsigned group=product==0x61 ? 0 : product==0x63 ? 1 : product==0x132 ? 2 : product==0x60 ? 3 : 4;
    return group<4 && s->product_yield[group] ? s->product_yield[group] : s->workshop_yield;
}

int32_t EconomyWorkshopOutput(Byte *machine,int32_t count,uint32_t product) {
    const Rules *s=active();
    if (!s || count<=0 || AT(uint32_t,machine,0x40)-0x119u>=3) return count;
    uint32_t rate=product_rate(s,product);
    return rate!=100 ? scaled(count,rate) : count;
}

#include "workshop_exports.inc"

/* Select an actual configured recipe row only for an empty input slot. The
   simulator still owns staffing, duration, output space, yield and statistics.
   Nothing gets registered as material in the world or the delivery economy. */
static SawBatch *saw_batch(Rules *s,uint64_t handle) {
    SawBatch **link=&s->saws[(handle>>32)&63];
    while (*link) {
        SawBatch *row=*link;
        if (row->handle==handle) return row;
        if ((uint32_t)(row->handle>>32)==(uint32_t)(handle>>32)) {
            row->handle=handle;row->next_wood=(uint32_t)handle&1u;return row;
        }
        link=&row->next;
    }
    SawBatch *row=AllocateEconomy(sizeof(*row));
    if (row) {row->handle=handle;row->next_wood=(uint32_t)handle&1u;row->next=0;*link=row;}
    return row;
}

void EconomyManufactured(Byte *statistics,int32_t product,int32_t quantity,Byte *machine) {
    NativeManufactured(statistics,product,quantity);
    Rules *s=active();
    if (!s || (s->free_recipes&3)!=3 || quantity<=0 || AT(uint32_t,machine,0x40)!=0x119 ||
        (product!=0x60 && product!=0x63)) return;
    SawBatch *row=saw_batch(s,AT(uint64_t,machine,0x38));
    if (row) row->next_wood=product==0x60;
}

static void saw_key(char key[12],uint32_t index,char field) {
    cell_key(key,index,field);
    key[1]='S';key[2]='W';
}

static void save_saw_batches(const Rules *s,void *root) {
    uint32_t count=0;
    if (s && (s->free_recipes&3)==3) {
        for (unsigned h=0;h<64;++h) for (const SawBatch *row=s->saws[h];row;row=row->next) {
            Byte *machine=ResolveEconomyObject(s->world,&row->handle);
            if (!machine || AT(uint32_t,machine,0x40)!=0x119) continue;
            char key[12];
            saw_key(key,count,'I'); QolSaveInt(root,key,(int32_t)row->handle);
            saw_key(key,count,'S'); QolSaveInt(root,key,(int32_t)(row->handle>>32));
            saw_key(key,count,'W'); QolSaveInt(root,key,(int32_t)row->next_wood);
            ++count;
        }
    }
    QolSaveInt(root,"QSawBatchCount",(int32_t)count);
}

static void load_saw_batches(Rules *s,void *root) {
    int32_t count=QolLoadInt(root,"QSawBatchCount",0);
    if ((s->free_recipes&3)!=3 || count<=0 || count>MaxCellSlots) return;
    for (int32_t i=0;i<count;++i) {
        char key[12];
        saw_key(key,(uint32_t)i,'I');uint32_t uid=(uint32_t)QolLoadInt(root,key,-1);
        saw_key(key,(uint32_t)i,'S');int32_t slot=QolLoadInt(root,key,-1);
        saw_key(key,(uint32_t)i,'W');int32_t wood=QolLoadInt(root,key,-1);
        if (uid==UINT32_MAX || slot<0 || slot>=MaxCellSlots || (uint32_t)wood>1) continue;
        SawBatch *row=saw_batch(s,((uint64_t)(uint32_t)slot<<32)|uid);
        if (!row) return;
        row->next_wood=(uint32_t)wood;
    }
}

bool EconomyKeepWorkshopStock(const Byte *machine,const Byte *work,const Byte *delivered) {
    const Rules *s=active();
    if (!s || !s->free_recipes || !work || !delivered || AT(uint32_t,delivered,0x40)!=2) return false;
    uint32_t raw=AT(uint32_t,work,0x40);
    if (raw!=AT(uint32_t,delivered,0x238)) return false;
    uint32_t type=AT(uint32_t,machine,0x40);
    return (type==0x119 && ((raw==0x5f && (s->free_recipes&1)) || (raw==0x62 && (s->free_recipes&2)))) ||
           (type==0x11a && raw==0x60 && (s->free_recipes&4)) ||
           (type==0x11b && raw==0x63 && (s->free_recipes&8));
}

int32_t EconomyFreeWorkshopInput(Byte *machine,const Byte *output,const Byte *incoming) {
    Rules *s=active();
    if (!s || !s->free_recipes || !EconomyWorkshopRecipes) return -1;
    uint32_t type=AT(uint32_t,machine,0x40),input,product;
    uint32_t physical=incoming && AT(uint32_t,incoming,0x40)==2 ? AT(uint32_t,incoming,0x238) : 0;
    if (incoming && !physical) return -1;
    if (type==0x119 && (s->free_recipes&3)) {
        bool wood=(s->free_recipes&2)!=0;
        if (incoming && !((physical==0x5f && (s->free_recipes&1)) || (physical==0x62 && (s->free_recipes&2)))) return -1;
        if ((s->free_recipes&3)==3) {
            if (output) wood=AT(uint32_t,output,0x238)==0x63;
            else {
                SawBatch *row=saw_batch(s,AT(uint64_t,machine,0x38));
                if (!row) return -1;
                wood=row->next_wood!=0;
            }
        }
        input=wood ? 0x62 : 0x5f; product=wood ? 0x63 : 0x60;
    } else if (type==0x11a && (s->free_recipes&4)) {
        input=0x60; product=0x61;
        if (incoming && physical!=input) return -1;
    } else if (type==0x11b && (s->free_recipes&8)) {
        input=0x63; product=0x132;
        if (incoming && physical!=input) return -1;
    } else return -1;
    if (output) {
        if (AT(uint32_t,output,0x40)!=2 || AT(uint32_t,output,0x238)!=product) return -1;
        const Byte *def=NativeCookerDefinition((int32_t)product);
        if (!def || AT(int32_t,output,0x23c)>=AT(int32_t,def,0x5c)) return -1;
    }
    if (EconomyWorkshopRecipeCount<0 || EconomyWorkshopRecipeCount>65536) return -1;
    for (int32_t i=0;i<EconomyWorkshopRecipeCount;++i) {
        const Byte *recipe=EconomyWorkshopRecipes+(uint32_t)i*0x50;
        if (AT(uint32_t,recipe,0)==type && AT(uint32_t,recipe,4)==input)
            return AT(uint32_t,recipe,12)==product ? (int32_t)input : -1;
    }
    return -1;
}

int32_t EconomyWorkshopFurniture(Byte *machine,Byte *first,int32_t quantity) {
    const Rules *s=active();
    if (!s || !first) return quantity;
    uint32_t rate=product_rate(s,0x132);
    if (rate==100 || quantity!=1 || AT(uint32_t,machine,0x40)!=0x11b ||
        AT(uint32_t,first,0x40)!=1 || AT(uint32_t,first,0x238)!=0x132 || !first[0x23c]) return quantity;
    /* A superior bed is one packed Box. Only the first box occupies the
       machine slot. Extra packed, pickup-ready boxes use the same output tile. */
    for (unsigned n=1;n<rate/100;++n) {
        Byte *box=NativeNewProductionObject(1);
        if (!box) break;
        AT(uint32_t,box,0x238)=0x132;
        box[0x23c]=1;
        AT(uint64_t,box,0x48)=AT(uint64_t,first,0x48);
        AT(uint64_t,box,0x54)=AT(uint64_t,first,0x54);
        NativeRegisterProductionObject(s->world,box,-1);
        sell_new_workshop_goods(s,machine,box);
        ++quantity;
    }
    return quantity;
}
int32_t EconomyFinishWorkshopObject(Byte *machine,Byte *first,int32_t quantity) {
    int32_t made=EconomyWorkshopFurniture(machine,first,quantity);
    EconomySellStackOutput(machine,(const uint64_t *)(first+0x38),2);
    return made;
}
static int crop_class(uint32_t kind) {
    if (kind - 0x17eu <= 2) return 0;
    if (kind - 0x175u <= 3) return 1;
    if (kind - 0x17au <= 3) return 2;
    return -1;
}
int32_t EconomyYield(Byte *crop, int32_t units) {
    Rules *s = active();
    int k = crop_class(AT(uint32_t,crop,0x40));
    return s && units > 0 && k >= 0 ? scaled(units,s->yield[k]) : units;
}
void EconomyGrant(int32_t *category) {
    Rules *s=active();
    if (s && s->income[0]!=100 && *category>0) *category=scaled(*category,s->income[0]);
}
static int labor_product(uint32_t type) {
    if (type>=(uint32_t)ObjectDefinitionCount) return -1;
    if (type>=0x119 && type<=0x11b) return 4;
    if (crop_class(type)>=0) return 3;
    const LedgerName *name=(const LedgerName *)NativeCookerDefinition((int32_t)type);
    #define HAS(n) name_matches(name,n,sizeof(n)-1)
    if (HAS("PrisonerUniform") || HAS("DirtyPrisonerUniform") || HAS("CrumpledPrisonerUniform") ||
        HAS("LaundryMachine") || HAS("LaundryBasket") || HAS("IroningBoard") || HAS("IroningBoardShort")) return 1;
    if ((type>=0x53 && type<=0x55) || HAS("Cooker") || HAS("Fridge") || HAS("TallFridge") ||
        HAS("Sink") || HAS("FoodTray") || HAS("FoodTrayDirty")) return 2;
    if (type>=0x5f && type<=0x63) return 4;
    #undef HAS
    return -1;
}

static int labor_group(const Rules *s,const Byte *job) {
    uint32_t work=AT(uint32_t,job,0x20);
    if (work==14) return 0;                 /* ImproveCellIndoor: clean indoor area */
    if (work>=24 && work<=26) return 3;     /* HarvestCrop, WaterCrop, TendCrop */
    if (work==20) return 1;                /* GiveUniform */
    if (work!=3 && work!=4 && work!=5 && work!=9) return -1;
    /* Classify the actual stock or equipment named by this work order. The
       claimant can be walking outside the room where the task originated. */
    for (unsigned i=0;i<2;++i) {
        const uint64_t *handle=(const uint64_t *)(job+(i ? 0xc0 : 0x70));
        const Byte *object=ResolveEconomyObject(s->world,handle);
        if (!object) continue;
        uint32_t type=AT(uint32_t,object,0x40);
        if (type==2 || (type==1 && !object[0x23d])) type=AT(uint32_t,object,0x238);
        int group=labor_product(type);
        if (group>=0) return group;
    }
    return labor_product(AT(uint32_t,job,0x4c));
}

float EconomyStaffHealthDelta(const Byte *actor,float delta) {
    const Rules *s=active();
    if (!s || !actor || (AT(uint32_t,actor,0x40)!=0x6e && AT(uint32_t,actor,0x40)!=0x6f)) return delta;
    uint32_t rate=s->staff_roles[3] ? s->staff_roles[3] : s->staff_work;
    return delta*(rate/100);
}

float EconomyWorkRate(Byte *job, Byte *worker) {
    float base=NativeWorkRate(job,worker);
    Rules *s=active();
    if (!s || !worker) return base;
    uint32_t role=AT(uint32_t,worker,0x40);
    if (role==0x6d) {
        if (!worker[0x30a]) {
            uint32_t rate=s->prisoner_work;
            if (s->labor_roles[0] || s->labor_roles[1] || s->labor_roles[2] || s->labor_roles[3] || s->labor_roles[4]) {
                int group=labor_group(s,job);
                if (group>=0 && s->labor_roles[group]) rate=s->labor_roles[group];
            }
            if (rate!=100) base*=rate/100;
        }
    } else if (role<(uint32_t)ObjectDefinitionCount) {
        unsigned group=role==0x71 ? 0 : role==0x73 ? 1 : (role==0x72 || role==0x173) ? 2 :
                       (role==0x6e || role==0x6f) ? 3 : role==0x68 ? 4 : 5;
        uint32_t rate=group<5 && s->staff_roles[group] ? s->staff_roles[group] : s->staff_work;
        if (rate!=100) {
            const Byte *definition=NativeCookerDefinition(role);
            if (definition && (AT(uint32_t,definition,0x98)&0x102)==0x102)
                base*=rate/100;
        }
    }
    if (role!=0x68) return base;
    uint32_t type=AT(uint32_t,job,0x20);
    if (type!=1 && type!=2 && type!=6) return base;
    if (type==2) {
        uint32_t kind=AT(uint32_t,job,0x4c);
        if (crop_class(kind)>=0 || kind==0x174 || kind==0x1aa || kind-0x19eu<=4) return base;
    }
    uint32_t rate=s->work[type==1 ? 0 : type==6 ? 1 : 2];
    return rate==100 ? base : base*((float)rate/100.0f);
}
static bool endless_farm(const Byte *stock) {
    Rules *s=active();
    if (!s || !stock || stock[0x6c] || stock[0x70]) return false;
    uint32_t kind=AT(uint32_t,stock,0x40);
    if (kind==2) {
        if (AT(int32_t,stock,0x23c)<=0) return false;
        kind=AT(uint32_t,stock,0x238);
    }
    if (kind==0x174) return s->infinite[1];
    if (kind==0x1aa) return s->infinite[2];
    return (crop_class(kind)>=0 || kind-0x19eu<=4) && s->infinite[0];
}
bool EconomyInfiniteStock(uint32_t group) {
    Rules *s=active();
    return group<5 && s && s->infinite[group]!=0;
}
bool EconomyWallProtected(const Byte *tile) {
    Rules *s=active();
    return s && s->protection[0] && tile && IsWallMaterial(AT(int32_t,tile,0x18));
}
void EconomyHazardTerrain(void *context,int32_t x,int32_t y,int32_t kind,int32_t variant,bool update) {
    Rules *s=active();
    if (s && s->protection[0]) {
        int32_t width=AT(int32_t,s->world,0x60),height=AT(int32_t,s->world,0x64);
        Byte *grid=AT(Byte *,s->world,0x48e8);
        if (grid && x>=0 && y>=0 && x<width && y<height &&
            EconomyWallProtected(grid+((uint64_t)y*width+x)*0xe0)) return;
    }
    NativeChangeTerrain(context,x,y,kind,variant,update);
}
void EconomyFarmStack(Byte *stock,int32_t change) {
    if (change!=-1 || !endless_farm(stock)) NativeChangeStack(stock,change);
}
void EconomyFarmDose(Byte *world,const uint64_t *handle) {
    if (!endless_farm(ResolveEconomyObject(world,handle))) NativeRemoveStock(world,handle);
}
static bool inside(const Byte *object, Bounds bounds) {
    float x=AT(float,object,0x48), y=AT(float,object,0x4c);
    return bounds.left < 0 || (x >= bounds.left && x < bounds.right+1 &&
                               y >= bounds.top && y < bounds.bottom+1);
}
static int32_t dressing_index(const Rules *s,Bounds b) {
    for (uint32_t i=0;i<s->dressing_count;i++) {
        Bounds a=s->dressings[i].bounds;
        if (a.left==b.left && a.right==b.right && a.top==b.top && a.bottom==b.bottom) return (int32_t)i;
    }
    return -1;
}
float EconomyGrowth(Byte *crop) {
    float base = NativeGrowth(crop);
    Rules *s = active();
    int k = crop_class(AT(uint32_t,crop,0x40));
    if (!s || !(base > 0) || k < 0) return base;
    uint32_t grade=0;
    for (uint32_t i=s->dressing_count;i>0;i--) {
        const Dressing *rule=&s->dressings[i-1];
        if (inside(crop,rule->bounds)) { grade=rule->grade;break; }
    }
    if (grade) {
        /* The stock callback already applies moisture and real fertilizer.
           Preserve its seasonal zero and replace only the fertilizer factor. */
        uint64_t handle = AT(uint64_t,crop,0x248);
        float actual = 1.0f;
        if ((uint32_t)handle != UINT32_MAX && (uint32_t)(handle >> 32) != UINT32_MAX) {
            Byte *object = ResolveEconomyObject(s->world,&handle);
            if (object) {
                uint32_t kind = AT(uint32_t,object,0x40);
                if (kind == 0x174) actual = NativeCompostFactor;
                if (kind == 0x1aa) actual = NativePremiumFactor;
            }
        }
        base = (base / actual) * (grade == 1 ? NativeCompostFactor : NativePremiumFactor);
    }
    return s->growth[k == 2] == 100 ? base : base * ((float)s->growth[k == 2] / 100.0f);
}
bool EconomyProtect(Byte *object, float damage, const Byte *definition) {
    Rules *s = active();
    if (!s || !(damage > 0) || object[0x6c] || object[0x70] || !object[0x1e8]) return false;
    uint32_t k = AT(uint32_t,object,0x40);
    if (!CanRepair(k)) return false;
    if (IsDoorKind(k)) return s->protection[1];
    if (IsUtilityBuildItem(k)) return s->protection[3];
    return s->protection[2] && IsObjectMenuItem(definition,k);
}
#include "room_jobs.inc"

static bool supported(uint32_t id, uint32_t k) {
    switch (id) {
        case CheatFunds: return k <= FundsRead;
        case 28: case 30: case 45: case 46: return k < 3;
        case 29: return k < 4;
        case 44: return k < 5;
        case 47: return k < 2;
        case 68: return k<5;
        case 70: case 72: return k==0;
        case 73: case 75: return k<2;
        case 69: return k<=3;
        case 71: return k<4;
        case 74: case 84: case 85: return k==0;
        case 99: case 120: case 123: return k<5;
        case 100: return k<5;
        case 101: case 102: return k==0;
        case 119: return k<3;
        case 122: return k==0;
        case 121: case 124: return k<4;
        case 61: case 63: case 64: return k==0;
        case 62: return k<2;
        default: return false;
    }
}

static int32_t finance_rule(Rules *s,const CheatRequest *r) {
    const bool read=r->mode==CheatRead, clear=r->mode==CheatDisable;
    if (!read && !clear && r->mode!=CheatApply && r->mode!=CheatEnable) return -1;
    if (r->id==68 && r->kind) {
        uint32_t bit=1u<<(r->kind-1);
        if (read) return (s->wage_groups&bit)!=0;
        if (!clear && r->amount>1) return -1;
        if (clear || !r->amount) s->wage_groups&=~bit;
        else s->wage_groups|=bit;
        return 1;
    }
    if (r->id==75) {
        if (r->kind==1) {
            float minutes=AT(float,s->world,0xf64);
            if (read) return minutes>=0 && minutes/1440.0f<2147483648.0f ?
                             (int32_t)(minutes/1440.0f) : -1;
            if (clear || r->amount>9999) return -1;
            s->incident_days=-1;
            EconomyClockLocked=0;
            AT(float,s->world,0xf64)=(float)(r->amount*1440u);
            return 1;
        }
        if (read) return s->incident_days;
        if (!clear && r->amount>9999) return -1;
        s->incident_days=clear ? -1 : (int32_t)r->amount;
        EconomyClockLocked=!clear;
        if (!clear) AT(float,s->world,0xf64)=(float)(r->amount*1440u);
        return 1;
    }
    if (r->id==71) {
        int32_t *debt=(int32_t *)(s->world+0x7c0+0x6c);
        if (r->kind==1) {
            if (read) return s->loan_limit;
            if (!clear && r->amount>FundsAmountLimit) return -1;
            s->loan_limit=clear ? -1 : (int32_t)r->amount;
            return 1;
        }
        if (r->kind==2) {
            if (read) return s->loan_interest;
            if (!clear && r->amount>100) return -1;
            set_interest(s,clear ? -1 : (int32_t)r->amount);
            return 1;
        }
        if (read) return *debt;
        if (clear || (r->kind==0 && r->amount>FundsAmountLimit)) return -1;
        *debt=r->kind==3 ? 0 : (int32_t)r->amount;
        return 1;
    }
    uint32_t *value=r->id==68 ? &s->free_wages : r->id==70 ? &s->free_tax : r->id==72 ? &s->unlimited_grants :
                    r->kind==0 ? &s->free_food : r->kind==1 ? &s->free_repairs :
                    r->kind==2 ? &s->free_materials : &s->free_farm;
    if (read) return (int32_t)*value;
    if (!clear && r->amount>1) return -1;
    *value=clear ? 0 : r->amount;
    return 1;
}

static int32_t funds_rule(Byte *world, const CheatRequest *r) {
    static const LedgerName name = {{.text="QoL Cheat"}, sizeof("QoL Cheat") - 1, 15};
    if (AT(int32_t,world,0x60) <= 0 || AT(int32_t,world,0x64) <= 0) return -1;
    Byte *ledger = world + 0x7c0;
    const float balance = AT(float,ledger,0x30);
    Rules *s = active();
    const enum CheatBalanceMode current = s ? s->balance_mode : BalanceFree;
    const uint32_t kind = r->kind;
    if (r->mode == CheatRead && kind == FundsRead && r->target && r->target != UINT64_MAX &&
        cheat_valid_balance(balance)) {
        CheatBalance *out = (CheatBalance *)(uintptr_t)r->target;
        *out = (CheatBalance){balance, current != BalanceFree ? s->balance_target : 0.0f, current};
        return 1;
    }
    if (r->mode == CheatDisable) {
        if ((kind == FundsLock && current == BalanceLocked) ||
            (kind == FundsMinimum && current == BalanceMinimum)) {
            s->balance_mode = BalanceFree;
            return 1;
        }
        return -1;
    }
    if ((r->mode != CheatApply && r->mode != CheatEnable) || !cheat_valid_balance(balance)) return -1;
    if (kind == FundsLock) {
        if (current != BalanceFree || !(s = begin_rules(world))) return -1;
        s->balance_target = balance;
        s->balance_mode = BalanceLocked;
        return 1;
    }
    if (current == BalanceLocked || kind >= FundsRead) return -1;

    const int32_t amount = (int32_t)r->amount;
    if (amount < -FundsAmountLimit || amount > FundsAmountLimit) return -1;
    if (kind == FundsDeposit || kind == FundsWithdraw) {
        if (amount <= 0) return -1;
        const int32_t delta = kind == FundsDeposit ? amount : -amount;
        const float expected = balance + (float)delta;
        if (!cheat_valid_balance_change((CheatBalance){balance, s ? s->balance_target : 0, current}, expected))
            return -1;
        AddTransaction(ledger, delta, &name);
        return AT(float,ledger,0x30) == expected ? 1 : -1;
    }

    const float target = (float)amount;
    if (kind == FundsSet && current == BalanceMinimum && target < s->balance_target) return -1;
    if (kind == FundsMinimum && !(s = begin_rules(world))) return -1;
    if ((kind == FundsSet && balance != target) || (kind == FundsMinimum && balance < target)) {
        if (!cheat_valid_balance_target(balance, target)) return -1;
        const double difference = (double)target - balance;
        const int32_t delta = (int32_t)(difference + (difference < 0 ? -0.5 : 0.5));
        if (delta) AddTransaction(ledger, delta, &name);
        /* The native ledger records whole dollars. Set the exact target after
           the transaction to account for fractional balances and float rounding. */
        AT(float,ledger,0x30) = target;
    }
    if (kind == FundsMinimum) {
        s->balance_target = target;
        s->balance_mode = BalanceMinimum;
    }
    return 1;
}

int32_t CheatEconomyRule(const CheatRequest *r) {
    if (!r) return -1;
    uint32_t id = r->id, k = r->kind;
    if (r->mode == 6) return supported(id,k);
    if (!supported(id,k) || !Game || Game[0xe4f]) return -1;
    Byte *world = AT(Byte *,Game,0x198);
    if (!world) return -1;
    if (id == CheatFunds) return funds_rule(world, r);
    if (id==73) return complete_grant(world,r);
    Rules *s = begin_rules(world);
    if (!s) return -1;
    if (id==61) return room_rule(s,r);
    if (id==63) return edit_cell_grades(s,r);
    if (id==102) {
        if (r->mode==CheatRead) return (int32_t)s->prevent_resignation;
        if (r->mode==CheatDisable) s->prevent_resignation=0;
        else if ((r->mode==CheatApply || r->mode==CheatEnable) && r->amount<=1)
            s->prevent_resignation=r->amount;
        else return -1;
        return 1;
    }
    if (id==100 || id==121 || id==124) {
        uint32_t *mask=id==100 ? &s->arrival_roles : id==121 ? &s->free_recipes : &s->workshop_exports;
        uint32_t bit=1u<<k;
        if (r->mode==CheatRead) return (*mask&bit)!=0;
        if (r->mode==CheatDisable) *mask&=~bit;
        else if ((r->mode==CheatApply || r->mode==CheatEnable) && r->amount<=1) {
            *mask=(*mask&~bit) | (r->amount ? bit : 0);
        } else return -1;
        return 1;
    }
    if (id==122) return change_room_jobs(s,r);
    if (id==64) {
        if (r->mode==CheatRead) return (int32_t)s->free_land;
        if (r->mode==CheatDisable) s->free_land=0;
        else if ((r->mode==CheatApply || r->mode==CheatEnable) && r->amount<=1) s->free_land=r->amount;
        else return -1;
        EconomyFreeLand=(Byte)s->free_land;
        return 1;
    }
    if (id==62) {
        uint32_t *v=k ? &s->room_outdoor : &s->room_indoor;
        if (r->mode==CheatRead) return (int32_t)*v;
        if (r->mode==CheatDisable) *v=0;
        else if ((r->mode==CheatApply || r->mode==CheatEnable) && r->amount<=1) *v=r->amount;
        else return -1;
        if (k) EconomyOutdoorPlacement=(Byte)*v; else EconomyIndoorPlacement=(Byte)*v;
        return 1;
    }
    if (id==74) {
        if (r->mode==CheatRead) return (int32_t)s->valuation;
        if (r->mode!=CheatDisable && ((r->mode!=CheatApply && r->mode!=CheatEnable) ||
            !cheat_valid_rate(r->amount))) return -1;
        s->valuation=r->mode==CheatDisable ? 100 : r->amount;
        NativeRevaluePrison(s->world+0x7c0);
        return 1;
    }
    if (id>=68 && id<=75) return finance_rule(s,r);
    if (id==99 || id==123 || (id==120 && k>0)) {
        uint32_t *field=id==99 ? &s->staff_roles[k] : id==123 ? &s->labor_roles[k] : &s->product_yield[k-1];
        uint32_t inherited=id==99 ? s->staff_work : id==123 ? s->prisoner_work : s->workshop_yield;
        if (r->mode==CheatRead) return (int32_t)(*field ? *field : inherited);
        if (r->mode==CheatDisable) { *field=0; return 1; }
        if ((r->mode!=CheatApply && r->mode!=CheatEnable) || !cheat_valid_rate(r->amount)) return -1;
        *field=r->amount;
        return 1;
    }
    if (id==84 || id==85 || id==101 || id==119 || id==120) {
        uint32_t *field=id==84 ? &s->cook_speed : id==85 ? &s->cook_yield :
                        id==119 ? &s->workshop_speed[k] : id==120 ? &s->workshop_yield :
                        &s->haul_rate;
        if (r->mode==CheatRead) return (int32_t)*field;
        if (r->mode==CheatDisable) { *field=100; return 1; }
        if ((r->mode!=CheatApply && r->mode!=CheatEnable) || !cheat_valid_rate(r->amount)) return -1;
        *field=r->amount;
        return 1;
    }
    bool reading = r->mode == CheatRead || r->mode == CheatPreview;
    bool restore = r->mode == CheatDisable;
    if (!reading && !restore && r->mode != CheatApply && r->mode != CheatEnable) return -1;
    if (id == 47) {
        Bounds bounds={r->left,r->top,r->right,r->bottom};
        if (r->target != UINT64_MAX && r->target && bounds.left < 0) {
            Byte *crop=ResolveEconomyObject(world,&r->target);
            if (!crop || crop_class(AT(uint32_t,crop,0x40))<0) return -1;
            bounds.left=bounds.right=(int32_t)AT(float,crop,0x48);
            bounds.top=bounds.bottom=(int32_t)AT(float,crop,0x4c);
        }
        bool all=bounds.left==-1 && bounds.top==-1 && bounds.right==-1 && bounds.bottom==-1;
        if (!all && (bounds.left<0 || bounds.top<0 || bounds.right<bounds.left ||
            bounds.bottom<bounds.top || bounds.right>=AT(int32_t,world,0x60) ||
            bounds.bottom>=AT(int32_t,world,0x64))) return -1;
        int32_t slot=dressing_index(s,bounds);
        if (r->mode==CheatRead) return slot>=0 && s->dressings[slot].grade==k+1;
        if (r->mode==CheatPreview) {
            Byte **objects=AT(Byte **,world,0x44b8);
            const Byte *present=AT(Byte *,world,0x44c0);
            int32_t count=0;
            for(int32_t i=0;objects && present && i<AT(int32_t,world,0x44b4);i++) {
                Byte *p=present[i] ? objects[i] : 0;
                if (p && !p[0x6c] && !p[0x70] && p[0x1e8] && crop_class(AT(uint32_t,p,0x40))>=0 &&
                    inside(p,bounds)) count++;
            }
            return count;
        }
        if (slot>=0) {
            if (restore && s->dressings[slot].grade!=k+1) return 0;
            for (uint32_t i=(uint32_t)slot+1;i<s->dressing_count;i++) s->dressings[i-1]=s->dressings[i];
            s->dressing_count--;
        }
        if (restore) return 0;
        if (s->dressing_count==MaxDressings) return -1;
        s->dressings[s->dressing_count++]=(Dressing){bounds,k+1};
        return 1;
    }
    uint32_t *field = id==28 ? &s->income[k] : id==29 ? &s->protection[k] : id==30 ? &s->work[k] :
                      id==44 ? &s->infinite[k] :
                      id==45 ? &s->yield[k] : &s->growth[k];
    if (reading) return (int32_t)*field;
    bool toggle=id==29 || id==44;
    uint32_t value=restore ? (toggle ? 0 : CheatRateUnit) : r->amount;
    if (toggle ? value > 1 : !cheat_valid_rate(value)) return -1;
    *field=value;
    if(id==46 && k==2) EconomyTreeFactor=(float)value/100.0f;
    return 1;
}

/* Stored fertilizer regions, independent of the editor's current selection. */
int32_t CheatEconomyActive(uint32_t id, uint32_t kind) {
    if (id != 47) return -1;
    const Rules *rules = active();
    if (!rules) return 0;
    uint32_t count = 0;
    for (uint32_t i = 0; i < rules->dressing_count; ++i)
        if (kind == UINT32_MAX || rules->dressings[i].grade == kind + 1) ++count;
    return (int32_t)count;
}

#include "../cheat_persistence/persistence.h"
/* Fixed-width field keys avoid formatting/runtime dependencies in the payload. */
static void setting_key(char *key, char domain, unsigned row, unsigned field) {
    key[0]='Q'; key[1]=domain; key[2]=(char)('A'+row/26);
    key[3]=(char)('A'+row%26); key[4]=(char)('A'+field); key[5]=0;
}
static void save_field(void *root, char domain, unsigned row, unsigned field, int32_t value) {
    char key[6]; setting_key(key,domain,row,field); QolSaveInt(root,key,value);
}
static int32_t load_field(void *root, char domain, unsigned row, unsigned field, int32_t fallback) {
    char key[6]; setting_key(key,domain,row,field); return QolLoadInt(root,key,fallback);
}

/* A mod can reorder room declarations. Store each waiver under its definition
   name, while using a fast type-indexed bit set during simulation. */
static bool room_save_key(uint32_t kind,char key[256]) {
    const LedgerName *name=room_definition(kind);
    if (!name || !name->length || name->length>240 || name->length>name->capacity) return false;
    const char *raw=name->capacity<16 ? name->storage.text : name->storage.pointer;
    if (!raw) return false;
    for (uint32_t i=0;i<6;++i) key[i]="QRoom_"[i];
    for (uint32_t i=0;i<name->length;++i) key[6+i]=raw[i];
    key[6+name->length]=0;
    return true;
}

void SaveEconomySettings(Byte *world, void *root) {
    const Rules *s = world && EconomyWorld == world ? EconomyRules : 0;
    QolSaveInt(root,"QEconomy",1);
    QolSaveInt(root,"QBalMode",s ? s->balance_mode : BalanceFree);
    QolSaveInt(root,"QStaffWagesFree",s ? s->free_wages : 0);
    QolSaveInt(root,"QFreeWageGroups",s ? s->wage_groups : 0);
    QolSaveInt(root,"QCorpTaxFree",s ? s->free_tax : 0);
    QolSaveInt(root,"QFoodFree",s ? s->free_food : 0);
    QolSaveInt(root,"QFarmSupplyFree",s ? s->free_farm : 0);
    QolSaveInt(root,"QRepairFree",s ? s->free_repairs : 0);
    QolSaveInt(root,"QMaterialsFree",s ? s->free_materials : 0);
    QolSaveInt(root,"QLoanInterest",s ? s->loan_interest : -1);
    QolSaveInt(root,"QLoanLimit",s ? s->loan_limit : -1);
    QolSaveInt(root,"QIncidentDays",s ? s->incident_days : -1);
    QolSaveInt(root,"QCookRate",s ? s->cook_speed : 100);
    QolSaveInt(root,"QKitchenYield",s ? s->cook_yield : 100);
    QolSaveInt(root,"QStaffWorkRate",s ? s->staff_work : 100);
    QolSaveInt(root,"QStaffJobTravel",s ? s->arrival_roles : 0);
    QolSaveInt(root,"QStaffHaulRate",s ? s->haul_rate : 100);
    QolSaveInt(root,"QKeepStrikers",s ? s->prevent_resignation : 0);
    QolSaveInt(root,"QInmateWorkRate",s ? s->prisoner_work : 100);
    QolSaveInt(root,"QUnlimitedGrants",s ? s->unlimited_grants : 0);
    QolSaveInt(root,"QValuationRate",s ? s->valuation : 100);
    QolSaveInt(root,"QWorkshopYield",s ? s->workshop_yield : 100);
    QolSaveInt(root,"QRoomIndoor",s ? s->room_indoor : 0);
    QolSaveInt(root,"QRoomOutdoor",s ? s->room_outdoor : 0);
    QolSaveInt(root,"QFreeLand",s ? s->free_land : 0);
    save_room_jobs(s,root);
    QolSaveInt(root,"QWorkshopExports",s ? s->workshop_exports : 0);
    QolSaveInt(root,"QFreeRecipes",s ? s->free_recipes : 0);
    save_saw_batches(s,root);
    save_cell_grades(s,root);
    if (s) for (uint32_t i=1,n=room_type_count();i<=n;++i) {
        char key[256];
        if (!room_save_key(i,key)) continue;
        bool on=(s->room_objects[i/32]&(1u<<(i%32)))!=0;
        if (on || QolLoadInt(root,key,0)) QolSaveInt(root,key,on);
    }
    for (unsigned i=0;i<3;++i) save_field(root,'W',i,0,s ? s->workshop_speed[i] : 100);
    for (unsigned i=0;i<5;++i) {
        save_field(root,'J',i,0,s ? s->staff_roles[i] : 0);
        save_field(root,'J',i,1,s ? s->labor_roles[i] : 0);
        if (i<4) save_field(root,'J',i,2,s ? s->product_yield[i] : 0);
    }
    union {float f; int32_t i;} target = {.f=s ? s->balance_target : 0};
    QolSaveInt(root,"QBalTarget",target.i);
    for (unsigned i=0;i<3;++i) {
        save_field(root,'E',i,0,s ? s->income[i] : 100);
        save_field(root,'E',i,1,s ? s->work[i] : 100);
        save_field(root,'E',i,2,s ? s->yield[i] : 100);
        save_field(root,'E',i,3,s ? s->growth[i] : 100);
    }
    for(unsigned i=0;i<4;++i) save_field(root,'E',i,4,s ? s->protection[i] : 0);
    for(unsigned i=0;i<5;++i) save_field(root,'E',i,5,s ? s->infinite[i] : 0);
    QolSaveInt(root,"QDressCount",s ? s->dressing_count : 0);
    for(unsigned i=0;s && i<s->dressing_count;++i) {
        const Dressing *d=&s->dressings[i];
        save_field(root,'D',i,0,d->bounds.left); save_field(root,'D',i,1,d->bounds.top);
        save_field(root,'D',i,2,d->bounds.right); save_field(root,'D',i,3,d->bounds.bottom);
        save_field(root,'D',i,4,d->grade);
    }
}
void LoadEconomySettings(Byte *world, void *root) {
    EconomyWorld=0; EconomyTreeFactor=1.0f;
    Rules *s=begin_rules(world);
    if(!s || QolLoadInt(root,"QEconomy",0)!=1) return;
    load_cell_grades(s,root);
    s->free_wages=QolLoadInt(root,"QStaffWagesFree",0)==1;
    uint32_t wage_groups=(uint32_t)QolLoadInt(root,"QFreeWageGroups",0);
    s->wage_groups=wage_groups<16 ? wage_groups : 0;
    s->free_tax=QolLoadInt(root,"QCorpTaxFree",0)==1;
    s->free_food=QolLoadInt(root,"QFoodFree",0)==1;
    s->free_farm=QolLoadInt(root,"QFarmSupplyFree",0)==1;
    s->free_repairs=QolLoadInt(root,"QRepairFree",0)==1;
    s->free_materials=QolLoadInt(root,"QMaterialsFree",0)==1;
    int32_t interest=QolLoadInt(root,"QLoanInterest",-1);
    if (interest>=0 && interest<=100) set_interest(s,interest);
    s->unlimited_grants=QolLoadInt(root,"QUnlimitedGrants",0)==1;
    int32_t travel=QolLoadInt(root,"QStaffJobTravel",0);
    s->arrival_roles=travel>=0 && travel<32 ? (uint32_t)travel : 0;
    int32_t hauling=QolLoadInt(root,"QStaffHaulRate",100);
    s->haul_rate=cheat_valid_rate((uint32_t)hauling) ? (uint32_t)hauling : 100;
    s->prevent_resignation=QolLoadInt(root,"QKeepStrikers",0)==1;
    int32_t valuation=QolLoadInt(root,"QValuationRate",100);
    if (cheat_valid_rate(valuation)) s->valuation=valuation;
    int32_t workshop=QolLoadInt(root,"QWorkshopYield",100);
    s->room_indoor=QolLoadInt(root,"QRoomIndoor",0)==1;
    s->room_outdoor=QolLoadInt(root,"QRoomOutdoor",0)==1;
    load_room_jobs(s,root);
    int32_t exports=QolLoadInt(root,"QWorkshopExports",0);
    if (exports>=0 && exports<16) s->workshop_exports=(uint32_t)exports;
    int32_t recipes=QolLoadInt(root,"QFreeRecipes",0);
    if (recipes>=0 && recipes<16) s->free_recipes=(uint32_t)recipes;
    load_saw_batches(s,root);
    EconomyFreeLand=(Byte)(s->free_land=QolLoadInt(root,"QFreeLand",0)==1);
    EconomyIndoorPlacement=(Byte)s->room_indoor;
    EconomyOutdoorPlacement=(Byte)s->room_outdoor;
    for (uint32_t i=1,n=room_type_count();i<=n;++i) {
        char key[256];
        if (room_save_key(i,key) && QolLoadInt(root,key,0)==1) s->room_objects[i/32]|=1u<<(i%32);
    }
    if (cheat_valid_rate(workshop)) s->workshop_yield=workshop;
    for (unsigned i=0;i<3;++i) {
        uint32_t work=load_field(root,'W',i,0,100);
        if (cheat_valid_rate(work)) s->workshop_speed[i]=work;
    }
    int32_t limit=QolLoadInt(root,"QLoanLimit",-1);
    if (limit>=0 && limit<=FundsAmountLimit) s->loan_limit=limit;
    int32_t speed=QolLoadInt(root,"QCookRate",100), yield=QolLoadInt(root,"QKitchenYield",100);
    if (cheat_valid_rate(speed)) s->cook_speed=speed;
    if (cheat_valid_rate(yield)) s->cook_yield=yield;
    int32_t staff=QolLoadInt(root,"QStaffWorkRate",100), prisoner=QolLoadInt(root,"QInmateWorkRate",100);
    if (cheat_valid_rate(staff)) s->staff_work=staff;
    if (cheat_valid_rate(prisoner)) s->prisoner_work=prisoner;
    for (unsigned i=0;i<5;++i) {
        uint32_t employee=load_field(root,'J',i,0,0),labor=load_field(root,'J',i,1,0);
        s->staff_roles[i]=cheat_valid_rate(employee) ? employee : 0;
        s->labor_roles[i]=cheat_valid_rate(labor) ? labor : 0;
        if (i<4) {
            uint32_t output=load_field(root,'J',i,2,0);
            s->product_yield[i]=cheat_valid_rate(output) ? output : 0;
        }
    }
    int32_t days=QolLoadInt(root,"QIncidentDays",-1);
    if (days>=0 && days<=9999) {
        s->incident_days=days;
        EconomyClockLocked=1;
        AT(float,world,0xf64)=(float)(days*1440);
    }
    int32_t mode=QolLoadInt(root,"QBalMode",0);
    union {float f; int32_t i;} target={.i=QolLoadInt(root,"QBalTarget",0)};
    if(mode>=BalanceFree && mode<=BalanceMinimum && cheat_valid_balance(target.f)) {
        s->balance_mode=mode; s->balance_target=target.f;
    }
    for(unsigned i=0;i<3;++i) {
        uint32_t *fields[4]={&s->income[i],&s->work[i],&s->yield[i],&s->growth[i]};
        for(unsigned f=0;f<4;++f) {
            uint32_t v=load_field(root,'E',i,f,100);
            if(cheat_valid_rate(v)) *fields[f]=v;
        }
    }
    for(unsigned i=0;i<4;++i) s->protection[i]=load_field(root,'E',i,4,0)==1;
    for(unsigned i=0;i<5;++i) s->infinite[i]=load_field(root,'E',i,5,0)==1;
    EconomyTreeFactor=(float)s->growth[2]/100.0f;
    uint32_t count=QolLoadInt(root,"QDressCount",0);
    if(count>MaxDressings) return;
    for(unsigned i=0;i<count;++i) {
        Dressing d={{load_field(root,'D',i,0,-2),load_field(root,'D',i,1,-2),
            load_field(root,'D',i,2,-2),load_field(root,'D',i,3,-2)},load_field(root,'D',i,4,0)};
        Bounds b=d.bounds;
        bool all=b.left==-1 && b.top==-1 && b.right==-1 && b.bottom==-1;
        if((d.grade==1 || d.grade==2) && (all || (b.left>=0 && b.top>=0 && b.right>=b.left &&
            b.bottom>=b.top && b.right<4096 && b.bottom<4096)))
            s->dressings[s->dressing_count++]=d;
    }
}
