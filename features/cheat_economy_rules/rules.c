#include <stdbool.h>
#include <stdint.h>
#include "../cheat_panel/request.h"

typedef uint8_t Byte;
#define AT(t, p, n) (*(t *)((Byte *)(p) + (n)))
typedef struct { int32_t left, top, right, bottom; } Bounds;
typedef struct { Bounds bounds; uint32_t grade; } Dressing;
enum { MaxDressings=128 };
typedef struct {
    Byte *world;
    enum CheatBalanceMode balance_mode;
    float balance_target;
    uint32_t income[3], protection[4], work[3], infinite[5];
    uint32_t yield[3], growth[3], dressing_count;
    Dressing dressings[MaxDressings];
} Rules;
typedef struct {
    union { char text[16]; const char *pointer; } storage;
    uint64_t length, capacity;
} LedgerName;
extern Rules *EconomyRules;
extern Byte *EconomyWorld;
extern float EconomyTreeFactor;
extern Byte *const Game;
extern void *AllocateEconomy(uint64_t bytes);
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

static Rules *active(void) {
    return EconomyRules && Game && EconomyWorld && EconomyWorld == AT(Byte *,Game,0x198)
            && !Game[0xe4f] ? EconomyRules : 0;
}
static Rules *begin_rules(Byte *world) {
    Rules *s = EconomyRules;
    if (!s) {
        s = AllocateEconomy(sizeof(*s));
        if (!s) return 0;
        EconomyRules = s;
    }
    if (EconomyWorld != world) {
        for (unsigned i = 0; i < sizeof(*s); ++i) ((Byte *)s)[i] = 0;
        for (int i = 0; i < 3; ++i)
            s->income[i] = s->work[i] = s->yield[i] = s->growth[i] = 100;
        s->world = EconomyWorld = world;
        EconomyTreeFactor=1.0f;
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
int32_t EconomyTransaction(Byte *ledger, int32_t delta, const LedgerName *name) {
    Rules *s = active();
    if (s && ledger == s->world + 0x7c0 && delta > 0) {
        if (s->income[1] != 100 && name_matches(name,"finance_cost_prisonerintake",sizeof("finance_cost_prisonerintake")-1))
            delta = scaled(delta,s->income[1]);
        else if (s->income[2] != 100 && name_matches(name,"finance_cost_exports",sizeof("finance_cost_exports")-1))
            delta = scaled(delta,s->income[2]);
    }
    float balance = AT(float,ledger,0x30) + (float)delta;
    if (s && ledger == s->world + 0x7c0 &&
        (s->balance_mode == BalanceLocked || (s->balance_mode == BalanceMinimum && balance < s->balance_target)))
        balance = s->balance_target;
    AT(float,ledger,0x30) = balance;
    return delta;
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
float EconomyWorkRate(Byte *job, Byte *worker) {
    float base=NativeWorkRate(job,worker);
    Rules *s=active();
    if (!s || !worker || AT(uint32_t,worker,0x40)!=0x68) return base;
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
static bool supported(uint32_t id, uint32_t k) {
    switch (id) {
        case CheatFunds: return k <= FundsRead;
        case 28: case 30: case 45: case 46: return k < 3;
        case 29: return k < 4;
        case 44: return k < 5;
        case 47: return k < 2;
        default: return false;
    }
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
    Rules *s = begin_rules(world);
    if (!s) return -1;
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

void SaveEconomySettings(Byte *world, void *root) {
    const Rules *s = world && EconomyWorld == world ? EconomyRules : 0;
    QolSaveInt(root,"QEconomy",1);
    QolSaveInt(root,"QBalMode",s ? s->balance_mode : BalanceFree);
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
