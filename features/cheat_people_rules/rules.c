#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "../cheat_panel/request.h"

typedef uint8_t Byte;

enum {
    Health = 48, Movement = 49, Reputation = 50, Gang = 51, Sentence = 52, Danger = 53,
    ContrabandSources = 54, FindContraband = 55, Tunnels = 56, CoursePass = 57, Capability = 6,
    Prisoner = 0x6d, MaxCourseKinds = 64,
};

typedef struct {
    const Byte *world;
    uint64_t passing_courses;
    float movement[4];
    uint16_t percentages[4];
    bool tunnels;
    uint8_t health[3];
    uint64_t protected_actor;
    float danger, danger_before;
    bool danger_locked, find_contraband;
    uint8_t blocked_sources, recruitment, morale, recovery[2];
    bool parole;
    bool prevent_strikes, avoid_illness;
    uint8_t no_addiction[2];
    uint16_t learning;
    double next_heal;
    float treatment;
    uint16_t treatment_rate;
    uint8_t parole_mask, illness_mask;
    uint8_t course_rates[64];
} PeopleRules;

_Static_assert(sizeof(PeopleRules) == 160 && offsetof(PeopleRules,treatment)==88 && offsetof(PeopleRules,no_addiction)==74 && offsetof(PeopleRules, health) == 41 &&
                offsetof(PeopleRules, protected_actor) == 48 && offsetof(PeopleRules, danger) == 56 &&
                offsetof(PeopleRules, danger_locked) == 64 && offsetof(PeopleRules, find_contraband) == 65,
                "writable people-rule state layout");

extern PeopleRules CheatRules;
typedef struct { uint64_t handle; uint32_t mode, reserved; } PersonalProtection;
typedef struct {
    const Byte *world, *tiles;
    double clock;
    uint64_t epoch;
    uint32_t count, capacity;
    PersonalProtection *entries;
} PersonalProtectionState;
_Static_assert(sizeof(PersonalProtectionState) == 48, "personal protection ABI");
extern PersonalProtectionState *CheatPersonalRules;
extern uint64_t CheatPeopleEpoch;
extern void *RulesAllocate(size_t bytes);
extern void RulesFree(void *memory);
extern Byte *const Game;
extern const int32_t CourseDefinitionCount;
extern const Byte *const ObjectDefinitions;
extern const int32_t ObjectDefinitionCount;
extern Byte *ResolvePeopleObject(Byte *world, const uint64_t *handle);
extern bool ActorUnavailable(const Byte *actor);
extern void WaitForPrisonUpdate(Byte *game);
extern bool NativeJoinGang(Byte *manager, Byte *actor, uint32_t gang, bool initial_assignment);
extern void NativeLeaveGang(Byte *manager, Byte *actor);
extern void NativeSetGangRank(Byte *manager, const uint64_t *handle, uint32_t gang, uint32_t rank);
extern uintptr_t OriginalActorDamage(Byte *actor, float amount, Byte *source, uint32_t flags);
extern uintptr_t OriginalInmateDamage(Byte *actor, float amount, Byte *source, uint32_t flags);
extern const Byte *ResolveContrabandRoom(Byte *world, const uint64_t *handle);
extern void NativeRoomContraband(Byte *manager, Byte *actor, const uint64_t *room, uint32_t item,
                                float discovery, float concealment);
extern bool NativeGangThrownContraband(Byte *manager, Byte *actor);
extern bool NativeThrownContraband(Byte *manager, Byte *actor);

#define READ(type, base, offset) (*(type const *)((base) + (offset)))
#define WRITE(type, base, offset) (*(type *)((base) + (offset)))

static Byte *current_world(void) {
    return Game && !Game[0xe4f] ? READ(Byte *, Game, 0x198) : 0;
}

static void forget_terms(void);
static void bind_world(Byte *world) {
    if (CheatRules.world == world) return;
    CheatRules.passing_courses = 0;
    CheatRules.tunnels = false;
    CheatRules.health[0] = CheatRules.health[1] = CheatRules.health[2] = 0;
    CheatRules.protected_actor = UINT64_MAX;
    CheatRules.danger_locked = CheatRules.find_contraband = false;
    CheatRules.blocked_sources = 0;
    CheatRules.recruitment=CheatRules.morale=CheatRules.recovery[0]=CheatRules.recovery[1]=0;
    CheatRules.next_heal=0;
    CheatRules.parole=CheatRules.prevent_strikes=CheatRules.avoid_illness=false;
    CheatRules.no_addiction[0]=CheatRules.no_addiction[1]=0;
    CheatRules.parole_mask=CheatRules.illness_mask=0;
    for(uint32_t c=0;c<64;c++) CheatRules.course_rates[c]=0;
    CheatRules.learning=100;
    CheatRules.treatment_rate=100;
    CheatRules.treatment=1.0f;
    forget_terms();
    for (uint32_t i = 0; i < 4; ++i) {
        CheatRules.percentages[i] = 100;
        CheatRules.movement[i] = 1.0f;
    }
    CheatRules.world = world;
}

static Byte *find_actor(Byte *world, uint64_t handle) {
    const int32_t count = READ(int32_t, world, 0x44b4);
    if (count <= 0 || (uint32_t)handle == UINT32_MAX || (uint32_t)(handle >> 32) >= (uint32_t)count) return 0;
    return ResolvePeopleObject(world, &handle);
}

static Byte *find_prisoner(Byte *world, uint64_t handle) {
    Byte *actor = find_actor(world, handle);
    return actor && READ(uint32_t, actor, 0x40) == Prisoner && !actor[0x30a] && !ActorUnavailable(actor) ? actor : 0;
}

static bool staff_kind(uint32_t kind) {
    const uint32_t flags = (1u << 1) | (1u << 8);
    return ObjectDefinitions && ObjectDefinitionCount > 0 && kind < (uint32_t)ObjectDefinitionCount &&
        (READ(uint32_t, ObjectDefinitions + (size_t)kind * 0x198, 0x98) & flags) == flags;
}

static uint8_t health_mode(const Byte *actor) {
    const Byte *world = current_world();
    if (!actor || !world || CheatRules.world != world || actor[0x6c] || actor[0x70] || (READ(uint32_t,actor,0x40)==Prisoner && actor[0x30a])) return 0;
    if (CheatPersonalRules && CheatPersonalRules->epoch == CheatPeopleEpoch && CheatPersonalRules->world == world && CheatPersonalRules->tiles == READ(const Byte *, world, 0x48e8) &&
        READ(double, world, 0x80) >= CheatPersonalRules->clock) {
        const uint64_t handle = READ(uint64_t, actor, 0x38);
        const uint32_t slot = (uint32_t)(handle >> 32);
        if (slot < CheatPersonalRules->capacity) {
            const PersonalProtection *entry = &CheatPersonalRules->entries[slot];
            if (entry->reserved && entry->handle == handle) return (uint8_t)entry->mode;
        }
    }
    if (CheatRules.health[2] && READ(uint64_t, actor, 0x38) == CheatRules.protected_actor) return CheatRules.health[2];
    const uint32_t kind = READ(uint32_t, actor, 0x40);
    if (kind == Prisoner) return CheatRules.health[1];
    return CheatRules.health[0] && staff_kind(kind) ? CheatRules.health[0] : 0;
}

uintptr_t CheatActorDamage(Byte *actor, float amount, Byte *source, uint32_t flags) {
    const uint8_t mode = health_mode(actor);
    if (amount > 0.0f && (mode == 1 || mode == 3)) return 0;
    return OriginalActorDamage(actor, amount, source, flags);
}

uintptr_t CheatInmateDamage(Byte *actor, float amount, Byte *source, uint32_t flags) {
    const uint8_t mode = health_mode(actor);
    if (amount > 0.0f && (mode == 1 || mode == 3)) return 0;
    return OriginalInmateDamage(actor, amount, source, flags);
}

uint32_t CheatProtectionMode(const Byte *actor) { return health_mode(actor); }

int32_t CheatPersonalHealth(const uint64_t *handles, uint32_t count, uint32_t mode, uint32_t value) {
    Byte *world = current_world();
    if (!world || !handles || !count || value > 3 ||
        (mode != CheatApply && mode != CheatEnable && mode != CheatDisable && mode != CheatRead && mode != CheatPreview)) return -1;
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    if (current_world() != world) return -1;
    const int32_t object_count = READ(int32_t, world, 0x44b4);
    if (object_count <= 0 || object_count > 1048576 || count > (uint32_t)object_count) return -1;
    if (mode == CheatRead) {
        Byte *actor = count == 1 ? find_actor(world, handles[0]) : 0;
        if (!actor || READ(uint64_t, actor, 0x38) != handles[0]) return -1;
        /* The standard read is the effective mode. A source read distinguishes
           an explicit personal override from a matching inherited group mode. */
        if (value == 1) {
            if (CheatRules.world != world || actor[0x6c] || actor[0x70]) return 0;
            const uint32_t slot = (uint32_t)(handles[0] >> 32);
            const PersonalProtectionState *s = CheatPersonalRules;
            if (s && s->epoch == CheatPeopleEpoch && s->world == world &&
                s->tiles == READ(const Byte *, world, 0x48e8) && READ(double, world, 0x80) >= s->clock &&
                slot < s->capacity && s->entries[slot].reserved && s->entries[slot].handle == handles[0])
                return (int32_t)s->entries[slot].mode;
            return CheatRules.protected_actor == handles[0] ? CheatRules.health[2] : 0;
        }
        return health_mode(actor);
    }
    if (!CheatPersonalRules) {
        CheatPersonalRules = RulesAllocate(sizeof(*CheatPersonalRules));
        if (!CheatPersonalRules) return -1;
        *CheatPersonalRules = (PersonalProtectionState){0};
    }
    PersonalProtectionState *state = CheatPersonalRules;
    const bool reset = state->epoch != CheatPeopleEpoch || state->world != world || state->tiles != READ(const Byte *, world, 0x48e8) || READ(double, world, 0x80) < state->clock;
    if (reset || state->capacity < (uint32_t)object_count) {
        PersonalProtection *next = RulesAllocate((size_t)object_count * sizeof(*next));
        if (!next) return -1;
        for (uint32_t i = 0; i < (uint32_t)object_count; ++i) next[i] = !reset && i < state->capacity ? state->entries[i] : (PersonalProtection){0};
        if (state->entries) RulesFree(state->entries);
        state->entries = next; state->capacity = (uint32_t)object_count;
        if (reset) state->count = 0;
        state->epoch = CheatPeopleEpoch; state->world = world; state->tiles = READ(const Byte *, world, 0x48e8); state->clock = READ(double, world, 0x80);
    }
    uint32_t valid = 0;
    for (uint32_t i = 0; i < count; ++i) {
        Byte *actor = find_actor(world, handles[i]);
        if (!actor || READ(uint64_t, actor, 0x38) != handles[i] || actor[0x6c] || actor[0x70]) continue;
        const uint32_t kind = READ(uint32_t, actor, 0x40);
        if (kind != Prisoner && !staff_kind(kind)) continue;
        ++valid;
    }
    if (mode == CheatPreview) return (int32_t)valid;
    bind_world(world);
    for (uint32_t i = 0; i < count; ++i) {
        Byte *actor = find_actor(world, handles[i]);
        if (!actor || READ(uint64_t, actor, 0x38) != handles[i] || actor[0x6c] || actor[0x70]) continue;
        const uint32_t kind = READ(uint32_t, actor, 0x40);
        if (kind != Prisoner && !staff_kind(kind)) continue;
        PersonalProtection *entry = &state->entries[(uint32_t)(handles[i] >> 32)];
        if (mode == CheatDisable || !value) {
            if (entry->reserved) { entry->reserved = 0; --state->count; }
            if (CheatRules.protected_actor == handles[i]) { CheatRules.protected_actor = UINT64_MAX; CheatRules.health[2] = 0; }
        } else {
            if (!entry->reserved) ++state->count;
            *entry = (PersonalProtection){handles[i], value, 1};
        }
    }
    return (int32_t)valid;
}

static int32_t health(Byte *world, const CheatRequest *request) {
    const uint32_t group = request->kind;
    if (group >= 3 || request->flags > 3) return -1;
    if (group == 2) {
        if (request->mode == CheatRead) return CheatRules.world == world && CheatRules.protected_actor == request->target ? CheatRules.health[2] : 0;
        if (request->mode != CheatDisable) {
            Byte *actor = find_actor(world, request->target);
            if (!actor) return -1;
            const uint32_t type = READ(uint32_t, actor, 0x40);
            if ((type != Prisoner && !staff_kind(type)) || actor[0x6c] || actor[0x70]) return -1;
        }
    }
    if (request->mode == CheatPreview) return 1;
    if (request->mode == CheatRead) return CheatRules.world == world ? CheatRules.health[group] : 0;
    if (request->mode != CheatApply && request->mode != CheatEnable && request->mode != CheatDisable) return -1;
    bind_world(world);
    const uint8_t value = request->mode == CheatDisable ? 0 : (uint8_t)request->flags;
    if (group == 2) {
        if (!value && CheatRules.protected_actor != request->target) return 0;
        CheatRules.protected_actor = value ? request->target : UINT64_MAX;
    }
    CheatRules.health[group] = value;
    return value;
}

static bool editable_reputation(uint32_t kind) {
    // Gang membership and special biography classifications use separate native procedures.
    return (kind >= 1 && kind <= 12) || (kind >= 15 && kind <= 21) ||
        (kind >= 23 && kind <= 29) || (kind >= 34 && kind <= 38);
}

static int32_t reputation(Byte *world, const CheatRequest *request) {
    if (!editable_reputation(request->kind) || request->flags > 1) return -1;
    Byte *actor = find_prisoner(world, request->target);
    if (!actor) return -1;
    const uint64_t bit = UINT64_C(1) << request->kind;
    uint64_t *normal = (uint64_t *)(actor + 0xd38);
    uint64_t *high = (uint64_t *)(actor + 0xd40);
    const bool present = ((*normal | *high) & bit) != 0;
    if (request->mode == CheatRead) return present;
    if (request->mode != CheatApply && request->mode != CheatPreview) return -1;
    const bool add = !request->flags;
    if (present == add) return 0;
    if (request->mode == CheatApply) {
        if (add) *normal |= bit;
        else { *normal &= ~bit; *high &= ~bit; }
    }
    return 1;
}

static uint32_t gang_number(uint32_t color, uint32_t first) {
    if (!color) return 0;
    if (color == 1) return first;
    return color == 2 ? first + 2 : first + 1;
}

static int32_t gang_membership(Byte *world, const CheatRequest *request, Byte *verified_leave) {
    const uint32_t mode = READ(uint32_t, world, 0x4644);
    if (!mode || mode > 4 || request->kind > 3 || request->flags > 2) return -1;
    Byte *actor = verified_leave ? verified_leave : find_prisoner(world, request->target);
    if (!actor || (verified_leave && (request->kind || request->flags ||
        READ(uint64_t,actor,0x38)!=request->target || READ(uint32_t,actor,0x40)!=Prisoner))) return -1;
    const uint32_t first = mode == 1 ? 2 : 5;
    const uint32_t current = READ(uint32_t, actor, 0xef8), rank = READ(uint32_t, actor, 0xefc);
    if (current && (current < first || current > first + 2 || rank < 1 || rank > 3)) return -1;
    if (request->mode == CheatRead) {
        if (request->amount == 1) return current ? (int32_t)rank - 1 : 0;
        if (request->amount != 0) return -1;
        return !current ? 0 : current == first ? 1 : current == first + 2 ? 2 : 3;
    }
    if (request->mode != CheatPreview && request->mode != CheatApply) return -1;
    const uint32_t desired = gang_number(request->kind, first), desired_rank = desired ? request->flags + 1 : 0;
    Byte *manager = world + 0x11a0;
    Byte *const previous = current ? READ(Byte *, manager, 0x48 + 8 * current) : 0;
    Byte *const next = desired ? READ(Byte *, manager, 0x48 + 8 * desired) : 0;
    if ((desired && !next) || (current && !previous)) return -1;
    if (current == desired && rank == desired_rank) return 0;
    if (request->mode == CheatPreview) return 1;
    const uint64_t handle = request->target;
    if (current != desired) {
        if (!desired) NativeLeaveGang(manager, actor);
        else if (!NativeJoinGang(manager, actor, desired, false)) return -1;
        if (READ(uint32_t, actor, 0xef8) != desired) return -1;
    }
    if (previous && (current != desired || desired_rank != 3) && READ(uint64_t, previous, 0x30) == handle)
        WRITE(uint64_t, previous, 0x30) = UINT64_MAX;
    if (desired) {
        if (desired_rank == 3) {
            const uint64_t leader = READ(uint64_t, next, 0x30);
            Byte *other = leader != handle ? find_prisoner(world, leader) : 0;
            if (other && READ(uint32_t, other, 0xef8) == desired && READ(uint32_t, other, 0xefc) == 3)
                NativeSetGangRank(manager, &leader, desired, 1);
        }
        if (READ(uint32_t, actor, 0xefc) != desired_rank) NativeSetGangRank(manager, &handle, desired, desired_rank);
    }
    world[0x3030] = 1;
    return READ(uint32_t, actor, 0xefc) == desired_rank ? 1 : -1;
}

static int32_t sentence(Byte *world, const CheatRequest *request) {
    Byte *actor = find_prisoner(world, request->target);
    if (!actor || READ(uint32_t, actor, 0xa34) == 6) return -1;
    const float total = READ(float, actor, 0xd4c), served = READ(float, actor, 0xd54);
    if (!(total >= 0.0f && total <= 100000.0f && served >= 0.0f && served <= 100000.0f)) return -1;
    if (request->mode == CheatRead) {
        if (request->amount > 2) return -1;
        const float years = request->amount == 1 ? served : request->amount == 2 ? (total > served ? total - served : 0.0f) : total;
        return (int32_t)(years * 100.0f + 0.5f);
    }
    enum { EditTotal = 1, EditServed = 2, EditBoth = EditTotal | EditServed };
    if ((request->mode != CheatApply && request->mode != CheatPreview) || request->flags > EditBoth) return -1;
    const uint32_t edit = request->flags ? request->flags : EditBoth;
    const float next_total = (edit & EditTotal) ? (float)request->amount : total;
    const float next_served = (edit & EditServed) ? (float)request->hours : served;
    if (((edit & EditTotal) && request->amount > 10000) || next_served > next_total) return -1;
    if (request->mode == CheatApply) {
        if (edit & EditTotal) WRITE(float, actor, 0xd4c) = next_total;
        if (edit & EditServed) WRITE(float, actor, 0xd54) = next_served;
    }
    return 1;
}

static bool valid_course(uint32_t kind) {
    return kind && CourseDefinitionCount > 0 && kind < (uint32_t)CourseDefinitionCount && kind < MaxCourseKinds;
}

bool CheatPeopleCoursePass(const Byte *course, const uint64_t *student) {
    Byte *world = current_world();
    if (!world || CheatRules.world != world || !CheatRules.passing_courses || !course || !student) return false;
    const uint32_t kind = READ(uint32_t, course, 0x34);
    return valid_course(kind) && (CheatRules.passing_courses & (UINT64_C(1) << kind)) && find_prisoner(world, *student);
}

static int32_t course_pass(Byte *world, const CheatRequest *request) {
    if (!valid_course(request->kind)) return -1;
    const uint64_t bit = UINT64_C(1) << request->kind;
    if (request->mode == CheatRead) return CheatRules.world == world && (CheatRules.passing_courses & bit) != 0;
    if (request->mode != CheatApply && request->mode != CheatEnable && request->mode != CheatDisable) return -1;
    bind_world(world);
    if (request->mode == CheatDisable) { CheatRules.passing_courses &= ~bit; return 0; }
    CheatRules.passing_courses |= bit;
    return 1;
}

uint64_t CheatCourseTypeMask(void) {
    return current_world() && CheatRules.world == current_world() ? CheatRules.passing_courses : 0;
}

int32_t CheatCourseTypes(uint64_t mask, uint32_t mode) {
    Byte *world = current_world();
    if (!world || !mask || (mask & 1) || CourseDefinitionCount <= 1 ||
        (mode != CheatApply && mode != CheatEnable && mode != CheatDisable && mode != CheatPreview)) return -1;
    const uint32_t limit = CourseDefinitionCount < 64 ? (uint32_t)CourseDefinitionCount : 64;
    if (limit < 64 && (mask >> limit)) return -1;
    uint64_t remaining = mask;
    int32_t count = 0;
    while (remaining) { remaining &= remaining - 1; ++count; }
    if (mode == CheatPreview) return count;
    bind_world(world);
    if (mode == CheatDisable) CheatRules.passing_courses &= ~mask;
    else CheatRules.passing_courses |= mask;
    return count;
}

int32_t CheatProtectionActive(uint32_t group) {
    Byte *world = current_world();
    if (!world || group > 2 || CheatRules.world != world) return 0;
    if (group < 2) return CheatRules.health[group] != 0;
    if (!CheatPersonalRules || CheatPersonalRules->epoch != CheatPeopleEpoch || CheatPersonalRules->world != world || CheatPersonalRules->tiles != READ(const Byte *, world, 0x48e8) ||
        READ(double, world, 0x80) < CheatPersonalRules->clock) return CheatRules.health[2] != 0;
    int32_t count = 0;
    for (uint32_t i = 0; i < CheatPersonalRules->capacity; ++i) {
        const PersonalProtection *entry = &CheatPersonalRules->entries[i];
        if (!entry->reserved) continue;
        const Byte *actor = find_actor(world, entry->handle);
        if (actor && READ(uint64_t, actor, 0x38) == entry->handle && !actor[0x6c] && !actor[0x70]) ++count;
    }
    return count + (CheatRules.health[2] != 0);
}

static int32_t movement(Byte *world, const CheatRequest *request) {
    const uint32_t group = request->kind;
    if (group >= 4) return -1;
    if (request->mode == CheatRead) return CheatRules.world == world ? CheatRules.percentages[group] : 100;
    if (request->mode != CheatApply && request->mode != CheatDisable) return -1;
    const uint32_t percent = request->mode == CheatDisable ? 100 : request->amount;
    if (!cheat_valid_rate(percent)) return -1;
    bind_world(world);
    CheatRules.percentages[group] = (uint16_t)percent;
    CheatRules.movement[group] = (float)percent / CheatRateUnit;
    return 1;
}

static int32_t toggle(Byte *world, const CheatRequest *request, bool *enabled) {
    if (request->mode == CheatRead) return CheatRules.world == world && *enabled;
    if (request->mode != CheatApply && request->mode != CheatEnable && request->mode != CheatDisable) return -1;
    bind_world(world);
    *enabled = request->mode != CheatDisable;
    return *enabled;
}

static uint8_t contraband_mask_for(const Byte *manager) {
    const Byte *world = current_world();
    return world && CheatRules.world == world && manager == world + 0x21a0 ? CheatRules.blocked_sources : 0;
}

void CheatRoomContraband(Byte *manager, Byte *actor, const uint64_t *room, uint32_t item,
                         float discovery, float concealment) {
    const uint8_t mask = contraband_mask_for(manager);
    if (mask & 3) {
        Byte *world = current_world();
        const Byte *source = room && world ? ResolveContrabandRoom(world, room) : 0;
        if (source) {
            const uint32_t kind = READ(uint32_t, source, 0x38);
            const uint8_t blocked = kind == 0x16 ? 2 : 1;
            if (mask & blocked) return;
        }
    }
    NativeRoomContraband(manager, actor, room, item, discovery, concealment);
}

bool CheatGangThrownContraband(Byte *manager, Byte *actor) {
    return !(contraband_mask_for(manager) & 4) && NativeGangThrownContraband(manager, actor);
}

bool CheatThrownContraband(Byte *manager, Byte *actor) {
    return !(contraband_mask_for(manager) & 4) && NativeThrownContraband(manager, actor);
}

static int32_t contraband_sources(Byte *world, const CheatRequest *request) {
    if (request->kind > 2) return -1;
    const uint8_t bit = (uint8_t)(1u << request->kind);
    if (request->mode == CheatRead) return CheatRules.world == world && (CheatRules.blocked_sources & bit) != 0;
    if (request->mode != CheatApply && request->mode != CheatEnable && request->mode != CheatDisable) return -1;
    bind_world(world);
    if (request->mode == CheatDisable) { CheatRules.blocked_sources &= (uint8_t)~bit; return 0; }
    CheatRules.blocked_sources |= bit;
    return 1;
}

static int32_t danger(Byte *world, const CheatRequest *request) {
    const bool locked = CheatRules.world == world && CheatRules.danger_locked;
    if (request->mode == CheatRead) {
        const float actual = READ(float, world, 0x2058);
        if (!request->amount) return locked;
        return request->amount == 1 && actual >= 0.0f && actual <= 100.0f ? (int32_t)(actual + 0.5f) : -1;
    }
    if (request->mode == CheatDisable) {
        if (locked) {
            CheatRules.danger_locked = false;
            WRITE(float, world, 0x2058) = CheatRules.danger_before;
        }
        return 0;
    }
    if ((request->mode != CheatApply && request->mode != CheatEnable) || request->kind > 2 ||
        (!request->kind && request->amount > 100)) return -1;
    bind_world(world);
    if (!locked) CheatRules.danger_before = READ(float, world, 0x2058);
    CheatRules.danger = request->kind == 1 ? 0.0f : request->kind == 2 ? 100.0f : (float)request->amount;
    CheatRules.danger_locked = true;
    WRITE(float, world, 0x2058) = CheatRules.danger;
    return 1;
}

#include "people_systems.inc"

int32_t CheatPeopleRule(const CheatRequest *request) {
    if (!request) return -1;
    if (request->id > CoursePass) {
        const uint32_t id=request->id;
        const bool option=id==PreventRecruitment || id==MoraleLock || id==Regenerate || id==PassParole || id==StrikeBlock || id==Resist || (id==AddictionBlock && request->kind<2) || id==Learning || id==TreatmentRate;
        if (!option && id!=RepairHealth && id!=InmateFunds && id!=InmateAge && id!=Penalty && id!=Risk && id!=DissolveGang && id!=Cure && id!=Suppress && id!=Treat && id!=Qualify && id!=Grade && id!=AddictionBlock) return -1;
        const uint32_t fields=id==Resist?6:id==AddictionBlock?4:id==PassParole?8:id==Learning?2:id==Qualify?6:id==Grade?6:id==Suppress?2:id==Treat?3:id==InmateFunds?4:id==PreventRecruitment || id==DissolveGang ? 3 : id==Regenerate || id==Penalty ? 2 : 1;
        if (request->kind>=fields) return -1;
        if (request->mode==Capability) return 1;
        Byte *world=current_world();
        if (!world) return -1;
        return option?people_options(world,request):change_people(world,request,NULL);
    }
    if (request->mode == Capability) {
        if (request->id == Health) return request->kind < 3 ? 1 : -1;
        if (request->id == Movement) return request->kind < 4 ? 1 : -1;
        if (request->id == Reputation) return !request->kind || editable_reputation(request->kind) ? 1 : -1;
        if (request->id == Gang) return request->kind <= 3 ? 1 : -1;
        if (request->id == Sentence) return 1;
        if (request->id == Danger) return request->kind <= 2 ? 1 : -1;
        if (request->id == ContrabandSources) return request->kind <= 2 ? 1 : -1;
        if (request->id == Tunnels || request->id == FindContraband) return 1;
        if (request->id == CoursePass) return !request->kind || valid_course(request->kind) ? 1 : -1;
        return -1;
    }
    Byte *world = current_world();
    if (!world) return -1;
    if (request->id == Movement) return movement(world, request);
    if (request->id == CoursePass) return course_pass(world, request);
    if (request->id == Tunnels) return toggle(world, request, &CheatRules.tunnels);
    if (request->id == FindContraband) return toggle(world, request, &CheatRules.find_contraband);
    if (request->id == ContrabandSources) return contraband_sources(world, request);
    /* CheatApplyPeople sends one resolved handle per selected actor. Keep the
       original single-target Health modes and their legacy save field intact. */
    if(request->id==Health && request->kind==2 && request->mode==CheatUpdate) {
        if(!((request->amount==CheatRead && request->flags==1) ||
             (request->amount==CheatDisable && !request->flags) ||
             ((request->amount==CheatApply || request->amount==CheatPreview) && request->flags>=1 && request->flags<=3))) return -1;
        return CheatPersonalHealth(&request->target,1,request->amount,request->flags);
    }
    if (request->id != Sentence && request->id != Reputation && request->id != Gang && request->id != Health && request->id != Danger) return -1;
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    if (current_world() != world) return -1;
    if (request->id == Sentence) return sentence(world, request);
    if (request->id == Reputation) return reputation(world, request);
    if (request->id == Health) return health(world, request);
    if (request->id == Danger) return danger(world, request);
    return gang_membership(world, request, NULL);
}

#include "../cheat_personnel/persist_fields.h"
void BindPeopleSettings(Byte *world) {
    if(CheatPersonalRules&&CheatPersonalRules->epoch==CheatPeopleEpoch&&CheatPersonalRules->world==world&&!CheatPersonalRules->tiles){
        PersonalProtectionState *s=CheatPersonalRules;
        const int32_t count=READ(int32_t,world,0x44b4);
        if(count<0||count>1048576)return;
        if(s->count){
            PersonalProtection *next=count?RulesAllocate((size_t)count*sizeof(*next)):0;
            if(count&&!next)return;
            for(uint32_t k=0;k<(uint32_t)count;++k)next[k]=(PersonalProtection){0};
            uint32_t kept=0;
            for(uint32_t k=0;k<s->capacity;++k){
                const PersonalProtection p=s->entries[k];const uint32_t slot=(uint32_t)(p.handle>>32);
                const Byte *actor=p.reserved&&slot<(uint32_t)count?find_actor(world,p.handle):0;
                if(!actor||actor[0x6c]||actor[0x70]||(READ(uint32_t,actor,0x40)==Prisoner&&actor[0x30a]))continue;
                if(!next[slot].reserved)++kept;next[slot]=p;
            }
            RulesFree(s->entries);s->entries=next;s->capacity=(uint32_t)count;s->count=kept;
        }
        if(CheatRules.world==world&&CheatRules.danger_locked)WRITE(float,world,0x2058)=CheatRules.danger;
        CheatPersonalRules->tiles=READ(const Byte *,world,0x48e8);CheatPersonalRules->clock=READ(double,world,0x80);
    }
}
void SavePeopleSettings(Byte *world,void *root){
    pf_save(root,'P',0,0,1);
    /* Fixed values are written field by field; native addresses and transient actions are excluded. */
    const bool valid=CheatRules.world==world;
    const bool pending=valid&&CheatPersonalRules&&CheatPersonalRules->world==world&&CheatPersonalRules->epoch==CheatPeopleEpoch&&!CheatPersonalRules->tiles;
    pf_save64(root,'P',0,1,valid?CheatRules.passing_courses:0);
    for(uint32_t i=0;i<4;++i)pf_save(root,'P',0,3+i,valid?CheatRules.percentages[i]:100);
    pf_save(root,'P',0,7,valid&&CheatRules.tunnels);
    pf_save(root,'P',0,8,valid?CheatRules.health[0]:0);pf_save(root,'P',0,9,valid?CheatRules.health[1]:0);
    pf_save(root,'P',0,10,valid&&CheatRules.danger_locked);
    union{float f;uint32_t u;} d={.f=CheatRules.danger},b={.f=CheatRules.danger_before};
    pf_save(root,'P',0,11,valid?d.u:0);pf_save(root,'P',0,12,valid?b.u:0);
    pf_save(root,'P',0,13,valid&&CheatRules.find_contraband);pf_save(root,'P',0,14,valid?CheatRules.blocked_sources:0);
    pf_save(root,'P',0,16,valid?CheatRules.recruitment:0);
    pf_save(root,'P',0,20,valid && CheatRules.parole);
    pf_save(root,'P',0,28,valid?CheatRules.parole_mask:0);
    pf_save(root,'P',0,29,valid?CheatRules.illness_mask:0);
    for (uint32_t c=1;c<64;c++) {
        uint32_t rate=valid?CheatRules.course_rates[c]:0;
        if(rate || pf_load(root,'P',0,32+c,0))pf_save(root,'P',0,32+c,rate);
    }
    pf_save(root,'P',0,22,valid && CheatRules.prevent_strikes);
    pf_save(root,'P',0,23,valid && CheatRules.avoid_illness);
    pf_save(root,'P',0,24,valid && CheatRules.no_addiction[0]);
    pf_save(root,'P',0,25,valid && CheatRules.no_addiction[1]);
    pf_save(root,'P',0,26,valid?CheatRules.learning:100);
    pf_save(root,'P',0,27,valid?CheatRules.treatment_rate:100);
    uint32_t nt=0;
    if (valid && InmateTerms) for (uint32_t k=0;k<InmateTerms->count;k++) {
        const Terms t=InmateTerms->rows[k];
        if(!terms_active(&t)) continue;
        pf_save64(root,'I',++nt,0,t.id);
        pf_save(root,'I',nt,2,t.cash);
        pf_save(root,'I',nt,3,t.risk);
        for(uint32_t j=0;j<5;j++) if(t.grades[j])pf_save(root,'I',nt,4+j,t.grades[j]);
        if(t.suppression)pf_save(root,'I',nt,9,t.suppression);
        if(t.education)pf_save(root,'I',nt,11,t.education);
        if(t.addictions)pf_save(root,'I',nt,10,t.addictions);
    }
    pf_save(root,'P',0,21,nt);
    pf_save(root,'P',0,17,valid?CheatRules.morale:0);
    for(uint32_t k=0;k<2;k++)pf_save(root,'P',0,18+k,valid?CheatRules.recovery[k]:0);
    uint32_t n=0;
    if(valid&&CheatRules.health[2]&&(pending||find_actor(world,CheatRules.protected_actor))){
        pf_save64(root,'P',++n,0,CheatRules.protected_actor);pf_save(root,'P',n,2,CheatRules.health[2]);pf_save(root,'P',n,3,1);
    }
    if(valid&&CheatPersonalRules&&CheatPersonalRules->world==world&&CheatPersonalRules->epoch==CheatPeopleEpoch)
    for(uint32_t i=0;i<CheatPersonalRules->capacity;++i){
        const PersonalProtection *p=&CheatPersonalRules->entries[i];const Byte *actor=!pending&&p->reserved?find_actor(world,p->handle):0;
        if(!p->reserved||(!pending&&(!actor||actor[0x6c]||actor[0x70]||(READ(uint32_t,actor,0x40)==Prisoner&&actor[0x30a]))))continue;
        pf_save64(root,'P',++n,0,p->handle);pf_save(root,'P',n,2,p->mode);pf_save(root,'P',n,3,0);
    }
    pf_save(root,'P',0,15,n);
}
void LoadPeopleSettings(Byte *world,void *root){
    CheatRules.world=0;bind_world(world);
    if(CheatPersonalRules){if(CheatPersonalRules->entries)RulesFree(CheatPersonalRules->entries);*CheatPersonalRules=(PersonalProtectionState){0};}
    if(!world||pf_load(root,'P',0,0,0)!=1)return;
    CheatRules.passing_courses=pf_load64(root,'P',0,1,0);
    for(uint32_t i=0;i<4;++i){const uint32_t rate=pf_load(root,'P',0,3+i,100);CheatRules.percentages[i]=cheat_valid_rate(rate)?rate:100;CheatRules.movement[i]=(float)CheatRules.percentages[i]/CheatRateUnit;}
    CheatRules.tunnels=pf_load(root,'P',0,7,0)==1;
    for(uint32_t i=0;i<2;++i){const uint32_t h=pf_load(root,'P',0,8+i,0);CheatRules.health[i]=h<=3?h:0;}
    union{float f;uint32_t u;}d={.u=pf_load(root,'P',0,11,0)},b={.u=pf_load(root,'P',0,12,0)};
    CheatRules.danger_locked=pf_load(root,'P',0,10,0)==1&&d.f>=0&&d.f<=100&&b.f>=0&&b.f<=100;
    CheatRules.danger=d.f;CheatRules.danger_before=b.f;
    CheatRules.find_contraband=pf_load(root,'P',0,13,0)==1;CheatRules.blocked_sources=pf_load(root,'P',0,14,0)&7;
    CheatRules.recruitment=pf_load(root,'P',0,16,0)&7;
    CheatRules.parole=pf_load(root,'P',0,20,0)==1;
    CheatRules.parole_mask=pf_load(root,'P',0,28,0)&254u;
    CheatRules.illness_mask=pf_load(root,'P',0,29,0)&31u;
    for (uint32_t c=1;c<64;c++) {
        const uint32_t rate=pf_load(root,'P',0,32+c,0);
        CheatRules.course_rates[c]=(uint8_t)(rate<=10?rate:0);
    }
    CheatRules.prevent_strikes=pf_load(root,'P',0,22,0)==1;
    CheatRules.avoid_illness=pf_load(root,'P',0,23,0)==1;
    for (int n=0;n<2;n++) CheatRules.no_addiction[n]=pf_load(root,'P',0,24+n,0)==1;
    uint32_t study=pf_load(root,'P',0,26,100);
    CheatRules.learning=cheat_valid_rate(study)?(uint16_t)study:100;
    const uint32_t doctor=pf_load(root,'P',0,27,100);
    CheatRules.treatment_rate=cheat_valid_rate(doctor)?(uint16_t)doctor:100;
    CheatRules.treatment=(float)CheatRules.treatment_rate/100.0f;
    uint32_t nt=pf_load(root,'P',0,21,0);
    if(nt && nt<=65536 && reserve_terms(nt)) for (uint32_t k=1;k<=nt;k++) {
        Terms t={pf_load64(root,'I',k,0,UINT64_MAX),pf_load(root,'I',k,2,0),pf_load(root,'I',k,3,0)};
        for(uint32_t j=0;j<5;j++) {
            uint32_t v=pf_load(root,'I',k,4+j,0);
            if(v<=101)t.grades[j]=(uint8_t)v;
        }
        const uint32_t value=pf_load(root,'I',k,9,0);
        if(value<=101)t.suppression=(uint8_t)value;
        t.addictions=pf_load(root,'I',k,10,0)&3u;
        const uint32_t bonus=pf_load(root,'I',k,11,0);
        if(bonus<=101)t.education=(uint8_t)bonus;
        if((uint32_t)t.id!=UINT32_MAX && (t.id>>32)<0x400000 && terms_active(&t) &&
           t.cash<=FundsAmountLimit+1 && t.risk<=101) InmateTerms->rows[InmateTerms->count++]=t;
    }
    const uint32_t morale=pf_load(root,'P',0,17,0);
    CheatRules.morale=morale<=101?(uint8_t)morale:0;
    for(uint32_t k=0;k<2;k++){
        const uint32_t recovery=pf_load(root,'P',0,18+k,0);
        CheatRules.recovery[k]=recovery<=100?(uint8_t)recovery:0;
    }
    CheatRules.next_heal=READ(double,world,0x80)+5;
    const uint32_t n=pf_load(root,'P',0,15,0);if(n>1048576)return;
    if(!CheatPersonalRules){CheatPersonalRules=RulesAllocate(sizeof(*CheatPersonalRules));if(!CheatPersonalRules)return;*CheatPersonalRules=(PersonalProtectionState){0};}
    PersonalProtectionState *state=CheatPersonalRules;
    state->world=world;state->epoch=CheatPeopleEpoch;
    uint32_t valid=0;
    for(uint32_t i=1;i<=n;++i){
        const uint64_t h=pf_load64(root,'P',i,0,UINT64_MAX);const uint32_t mode=pf_load(root,'P',i,2,0);
        if((uint32_t)(h>>32)>=1048576||(uint32_t)h==UINT32_MAX||!mode||mode>3)continue;
        if(pf_load(root,'P',i,3,0)==1){CheatRules.protected_actor=h;CheatRules.health[2]=mode;}else ++valid;
    }
    if(valid){state->entries=RulesAllocate((size_t)valid*sizeof(*state->entries));if(!state->entries)return;}
    for(uint32_t i=1;i<=n;++i){
        const uint64_t h=pf_load64(root,'P',i,0,UINT64_MAX);const uint32_t mode=pf_load(root,'P',i,2,0);
        if((uint32_t)(h>>32)>=1048576||(uint32_t)h==UINT32_MAX||!mode||mode>3||pf_load(root,'P',i,3,0)==1)continue;
        state->entries[state->count++]=(PersonalProtection){h,mode,1};
    }
    state->capacity=state->count;
}
