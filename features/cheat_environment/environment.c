#include <stdbool.h>
#include <stdint.h>
#include "../cheat_area/batch.h"

typedef uint8_t Byte;
typedef struct { uint64_t handle; uint32_t prior, placed; } DoorOverride;
enum { DoorLimit = 4096 };
typedef struct {
    Byte *world;
    const Byte *tiles;
    double clock;
    uint32_t door_count;
    bool reveal, pause_events, hold_weather, highlight;
    DoorOverride *doors;
} EnvironmentState;

_Static_assert(sizeof(EnvironmentState) == 40, "environment state size");

extern Byte *const Game;
extern const Byte *const Viewport;
extern void *const Font;
extern EnvironmentState CheatEnvironmentState;
extern void RefreshVisibility(Byte *world);
extern bool IsDoorKind(uint32_t kind);
extern Byte *ResolveObject(Byte *world, const uint64_t *handle);
extern bool DoorAction(Byte *context, int32_t action, const uint64_t *handle);
extern void *AllocateNative(uint64_t bytes);
extern void ReserveEventSlots(Byte *list, uint32_t capacity);
extern Byte *CreateNativeEvent(Byte *events, uint32_t index);
extern void StartNativeEvent(Byte *event);
extern void OnWeatherChanged(Byte *weather_link, uint32_t old, uint32_t next);
extern int32_t ScheduledActivity(const Byte *timetable, uint32_t hour);
extern void WaitForPrisonUpdate(Byte *game);
extern uintptr_t SavePrison(Byte *game, const void *path, bool backup, bool options);

#define READ(type, base, offset) (*(type const *)((base) + (offset)))
#define WRITE(type, base, offset) (*(type *)((base) + (offset)))

static EnvironmentState *synchronize(Byte *world) {
    EnvironmentState *state = &CheatEnvironmentState;
    const Byte *tiles = READ(Byte *, world, 0x48e8);
    const double now = READ(double, world, 0x80);
    if (state->world != world || state->tiles != tiles || now < state->clock) {
        state->world = world;
        state->tiles = tiles;
        state->door_count = 0;
        state->reveal = state->pause_events = state->hold_weather = state->highlight = false;
    }
    state->clock = now;
    return state;
}

static int32_t reveal(Byte *world, EnvironmentState *state, uint32_t mode) {
    if (mode == CheatRead) return state->reveal;
    if (mode == CheatPreview) return 1;
    if (mode > CheatDisable) return -1;
    state->reveal = mode != CheatDisable;
    RefreshVisibility(world);
    return 1;
}

static const Byte *contraband_location(Byte *world, const Byte *tracker) {
    const uint32_t state = READ(uint32_t, tracker, 0x34);
    if (state > 1) return 0;
    const Byte *stash = READ(float, tracker, 0x4c) >= 1.0f ? ResolveObject(world, (const uint64_t *)(tracker + 0x44)) : 0;
    if (stash && !stash[0x6c]) return stash;
    const Byte *carrier = READ(float, tracker, 0x40) >= 1.0f ? ResolveObject(world, (const uint64_t *)(tracker + 0x38)) : 0;
    return carrier && !carrier[0x6c] ? carrier : 0;
}

uint32_t CheatDrawContraband(const Byte *map_tool) {
    Byte *world = Game ? READ(Byte *, Game, 0x198) : 0;
    const EnvironmentState *state = &CheatEnvironmentState;
    if (!world || !map_tool || !state->highlight || state->world != world || state->tiles != READ(Byte *, world, 0x48e8) ||
        READ(double, world, 0x80) < state->clock || !Font || !Viewport) return 0;
    if (Game[0x3b80]) WaitForPrisonUpdate(Game);
    if (READ(Byte *, Game, 0x198) != world || !state->highlight || state->tiles != READ(Byte *, world, 0x48e8)) return 0;
    const float scale = READ(float, map_tool, 0x2c);
    const float width = (float)READ(int32_t, Viewport, 0x20), height = (float)READ(int32_t, Viewport, 0x24);
    const float cx = READ(float, map_tool, 0x24), cy = READ(float, map_tool, 0x28);
    if (!(scale > 0.0f && scale < 100.0f && width > 0.0f && height > 0.0f && cx == cx && cy == cy)) return 0;
    const float origin_x = width * 0.5f - cx / scale, origin_y = height * 0.5f - cy / scale;
    const Byte *const *trackers = READ(const Byte **, world, 0x2248);
    const uint32_t count = READ(uint32_t, world, 0x2254);
    if (!trackers || count > 1000000) return 0;
    typedef void (*DrawQuad)(void *, float, float, float, float, const uint32_t *, const uint32_t *,
                             const uint32_t *, const uint32_t *);
    DrawQuad draw = (DrawQuad)(*(const uintptr_t *const *)Font)[0xa8 / 8];
    const uint32_t outline = 0xff222222, center = 0xff28bdf2;
    uint32_t marked = 0;
    for (uint32_t i = 0; i < count; ++i) {
        const Byte *location = trackers[i] ? contraband_location(world, trackers[i]) : 0;
        if (!location) continue;
        const float x = origin_x + READ(float, location, 0x48) / scale;
        const float y = origin_y + READ(float, location, 0x4c) / scale;
        if (!(x >= 5.0f && x <= width - 5.0f && y >= 5.0f && y <= height - 5.0f)) continue;
        draw(Font, x - 5.0f, y - 5.0f, 10.0f, 10.0f, &outline, &outline, &outline, &outline);
        draw(Font, x - 3.0f, y - 3.0f, 6.0f, 6.0f, &center, &center, &center, &center);
        ++marked;
    }
    return marked;
}

static bool eligible(const Byte *door, const CheatRequest *request, uint32_t scope) {
    if (!door || door[0x6c] || door[0x70] || door[0x1e8] != 1 || !IsDoorKind(READ(uint32_t, door, 0x40))) return false;
    const uint64_t handle = READ(uint64_t, door, 0x38);
    return CheatValidTarget(handle) && CheatPlacedWithin(request, scope, handle, door);
}

static uint32_t restore_doors(Byte *world, EnvironmentState *state) {
    uint32_t restored = 0;
    for (uint32_t i = 0; i < state->door_count; ++i) {
        const DoorOverride *entry = &state->doors[i];
        Byte *door = ResolveObject(world, &entry->handle);
        const uint32_t command = 15 + (entry->prior ? entry->prior : entry->placed);
        if (door && READ(uint32_t, door, 0x27c) == entry->placed &&
            DoorAction(Game + 0xc68, (int32_t)command, &entry->handle) &&
            READ(uint32_t, door, 0x27c) == entry->prior) ++restored;
    }
    state->door_count = 0;
    return restored;
}

uintptr_t CheatSavePrison(Byte *game, const void *path, bool backup, bool options) {
    EnvironmentState *state = &CheatEnvironmentState;
    Byte *world = READ(Byte *, game, 0x198);
    if (!state->door_count || !world || world != state->world || READ(Byte *, world, 0x48e8) != state->tiles)
        return SavePrison(game, path, backup, options);

    if (game[0x3b80]) WaitForPrisonUpdate(game);
    for (uint32_t i = 0; i < state->door_count; ++i) {
        DoorOverride *entry = &state->doors[i];
        Byte *door = ResolveObject(world, &entry->handle);
        if (door && READ(uint32_t, door, 0x27c) == entry->placed) {
            WRITE(uint32_t, door, 0x27c) = entry->prior;
            entry->placed |= UINT32_C(0x80000000);
        }
    }
    const uintptr_t result = SavePrison(game, path, backup, options);
    if (READ(Byte *, game, 0x198) == world && READ(Byte *, world, 0x48e8) == state->tiles) {
        for (uint32_t i = 0; i < state->door_count; ++i) {
            DoorOverride *entry = &state->doors[i];
            if (!(entry->placed & UINT32_C(0x80000000))) continue;
            entry->placed &= UINT32_C(0x7fffffff);
            Byte *door = ResolveObject(world, &entry->handle);
            if (door && READ(uint32_t, door, 0x27c) == entry->prior) WRITE(uint32_t, door, 0x27c) = entry->placed;
        }
    }
    return result;
}

static uint32_t restored_mode(const EnvironmentState *state, uint64_t handle, uint32_t mode) {
    for (uint32_t i = 0; i < state->door_count; ++i) {
        const DoorOverride *entry = &state->doors[i];
        if (entry->handle == handle && entry->placed == mode) return entry->prior;
    }
    return mode;
}

/* A partial restore removes only selected overrides. Unselected doors retain
   their temporary mode and original-mode receipt for a later restore. */
static uint32_t restore_selected_doors(Byte *world, EnvironmentState *state, const CheatRequest *request) {
    const uint32_t scope = CheatValidTarget(request->target) ? CheatPoint : CheatRectangle;
    uint32_t restored = 0, kept = 0;
    for (uint32_t i = 0; i < state->door_count; ++i) {
        const DoorOverride entry = state->doors[i];
        Byte *door = ResolveObject(world, &entry.handle);
        if (!door || !eligible(door, request, scope)) {
            state->doors[kept++] = entry;
            continue;
        }
        const uint32_t command = 15 + (entry.prior ? entry.prior : entry.placed);
        if (READ(uint32_t, door, 0x27c) == entry.placed) {
            if (DoorAction(Game + 0xc68, (int32_t)command, &entry.handle) &&
                READ(uint32_t, door, 0x27c) == entry.prior) ++restored;
            else state->doors[kept++] = entry;
        }
    }
    state->door_count = kept;
    return restored;
}

static bool door_operation_ready(const EnvironmentState *state, const Byte *door, uint32_t operation) {
    const uint32_t mode = READ(uint32_t, door, 0x27c);
    if (mode > 2) return false;
    if (operation <= 2) return mode != operation;
    const int32_t movement = READ(int32_t, door, 0x238);
    const float opened = READ(float, door, 0x274);
    if (!(opened >= 0.0f && opened <= 1.0f)) return false;
    if (operation == 3) return mode != 2 && (opened > 0.0f || movement == 1);
    if (operation == 4) return mode != 1 && (opened < 1.0f || movement == -1);
    (void)state;
    return false;
}

static bool one_shot_door(Byte *door, uint32_t operation) {
    const uint32_t mode = READ(uint32_t, door, 0x27c);
    if (operation == 4) {
        const uint64_t handle = READ(uint64_t, door, 0x38);
        const float before = READ(float, door, 0x274);
        if (!DoorAction(Game + 0xc68, 14, &handle)) return false;
        return READ(uint32_t, door, 0x27c) == mode &&
            (READ(int32_t, door, 0x238) == 1 || READ(float, door, 0x274) > before);
    }
    /* Native Door::Update closes an open door when its short open timer
       expires. The persistent LockShut/LockOpen mode is never rewritten. */
    const Byte *vtable = READ(const Byte *, door, 0);
    typedef void (*DoorUpdate)(Byte *, float);
    DoorUpdate update = vtable ? READ(DoorUpdate, vtable, 0x18) : 0;
    if (!update) return false;
    const float previous = READ(float, door, 0x23c);
    /* Zero is the native inactive-timer sentinel, not an expiry transition.
       A tiny positive timer and matching elapsed time take the actual native
       occupancy check and BeginClose path without changing persistent mode. */
    const float elapsed = 0.000001f;
    WRITE(float, door, 0x23c) = elapsed;
    update(door, elapsed);
    if (READ(uint32_t, door, 0x27c) == mode &&
        (READ(int32_t, door, 0x238) == -1 || READ(float, door, 0x274) <= 0.0f)) return true;
    WRITE(float, door, 0x23c) = previous;
    return false;
}

static int32_t control_doors(Byte *world, EnvironmentState *state, const CheatRequest *request,
                             uint32_t scope, CheatBatchResult *result) {
    if (request->mode == CheatRead) {
        if (request->kind >= 3) return 0;
        uint32_t active = 0;
        for (uint32_t i = 0; i < state->door_count; ++i) {
            const DoorOverride *entry = &state->doors[i];
            if (request->kind && request->kind != entry->placed) continue;
            if (request->left >= 0) {
                Byte *door = ResolveObject(world, &entry->handle);
                if (!eligible(door, request, CheatValidTarget(request->target) ? CheatPoint : CheatRectangle)) continue;
            }
            ++active;
        }
        return (int32_t)active;
    }
    if (request->mode == CheatDisable) {
        if (request->left == -1 && request->top == -1 && request->right == -1 && request->bottom == -1)
            return (int32_t)restore_doors(world, state);
        if (request->left < 0 || request->top < 0 || request->right < request->left || request->bottom < request->top ||
            request->right >= READ(int32_t, world, 0x60) || request->bottom >= READ(int32_t, world, 0x64)) return -1;
        return (int32_t)restore_selected_doors(world, state, request);
    }
    if (request->mode > CheatEnable || request->kind < 1 || request->kind > 4 || request->left < 0 ||
        request->top < 0 || request->right < request->left || request->bottom < request->top ||
        request->right >= READ(int32_t, world, 0x60) || request->bottom >= READ(int32_t, world, 0x64)) return -1;
    const int32_t count = READ(int32_t, world, 0x44b4);
    Byte *const *objects = READ(Byte **, world, 0x44b8);
    const Byte *present = READ(Byte *, world, 0x44c0);
    if (!objects || !present || count <= 0) return 0;
    if (request->mode != CheatPreview && request->kind <= 2 && !state->doors)
        state->doors = AllocateNative(DoorLimit * sizeof(*state->doors));
    if (request->mode != CheatPreview && request->kind <= 2 && !state->doors) return -1;
    uint32_t matches = 0;
    for (int32_t i = 0; i < count; ++i) {
        Byte *door = present[i] ? objects[i] : 0;
        if (!eligible(door, request, scope)) continue;
        if (!door_operation_ready(state, door, request->kind)) { if (result) ++result->skipped; continue; }
        const uint64_t handle = READ(uint64_t, door, 0x38);
        uint32_t slot = state->door_count;
        if (request->kind <= 2) {
            for (uint32_t n = 0; n < state->door_count; ++n) if (state->doors[n].handle == handle) { slot = n; break; }
            if (slot == DoorLimit) { if (result) ++result->skipped; continue; }
        }
        bool changed = request->mode == CheatPreview;
        if (!changed && request->kind >= 3) changed = one_shot_door(door, request->kind);
        else if (!changed) {
            const uint32_t prior = restored_mode(state, handle, READ(uint32_t, door, 0x27c));
            if (DoorAction(Game + 0xc68, 15 + (int32_t)request->kind, &handle) &&
                READ(uint32_t, door, 0x27c) == request->kind) {
                state->doors[slot] = (DoorOverride){handle, prior, request->kind};
                if (slot == state->door_count) ++state->door_count;
                changed = true;
            }
        }
        if (changed) { ++matches; if (result) CheatBatchRecord(result, handle, 0); }
        else if (result) ++result->skipped;
        if (scope == CheatPoint) break;
    }
    return (int32_t)matches;
}

static uint32_t event_count(Byte *events) {
    const uint32_t count = READ(uint32_t, events, 0x54);
    return count <= 512 && READ(Byte *, events, 0x58) ? count : 0;
}

const char *CheatEventName(uint32_t option) {
    const Byte *world = Game ? READ(Byte *, Game, 0x198) : 0;
    if (!world || Game[0xe4f]) return 0;
    Byte *events = (Byte *)world + 0x2d28;
    if (!option || option > event_count(events)) return 0;
    const Byte *name = READ(Byte *, events, 0x58) + (option - 1) * 0xc8 + 0x20;
    const uint64_t size = READ(uint64_t, name, 0x10);
    if (!size || size > 96) return 0;
    return READ(uint64_t, name, 0x18) < 16 ? (const char *)name : READ(const char *, name, 0);
}

static int32_t events_action(Byte *world, EnvironmentState *state, const CheatRequest *request) {
    Byte *events = world + 0x2d28;
    if (request->mode == CheatRead) return request->kind ? (int32_t)event_count(events) : state->pause_events;
    if (request->mode == CheatEnable || request->mode == CheatDisable) {
        state->pause_events = request->mode == CheatEnable;
        return 1;
    }
    if (request->mode > CheatPreview || !request->kind || request->kind > event_count(events)) return -1;
    const uint32_t index = request->kind - 1;
    const int32_t count = READ(int32_t, events, 0x8c);
    if (count < 0 || count >= 1024) return -1;
    Byte *const *active = READ(Byte **, events, 0x80);
    if (count && !active) return -1;
    for (int32_t i = 0; i < count; ++i) {
        if (active[i] && READ(uint32_t, active[i], 0) == index) return 0;
    }
    if (request->mode == CheatPreview) return 1;
    const uint32_t capacity = READ(uint32_t, events, 0x88);
    if (capacity <= (uint32_t)count) ReserveEventSlots(events + 0x80, count + 1 < 10 ? 10 : 2 * (count + 1));
    Byte **slots = READ(Byte **, events, 0x80);
    if (!slots || READ(uint32_t, events, 0x88) <= (uint32_t)count) return -1;
    Byte *event = CreateNativeEvent(events, index);
    if (!event) return -1;
    StartNativeEvent(event);
    slots[count] = event;
    WRITE(int32_t, events, 0x8c) = count + 1;
    events[0x90] = 1;
    return 1;
}

static int32_t change_weather(Byte *world, EnvironmentState *state, const CheatRequest *request) {
    if (request->mode == CheatRead) return state->hold_weather;
    if (request->mode == CheatDisable) {
        state->hold_weather = false;
        return 1;
    }
    Byte *weather = READ(Byte *, world, 0x3598);
    if (!weather || READ(uint32_t, world, 0x4638) < 1 || request->kind > 9 || request->flags > 1) return -1;
    if (request->mode == CheatPreview) return 1;
    if (request->mode != CheatEnable && request->mode != CheatApply) return -1;
    if (!request->kind) {
        state->hold_weather = true;
        return 1;
    }
    void **methods = READ(void **, weather, 0);
    const uint32_t prior = ((uint32_t (*)(Byte *))methods[8])(weather);
    const uint32_t next = request->kind - 1;
    if (!((bool (*)(Byte *, uint32_t))methods[18])(weather, next)) return -1;
    OnWeatherChanged(world + 0x3598, prior, next);
    state->hold_weather = request->flags != 0;
    return 1;
}

static bool same_regime_activity(uint32_t kind, int32_t activity) {
    if (kind == 1) return activity == 2 || activity == 9;  // Eat and Eat/Lockup
    return activity == (kind == 2 ? 1 : 8);
}

static int32_t jump_time(Byte *world, const CheatRequest *request) {
    if (request->kind > 3 || request->mode > CheatPreview) return -1;
    const double old = READ(double, world, 0x80);
    if (!(old >= 0.0 && old < 1.0e10)) return -1;
    double desired;
    if (!request->kind) {
        if (request->amount >= 1440) return -1;
        const uint64_t day = (uint64_t)(old / 1440.0);
        desired = (double)(day * 1440 + request->amount);
        if (desired <= old) desired += 1440.0;
    } else {
        const Byte *const *schedule = READ(const Byte **, world, 0x5e8);
        if (!schedule || READ(uint32_t, world, 0x5f4) < 3 || !schedule[2]) return -1;
        const uint64_t hour = (uint64_t)(old / 60.0);
        bool match = false;
        bool was_active = same_regime_activity(request->kind, ScheduledActivity(schedule[2], (uint32_t)(hour % 24)));
        uint32_t step = 1;
        for (; step <= 24; ++step) {
            const int32_t activity = ScheduledActivity(schedule[2], (uint32_t)((hour + step) % 24));
            const bool active = same_regime_activity(request->kind, activity);
            match = active && !was_active;
            if (match) break;
            was_active = active;
        }
        if (!match) return 0;
        desired = (double)((hour + step) * 60);
    }
    if (request->mode == CheatApply) WRITE(double, world, 0x80) = desired;
    return 1;
}

int32_t CheatEnvironment(const CheatRequest *request) {
    Byte *world = Game ? READ(Byte *, Game, 0x198) : 0;
    if (!world) return -1;
    EnvironmentState *state = synchronize(world);
    switch (request->id) {
    case 20: return reveal(world, state, request->mode);
    case 21:
        if (request->mode == CheatRead) return state->highlight;
        if (request->mode > CheatDisable) return -1;
        if (request->mode != CheatPreview) state->highlight = request->mode != CheatDisable;
        return 1;
    case 22: return control_doors(world, state, request, 0, 0);
    case 23: return change_weather(world, state, request);
    case 24: return events_action(world, state, request);
    case 25: return jump_time(world, request);
    default: return -1;
    }
}

bool CheatBatchEnvironment(const CheatRequest *request, uint32_t scope, CheatBatchResult *result) {
    Byte *world = Game ? READ(Byte *, Game, 0x198) : 0;
    return world && request && result && request->id == 22 &&
        control_doors(world, synchronize(world), request, scope, result) >= 0;
}

#include "../cheat_personnel/persist_fields.h"
void BindEnvironmentSettings(Byte *world){
    EnvironmentState *s=&CheatEnvironmentState;if(s->world!=world||s->tiles)return;
    s->tiles=READ(const Byte *,world,0x48e8);s->clock=READ(double,world,0x80);
    uint32_t kept=0;
    for(uint32_t i=0;i<s->door_count;++i){
        const DoorOverride p=s->doors[i];Byte *door=ResolveObject(world,&p.handle);
        if(!door||door[0x6c]||door[0x70]||!IsDoorKind(READ(uint32_t,door,0x40)))continue;
        const uint32_t actual=READ(uint32_t,door,0x27c);
        if(actual!=p.prior&&actual!=p.placed)continue;
        WRITE(uint32_t,door,0x27c)=p.placed;s->doors[kept++]=p;
    }
    s->door_count=kept;if(s->reveal)RefreshVisibility(world);
}
void SaveEnvironmentSettings(Byte *world,void *root){
    const EnvironmentState *s=&CheatEnvironmentState;const bool pending=world&&s->world==world&&!s->tiles;
    const bool valid=pending||(world&&s->world==world&&s->tiles==READ(const Byte *,world,0x48e8));
    pf_save(root,'E',0,0,1);pf_save(root,'E',0,1,valid&&s->reveal);pf_save(root,'E',0,2,valid&&s->pause_events);
    pf_save(root,'E',0,3,valid&&s->hold_weather);pf_save(root,'E',0,4,valid&&s->highlight);
    uint32_t n=0;
    if(valid)for(uint32_t i=0;i<s->door_count;++i){
        const DoorOverride p=s->doors[i];const Byte *door=pending?0:ResolveObject(world,&p.handle);const uint32_t placed=p.placed&0x7fffffff;
        if(!pending&&(!door||door[0x6c]||door[0x70]||!IsDoorKind(READ(uint32_t,door,0x40))))continue;
        const uint32_t actual=pending?placed:READ(uint32_t,door,0x27c);
        /* CheatSavePrison temporarily writes the original mode before native serialization. */
        if(actual!=placed&&(!(p.placed&0x80000000)||actual!=p.prior))continue;
        pf_save64(root,'E',++n,0,p.handle);pf_save(root,'E',n,2,p.prior);pf_save(root,'E',n,3,placed);
    }
    pf_save(root,'E',0,5,n);
}
void LoadEnvironmentSettings(Byte *world,void *root){
    EnvironmentState *s=&CheatEnvironmentState;
    s->world=world;s->tiles=0;s->clock=0;s->door_count=0;s->reveal=s->pause_events=s->hold_weather=s->highlight=false;
    if(!world||pf_load(root,'E',0,0,0)!=1)return;
    s->reveal=pf_load(root,'E',0,1,0)==1;s->pause_events=pf_load(root,'E',0,2,0)==1;
    s->hold_weather=pf_load(root,'E',0,3,0)==1;s->highlight=pf_load(root,'E',0,4,0)==1;
    const uint32_t n=pf_load(root,'E',0,5,0);if(n>DoorLimit)return;
    if(n&&!s->doors)s->doors=AllocateNative(DoorLimit*sizeof(*s->doors));if(n&&!s->doors)return;
    for(uint32_t i=1;i<=n;++i){DoorOverride p={pf_load64(root,'E',i,0,UINT64_MAX),pf_load(root,'E',i,2,3),pf_load(root,'E',i,3,0)};
        if((uint32_t)p.handle==UINT32_MAX||(uint32_t)(p.handle>>32)>=1048576||p.prior>2||p.placed<1||p.placed>2)continue;
        s->doors[s->door_count++]=p;
    }
}
