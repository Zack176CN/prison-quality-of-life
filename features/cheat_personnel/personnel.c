/* Personnel actions for the Steam x64 10630057 simulation. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "../cheat_panel/request.h"
#include "people.h"
#include "../cheat_area/batch.h"

typedef uint8_t Byte;
typedef struct { int32_t x, y; uint32_t option; } HirePlacement;
typedef struct { int32_t x, y; } Tile;
typedef struct { uint64_t kinds; double until; bool hold_all; } NeedPolicy;
typedef struct {
    const Byte *world, *tiles;
    double since;
    NeedPolicy group[2];
    const Byte *forced_course;
    uint64_t epoch;
} PersonnelState;

_Static_assert(sizeof(PersonnelState) == 88, "writable personnel state size");

enum {
    StaffNeeds = 13, PrisonerNeeds = 14, Hire = 15, Intake = 16, InmateEdit = 17, Grade = 18, FreezeNeed = 19,
    Prisoner = 0x6d, NeedLimit = 64, HireLimit = 100, HoursLimit = 720, IntakeKinds = 16,
    EntityFlag = 1 << 1, StaffFlag = 1 << 8,
};

enum { ShortenSentence, ExtendSentence, StartRelease, ChangeSecurity, EditSentenceAndSecurity, SelectForEditing };
enum { KeepSentence, ShortenInForm, ExtendInForm };

extern Byte *const Game;
extern const Byte *const ObjectDefinitions;
extern const int32_t ObjectDefinitionCount, NeedDefinitionCount, CourseDefinitionCount;
extern PersonnelState CheatPersonnelState;
extern uint64_t CheatPeopleEpoch;
extern void WaitForPrisonUpdate(Byte *game);
extern bool IsActorIncapacitated(const Byte *actor);
extern bool OriginalUpdateNeeds(Byte *needs, float dt, bool scheduled, bool skip_tick);
extern void NativeFinishHire(void *context, Byte *hire_tool);
extern Byte *NativeSpawnObject(void *context, float x, float y, uint32_t kind, int32_t variant);
extern void NativeRegisterArrival(Byte *cargo_manager, Byte *actor);
extern const Byte *NativeObjectOnTile(Byte *world, int32_t x, int32_t y);
extern bool NativeAttemptRelease(Byte *inmate, float elapsed);
extern const Byte *NativeActorRoom(const Byte *actor);
extern bool NativeIsAttending(const Byte *course, const Byte *actor);
extern float NativeGradeScore(const Byte *course, const uint64_t *student);
extern bool CheatPeopleCoursePass(const Byte *course, const uint64_t *student);
extern void NativeGradeCourse(Byte *manager, Byte *course);
extern void NativeFinishPresentation(Byte *manager, Byte *course);
extern int32_t CheatPeopleApplyRule(const CheatRequest *request);

#define GET(type, object, offset) (*(type const *)((object) + (offset)))
#define SET(type, object, offset) (*(type *)((object) + (offset)))

static Byte *current_world(void) {
    return Game && !Game[0xe4f] ? GET(Byte *, Game, 0x198) : 0;
}

static bool same_world(const Byte *world) {
    return world && CheatPersonnelState.epoch == CheatPeopleEpoch && CheatPersonnelState.world == world &&
        CheatPersonnelState.tiles == GET(const Byte *, world, 0x48e8) &&
        GET(double, world, 0x80) >= CheatPersonnelState.since;
}

static void bind_world(const Byte *world) {
    if (same_world(world)) return;
    CheatPersonnelState.epoch = CheatPeopleEpoch;
    CheatPersonnelState.world = world;
    CheatPersonnelState.tiles = GET(const Byte *, world, 0x48e8);
    CheatPersonnelState.since = GET(double, world, 0x80);
    CheatPersonnelState.forced_course = 0;
    for (int i = 0; i < 2; ++i) {
        CheatPersonnelState.group[i].kinds = 0;
        CheatPersonnelState.group[i].until = 0.0;
        CheatPersonnelState.group[i].hold_all = false;
    }
}

static bool is_staff(uint32_t kind) {
    if (kind >= (uint32_t)ObjectDefinitionCount || !ObjectDefinitions) return false;
    const uint32_t flags = GET(uint32_t, ObjectDefinitions + (size_t)kind * 0x198, 0x98);
    return (flags & (EntityFlag | StaffFlag)) == (EntityFlag | StaffFlag);
}

static uint64_t need_mask(const NeedPolicy *policy, double clock) {
    return policy->hold_all || clock < policy->until ? UINT64_MAX : policy->kinds;
}

static void satisfy(Byte *needs, uint64_t mask) {
    Byte *const *list = GET(Byte **, needs, 0x28);
    const int32_t count = GET(int32_t, needs, 0x34);
    if (!list || count <= 1 || count > NeedLimit) return;
    for (int32_t index = 1; index < count; ++index) {
        Byte *need = list[index];
        if (!need) continue;
        const uint32_t kind = GET(uint32_t, need, 0x20);
        if (kind < NeedLimit && (mask & (UINT64_C(1) << kind))) SET(float, need, 0x30) = 0.0f;
    }
}

#include "selection.inc"

bool CheatUpdateNeeds(Byte *needs, float dt, bool scheduled, bool skip_tick) {
    const Byte *world = current_world();
    if (!world) return OriginalUpdateNeeds(needs, dt, scheduled, skip_tick);
    const double clock = GET(double, world, 0x80);
    const uint64_t prisoner_mask = same_world(world) ? need_mask(&CheatPersonnelState.group[0], clock) : 0;
    const uint64_t staff_mask = same_world(world) ? need_mask(&CheatPersonnelState.group[1], clock) : 0;
    const Byte *actor = GET(const Byte *, needs, 0x20);
    if (!actor) return OriginalUpdateNeeds(needs, dt, scheduled, skip_tick);
    const uint32_t kind = GET(uint32_t, actor, 0x40);
    const uint64_t mask = (kind == Prisoner ? prisoner_mask : staff_mask) | person_need_mask(actor, clock);
    if (!mask || (kind != Prisoner && !is_staff(kind))) return OriginalUpdateNeeds(needs, dt, scheduled, skip_tick);
    satisfy(needs, mask);
    const bool result = OriginalUpdateNeeds(needs, dt, scheduled, skip_tick);
    satisfy(needs, mask);
    return result;
}

static int32_t visit_actors(Byte *world, uint32_t kind, bool staff, uint64_t satisfy_mask) {
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0) return 0;
    int32_t matched = 0;
    for (int32_t index = 0; index < count; ++index) {
        Byte *actor = present[index] ? objects[index] : 0;
        if (!actor || GET(uint32_t, actor, 0x3c) != (uint32_t)index || GET(uint32_t, actor, 0x38) == UINT32_MAX) continue;
        const uint32_t role = GET(uint32_t, actor, 0x40);
        if (!(kind ? role == kind : staff ? is_staff(role) : role == Prisoner) || IsActorIncapacitated(actor)) continue;
        if (kind) { ++matched; continue; }
        typedef Byte *(*GetNeeds)(Byte *);
        const Byte *vtable = GET(const Byte *, actor, 0);
        Byte *needs = GET(GetNeeds, vtable, 0x158)(actor);
        if (!needs || GET(const Byte *, needs, 0x20) != actor || GET(int32_t, needs, 0x34) <= 1) continue;
        if (satisfy_mask) satisfy(needs, satisfy_mask);
        ++matched;
    }
    return matched;
}

static bool can_hire(uint32_t role) {
    switch (role) {
        case 0x68: case 0x69: case 0x6a: case 0x6b: case 0x6c:
        case 0x6e: case 0x6f: case 0x71: case 0x72: case 0x73:
        case 0x84: case 0x85: case 0x86: case 0x87: case 0x88:
        case 0x89: case 0x8a: case 0x173:
            return is_staff(role);
        default: return false;
    }
}

static int32_t hire_staff(Byte *world, const CheatRequest *request) {
    const uint32_t role = request->kind;
    if (!can_hire(role) || !request->amount || request->amount > HireLimit ||
        request->left < 0 || request->top < 0 || request->left >= GET(int32_t, world, 0x60) ||
        request->top >= GET(int32_t, world, 0x64)) return -1;
    if (role >= 0x84 && role <= 0x8a && (request->amount != 1 || visit_actors(world, role, true, 0))) return -1;
    if (request->mode == CheatPreview) return (int32_t)request->amount;
    if (request->mode != CheatApply) return -1;
    const int32_t before = visit_actors(world, role, true, 0);
    HirePlacement placements[HireLimit];
    _Alignas(8) Byte hire_tool[0xd8];
    for (uint32_t i = 0; i < sizeof(hire_tool); ++i) hire_tool[i] = 0;
    for (uint32_t i = 0; i < request->amount; ++i) placements[i] = (HirePlacement){request->left, request->top, 0};
    SET(uint32_t, hire_tool, 4) = role;
    SET(HirePlacement *, hire_tool, 0xc8) = placements;
    SET(uint32_t, hire_tool, 0xd4) = request->amount;
    /* Cost is the stock tool's accumulated +0x2c field. Leave it at zero. */
    NativeFinishHire(0, hire_tool);
    return visit_actors(world, role, true, 0) - before;
}

static uint32_t delivery_tiles(Byte *world, Tile *selected, uint32_t limit) {
    const int32_t total = GET(int32_t, world, 0x449c);
    const Byte *const *rooms = GET(const Byte **, world, 0x44a0);
    const Byte *present = GET(const Byte *, world, 0x44a8);
    if (!rooms || !present || total <= 0) return 0;
    const int32_t width = GET(int32_t, world, 0x60), height = GET(int32_t, world, 0x64);
    uint32_t count = 0;
    for (int32_t i = 0; i < total && count < limit; ++i) {
        const Byte *room = present[i] ? rooms[i] : 0;
        if (!room || GET(uint32_t, room, 0x38) != 0x0c) continue;
        const Byte *tiles = GET(const Byte *, room, 0x98);
        const int32_t tile_count = GET(int32_t, room, 0xa4);
        if (!tiles || tile_count <= 0) continue;
        for (int32_t n = 0; n < tile_count && count < limit; ++n) {
            const Tile tile = GET(Tile, tiles + n * 12, 0);
            if (tile.x >= 0 && tile.y >= 0 && tile.x < width && tile.y < height &&
                !NativeObjectOnTile(world, tile.x, tile.y)) selected[count++] = tile;
        }
    }
    return count;
}

static int32_t receive_inmates(Byte *world, const CheatRequest *request) {
    if (!request->amount || request->amount > HireLimit ||
        (request->mode != CheatPreview && request->mode != CheatApply) ||
        (request->kind != 1 && request->kind != 2 && request->kind != 3 &&
         request->kind != 5 && request->kind != 6 && request->kind != 7)) return -1;
    if ((world[0x4704] || world[0x4705]) && request->kind != 7) return -1;
    Byte *intake = world + 0x1778;
    Byte *rows = GET(Byte *, intake, 0x298);
    const int32_t count = GET(int32_t, intake, 0x2a4);
    if (!rows || count <= 0 || count > IntakeKinds) return -1;
    Byte *requested = 0;
    for (int32_t index = 0; index < count; ++index) {
        Byte *row = rows + index * 0x1c;
        if (GET(uint32_t, row, 0) == request->kind) requested = row;
    }
    if (!requested) return -1;
    Tile tiles[HireLimit];
    const uint32_t spots = delivery_tiles(world, tiles, request->amount);
    if (!spots) return -1;
    if (request->mode == CheatPreview) return (int32_t)request->amount;

    /* The native prisoner factory consumes the first admission queue entry.
       Isolate this group while using the same placement/finalization path as
       stock direct deliveries, then restore all native bus queues. */
    int32_t queued[IntakeKinds], non_transfer[IntakeKinds];
    for (int32_t index = 0; index < count; ++index) {
        Byte *row = rows + index * 0x1c;
        queued[index] = GET(int32_t, row, 0x14);
        non_transfer[index] = GET(int32_t, row, 0x18);
        SET(int32_t, row, 0x14) = row == requested ? (int32_t)request->amount : 0;
        SET(int32_t, row, 0x18) = 0;
    }
    int32_t created = 0;
    for (uint32_t i = 0; i < request->amount; ++i) {
        const Tile tile = tiles[i % spots];
        Byte *actor = NativeSpawnObject(0, (float)tile.x, (float)tile.y, Prisoner, -1);
        if (!actor) break;
        NativeRegisterArrival(world + 0xe8, actor);
        if (GET(uint32_t, actor, 0xa34) == request->kind) ++created;
    }
    for (int32_t index = 0; index < count; ++index) {
        SET(int32_t, rows + index * 0x1c, 0x14) = queued[index];
        SET(int32_t, rows + index * 0x1c, 0x18) = non_transfer[index];
    }
    return created;
}

static Byte *selected_inmate(Byte *world, uint64_t handle) {
    const uint32_t slot = (uint32_t)(handle >> 32);
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0 || slot >= (uint32_t)count || !present[slot] || (uint32_t)handle == UINT32_MAX) return 0;
    Byte *actor = objects[slot];
    return actor && GET(uint64_t, actor, 0x38) == handle && GET(uint32_t, actor, 0x40) == Prisoner &&
        !IsActorIncapacitated(actor) && !actor[0x30a] ? actor : 0;
}

/* The native biography serializer stores Forname and Surname as two UTF-8 strings. */
static uint32_t append_name(const Byte *name, uint32_t *text, uint32_t length, uint32_t capacity) {
    const uint64_t size = GET(uint64_t, name, 0x10), reserved = GET(uint64_t, name, 0x18);
    if (!size || size > reserved || size > 1024 || length + 2 >= capacity) return length;
    const Byte *bytes = reserved < 16 ? name : GET(const Byte *, name, 0);
    if (!bytes) return length;
    if (length) text[length++] = ' ';
    for (uint32_t i = 0; i < size && length + 1 < capacity;) {
        const uint32_t first = bytes[i++];
        if (first < 0x80) { text[length++] = first < 32 ? ' ' : first; continue; }
        const uint32_t extra = first < 0xc2 || first > 0xf4 ? 0 : first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
        uint32_t value = first & (0x7f >> (extra + 1));
        uint32_t consumed = 0;
        while (consumed < extra && i < size && (bytes[i] & 0xc0) == 0x80) {
            value = (value << 6) | (bytes[i++] & 0x3f);
            ++consumed;
        }
        const uint32_t minimum = extra == 3 ? 0x10000 : extra == 2 ? 0x800 : 0x80;
        text[length++] = !extra || consumed != extra || value < minimum || value > 0x10ffff ||
                         (value >= 0xd800 && value <= 0xdfff) ? 0xfffd : value;
    }
    return length;
}

uint32_t CheatInmateCaption(uint64_t handle, uint32_t *text, uint32_t capacity) {
    if (!text || !capacity) return 0;
    Byte *world = current_world();
    if (world && Game[0x3b80]) {
        WaitForPrisonUpdate(Game);
        if (current_world() != world) world = 0;
    }
    Byte *inmate = world ? selected_inmate(world, handle) : 0;
    uint32_t length = 0;
    if (inmate) {
        length = append_name(inmate + 0xcc8, text, length, capacity);
        length = append_name(inmate + 0xce8, text, length, capacity);
    }
    text[length] = 0;
    return length;
}

uint64_t CheatPickInmate(const CheatRequest *request) {
    Byte *world = current_world();
    if (!world || !request) return UINT64_MAX;
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0) return UINT64_MAX;
    uint64_t found = UINT64_MAX;
    for (int32_t i = 0; i < count; ++i) {
        const Byte *actor = present[i] ? objects[i] : 0;
        if (!actor || GET(uint32_t, actor, 0x40) != Prisoner || actor[0x30a]) continue;
        const float x = GET(float, actor, 0x48), y = GET(float, actor, 0x4c);
        if (!(x >= (float)request->left && x < (float)request->right + 1.0f &&
              y >= (float)request->top && y < (float)request->bottom + 1.0f)) continue;
        const uint64_t handle = GET(uint64_t, actor, 0x38);
        if (!selected_inmate(world, handle)) continue;
        if (found != UINT64_MAX) return UINT64_MAX;
        found = handle;
    }
    return found;
}

static int32_t edit_inmate(Byte *world, const CheatRequest *request) {
    Byte *inmate = selected_inmate(world, request->target);
    if (!inmate) return -1;
    const uint32_t category = GET(uint32_t, inmate, 0xa34);
    const float sentence = GET(float, inmate, 0xd4c), served = GET(float, inmate, 0xd54);
    const bool valid_term = sentence >= 0.0f && sentence <= 100000.0f && served >= 0.0f && served <= 100000.0f;
    if (request->mode == CheatRead) {
        if (request->amount != 1) return (int32_t)category;
        if (!valid_term || category == 6) return -1;
        return sentence > served ? (int32_t)((sentence - served) * 100.0f + 0.5f) : 0;
    }
    if (request->mode != CheatApply && request->mode != CheatPreview) return -1;
    if (request->flags == SelectForEditing) return 1;
    if (request->flags == StartRelease) {
        if (!valid_term || category == 6) return -1;
        if (request->mode == CheatApply) {
            SET(float, inmate, 0xd54) = sentence;
            NativeAttemptRelease(inmate, 0.0f);
        }
        return 1;
    }
    if (request->flags == CheatInmateEditForm) {
        const int32_t term = request->left;
        const bool edit_served = request->top == 1;
        const uint32_t security = request->kind;
        if (term < InmateKeepTerm || term > InmateExtendTerm || request->top < 0 || request->top > 1 ||
            security > 7 || request->amount > 10000 || request->hours > 10000) return -1;
        const uint32_t next_security = security ? security : category;
        float next_total = sentence, next_served = served;
        if (term != InmateKeepTerm || edit_served) {
            if (!valid_term || next_security == 6 ||
                (category == 6 && term != InmateSetTerm)) return -1;
            if (edit_served) next_served = (float)request->hours;
            if (term == InmateSetTerm) next_total = (float)request->amount;
            if (term == InmateShortenTerm) {
                next_total -= (float)request->amount;
                if (!edit_served && next_total < served) next_total = served;
            }
            if (term == InmateExtendTerm) next_total += (float)request->amount;
            if (next_total > 100000.0f || next_served > next_total) return -1;
        }
        if (request->mode == CheatApply) {
            if (term != InmateKeepTerm) SET(float, inmate, 0xd4c) = next_total;
            if (edit_served) SET(float, inmate, 0xd54) = next_served;
            if (next_security != category) {
                SET(uint32_t, inmate, 0xa34) = next_security;
                world[0x3030] = 1;
            }
        }
        return next_security != category || term != InmateKeepTerm || edit_served;
    }
    uint32_t security = 0, term = KeepSentence;
    switch (request->flags) {
    case EditSentenceAndSecurity: security = request->kind; term = request->hours; break;
    case ChangeSecurity: security = request->kind; break;
    case ShortenSentence: term = ShortenInForm; break;
    case ExtendSentence: term = ExtendInForm; break;
    default: return -1;
    }
    if (security > 7 || term > ExtendInForm || (!term && (!security || security == category))) return -1;
    float adjusted = sentence;
    if (term) {
        /* A death sentence has no editable remaining term. Validate both fields before writing either. */
        if (!valid_term || category == 6 || security == 6 || !request->amount || request->amount > 10000) return -1;
        adjusted = term == ExtendInForm ? sentence + (float)request->amount : sentence - (float)request->amount;
        if (adjusted > 100000.0f) return -1;
        if (adjusted < served) adjusted = served;
    }
    if (request->mode == CheatApply) {
        if (term) SET(float, inmate, 0xd4c) = adjusted;
        if (security && security != category) {
            SET(uint32_t, inmate, 0xa34) = security;
            world[0x3030] = 1;
        }
    }
    return 1;
}

static bool attending(Byte *world, const Byte *course, uint64_t handle) {
    const Byte *actor = selected_inmate(world, handle);
    if (!actor || !NativeIsAttending(course, actor)) return false;
    const Byte *room = NativeActorRoom(actor);
    const uint32_t uid = GET(uint32_t, course, 0x4c), slot = GET(uint32_t, course, 0x50);
    return room && uid != UINT32_MAX && slot != UINT32_MAX &&
        GET(uint32_t, room, 0x30) == uid && GET(uint32_t, room, 0x34) == slot;
}

float CheatCourseGradeScore(const Byte *course, const uint64_t *student) {
    if (CheatPeopleCoursePass(course, student)) return 1.0f;
    if (CheatPersonnelState.forced_course == course && student) {
        Byte *world = current_world();
        if (world && attending(world, course, *student)) return 1.0f;
    }
    return NativeGradeScore(course, student);
}

static bool course_active(const Byte *course) {
    if (!course || GET(int32_t, course, 0x30) < 0 || course[0x64] || !course[0x5c] || GET(int32_t, course, 0x54) != 0)
        return false;
    const int32_t type = GET(int32_t, course, 0x34);
    const int32_t students = GET(int32_t, course, 0x94);
    const float progress = GET(float, course, 0x58);
    return type > 0 && type < CourseDefinitionCount && students > 0 && students <= 1000 &&
        GET(const uint64_t *, course, 0x88) && progress > 0.0f && progress < 1.0e10f;
}

static int32_t grade_course(Byte *world, const CheatRequest *request) {
    Byte *manager = world + 0x2340;
    Byte *const *courses = GET(Byte **, manager, 0x30);
    const int32_t count = GET(int32_t, manager, 0x3c);
    if (!courses || count <= 0 || count > 16384 || request->flags > 1) return -1;
    Byte *course = 0;
    uint32_t available = 0;
    for (int32_t n = 0; n < count; ++n) {
        Byte *candidate = courses[n];
        if (!course_active(candidate)) continue;
        const uint32_t id = GET(uint32_t, candidate, 0x30);
        if (request->mode == CheatRead && request->flags == 0 && available++ == request->amount) return (int32_t)id;
        if (id == request->kind) course = candidate;
    }
    if (!course) return -1;
    const int32_t kind = GET(int32_t, course, 0x34);
    if (request->mode == CheatRead) return request->flags == 1 ? kind : -1;
    if (request->mode != CheatPreview && request->mode != CheatApply) return -1;
    const uint64_t *students = GET(const uint64_t *, course, 0x88);
    const int32_t size = GET(int32_t, course, 0x94);
    int32_t affected = 0;
    for (int32_t n = 0; n < size; ++n) {
        if (request->flags ? attending(world, course, students[n]) : selected_inmate(world, students[n]) != 0) ++affected;
    }
    if (!affected || request->mode == CheatPreview) return affected;

    if (kind == 0x18) NativeFinishPresentation(manager, course);
    course[0x65] = 0;
    CheatPersonnelState.forced_course = request->flags ? course : 0;
    NativeGradeCourse(manager, course);
    CheatPersonnelState.forced_course = 0;
    SET(float, course, 0x58) = 0.0f;
    course[0x5c] = 0;
    return affected;
}

int32_t CheatPeopleCourses(const uint32_t *instances, uint32_t count, uint32_t mode, uint32_t force_pass) {
    Byte *world = current_world();
    if (!world || !instances || !count || count > 16384 || force_pass > 1 || (mode != CheatApply && mode != CheatPreview)) return -1;
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    if (current_world() != world) return -1;
    int32_t affected = 0;
    /* Reject duplicate instance IDs and stale/inactive selections before the first settlement. */
    for (uint32_t i = 0; i < count; ++i) {
        for (uint32_t j = 0; j < i; ++j) if (instances[i] == instances[j]) return -1;
        const CheatRequest request = {.id = Grade, .mode = CheatPreview, .kind = instances[i], .flags = force_pass};
        const int32_t result = grade_course(world, &request);
        if (result < 0) return -1;
        affected += result;
    }
    if (mode == CheatPreview) return affected;
    affected = 0;
    for (uint32_t i = 0; i < count; ++i) {
        const CheatRequest request = {.id = Grade, .mode = CheatApply, .kind = instances[i], .flags = force_pass};
        const int32_t result = grade_course(world, &request);
        if (result < 0) return -1;
        affected += result;
    }
    return affected;
}

void CheatBatchPeople(const CheatRequest *request, uint32_t scope, CheatBatchResult *result) {
    if (!request || !result || request->kind > 2 || request->amount >= PeopleSelectionSlots || scope < 1 || scope > 3) return;
    Byte *world = current_world();
    if (!world) return;
    const int32_t count = GET(int32_t, world, 0x44b4);
    Byte *const *objects = GET(Byte **, world, 0x44b8);
    const Byte *present = GET(const Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0) return;
    for (int32_t i = 0; i < count; ++i) {
        const Byte *actor = present[i] ? objects[i] : 0;
        if (!actor) continue;
        const uint64_t handle = GET(uint64_t, actor, 0x38);
        if (!people_eligible(request->amount,people_resolve(world, handle, request->kind))) continue;
        if (scope == CheatPoint && CheatValidTarget(request->target)) { if (handle != request->target) continue; }
        else if (scope != CheatWholeMap && !CheatWithin(request, GET(float, actor, 0x48), GET(float, actor, 0x4c))) continue;
        CheatBatchRecord(result, handle, 0);
    }
    if (scope == CheatPoint && result->targets > 1) { result->skipped += result->targets; result->targets = 0; }
}

int32_t CheatApplyPeople(const CheatRequest *request, uint32_t slot) {
    Byte *world = current_world();
    if (!request || slot >= PeopleSelectionSlots || !people_same_world(world)) return -1;
    const bool protection=request->id==48 && request->kind==2 && slot==5;
    if (!protection && request->id != InmateEdit && request->id != 50 && request->id != 51 && request->id != 52) return -1;
    if (request->mode != CheatApply && request->mode != CheatPreview && request->mode != CheatRead &&
        !(protection && request->mode==CheatDisable)) return -1;
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    if (!people_same_world(current_world())) return -1;
    const PeopleSelection *selection = &PeopleState.selection[slot];
    if (protection) {
        if(request->mode==CheatApply && (!request->flags || request->flags>3)) return -1;
        /* One walk of the selected handles. Each request resolves its own slot
           directly. Group protection and entries elsewhere are not removable. */
        int32_t count=0;
        for(uint32_t i=0;i<selection->count;++i) {
            const uint64_t handle=selection->handles[i];
            if(!people_resolve(world,handle,2)) continue;
            CheatRequest item={.id=48,.kind=2,.mode=CheatUpdate,.target=handle,
                               .amount=request->mode,.flags=request->flags};
            if(request->mode==CheatRead || request->mode==CheatDisable) {
                item.amount=CheatRead; item.flags=1;
                const int32_t personal=CheatPeopleApplyRule(&item);
                if(personal<0) return -1;
                if(!personal) continue;
                if(request->mode==CheatRead) { ++count; continue; }
                item.amount=CheatDisable; item.flags=0;
            }
            const int32_t result=CheatPeopleApplyRule(&item);
            if(result<0) return -1;
            if(result) ++count;
        }
        return count;
    }
    if (request->mode == CheatRead) {
        /* Aggregate by live handle, never display the first person's biography
           or hand their gang/rank to the rest of a mixed selection. */
        if (slot || request->id == 50) return -1;
        bool any=false;
        int32_t value=-1;
        for(uint32_t i=0;i<selection->count;++i) {
            const uint64_t handle=selection->handles[i];
            if(!people_eligible(slot,people_resolve(world,handle,0))) continue;
            CheatRequest item=*request; item.target=handle;
            const int32_t actual=item.id==InmateEdit?edit_inmate(world,&item):CheatPeopleApplyRule(&item);
            if(any && actual!=value) return -2;
            any=true; value=actual;
        }
        return value;
    }
    int32_t affected = 0;
    /* All targets are validated before writing any; omitted form fields retain each person's actual value. */
    for (uint32_t pass = 0; pass < (request->mode == CheatApply ? 2u : 1u); ++pass) {
        affected = 0;
        for (uint32_t i = 0; i < selection->count; ++i) {
            CheatRequest item = *request;
            if (!people_eligible(slot,people_resolve(world,selection->handles[i],0))) continue;
            item.target = selection->handles[i]; item.mode = pass ? CheatApply : CheatPreview;
            if (item.id==51 && (item.kind==UINT32_MAX || item.flags==UINT32_MAX)) {
                CheatRequest lookup={.id=51,.mode=CheatRead,.target=item.target};
                const int32_t gang=CheatPeopleApplyRule(&lookup);
                lookup.amount=1;
                const int32_t rank=CheatPeopleApplyRule(&lookup);
                if(gang<0 || rank<0) return -1;
                if(item.kind==UINT32_MAX) item.kind=(uint32_t)gang;
                if(item.flags==UINT32_MAX) item.flags=item.kind==(uint32_t)gang?(uint32_t)rank:0;
            }
            const int32_t result = item.id == InmateEdit ? edit_inmate(world, &item) : CheatPeopleApplyRule(&item);
            if (result < 0) return -1;
            if (result) ++affected;
        }
    }
    return affected;
}

int32_t CheatPersonnel(const CheatRequest *request) {
    if (!request) return -1;
    Byte *world = current_world();
    if (!world) return -1;
    if (request->mode == CheatRead) {
        if (request->id == StaffNeeds || request->id == PrisonerNeeds) {
            const NeedPolicy *policy = &CheatPersonnelState.group[request->id == StaffNeeds];
            if (!same_world(world)) return 0;
            const double remaining = policy->until - GET(double, world, 0x80);
            if (request->kind == 1) {
                if (policy->hold_all) return -2;
                if (remaining <= 0.0) return 0;
                if (!(remaining <= HoursLimit*60.0)) return -2;
                const int32_t minutes = (int32_t)remaining;
                return minutes + (remaining > minutes);
            }
            return policy->hold_all || remaining > 0.0;
        }
        if (request->id == FreezeNeed) {
            /* A legacy group mask is separate from current per-person policies.
               Flags 4 and 5 address just the prisoner or staff mask. */
            if(!request->kind && (request->flags==4 || request->flags==5)) {
                uint64_t mask=same_world(world)?CheatPersonnelState.group[request->flags&1].kinds:0;
                int32_t count=0;
                while(mask) { mask &= mask - 1; ++count; }
                return count;
            }
            if (!request->kind && request->flags == 2) {
                int32_t count = 0;
                if (same_world(world)) for (uint32_t group = 0; group < 2; ++group) {
                    uint64_t mask = CheatPersonnelState.group[group].kinds;
                    while (mask) { mask &= mask - 1; ++count; }
                }
                return count;
            }
            if (request->kind == 0 || request->kind >= NeedLimit || request->kind >= (uint32_t)NeedDefinitionCount || request->flags > 1) return -1;
            return same_world(world) && (CheatPersonnelState.group[request->flags].kinds & (UINT64_C(1) << request->kind)) != 0;
        }
    }
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    if (current_world() != world) return -1;
    if (request->id == Hire) return hire_staff(world, request);
    if (request->id == Intake) return receive_inmates(world, request);
    if (request->id == InmateEdit) return edit_inmate(world, request);
    if (request->id == Grade) return grade_course(world, request);
    if (request->id == StaffNeeds || request->id == PrisonerNeeds) {
        if (request->hours > HoursLimit || request->flags > 1) return -1;
        const bool staff = request->id == StaffNeeds;
        if (request->mode == CheatPreview) return visit_actors(world, 0, staff, 0);
        if (request->mode != CheatApply && request->mode != CheatDisable) return -1;
        bind_world(world);
        NeedPolicy *policy = &CheatPersonnelState.group[staff];
        if (request->mode == CheatDisable) { policy->hold_all = false; policy->until = 0.0; return 0; }
        policy->hold_all = (request->flags & 1u) != 0;
        policy->until = request->hours ? GET(double, world, 0x80) + (double)request->hours * 60.0 : 0.0;
        return visit_actors(world, 0, staff, UINT64_MAX);
    }
    if (request->id == FreezeNeed) {
        if(request->mode==CheatDisable && !request->kind && (request->flags==4 || request->flags==5)) {
            if(!same_world(world)) return -1;
            CheatPersonnelState.group[request->flags&1].kinds=0;
            return 0;
        }
        if (request->flags > 3 || NeedDefinitionCount <= 1) return -1;
        const bool staff = (request->flags & 1) != 0;
        const bool multi = request->flags >= 2;
        if (!multi && (!request->kind || request->kind >= NeedLimit)) return -1;
        const uint64_t mask = multi ? request->target : UINT64_C(1) << request->kind;
        uint64_t valid = UINT64_MAX - 1;
        if (NeedDefinitionCount < NeedLimit) valid = (UINT64_C(1) << NeedDefinitionCount) - 2;
        if (multi) valid &= staff ? UINT64_C(0x1ff000000) : UINT64_C(0x4ffffe);
        if (!mask || (mask & ~valid)) return -1;
        if (request->mode != CheatEnable && request->mode != CheatDisable) return -1;
        bind_world(world);
        if (request->mode == CheatDisable) { CheatPersonnelState.group[staff].kinds &= ~mask; return 0; }
        CheatPersonnelState.group[staff].kinds |= mask;
        visit_actors(world, 0, staff, mask);
        return 1;
    }
    return -1;
}


#include "persist_fields.h"
void BindPersonnelSettings(Byte *world) {
    if (!world || CheatPersonnelState.epoch != CheatPeopleEpoch || CheatPersonnelState.world != world || CheatPersonnelState.tiles) return;
    if (CheatPeopleState && PeopleState.world==world && PeopleState.policy_count) {
        const int32_t count=GET(int32_t,world,0x44b4);
        if(count<0||count>1048576)return;
        /* Loaded records are compact. Only the completed native table determines
           the indexed allocation, never an untrusted saved slot number. */
        PersonNeedPolicy *next=count?PeopleAllocate((size_t)count*sizeof(*next)):0;
        if(count&&!next)return;
        for(uint32_t k=0;k<(uint32_t)count;++k)next[k]=(PersonNeedPolicy){0};
        uint32_t kept=0;
        for(uint32_t k=0;k<PeopleState.capacity;++k){
            PersonNeedPolicy p=PeopleState.policies[k];const uint32_t slot=(uint32_t)(p.handle>>32);
            if(p.reserved&&slot<(uint32_t)count&&!next[slot].reserved&&people_resolve(world,p.handle,2)){
                next[slot]=p;++kept;
            }else if(p.until)PeopleFree(p.until);
        }
        PeopleFree(PeopleState.policies);PeopleState.policies=next;PeopleState.capacity=(uint32_t)count;PeopleState.policy_count=kept;
    }
    CheatPersonnelState.tiles=GET(const Byte *,world,0x48e8);
    CheatPersonnelState.since=GET(double,world,0x80);
    if (CheatPeopleState && PeopleState.world==world) {PeopleState.tiles=CheatPersonnelState.tiles;PeopleState.clock=CheatPersonnelState.since;}

}
void SavePersonnelSettings(Byte *world, void *root) {
    pf_save(root,'N',0,0,1);
    const bool pending=world&&CheatPersonnelState.world==world&&CheatPersonnelState.epoch==CheatPeopleEpoch&&!CheatPersonnelState.tiles;
    const bool active=pending||same_world(world);
    for(uint32_t g=0;g<2;++g){
        const NeedPolicy *p=&CheatPersonnelState.group[g];
        pf_save64(root,'N',g+1,0,active?p->kinds:0);
        pf_saved(root,'N',g+1,2,active&&(pending||p->until>GET(double,world,0x80))?p->until:0);
        pf_save(root,'N',g+1,4,active&&p->hold_all);
    }
    uint32_t n=0;
    const bool people_pending=pending&&CheatPeopleState&&PeopleState.world==world&&PeopleState.epoch==CheatPeopleEpoch&&!PeopleState.tiles;
    if(people_pending||people_same_world(world))for(uint32_t i=0;i<PeopleState.capacity;++i){
        const PersonNeedPolicy *p=&PeopleState.policies[i];
        if(p->reserved!=1||(!people_pending&&!people_resolve(world,p->handle,2)))continue;
        const uint64_t sat=people_pending?p->satisfied:active_person_satisfied(p,GET(double,world,0x80));
        if(!p->frozen&&!sat)continue;
        const uint32_t row=++n+2;
        pf_save64(root,'N',row,0,p->handle);pf_save64(root,'N',row,2,p->frozen);
        pf_save64(root,'N',row,4,sat);pf_save64(root,'N',row,6,p->held&sat);
        for(uint32_t k=0;k<64;++k)if((sat&~p->held)&(UINT64_C(1)<<k))pf_saved(root,'N',row,8+2*k,p->until[k]);
    }
    pf_save(root,'N',0,1,n);
}
void LoadPersonnelSettings(Byte *world, void *root) {
    /* Reset first even for old saves. Selection snapshots and one-shot work are never persisted. */
    CheatPersonnelState.world=0;
    if(world) {bind_world(world);if(CheatPeopleState)PeopleState.epoch=~CheatPeopleEpoch;people_bind(world);}
    if(!world||pf_load(root,'N',0,0,0)!=1)return;
    for(uint32_t g=0;g<2;++g){
        NeedPolicy *p=&CheatPersonnelState.group[g];
        p->kinds=pf_load64(root,'N',g+1,0,0)&~UINT64_C(1);
        p->until=pf_loadd(root,'N',g+1,2);
        if(!(p->until>0&&p->until<1.0e10))p->until=0;
        p->hold_all=pf_load(root,'N',g+1,4,0)==1;
    }
    const uint32_t n=pf_load(root,'N',0,1,0);
    uint32_t valid=0;
    /* A count or high slot alone cannot force a large allocation: preflight
       actual, bounded records and allocate the compact pending array once. */
    if(CheatPeopleState&&n<=1048576){
        for(uint32_t i=0;i<n;++i){
            const uint32_t row=i+3;const uint64_t h=pf_load64(root,'N',row,0,UINT64_MAX);
            if((uint32_t)(h>>32)<1048576&&(uint32_t)h!=UINT32_MAX&&
               (pf_load64(root,'N',row,2,0)||pf_load64(root,'N',row,4,0)))++valid;
        }
        if(valid){PeopleState.policies=PeopleAllocate((size_t)valid*sizeof(*PeopleState.policies));if(PeopleState.policies)PeopleState.capacity=valid;}
        for(uint32_t i=0;PeopleState.policies&&i<n;++i){
            const uint32_t row=i+3;const uint64_t h=pf_load64(root,'N',row,0,UINT64_MAX);
            if((uint32_t)(h>>32)>=1048576||(uint32_t)h==UINT32_MAX)continue;
            const uint64_t frozen=pf_load64(root,'N',row,2,0),sat=pf_load64(root,'N',row,4,0);
            if(!frozen&&!sat)continue;
            PersonNeedPolicy p={.handle=h,.frozen=frozen,.satisfied=sat,.held=pf_load64(root,'N',row,6,0)&sat,.reserved=1};
            if(p.satisfied&~p.held){
                p.until=PeopleAllocate(64*sizeof(double));
                if(!p.until){p.satisfied&=p.held;}else for(uint32_t k=0;k<64;++k){
                    p.until[k]=pf_loadd(root,'N',row,8+2*k);
                    if(!(p.held&(UINT64_C(1)<<k))&&!(p.until[k]>0&&p.until[k]<1.0e10))p.satisfied&=~(UINT64_C(1)<<k);
                }
            }
            PeopleState.policies[PeopleState.policy_count++]=p;
        }
        /* Allocation can leave no holes; all scanned valid rows were appended. */
        PeopleState.capacity=PeopleState.policy_count;
    }
    CheatPersonnelState.tiles=0;if(CheatPeopleState)PeopleState.tiles=0;
}
