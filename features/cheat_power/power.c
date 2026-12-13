#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../cheat_panel/request.h"

typedef uint8_t Byte;
typedef void (*VirtualCall)(void);

enum {
    Generation = 31, RenewableConditions, Demand, Capacitors, BatteryCapacity, BatteryCharge,
    PreservePower, ParallelStations, ExportPrice, TransformerLimit, TransformerGain, TransformerFloor, Wireless,
    ChargeRate = 138, DischargeRate, FreeDeviceUpkeep, DemandDiscount, IndependentPower, ExportQuantity,
    QueryCapability = 6, FactorOne = CheatRateUnit, MaxPower = 1000000,
    BatterySet = 0, BatteryLock, BatteryFloor, LimitStock = 0, LimitCustom, LimitUnlimited,
    StockTransformerCap = 5000, InitialRuleCount = 16, MaxLocalRules = 16384, LinkCount = 48, EdgeCount = 64,
    PowerStationKind = 0xf1, CapacitorKind = 0xf2, WindKind = 0x181, HybridKind, SolarKind,
    BatteryKind, TransformerKind, BackupKind = 0x1ef, LargeCapacitorKind = 0x25b,
};

typedef struct {
    uint64_t target;
    int32_t left, top, right, bottom;
    uint32_t id, kind, amount;
} LocalRule;

typedef struct {
    uint64_t sender, receiver;
    uint32_t requested, pending;
} WirelessLink;

typedef struct { uint64_t first, second; } StationEdge;

typedef struct {
    uint32_t generation[5], no_conditions[2], reserve_capacity, export_price;
    uint32_t charge_rate, discharge_rate, demand_discount, export_quantity;
    uint32_t rule_count, link_count, edge_count[2], cycle;
    bool rebuilding, waiting_bind, free_device_upkeep;
    uint32_t rule_capacity;
    LocalRule *rules;
    WirelessLink links[LinkCount];
    StationEdge edges[2][EdgeCount];
} Rules;

typedef struct {
    Rules *rules;
    Byte *world;
    int32_t capacitor, large_capacitor;
    float discharge_step, export_price;
    uint32_t preserve_power, parallel;
    float battery_sale_units, charge_step, demand_fraction, export_quantity_factor;
} PowerState;

_Static_assert(sizeof(PowerState) == 56 && offsetof(PowerState, capacitor) == 16 &&
               offsetof(PowerState, battery_sale_units) == 40 && offsetof(PowerState, charge_step) == 44 &&
               offsetof(PowerState, demand_fraction) == 48 && offsetof(PowerState, export_quantity_factor) == 52, "Power fast reads");

extern Byte *Game;
extern void (*const BatteryVtable[])(void);
extern void (*const TransformerVtable[])(void);
extern PowerState PowerRules;
extern void *PowerAllocate(size_t size);
extern void PowerFree(void *memory);
extern void PowerWaitForUpdate(Byte *game);
extern Byte *PowerResolveObject(Byte *world, const uint64_t *handle);
extern bool NativeRequiresElectricity(uint32_t kind);
extern void StockPowerFootprint(const Byte *object, float *left, float *top, float *width, float *height);
extern int32_t StockRenewablePower(Byte *source, uint32_t kind);
extern bool StockPowerWeatherBonus(const Byte *climate);
extern void StockBatteryUpdate(Byte *battery, float elapsed);
extern void StockPowerSourceUpdate(Byte *source, float elapsed);
extern bool StockDemandUpdate(Byte *network, const uint64_t *handle, float demand);
extern bool StockDemandCheck(Byte *network, const uint64_t *handle, float demand);
extern void StockPowerGridRebuild(Byte *network);
extern int32_t StockDeviceUpkeep(uint32_t kind, int32_t *category);
extern const Byte *const PowerObjectDefinitions;
extern const int32_t PowerObjectDefinitionCount;

#define READ(type, ptr, offset) (*(type const *)((ptr) + (offset)))
#define WRITE(type, ptr, offset) (*(type *)((ptr) + (offset)))

static Byte *current_world(void) {
    return Game && !Game[0xe4f] ? READ(Byte *, Game, 0x198) : NULL;
}

static Rules *active_rules(void) {
    return PowerRules.world && PowerRules.world == current_world() ? PowerRules.rules : NULL;
}

static void update_battery_steps(const Rules *rules) {
    const float unit = (1.0f / 12000.0f) * 100.0f / (float)rules->reserve_capacity;
    PowerRules.charge_step = unit * ((float)rules->charge_rate / 100.0f);
    PowerRules.discharge_step = unit * ((float)rules->discharge_rate / 100.0f);
}

/* PowerAllocate pairs with PowerFree. Keep the previous table intact on failure.
   All changes run after PowerWaitForUpdate, or during world deserialization.
   The upper bound protects against corrupt saves, not an up-front allocation. */
static bool reserve_local(Rules *s, uint32_t count) {
    if (count > MaxLocalRules) return false;
    if (count <= s->rule_capacity) return true;
    uint32_t n = s->rule_capacity ? s->rule_capacity : InitialRuleCount;
    while (n < count) n *= 2;
    LocalRule *items = PowerAllocate(n * sizeof(*items));
    if (!items) return false;
    for (uint32_t i = 0; i < s->rule_count; ++i) items[i] = s->rules[i];
    LocalRule *old = s->rules;
    s->rules = items;
    s->rule_capacity = n;
    if (old) PowerFree(old);
    return true;
}

static Rules *initialize(Byte *world) {
    if (PowerRules.world == world) return PowerRules.rules;
    if (!PowerRules.rules) {
        PowerRules.rules = PowerAllocate(sizeof(Rules));
        if (PowerRules.rules) PowerRules.rules->rules = NULL;
    } else if (PowerRules.rules->rules) {
        PowerFree(PowerRules.rules->rules);
        PowerRules.rules->rules = NULL;
    }
    Rules *rules = PowerRules.rules;
    if (!rules) return NULL;
    for (uint32_t i = 0; i < 5; ++i) rules->generation[i] = FactorOne;
    rules->no_conditions[0] = rules->no_conditions[1] = 0;
    rules->reserve_capacity = rules->export_price = FactorOne;
    rules->rule_capacity = rules->rule_count = rules->link_count = rules->cycle = 0;
    rules->edge_count[0] = rules->edge_count[1] = 0;
    rules->rebuilding = rules->waiting_bind = false;
    rules->free_device_upkeep = false;
    PowerRules.capacitor = 50;
    PowerRules.large_capacitor = 100;
    rules->charge_rate = rules->discharge_rate = rules->export_quantity = FactorOne;
    rules->demand_discount = 0;
    PowerRules.charge_step = PowerRules.discharge_step = 1.0f / 12000.0f;
    PowerRules.demand_fraction = PowerRules.export_quantity_factor = 1.0f;
    PowerRules.battery_sale_units = 100.0f;
    PowerRules.export_price = 1.0f;
    PowerRules.preserve_power = PowerRules.parallel = 0;
    PowerRules.world = world;
    return rules;
}

static uint32_t smaller(uint32_t a, uint32_t b) { return a < b ? a : b; }
static uint32_t greater(uint32_t a, uint32_t b) { return a > b ? a : b; }

static uint32_t multiply(uint32_t value, uint32_t factor) {
    return (uint32_t)((uint64_t)value * factor / FactorOne);
}

static bool has_handle(uint64_t handle) { return handle && handle != UINT64_MAX; }

static bool in_rule(const LocalRule *rule, const Byte *object) {
    if (has_handle(rule->target)) return READ(uint64_t, object, 0x38) == rule->target;
    if (rule->left < 0 || rule->top < 0) return true;
    const int32_t x = (int32_t)READ(float, object, 0x48), y = (int32_t)READ(float, object, 0x4c);
    if (x >= rule->left && x <= rule->right && y >= rule->top && y <= rule->bottom) return true;
    if (rule->id == Demand || rule->left != rule->right || rule->top != rule->bottom) return false;
    float left, top, width, height;
    StockPowerFootprint(object, &left, &top, &width, &height);
    return width > 0.0f && height > 0.0f && left < (float)rule->right + 1.0f && top < (float)rule->bottom + 1.0f &&
        left + width > (float)rule->left && top + height > (float)rule->top;
}

static const LocalRule *latest_rule(const Rules *rules, uint32_t id, const Byte *object) {
    if (!rules) return NULL;
    for (uint32_t i = rules->rule_count; i; --i) {
        const LocalRule *rule = &rules->rules[i - 1];
        if (rule->id == id && (!object || in_rule(rule, object))) return rule;
    }
    return NULL;
}

static bool type_is(const Byte *object, const void *table) {
    return object && READ(const void *, object, 0) == table;
}

static bool installed(const Byte *object) {
    return object && object[0x1e8] == 1 && !object[0x6c] && !object[0x70] &&
           READ(uint64_t, object, 0x98) == UINT64_MAX;
}

static bool target_type(const Byte *object, uint32_t id) {
    if (!installed(object)) return false;
    if (id == IndependentPower) return NativeRequiresElectricity(READ(uint32_t, object, 0x40));
    if (id == Demand) return NativeRequiresElectricity(READ(uint32_t, object, 0x40)) && READ(float, object, 0x23c) > 0.0f;
    if (id == BatteryCharge) return type_is(object, BatteryVtable);
    return type_is(object, TransformerVtable);
}

static uint32_t count_selected(Byte *world, const LocalRule *rule, bool set_charge) {
    uint32_t count = 0;
    if (has_handle(rule->target)) {
        Byte *object = PowerResolveObject(world, &rule->target);
        if (!target_type(object, rule->id)) return 0;
        if (set_charge) WRITE(float, object, 0x268) = (float)rule->amount / 100.0f;
        return 1;
    }
    const int32_t length = READ(int32_t, world, 0x44b4);
    Byte **objects = READ(Byte **, world, 0x44b8);
    const Byte *present = READ(const Byte *, world, 0x44c0);
    if (!objects || !present || length <= 0 || length > 0x400000) return 0;
    for (int32_t i = 0; i < length; ++i) {
        Byte *object = present[i] ? objects[i] : NULL;
        if (!target_type(object, rule->id) || !in_rule(rule, object)) continue;
        if (set_charge) WRITE(float, object, 0x268) = (float)rule->amount / 100.0f;
        ++count;
    }
    return count;
}

static bool same_scope(const LocalRule *a, const LocalRule *b) {
    return a->id == b->id && a->target == b->target &&
        (has_handle(a->target) || (a->left == b->left && a->top == b->top &&
                                   a->right == b->right && a->bottom == b->bottom));
}

static void remove_local(Rules *rules, uint32_t index) {
    for (uint32_t next = index + 1; next < rules->rule_count; ++next) rules->rules[next - 1] = rules->rules[next];
    --rules->rule_count;
}

static const uint16_t power_equipment[] = {
    PowerStationKind, CapacitorKind, WindKind, HybridKind, SolarKind, BatteryKind,
    TransformerKind, BackupKind, LargeCapacitorKind,
};

static bool equipment_has_upkeep(void) {
    if (!PowerObjectDefinitions) return false;
    for (unsigned i=0; i<sizeof(power_equipment)/sizeof(*power_equipment); ++i) {
        const int32_t kind = power_equipment[i];
        if (kind >= PowerObjectDefinitionCount) continue;
        const Byte *definition = PowerObjectDefinitions + kind * 0x198;
        if (!(READ(uint32_t,definition,0x98) & 0x100) && READ(int32_t,definition,0x6c) < 0) return true;
    }
    return false;
}

/* Return chargeable models only. Never call the waived-price wrapper here. */
uint32_t CheatUpkeepModels(void) {
    uint32_t mask=0;
    if(!PowerObjectDefinitions)return 0;
    for(unsigned i=0;i<sizeof(power_equipment)/sizeof(*power_equipment);++i) {
        const int32_t kind=power_equipment[i];
        if(kind>=PowerObjectDefinitionCount)continue;
        const Byte *definition=PowerObjectDefinitions+kind*0x198;
        if(READ(uint32_t,definition,0x98)&0x100 || READ(int32_t,definition,0x6c)>=0)continue;
        int32_t category=-1;
        if(StockDeviceUpkeep(kind,&category)<0 && category==14)mask|=1u<<i;
    }
    return mask;
}

int32_t PowerDeviceUpkeep(uint32_t kind, int32_t *category) {
    const int32_t price = StockDeviceUpkeep(kind,category);
    const Rules *rules = active_rules();
    if (price >= 0 || *category != 14 || !rules || !rules->free_device_upkeep) return price;
    for (unsigned i=0; i<sizeof(power_equipment)/sizeof(*power_equipment); ++i)
        if (kind == power_equipment[i]) return 0;
    return price;
}

static bool capability(uint32_t id, uint32_t kind) {
    switch (id) {
        case ChargeRate: case DischargeRate: case FreeDeviceUpkeep: case DemandDiscount: case IndependentPower: case ExportQuantity: return kind == 0;
        case Generation: return kind < 5;
        case RenewableConditions: return kind < 2;
        case Demand: case Capacitors: case BatteryCapacity: case PreservePower: case ExportPrice:
        case TransformerGain: case ParallelStations: case Wireless: return kind == 0;
        case BatteryCharge: case TransformerLimit: return kind < 3;
        case TransformerFloor: return kind < 2;
        default: return false;
    }
}

static bool binary_rule(uint32_t id, uint32_t kind) {
    return id == FreeDeviceUpkeep || id == IndependentPower || id == RenewableConditions || id == PreservePower || id == ParallelStations ||
           (id == TransformerFloor && kind == 1);
}

static uint32_t default_amount(uint32_t id, uint32_t kind) {
    if (id == DemandDiscount || binary_rule(id, kind) || id == BatteryCharge || id == Wireless || id == TransformerFloor) return 0;
    if (id == TransformerLimit) return kind != LimitUnlimited ? StockTransformerCap : MaxPower;
    return FactorOne;
}

static uint32_t local_amount(const LocalRule *rule, uint32_t id, uint32_t kind) {
    return rule ? rule->amount : default_amount(id, kind);
}

static LocalRule request_rule(const CheatRequest *request) {
    LocalRule rule = {
        .target = has_handle(request->target) ? request->target : UINT64_MAX,
        .left = request->left, .top = request->top, .right = request->right, .bottom = request->bottom,
        .id = request->id, .kind = request->kind, .amount = request->amount,
    };
    if (rule.left < 0 || rule.top < 0) rule.left = rule.right = rule.top = rule.bottom = -1;
    return rule;
}

static bool valid_amount(const CheatRequest *request) {
    const uint32_t id = request->id, kind = request->kind, amount = request->amount;
    if (binary_rule(id, kind)) return amount <= 1;
    if (id == BatteryCharge || id == DemandDiscount) return amount <= 100;
    if (id == TransformerLimit || id == TransformerFloor || id == Wireless) return amount <= MaxPower;
    return cheat_valid_rate(amount);
}

static const LocalRule *find_local(const Rules *rules, const LocalRule *selected) {
    if (!rules) return NULL;
    for (uint32_t i = rules->rule_count; i; --i) {
        const LocalRule *rule = &rules->rules[i - 1];
        if (same_scope(rule, selected) && (rule->id != TransformerFloor || rule->kind == selected->kind)) return rule;
    }
    return NULL;
}

static int32_t apply_local(Byte *world, Rules *rules, const CheatRequest *request) {
    LocalRule selected = request_rule(request);
    const uint32_t id = selected.id, kind = selected.kind, mode = request->mode;
    if (selected.left > selected.right || selected.top > selected.bottom) return -1;
    if (id == IndependentPower) {
        if (has_handle(selected.target)) {
            const Byte *device = PowerResolveObject(world, &selected.target);
            if (!target_type(device,id) || READ(uint64_t,device,0x38)!=selected.target) return -1;
        } else {
            const bool global = request->left==-1 && request->top==-1 && request->right==-1 && request->bottom==-1;
            if (!global && (request->left<0 || request->top<0 || request->right<request->left ||
                request->bottom<request->top || request->right>=READ(int32_t,world,0x60) ||
                request->bottom>=READ(int32_t,world,0x64))) return -1;
        }
    }
    if (has_handle(selected.target) && !target_type(PowerResolveObject(world, &selected.target), id)) {
        if (selected.left < 0 || selected.top < 0) return -1;
        selected.target = UINT64_MAX;
    }
    const LocalRule *current = find_local(rules, &selected);
    if (mode == CheatRead) {
        if (id == BatteryCharge) {
            if (kind == BatterySet) {
                const Byte *battery = has_handle(selected.target) ? PowerResolveObject(world, &selected.target) : NULL;
                if (!target_type(battery, id)) return -1;
                const float charge = READ(float, battery, 0x268);
                return charge >= 0.0f && charge <= 1.0f ? (int32_t)(charge * 100.0f + 0.5f) : -1;
            }
            return current && current->kind == kind ? (int32_t)current->amount : -1;
        }
        return (int32_t)local_amount(current, id, kind);
    }
    const uint32_t count = count_selected(world, &selected, false);
    if (mode == CheatPreview) return count;
    if (mode == CheatDisable || (id == IndependentPower && mode == CheatApply && !request->amount)) {
        if (current && (id != BatteryCharge || current->kind == kind))
            remove_local(rules, (uint32_t)(current - rules->rules));
        return 0;
    }
    if (mode != CheatApply && mode != CheatEnable) return -1;
    if (!count && has_handle(selected.target)) return -1;
    if (id == BatteryCharge && kind == BatterySet) return count_selected(world, &selected, true);
    if (id == TransformerLimit) {
        if (kind == LimitStock) selected.amount = StockTransformerCap;
        if (kind == LimitUnlimited) selected.amount = MaxPower;
    }
    if (mode == CheatEnable && binary_rule(id, kind)) selected.amount = 1;
    if (current) remove_local(rules, (uint32_t)(current - rules->rules));
    else if (!reserve_local(rules, rules->rule_count + 1)) return -1;
    rules->rules[rules->rule_count++] = selected;
    return count;
}

static uint32_t read_global(const Rules *rules, uint32_t id, uint32_t kind) {
    if (!rules) return default_amount(id, kind);
    if (id == ChargeRate) return rules->charge_rate;
    if (id == DischargeRate) return rules->discharge_rate;
    if (id == FreeDeviceUpkeep) return rules->free_device_upkeep;
    if (id == DemandDiscount) return rules->demand_discount;
    if (id == ExportQuantity) return rules->export_quantity;
    if (id == Generation) return rules->generation[kind];
    if (id == RenewableConditions) return rules->no_conditions[kind];
    if (id == Capacitors) return (uint32_t)(PowerRules.large_capacitor);
    if (id == BatteryCapacity) return rules->reserve_capacity;
    if (id == ExportPrice) return rules->export_price;
    if (id == PreservePower) return PowerRules.preserve_power;
    return PowerRules.parallel;
}

static void switch_station(Byte *station, bool on) {
    VirtualCall *table = READ(VirtualCall *, station, 0);
    ((void (*)(Byte *, bool))table[0x130 / 8])(station, on);
}

static void configure_parallel(Rules *rules, bool enabled) {
    if (PowerRules.parallel == enabled) return;
    PowerRules.parallel = enabled;
    rules->edge_count[0] = rules->edge_count[1] = 0;
    rules->rebuilding = false;
    Byte *world = PowerRules.world;
    const int32_t count = READ(int32_t, world, 0x44b4);
    Byte **objects = READ(Byte **, world, 0x44b8);
    const Byte *occupied = READ(const Byte *, world, 0x44c0);
    if (enabled && objects && occupied && count > 0 && count <= 0x400000) {
        for (int32_t i = 0; i < count; ++i) {
            Byte *station = occupied[i] ? objects[i] : NULL;
            if (installed(station) && READ(uint32_t, station, 0x40) == PowerStationKind &&
                READ(uint32_t, station, 0x250) == 2) switch_station(station, true);
        }
    }
    // Request a normal rescan on the next native update once its queue is idle.
    WRITE(float, world, 0xb38 + 0x84) = 0.0f;
}

static int32_t apply_global(Rules *rules, const CheatRequest *request) {
    const uint32_t id = request->id, kind = request->kind, mode = request->mode;
    if (mode == CheatRead || mode == CheatPreview) return read_global(rules, id, kind);
    if (mode != CheatApply && mode != CheatEnable && mode != CheatDisable) return -1;
    const uint32_t amount = mode == CheatDisable ? default_amount(id, kind) :
                  mode == CheatEnable && binary_rule(id, kind) ? 1 : request->amount;
    if (id == Generation) rules->generation[kind] = amount;
    else if (id == RenewableConditions) rules->no_conditions[kind] = amount;
    else if (id == Capacitors) {
        PowerRules.capacitor = (int32_t)multiply(50, amount);
        PowerRules.large_capacitor = (int32_t)multiply(100, amount);
    } else if (id == BatteryCapacity) {
        rules->reserve_capacity = amount;
        update_battery_steps(rules);
        PowerRules.battery_sale_units = (float)amount;
    } else if (id == ChargeRate || id == DischargeRate) {
        if (id == ChargeRate) rules->charge_rate = amount;
        else rules->discharge_rate = amount;
        update_battery_steps(rules);
    } else if (id == FreeDeviceUpkeep) rules->free_device_upkeep = amount != 0;
    else if (id == DemandDiscount) {
        rules->demand_discount = amount;
        PowerRules.demand_fraction = (float)(100 - amount) / 100.0f;
    } else if (id == ExportQuantity) {
        rules->export_quantity = amount;
        PowerRules.export_quantity_factor = (float)amount / 100.0f;
    } else if (id == PreservePower) PowerRules.preserve_power = amount;
    else if (id == ExportPrice) {
        rules->export_price = amount;
        PowerRules.export_price = (float)amount / 100.0f;
    } else if (id == ParallelStations) configure_parallel(rules, amount != 0);
    return (int32_t)amount;
}

static bool reaches(const Rules *rules, uint64_t from, uint64_t target) {
    uint64_t visited[LinkCount + 1];
    visited[0] = from;
    uint32_t count = 1;
    for (uint32_t node = 0; node < count; ++node) {
        if (visited[node] == target) return true;
        for (uint32_t i = 0; i < rules->link_count; ++i) {
            const WirelessLink *link = &rules->links[i];
            if (link->sender != visited[node]) continue;
            uint32_t seen = 0;
            while (seen < count && visited[seen] != link->receiver) ++seen;
            if (seen == count) visited[count++] = link->receiver;
        }
    }
    return false;
}

static void remove_link(Rules *rules, uint32_t index) {
    for (uint32_t next = index + 1; next < rules->link_count; ++next) rules->links[next - 1] = rules->links[next];
    --rules->link_count;
}

/* Resolve the complete native identity before using type/installed predicates.
   A reused slot must never revive a removed target or a wireless endpoint. */
static bool live_target(Byte *world, uint64_t handle, uint32_t id) {
    if (!has_handle(handle)) return false;
    const Byte *object=PowerResolveObject(world,&handle);
    return object && READ(uint64_t,object,0x38)==handle && target_type(object,id);
}
static bool live_link(Byte *world, const WirelessLink *link) {
    return live_target(world,link->sender,Wireless) && live_target(world,link->receiver,Wireless);
}
static void prune_targets(Byte *world, Rules *rules) {
    if(!world || !rules || rules->waiting_bind) return;
    uint32_t kept=0;
    for(uint32_t i=0;i<rules->rule_count;++i) {
        const LocalRule rule=rules->rules[i];
        if(has_handle(rule.target) && !live_target(world,rule.target,rule.id)) continue;
        rules->rules[kept++]=rule;
    }
    rules->rule_count=kept; kept=0;
    for(uint32_t i=0;i<rules->link_count;++i) {
        const WirelessLink link=rules->links[i];
        if(live_link(world,&link)) rules->links[kept++]=link;
    }
    rules->link_count=kept;
}
void BindPowerSettings(Byte *world) {
    if(!world || PowerRules.world!=world || !PowerRules.rules || !PowerRules.rules->waiting_bind) return;
    PowerRules.rules->waiting_bind=false;
    prune_targets(world,PowerRules.rules);
}

static int32_t wireless_rule(Byte *world, Rules *rules, const CheatRequest *request) {
    const uint64_t sender = request->target, receiver = ((uint64_t)request->hours << 32) | request->flags;
    const bool specific = has_handle(receiver);
    if (!rules) {
        if (request->mode == CheatRead) return 0;
        return request->mode == CheatPreview && sender != receiver && has_handle(sender) && specific &&
            request->amount && target_type(PowerResolveObject(world, &sender), Wireless) &&
            target_type(PowerResolveObject(world, &receiver), Wireless) ? 1 : -1;
    }
    if (request->mode == CheatDisable) {
        for (uint32_t i = 0; i < rules->link_count;) {
            const WirelessLink *link = &rules->links[i];
            if ((!has_handle(sender) || link->sender == sender) && (!specific || link->receiver == receiver)) remove_link(rules, i);
            else ++i;
        }
        return 0;
    }
    if (!has_handle(sender)) return request->mode == CheatRead ? (int32_t)rules->link_count : -1;
    if (!target_type(PowerResolveObject(world, &sender), Wireless)) return -1;
    for (uint32_t i = 0; i < rules->link_count; ++i) {
        WirelessLink *link = &rules->links[i];
        if (link->sender != sender || link->receiver != receiver) continue;
        if (request->mode == CheatApply) {
            if (!request->amount) return -1;
            link->requested = request->amount;
            link->pending = smaller(link->pending, link->requested);
        }
        return (int32_t)link->requested;
    }
    if (request->mode == CheatRead) return 0;
    if (!specific || !request->amount || !target_type(PowerResolveObject(world, &receiver), Wireless) ||
        rules->link_count == LinkCount || reaches(rules, receiver, sender)) return -1;
    if (request->mode == CheatPreview) return 1;
    if (request->mode != CheatApply) return -1;
    rules->links[rules->link_count++] = (WirelessLink){sender, receiver, request->amount, 0};
    return 1;
}

int32_t CheatPowerRule(const CheatRequest *request) {
    if (!request || !capability(request->id, request->kind)) return -1;
    if (request->id == FreeDeviceUpkeep && request->mode != CheatDisable && !equipment_has_upkeep()) return -1;
    if (request->mode == QueryCapability) return 1;
    if ((request->mode == CheatApply || request->mode == CheatEnable) && !valid_amount(request)) return -1;
    Byte *world = current_world();
    if (!world) return -1;
    if (Game[0x3b80]) PowerWaitForUpdate(Game);
    if (world != current_world()) return -1;
    const uint32_t id = request->id;
    const bool passive = request->mode == CheatRead || request->mode == CheatPreview;
    Rules *rules = passive ? active_rules() : initialize(world);
    if (!rules && !passive) return -1;
    if (!passive) prune_targets(world,rules);
    if (id == Wireless) return wireless_rule(world, rules, request);
    if (id == IndependentPower || id == Demand || id == BatteryCharge || id == TransformerLimit || id == TransformerGain || id == TransformerFloor)
        return apply_local(world, rules, request);
    return apply_global(rules, request);
}

int32_t PowerRegular(Byte *source, int32_t watts) {
    const Rules *rules = active_rules();
    const uint32_t classification = READ(uint32_t, source, 0x40) == BackupKind ? 4 : 0;
    return rules ? (int32_t)multiply((uint32_t)watts, rules->generation[classification]) : watts;
}

void PowerBackupUpdate(Byte *backup, float elapsed) {
    WRITE(int32_t, backup, 0x264) = PowerRegular(backup, 600);
    StockPowerSourceUpdate(backup, elapsed);
}

static uint32_t normal_renewable_bonus(const Byte *world, uint32_t output) {
    if (world[0x3590]) output += 50;
    if (READ(uint32_t, world, 0x2e28) == 10 && StockPowerWeatherBonus(world + 0x2e28)) output += output / 3;
    return world[0x3591] ? output * 2 : output;
}

int32_t PowerRenewable(Byte *source, uint32_t kind) {
    int32_t output = StockRenewablePower(source, kind);
    const Rules *rules = active_rules();
    if (!rules) return output;
    if (kind == WindKind) {
        if (rules->no_conditions[1]) output = (int32_t)greater((uint32_t)output, normal_renewable_bonus(PowerRules.world, 125));
        return (int32_t)multiply((uint32_t)output, rules->generation[2]);
    }
    if (kind == SolarKind) {
        if (rules->no_conditions[0]) output = (int32_t)greater((uint32_t)output, normal_renewable_bonus(PowerRules.world, 125));
        return (int32_t)multiply((uint32_t)output, rules->generation[1]);
    }
    if (kind == HybridKind) {
        if (rules->no_conditions[0] || rules->no_conditions[1]) {
            const uint32_t nominal = rules->no_conditions[0] ? 250 : 125;
            output = (int32_t)greater((uint32_t)output, normal_renewable_bonus(PowerRules.world, nominal));
        }
        return (int32_t)multiply((uint32_t)output, rules->generation[3]);
    }
    return output;
}

int32_t CheatSupplySource(uint64_t handle) {
    Byte *world=current_world();
    if (!world || !has_handle(handle))return -1;
    if(Game[0x3b80])PowerWaitForUpdate(Game);
    if(world!=current_world())return -1;
    const Byte *o=PowerResolveObject(world,&handle);
    if (!target_type(o,IndependentPower) || READ(uint64_t,o,0x38)!=handle)return -1;
    const LocalRule *r=latest_rule(active_rules(),IndependentPower,o);
    return r && r->amount ? 1 : 0;
}

static bool independent_supply(const uint64_t *handle, float *demand) {
    const Rules *rules = active_rules();
    if (!rules || !rules->rule_count || !handle) return false;
    const Byte *device = PowerResolveObject(PowerRules.world, handle);
    if (!device) return false;
    const LocalRule *supply = latest_rule(rules, IndependentPower, device);
    if (supply && supply->amount && READ(uint64_t,device,0x38)==*handle && target_type(device,IndependentPower))
        return true;
    if (!(*demand > 0.0f)) return false;
    const LocalRule *rule = latest_rule(rules, Demand, device);
    if (rule && rule->amount != FactorOne) {
        const float scaled = *demand * ((float)rule->amount / 100.0f);
        *demand = scaled > 255.0f ? 255.0f : scaled > 0.0001f ? scaled : 0.0001f;
    }
    return false;
}

bool PowerDemandUpdate(Byte *network, const uint64_t *handle, float demand) {
    return independent_supply(handle,&demand) || StockDemandUpdate(network, handle, demand);
}

bool PowerDemandCheck(Byte *network, const uint64_t *handle, float demand) {
    return independent_supply(handle,&demand) || StockDemandCheck(network, handle, demand);
}

void PowerBatteryUpdate(Byte *battery, float elapsed) {
    StockBatteryUpdate(battery, elapsed);
    const LocalRule *rule = latest_rule(active_rules(), BatteryCharge, battery);
    if (!rule) return;
    const float charge = (float)rule->amount / 100.0f;
    if (rule->kind == BatteryLock || READ(float, battery, 0x268) < charge) WRITE(float, battery, 0x268) = charge;
}

void PowerGridRebuild(Byte *network) {
    Rules *rules = active_rules();
    if (rules && PowerRules.parallel) {
        rules->edge_count[rules->cycle ^ 1] = 0;
        rules->rebuilding = true;
    }
    StockPowerGridRebuild(network);
}

void PowerFinishGrid(Byte *network) {
    Rules *rules = active_rules();
    if (rules && PowerRules.parallel && rules->rebuilding && READ(int32_t, network, 0xc) == 0) {
        rules->cycle ^= 1;
        rules->rebuilding = false;
    }
}

static Byte *circuit_source(Byte *network, int32_t index, bool green) {
    const int32_t offset = green ? 0x3c : 0x24;
    const int32_t capacity = READ(int32_t, network, offset);
    const uint64_t *handles = READ(const uint64_t *, network, offset + 4);
    const Byte *occupied = READ(const Byte *, network, offset + 12);
    if (index < 0 || index >= capacity || !handles || !occupied || !occupied[index]) return NULL;
    return PowerResolveObject(PowerRules.world, &handles[index]);
}

static bool join_power_stations(Byte *first, Byte *second) {
    if (!installed(first) || !installed(second) || !first[0x23a] || !second[0x23a] ||
        READ(uint32_t, first, 0x40) != PowerStationKind || READ(uint32_t, second, 0x40) != PowerStationKind) return false;
    if (first == second) return true;
    Rules *rules = PowerRules.rules;
    const uint32_t cycle = rules->rebuilding ? rules->cycle ^ 1 : rules->cycle;
    const uint64_t lhs = READ(uint64_t, first, 0x38), rhs = READ(uint64_t, second, 0x38);
    for (uint32_t i = 0; i < rules->edge_count[cycle]; ++i) {
        const StationEdge *edge = &rules->edges[cycle][i];
        if ((edge->first == lhs && edge->second == rhs) || (edge->first == rhs && edge->second == lhs)) return true;
    }
    if (rules->edge_count[cycle] == EdgeCount) return false;
    rules->edges[cycle][rules->edge_count[cycle]++] = (StationEdge){lhs, rhs};
    return true;
}

static void stop_supply(Byte *station, uint32_t reason) {
    VirtualCall *table = READ(VirtualCall *, station, 0);
    ((void (*)(Byte *, uint32_t))table[0x138 / 8])(station, reason);
}

void PowerCollisionFirst(Byte *station, uint32_t reason, Byte *network, const Byte *cell) {
    if (reason == 2 && PowerRules.parallel && active_rules() &&
        join_power_stations(station, circuit_source(network, (int32_t)(int8_t)cell[6] - 1, cell[8] != 0))) return;
    stop_supply(station, reason);
}

void PowerCollisionSecond(Byte *station, uint32_t reason, Byte *network, const Byte *job) {
    if (reason == 2 && PowerRules.parallel && active_rules() &&
        join_power_stations(station, circuit_source(network, READ(int32_t, job, 0), READ(int32_t, job, 0x30) != 0))) return;
    stop_supply(station, reason);
}

static bool group_power(Byte *station, float *capacity, float *required) {
    const Rules *rules = active_rules();
    if (!rules || !PowerRules.parallel || READ(uint32_t, station, 0x40) != PowerStationKind) return false;
    const uint32_t cycle = rules->cycle;
    uint64_t members[EdgeCount + 1];
    members[0] = READ(uint64_t, station, 0x38);
    uint32_t count = 1;
    for (uint32_t member = 0; member < count; ++member) {
        for (uint32_t i = 0; i < rules->edge_count[cycle]; ++i) {
            const StationEdge *edge = &rules->edges[cycle][i];
            const uint64_t here = members[member], other = edge->first == here ? edge->second :
                                           edge->second == here ? edge->first : UINT64_MAX;
            if (!has_handle(other)) continue;
            uint32_t known = 0;
            while (known < count && members[known] != other) ++known;
            if (known == count && count < EdgeCount + 1) members[count++] = other;
        }
    }
    if (count == 1) return false;
    *capacity = 0.0f;
    *required = 0.0f;
    for (uint32_t i = 0; i < count; ++i) {
        const Byte *source = PowerResolveObject(PowerRules.world, &members[i]);
        if (!installed(source) || !source[0x23a] || READ(uint32_t, source, 0x40) != PowerStationKind) continue;
        *capacity += (float)READ(int32_t, source, 0x264);
        *required += READ(float, source, 0x260);
    }
    return true;
}

void PowerStationOverload(Byte *station, uint32_t reason) {
    if (PowerRules.preserve_power && active_rules()) return;
    float capacity, required;
    if (group_power(station, &capacity, &required) && capacity >= required) return;
    stop_supply(station, reason);
}

bool PowerCanDraw(Byte *station, const Byte *consumer, float requested) {
    if (PowerRules.preserve_power && active_rules()) return true;
    float capacity = (float)READ(int32_t, station, 0x264), required = READ(float, station, 0x260);
    group_power(station, &capacity, &required);
    if (consumer[0x23a] && capacity >= required) return true;
    return capacity >= required + requested;
}

static uint32_t output_cap(const Rules *rules, const Byte *transformer) {
    return local_amount(latest_rule(rules, TransformerLimit, transformer), TransformerLimit, LimitStock);
}

static uint32_t offer_wireless(Rules *rules, const Byte *source, uint32_t budget) {
    const uint64_t sender = READ(uint64_t, source, 0x38);
    uint32_t supplied = 0;
    for (uint32_t i = 0; i < rules->link_count; ++i) {
        WirelessLink *link = &rules->links[i];
        if (link->sender != sender || link->pending) continue;
        const Byte *receiver = PowerResolveObject(PowerRules.world, &link->receiver);
        if (!target_type(receiver, Wireless)) continue;
        const uint32_t cap = output_cap(rules, receiver);
        const float input = READ(float, receiver, 0x30c);
        uint32_t reserved = input > 0.0f ? smaller((uint32_t)input, cap) : 0;
        for (uint32_t j = 0; j < rules->link_count; ++j) {
            if (rules->links[j].receiver == link->receiver) reserved = smaller(reserved + rules->links[j].pending, cap);
        }
        link->pending = smaller(smaller(link->requested, budget - supplied), cap - reserved);
        supplied += link->pending;
    }
    return supplied;
}

/* Snapshot of the last settled tick. Do not call PowerTransformerOutput from UI:
   doing that would drain pending wireless transfers a second time. */
int32_t CheatTransformerSnapshot(uint64_t handle, uint32_t values[5]) {
    Byte *world=current_world();
    if (!world || !values || !has_handle(handle)) return 0;
    if (Game[0x3b80]) PowerWaitForUpdate(Game);
    if (world!=current_world()) return 0;
    const Byte *o=PowerResolveObject(world,&handle);
    if (!target_type(o,TransformerLimit) || READ(uint64_t,o,0x38)!=handle) return 0;
    const float input=READ(float,o,0x30c),x=READ(float,o,0x48),y=READ(float,o,0x4c);
    const int32_t output=READ(int32_t,o,0x264);
    if (!(input>=0 && input<2147483648.0f && output>=0 && x>=0 && y>=0 &&
          x<READ(int32_t,world,0x60) && y<READ(int32_t,world,0x64))) return 0;
    values[0]=(uint32_t)input;
    values[1]=(uint32_t)output;
    values[2]=output_cap(active_rules(),o);
    values[3]=(uint32_t)x;values[4]=(uint32_t)y;
    return 1;
}

static uint32_t accept_wireless(Rules *rules, const Byte *receiver) {
    const uint64_t handle = READ(uint64_t, receiver, 0x38);
    uint32_t received = 0;
    for (uint32_t i = 0; i < rules->link_count; ++i) {
        WirelessLink *link = &rules->links[i];
        if (link->receiver != handle || !link->pending) continue;
        if (target_type(PowerResolveObject(PowerRules.world, &link->sender), Wireless)) received += link->pending;
        link->pending = 0;
    }
    return received;
}

uint32_t PowerTransformerOutput(Byte *transformer) {
    const int32_t raw = READ(int32_t, transformer, 0x264);
    Rules *rules = active_rules();
    int32_t output = raw < StockTransformerCap ? raw : StockTransformerCap;
    bool on = raw > 0;
    if (rules) {
        const uint32_t cap = output_cap(rules, transformer);
        const uint32_t local = raw > 0 ? (uint32_t)raw : 0;
        const LocalRule *gain = latest_rule(rules, TransformerGain, transformer);
        const LocalRule *floor = NULL, *sustain = NULL;
        for (uint32_t i = rules->rule_count; i; --i) {
            const LocalRule *item = &rules->rules[i - 1];
            if (item->id != TransformerFloor || !in_rule(item, transformer)) continue;
            if (!item->kind && !floor) floor = item;
            else if (item->kind && !sustain) sustain = item;
        }
        uint32_t effective = smaller(multiply(local, local_amount(gain, TransformerGain, 0)), cap);
        if (local || (sustain && sustain->amount)) effective = smaller(greater(effective, floor ? floor->amount : 0), cap);
        if (rules->link_count && installed(transformer)) {
            const float load = READ(float, transformer, 0x260);
            uint32_t demand = load > 0.0f ? (uint32_t)load : 0;
            if ((float)demand < load) ++demand;
            const uint32_t native = smaller(local, effective);
            if (native > demand) effective -= offer_wireless(rules, transformer, native - demand);
            effective += accept_wireless(rules, transformer);
        }
        effective = smaller(effective, cap);
        output = (int32_t)effective;
        on = effective != 0;
    }
    WRITE(float, transformer, 0x30c) = (float)raw;
    WRITE(int32_t, transformer, 0x264) = output;
    transformer[0x239] = transformer[0x23a] = on;
    return on;
}

/* Count effective rules. Identity lookups do not traverse the map. */
int32_t CheatPowerActive(uint32_t id, uint32_t kind) {
    const Rules *rules = active_rules();
    if (!rules) return 0;
    if (id == BatteryCharge && kind == BatterySet) return 0;
    if (id == Wireless) {
        uint32_t count=0;
        for(uint32_t i=0;i<rules->link_count;++i) if(!rules->waiting_bind && live_link(PowerRules.world,&rules->links[i])) ++count;
        return (int32_t)count;
    }
    if (id != IndependentPower && id != Demand && id != BatteryCharge && id != TransformerLimit &&
        id != TransformerGain && id != TransformerFloor) return -1;
    uint32_t count = 0;
    for (uint32_t i = 0; i < rules->rule_count; ++i) {
        const LocalRule *rule = &rules->rules[i];
        if (rule->id != id || (kind != UINT32_MAX && rule->kind != kind)) continue;
        if(has_handle(rule->target) && (rules->waiting_bind || !live_target(PowerRules.world,rule->target,rule->id))) continue;
        if (id == BatteryCharge || rule->amount != default_amount(id, rule->kind)) ++count;
    }
    return (int32_t)count;
}

#include "../cheat_persistence/persistence.h"
/* Fixed-width field keys avoid formatting/runtime dependencies in the payload. */
static void setting_key(char *key, char domain, unsigned row, unsigned field) {
    // Preserve every original five-character name. Larger region tables
    // use four base-26 digits so there is no wrap or non-ASCII key.
    if (row>=26u*26u) {
        key[0]='Q'; key[1]=domain; key[2]='_';
        for(unsigned i=0;i<4;i++){key[6-i]=(char)('A'+row%26);row/=26;}
        key[7]=(char)('A'+field); key[8]=0; return;
    }
    key[0]='Q'; key[1]=domain; key[2]=(char)('A'+row/26);
    key[3]=(char)('A'+row%26); key[4]=(char)('A'+field); key[5]=0;
}
static void save_field(void *root, char domain, unsigned row, unsigned field, int32_t value) {
    char key[9]; setting_key(key,domain,row,field); QolSaveInt(root,key,value);
}
static int32_t load_field(void *root, char domain, unsigned row, unsigned field, int32_t fallback) {
    char key[9]; setting_key(key,domain,row,field); return QolLoadInt(root,key,fallback);
}

void SavePowerSettings(Byte *world, void *root) {
    Rules *s=world && PowerRules.world==world ? PowerRules.rules : NULL;
    prune_targets(world,s);
    QolSaveInt(root,"QPower",1);
    for(unsigned i=0;i<5;++i) save_field(root,'P',i,0,s ? s->generation[i] : FactorOne);
    for(unsigned i=0;i<2;++i) save_field(root,'P',i,1,s ? s->no_conditions[i] : 0);
    save_field(root,'P',0,2,s ? PowerRules.large_capacitor : FactorOne);
    save_field(root,'P',0,3,s ? s->reserve_capacity : FactorOne);
    save_field(root,'P',0,4,s ? s->export_price : FactorOne);
    save_field(root,'P',0,5,s ? PowerRules.preserve_power : 0);
    save_field(root,'P',0,6,s ? PowerRules.parallel : 0);
    const int32_t extra[4] = {s ? s->charge_rate : FactorOne, s ? s->discharge_rate : FactorOne,
                              s ? s->demand_discount : 0, s ? s->export_quantity : FactorOne};
    for (unsigned i=0;i<4;++i)
        if (load_field(root,'P',0,7+i,i==2 ? 0 : FactorOne)!=extra[i])
            save_field(root,'P',0,7+i,extra[i]);
    const int32_t waive = s && s->free_device_upkeep;
    if (load_field(root,'P',0,11,0)!=waive) save_field(root,'P',0,11,waive);
    QolSaveInt(root,"QPowerCount",s ? s->rule_count : 0);
    for(unsigned i=0;s && i<s->rule_count;++i) {
        const LocalRule *r=&s->rules[i];
        save_field(root,'R',i,0,(int32_t)r->target);save_field(root,'R',i,1,(int32_t)(r->target>>32));
        save_field(root,'R',i,2,r->left);save_field(root,'R',i,3,r->top);
        save_field(root,'R',i,4,r->right);save_field(root,'R',i,5,r->bottom);
        save_field(root,'R',i,6,r->id);save_field(root,'R',i,7,r->kind);save_field(root,'R',i,8,r->amount);
    }
    QolSaveInt(root,"QLinkCount",s ? s->link_count : 0);
    for(unsigned i=0;s && i<s->link_count;++i) {
        const WirelessLink *l=&s->links[i];
        save_field(root,'W',i,0,(int32_t)l->sender);save_field(root,'W',i,1,(int32_t)(l->sender>>32));
        save_field(root,'W',i,2,(int32_t)l->receiver);save_field(root,'W',i,3,(int32_t)(l->receiver>>32));
        save_field(root,'W',i,4,l->requested);
    }
}
void LoadPowerSettings(Byte *world, void *root) {
    PowerRules.world=NULL;
    Rules *s=initialize(world);
    if(!s || QolLoadInt(root,"QPower",0)!=1) return;
    s->waiting_bind=true;
    s->free_device_upkeep=load_field(root,'P',0,11,0)==1 && equipment_has_upkeep();
    for(unsigned i=0;i<5;++i) {
        uint32_t n=load_field(root,'P',i,0,FactorOne);
        if(cheat_valid_rate(n)) s->generation[i]=n;
    }
    for(unsigned i=0;i<2;++i) s->no_conditions[i]=load_field(root,'P',i,1,0)==1;
    uint32_t cap=load_field(root,'P',0,2,FactorOne),reserve=load_field(root,'P',0,3,FactorOne),price=load_field(root,'P',0,4,FactorOne);
    if(cheat_valid_rate(cap)) {PowerRules.capacitor=(int32_t)multiply(50,cap); PowerRules.large_capacitor=(int32_t)cap;}
    if(cheat_valid_rate(reserve)) {
        s->reserve_capacity=reserve;
        PowerRules.battery_sale_units=(float)reserve;
    }
    uint32_t charge=load_field(root,'P',0,7,FactorOne), discharge=load_field(root,'P',0,8,FactorOne);
    uint32_t discount=load_field(root,'P',0,9,0), quantity=load_field(root,'P',0,10,FactorOne);
    if (cheat_valid_rate(charge)) s->charge_rate=charge;
    if (cheat_valid_rate(discharge)) s->discharge_rate=discharge;
    update_battery_steps(s);
    if (discount<=100) {
        s->demand_discount=discount;
        PowerRules.demand_fraction=(float)(100-discount)/100.0f;
    }
    if (cheat_valid_rate(quantity)) {
        s->export_quantity=quantity;
        PowerRules.export_quantity_factor=(float)quantity/100.0f;
    }
    if(cheat_valid_rate(price)) {s->export_price=price;PowerRules.export_price=(float)price/100.0f;}
    PowerRules.preserve_power=load_field(root,'P',0,5,0)==1;
    /* Edges and grid queues are rebuilt by native updates, never loaded as pointers. */
    PowerRules.parallel=load_field(root,'P',0,6,0)==1;
    uint32_t count=QolLoadInt(root,"QPowerCount",0);
    if(reserve_local(s,count)) for(unsigned i=0;i<count;++i) {
        LocalRule r={.target=(uint32_t)load_field(root,'R',i,0,-1)|((uint64_t)(uint32_t)load_field(root,'R',i,1,-1)<<32),
            .left=load_field(root,'R',i,2,-2),.top=load_field(root,'R',i,3,-2),
            .right=load_field(root,'R',i,4,-2),.bottom=load_field(root,'R',i,5,-2),
            .id=load_field(root,'R',i,6,0),.kind=load_field(root,'R',i,7,0),.amount=load_field(root,'R',i,8,0)};
        CheatRequest q={.id=r.id,.kind=r.kind,.amount=r.amount};
        bool local=r.id==IndependentPower || r.id==Demand || r.id==BatteryCharge || r.id==TransformerLimit || r.id==TransformerGain || r.id==TransformerFloor;
        bool all=r.left==-1 && r.top==-1 && r.right==-1 && r.bottom==-1;
        bool region=r.left>=0 && r.top>=0 && r.right>=r.left && r.bottom>=r.top &&
            r.right<4096 && r.bottom<4096;
        if(local && capability(r.id,r.kind) && valid_amount(&q) &&
            !(r.id==BatteryCharge && r.kind==BatterySet) && (has_handle(r.target) || all || region))
            s->rules[s->rule_count++]=r;
    }
    count=QolLoadInt(root,"QLinkCount",0);
    if(count<=LinkCount) for(unsigned i=0;i<count;++i) {
        WirelessLink l={.sender=(uint32_t)load_field(root,'W',i,0,-1)|((uint64_t)(uint32_t)load_field(root,'W',i,1,-1)<<32),
            .receiver=(uint32_t)load_field(root,'W',i,2,-1)|((uint64_t)(uint32_t)load_field(root,'W',i,3,-1)<<32),
            .requested=load_field(root,'W',i,4,0),.pending=0};
        if(has_handle(l.sender) && has_handle(l.receiver) && l.sender!=l.receiver && l.requested>0 &&
            l.requested<=MaxPower && !reaches(s,l.receiver,l.sender)) s->links[s->link_count++]=l;
    }
}
