#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "../cheat_area/batch.h"

typedef uint8_t Byte;
typedef struct { uint64_t handle; uint32_t prior, placed; } DoorOverride;
enum { InlineHeatZones = 32, MaxSavedHeatZones = 1u << 20 };
typedef struct { int32_t x0,y0,x1,y1; uint32_t temperature; } HeatZone;
typedef struct { uint64_t permitted_target; uint32_t uid; uint8_t difference; } InmateRule;
typedef struct { uint32_t uid, service; } ServiceRoom;
typedef struct { Byte *event; uint32_t token, definition, type; } EventChoice;
typedef struct {
    uint32_t hot, freeze, distance, pressure, boiler;
    float cold_limit, hot_limit, hot_limit_squared;
    uint32_t zone_guard, zone_count;
    HeatZone zones[InlineHeatZones];
    uint32_t keep_meals, clean_trays, hunger_rate, unlimited_meals, remote_meals;
    float laundry_multiplier;
    uint32_t fresh_clothes,remote_clothes;
    InmateRule *inmates;
    uint32_t inmate_capacity, inmate_default;
    float ironing_multiplier;
    ServiceRoom *rooms;
    uint32_t room_capacity, room_exceptions[2];
    EventChoice *choices;
    uint32_t choice_count,choice_capacity,last_token;
    HeatZone *zone_storage;
    uint32_t zone_capacity;
} WaterRules;
_Static_assert(offsetof(WaterRules,unlimited_meals)==692,"serving donor policy");
_Static_assert(offsetof(WaterRules,laundry_multiplier)==700,"laundry timer multiplier");
_Static_assert(offsetof(WaterRules,ironing_multiplier)==728,"ironing timer multiplier");
enum { DoorLimit = 4096 };
typedef struct {
    Byte *world;
    const Byte *tiles;
    double clock;
    uint32_t door_count;
    bool reveal, pause_events, hold_weather, highlight;
    DoorOverride *doors;
    uint32_t temperature_plus_one;
    float custom_speed, prior_speed;
    uint32_t day_minutes;
    float prior_warp;
    uint32_t visual_light;
    WaterRules *water;
    double until_minute;
} EnvironmentState;

_Static_assert(sizeof(EnvironmentState) == 80 && offsetof(EnvironmentState,until_minute)==72, "environment state size");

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
extern const Byte WeatherOnTheFlyTable[], WeatherForecastTable[];
extern float StockWeatherTemperature(Byte *weather, double time);
extern float StockForecastTemperature(Byte *weather, double time);
extern uint32_t *StockLightColor(uint32_t *result, float minutes);
extern const uint32_t StockDayColor, StockNightColor;
extern bool StockHotDemand(Byte *water, int32_t x, int32_t y, float demand);
extern void StockWaterEdge(Byte *water, int32_t x, int32_t y, int32_t nx, int32_t ny, float pressure, bool hot, bool forced);
extern void StockPipeFreeze(Byte *water, float probability);
extern uint16_t StockTileTemperature(Byte *map, int32_t x, int32_t y);
extern void StockHeatCommit(Byte *map, Byte *snapshot);
extern void StockFinishEvent(Byte *event);
extern void FreeEventAllocation(void *allocation);
extern bool StockEndBlackout(void);
extern void StockThawPipes(Byte *water);
extern Byte *StockFindTableTray(Byte *table);
extern Byte *CreateKitchenObject(uint32_t type);
extern void RegisterKitchenObject(Byte *world,Byte *object,int32_t slot);
extern bool PutKitchenObject(Byte *table,const uint64_t *handle,int32_t slot);
extern void RemoveKitchenObject(Byte *world,const uint64_t *handle);
extern int32_t StockFoodReservation(Byte *jobs,Byte *stack);
extern void ChangeFoodQuantity(Byte *stack,int32_t change);
extern bool StockClearMeals(Byte *table);
extern int32_t StockPerishableKind(int32_t subtype);
extern float StockAdjustEatingNeed(Byte *needs, int32_t kind, float delta);
extern Byte *KitchenRoom(const Byte *object);
extern const Byte *KitchenDefinition(uint32_t kind);
extern Byte *KitchenSector(Byte *sectors,int32_t x,int32_t y);
typedef struct { Byte **items;int32_t capacity,count; } DiningRooms;
extern void AssignedDiningRooms(Byte *sector,DiningRooms *rooms,uint32_t room_kind);
extern bool StockIssueUniformsInSector(Byte *basket,Byte *sector);
extern void StockDispatchBasket(Byte *basket,int32_t x,int32_t y,bool outbound);

#define READ(type, base, offset) (*(type const *)((base) + (offset)))
#define WRITE(type, base, offset) (*(type *)((base) + (offset)))

static void water_limits(WaterRules *w) {
    w->cold_limit = 0.5f * ((float)w->pressure / 100.0f);
    w->hot_limit = 0.7f * ((float)w->pressure / 100.0f) * ((float)w->boiler / 100.0f);
    w->hot_limit_squared = w->hot_limit == 0.7f ? 0.49f : w->hot_limit * w->hot_limit;
}

static void lock_zones(WaterRules *w) {
    while (__atomic_exchange_n(&w->zone_guard, 1, __ATOMIC_ACQUIRE)) __builtin_ia32_pause();
}

static void unlock_zones(WaterRules *w) { __atomic_store_n(&w->zone_guard,0,__ATOMIC_RELEASE); }

static void reset_water(WaterRules *w) {
    if (!w) return;
    w->hot = w->freeze = w->distance = 0;
    w->pressure = w->boiler = 100;
    water_limits(w);
    lock_zones(w);
    if(w->zone_storage)FreeEventAllocation(w->zone_storage);
    w->zone_storage=0;w->zone_count=0;w->zone_capacity=InlineHeatZones;
    unlock_zones(w);
    w->keep_meals=w->clean_trays=0;
    w->hunger_rate=100;
    w->unlimited_meals=0;
    w->remote_meals=0;
    w->laundry_multiplier=w->ironing_multiplier=1;
    w->fresh_clothes=w->remote_clothes=0;
    if(w->inmates)FreeEventAllocation(w->inmates);
    w->inmates=0;w->inmate_capacity=w->inmate_default=0;
    if(w->rooms)FreeEventAllocation(w->rooms);
    w->rooms=0;w->room_capacity=w->room_exceptions[0]=w->room_exceptions[1]=0;
    if(w->choices)FreeEventAllocation(w->choices);
    w->choices=0;w->choice_count=w->choice_capacity=0;
}

static WaterRules *ensure_water(EnvironmentState *s) {
    if (!s->water) {
        WaterRules *w=AllocateNative(sizeof(*w));
        if(w){w->zone_storage=0;w->inmates=0;w->rooms=0;w->choices=0;w->last_token=1024;w->zone_guard=0;reset_water(w);s->water=w;}
    }
    return s->water;
}

static EnvironmentState *synchronize(Byte *world) {
    EnvironmentState *state = &CheatEnvironmentState;
    const Byte *tiles = READ(Byte *, world, 0x48e8);
    const double now = READ(double, world, 0x80);
    if (state->world != world || state->tiles != tiles || now < state->clock) {
        state->world = world;
        state->tiles = tiles;
        state->door_count = 0;
        state->reveal = state->pause_events = state->hold_weather = state->highlight = false;
        state->until_minute = 0;
        state->temperature_plus_one = state->day_minutes = state->visual_light = 0;
        state->custom_speed = state->prior_speed = state->prior_warp = 0;
        reset_water(state->water);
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
    if ((!state->door_count && !state->day_minutes && !state->custom_speed) || !world ||
        world != state->world || READ(Byte *, world, 0x48e8) != state->tiles)
        return SavePrison(game, path, backup, options);

    if (game[0x3b80]) WaitForPrisonUpdate(game);
    const bool restore_warp = state->day_minutes && READ(float, world, 0x8c) == 24.0f / state->day_minutes;
    const bool restore_speed = state->custom_speed && READ(float, world, 0x88) == state->custom_speed;
    if (restore_warp) WRITE(float, world, 0x8c) = state->prior_warp;
    if (restore_speed) WRITE(float, world, 0x88) = state->prior_speed;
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
        if (restore_warp && state->day_minutes && READ(float, world, 0x8c) == state->prior_warp)
            WRITE(float, world, 0x8c) = 24.0f / state->day_minutes;
        if (restore_speed && state->custom_speed && READ(float, world, 0x88) == state->prior_speed)
            WRITE(float, world, 0x88) = state->custom_speed;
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

static bool directly_finishable(uint32_t type) {
    // These event types either return completed in the stock update dispatcher
    // or have a verified expiry path (blackout, frozen pipes and timed heatwave).
    switch(type){
    case 0:case 1:case 4:case 8:case 11:case 12:case 14:case 15:case 16:case 17:
    case 18:case 19:case 20:case 22:case 23:return true;
    default:return false;
    }
}

static bool can_finish_event(Byte *world,const Byte *event) {
    if(!event)return false;
    const uint32_t type=READ(uint32_t,event,4);
    if(type==25){
        // This room event has an explicit native finalizer. Its update first
        // checks objective 0x24 before it may exit. Leave those scripted
        // variants to the game regardless of how the player selects the event.
        Byte *events=world+0x2d28;
        const uint32_t index=READ(uint32_t,event,0);
        if(index>=event_count(events))return false;
        const Byte *def=READ(Byte *,events,0x58)+index*0xc8;
        const int32_t count=READ(int32_t,def,0xc);
        const Byte *actions=READ(Byte *,def,0);
        if(count<0 || count>4096 || count>READ(int32_t,def,8) || (count && !actions))return false;
        for(int32_t i=0;i<count;++i)if(READ(uint32_t,actions+i*0x70,0)==0x24)return false;
        return true;
    }
    return directly_finishable(type) && (type!=15 || READ(Byte *,world,0x4568));
}

// Every native event constructor passes through this tail, including an event
// allocated at the exact same address with the exact same definition and type.
Byte *NewEventIdentity(Byte *event) {
    WaterRules *w=CheatEnvironmentState.water;
    if(w)for(uint32_t i=0;i<w->choice_count;++i)if(w->choices[i].event==event){
        w->choices[i]=w->choices[--w->choice_count];break;
    }
    return event;
}

static int32_t event_token(EnvironmentState *s,Byte **slots,uint32_t count,Byte *event) {
    WaterRules *w=ensure_water(s);if(!w)return -1;
    for(uint32_t i=0;i<w->choice_count;){
        const EventChoice choice=w->choices[i];
        if(choice.event==event && choice.definition==READ(uint32_t,event,0) && choice.type==READ(uint32_t,event,4))return choice.token;
        bool live=false;
        for(uint32_t j=0;j<count;++j)if(slots[j]==choice.event){live=true;break;}
        if(!live || choice.event==event)w->choices[i]=w->choices[--w->choice_count];else ++i;
    }
    if(w->last_token==INT32_MAX)return -1;
    if(w->choice_count==w->choice_capacity){
        uint32_t cap=w->choice_capacity?w->choice_capacity*2:8;if(cap>1024)return -1;
        EventChoice *next=AllocateNative((uint64_t)cap*sizeof(*next));if(!next)return -1;
        for(uint32_t i=0;i<w->choice_count;++i)next[i]=w->choices[i];
        if(w->choices)FreeEventAllocation(w->choices);
        w->choices=next;w->choice_capacity=cap;
    }
    uint32_t token=++w->last_token;
    w->choices[w->choice_count++]=(EventChoice){event,token,READ(uint32_t,event,0),READ(uint32_t,event,4)};
    return token;
}

static void remove_finished_event(Byte *world,Byte *events,Byte **slots,uint32_t count,uint32_t index) {
    Byte *event=slots[index];const uint32_t type=READ(uint32_t,event,4);
    // The transformer and frozen-pipe overrides belong to the whole prison.
    // Finish the selected record independently and release shared state once.
    if(type==15 || type==17){
        bool last=true;
        for(uint32_t i=0;i<count;++i)if(i!=index && slots[i] && READ(uint32_t,slots[i],4)==type){last=false;break;}
        if(last && type==15)StockEndBlackout();
        if(last && type==17)StockThawPipes(world+0x1628);
    }
    bool release_room=true;
    if(type==25)for(uint32_t i=0;i<count;++i){
        Byte *other=slots[i];
        if(i!=index && other && READ(uint32_t,other,4)==25 &&
           READ(uint64_t,other,0x28)==READ(uint64_t,event,0x28)){release_room=false;break;}
    }
    if(release_room)StockFinishEvent(event);
    NewEventIdentity(event);
    Byte *owned=READ(Byte *,event,0x18);
    if(owned)FreeEventAllocation(owned);
    FreeEventAllocation(event);
    for(uint32_t i=index+1;i<count;++i)slots[i-1]=slots[i];
    slots[count-1]=0;WRITE(uint32_t,events,0x8c)=count-1;events[0x90]=1;
}
static int32_t selected_event(Byte *world,Byte *events,Byte **slots,uint32_t count,const CheatRequest *r) {
    const bool read=r->mode==CheatRead, enumerate=read && !r->flags;
    if(r->flags>1 || (!read && r->flags))return -1;
    EnvironmentState *s=&CheatEnvironmentState;
    const WaterRules *w=s->water;
    const EventChoice *choice=0;
    if(!enumerate && w)for(uint32_t i=0;i<w->choice_count;++i)
        if(w->choices[i].token==r->amount){choice=&w->choices[i];break;}
    const uint32_t definitions=event_count(events);uint32_t eligible=0;
    for(uint32_t i=0;i<count;++i){
        Byte *event=slots[i];
        if(!can_finish_event(world,event) || READ(uint32_t,event,0)>=definitions)continue;
        const uint32_t type=READ(uint32_t,event,4);bool shared=false;
        for(uint32_t j=0;j<count;++j)if(i!=j && slots[j]==event){shared=true;break;}
        if(shared)continue;
        ++eligible;
        if(enumerate && eligible==r->amount)return event_token(s,slots,count,event);
        if(choice && choice->event==event && choice->definition==READ(uint32_t,event,0) && choice->type==type){
            if(read)return (int32_t)choice->definition+1;
            if(r->mode!=CheatPreview)remove_finished_event(world,events,slots,count,i);
            return 1;
        }
    }
    return enumerate && !r->amount ? (int32_t)eligible : -1;
}
static int32_t finish_events(Byte *world,const CheatRequest *r) {
    if(r->kind>1 || (r->mode>CheatRead && r->mode!=6) || r->mode==CheatDisable)return -1;
    if(r->mode==6)return 1;
    Byte *events=world+0x2d28;
    const uint32_t count=READ(uint32_t,events,0x8c);
    Byte **slots=READ(Byte **,events,0x80);
    if(count>1024 || count>READ(uint32_t,events,0x88) || (count && !slots))return -1;
    if(r->kind)return selected_event(world,events,slots,count,r);
    if(r->mode==CheatRead && r->amount==UINT32_MAX) {
        /* Census only. A non-eligible instance must never be handed to the
           native finalizer even if another event has the same name. */
        uint32_t shared=0, scripted=0, other=0;
        for(uint32_t i=0;i<count;++i) {
            Byte *e=slots[i];
            if(!e){++other;continue;}
            bool duplicate=false;
            for(uint32_t j=0;j<count;++j)if(j!=i && slots[j]==e){duplicate=true;break;}
            if(duplicate){++shared;continue;}
            if(!can_finish_event(world,e)) {
                if(READ(uint32_t,e,4)==25)++scripted;
                else ++other;
            }
        }
        return (int32_t)(other+scripted+shared) | (shared?1<<12:0) | (scripted?1<<13:0) | (other?1<<14:0);
    }
    if(r->mode==CheatRead)return (int32_t)count;
    // A mixed set is all-or-nothing. Some event-specific update methods must
    // resolve scripted objectives, prisoner effects, or dialog before removal.
    for(uint32_t i=0;i<count;++i){
        Byte *event=slots[i];if(!event)return -1;
        if(!can_finish_event(world,event))return -1;
        for(uint32_t j=0;j<i;++j)if(slots[j]==event)return -1;
    }
    if(r->mode==CheatPreview)return (int32_t)count;
    for(uint32_t n=count;n;--n)remove_finished_event(world,events,slots,n,n-1);
    return (int32_t)count;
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

static uint32_t locked_temperature(const Byte *weather) {
    const EnvironmentState *s = &CheatEnvironmentState;
    const Byte *world = s->world;
    if (!s->temperature_plus_one || !world || !Game || READ(Byte *, Game, 0x198) != world ||
        READ(Byte *, world, 0x3598) != weather || READ(const Byte *, world, 0x48e8) != s->tiles) return 0;
    return s->temperature_plus_one;
}

float WeatherTemperature(Byte *weather, double time) {
    uint32_t encoded = locked_temperature(weather);
    return encoded ? (float)(encoded - 1) : StockWeatherTemperature(weather, time);
}

float ForecastTemperature(Byte *weather, double time) {
    uint32_t encoded = locked_temperature(weather);
    return encoded ? (float)(encoded - 1) : StockForecastTemperature(weather, time);
}

static float custom_speed_value(uint32_t option) {
    if (option == 25 || option == 50) return (float)option / 100.0f;
    return option <= 20 ? (float)option : 0;
}

static uint32_t custom_speed_option(float speed) {
    return (uint32_t)(speed > 0 && speed < 1 ? speed * 100.0f : speed);
}

static const WaterRules *active_water(const Byte *water) {
    const EnvironmentState *s = &CheatEnvironmentState;
    return s->water && s->world && Game && READ(Byte *, Game, 0x198) == s->world &&
        water == s->world + 0x1628 && s->tiles && READ(const Byte *, s->world, 0x48e8) == s->tiles ? s->water : 0;
}

static const WaterRules *food_rules(void) {
    const EnvironmentState *s=&CheatEnvironmentState;
    return s->world ? active_water(s->world+0x1628):0;
}

#include "../cheat_personnel/persist_fields.h"
#include "inmate_ai.inc"
#include "service_rooms.inc"

float AdjustEatingNeed(Byte *needs, int32_t kind, float delta) {
    const WaterRules *s=food_rules();
    if(s && delta<0 && (kind==4 || kind==26)) delta *= (float)s->hunger_rate/100.0f;
    return StockAdjustEatingNeed(needs,kind,delta);
}

bool ClearServingMeals(Byte *table) {
    const WaterRules *s=food_rules();
    return (s && (s->keep_meals&2)) || StockClearMeals(table);
}

int32_t DeliverCookedStack(Byte *stack);
int32_t CookedShelfLife(int32_t subtype,Byte *stack) {
    const WaterRules *s=food_rules();
    const uint32_t contents=READ(uint32_t,stack,0x238);
    // Staff food arrives already prepared and never enters the cooker assignment
    // pass. Its stock update supplies a delivery opportunity in selected kitchens.
    if(contents==0x51 && service_active(s,RemoteKitchen)){
        DeliverCookedStack(stack);
        if(READ(int32_t,stack,0x23c)==0)return 0;
    }
    if(s && s->keep_meals && (contents==0x55 || contents==0x51)){
        const uint64_t handle=READ(uint64_t,stack,0x98);
        Byte *owner=CheatValidTarget(handle)?ResolveObject(CheatEnvironmentState.world,&handle):0;
        if(owner && READ(uint32_t,owner,0x40)==0x48){
            if(s->keep_meals&2)return 0;
        }else if(s->keep_meals&1){
            if(owner && READ(uint32_t,owner,0x40)==0x44)return 0;
            const Byte *room=KitchenRoom(owner?owner:stack);
            if(room && !room[0xc2] && READ(uint32_t,room,0x38)==8)return 0;
        }
    }
    return StockPerishableKind(subtype);
}

static Byte *place_food_stack(Byte *world,Byte *table,uint32_t slot,uint32_t contents,int32_t amount,uint32_t subtype) {
    const uint64_t occupied=READ(uint64_t,table,0xd8+8*slot);
    if(CheatValidTarget(occupied) && ResolveObject(world,&occupied))return 0;
    const float x=READ(float,table,0x48),y=READ(float,table,0x4c);
    if(!(x>=0 && y>=0 && x<READ(int32_t,world,0x60) && y<READ(int32_t,world,0x64)))return 0;
    Byte *stack=CreateKitchenObject(2);
    if(!stack)return 0;
    WRITE(uint32_t,stack,0x238)=contents;
    WRITE(int32_t,stack,0x23c)=amount;
    if(contents!=0x58)WRITE(uint32_t,stack,0x44)=subtype;
    WRITE(float,stack,0x48)=x;WRITE(float,stack,0x4c)=y;
    RegisterKitchenObject(world,stack,-1);
    const uint64_t handle=READ(uint64_t,stack,0x38);
    if(!CheatValidTarget(handle))return 0;
    bool attached;
    if(contents==0x5b){
        void **vtable=READ(void **,table,0);
        attached=((bool (*)(Byte *,const uint64_t *,int32_t))vtable[0x80/8])(table,&handle,(int32_t)slot);
    }else attached=PutKitchenObject(table,&handle,(int32_t)slot);
    if(!attached){
        RemoveKitchenObject(world,&handle);
        return 0;
    }
    return stack;
}

#include "serving.inc"
#include "laundry.inc"

Byte *CleanServingTray(Byte *table) {
    Byte *tray=StockFindTableTray(table);
    const WaterRules *s=food_rules();
    if(!s || table[0x6c] || table[0x70] || table[0x1e8]!=1)return tray;
    Byte *world=READ(Byte *,Game,0x198);
    return !tray && s->clean_trays ? place_food_stack(world,table,0,0x58,1,0):tray;
}

void ConsumeCleanTray(Byte *tray){
    const WaterRules *s=food_rules();
    if(!s || !s->clean_trays || READ(uint32_t,tray,0x40)!=2 ||
       READ(uint32_t,tray,0x238)!=0x58 || READ(int32_t,tray,0x23c)>1)
        --WRITE(int32_t,tray,0x23c);
}

bool HotWaterDemand(Byte *water, int32_t x, int32_t y, float demand) {
    const WaterRules *w = active_water(water);
    return (w && w->hot && x >= 0 && y >= 0 && x < READ(int32_t,water,0x18) && y < READ(int32_t,water,0x1c))
        || StockHotDemand(water, x, y, demand);
}

void SourceWaterEdge(Byte *water, int32_t x, int32_t y, int32_t nx, int32_t ny, float pressure, bool hot, bool forced) {
    const WaterRules *w = active_water(water);
    if (w) pressure *= (float)(hot ? w->boiler : w->pressure) / 100.0f;
    StockWaterEdge(water,x,y,nx,ny,pressure,hot,forced);
}

void PipeFreeze(Byte *water, float probability) {
    const WaterRules *w=active_water(water);
    if (!w || !(w->freeze&1)) StockPipeFreeze(water,probability);
}

uint32_t ValveWeather(Byte *weather) {
    const EnvironmentState *s=&CheatEnvironmentState;
    if (s->world && Game && READ(Byte *,Game,0x198)==s->world && READ(Byte *,s->world,0x3598)==weather) {
        const WaterRules *w=active_water(s->world+0x1628);
        if(w && (w->freeze&2)) return 0;
    }
    return ((uint32_t (*)(Byte *))READ(void **,weather,0)[8])(weather);
}

static int32_t water_action(EnvironmentState *s,const CheatRequest *r) {
    const bool rate=r->id==77 || r->id==79 || r->id==89 || r->id==115;
    if (((r->id==82 || r->id==78 || r->id==81 || r->id==86 || r->id==115) ? r->kind>1 : r->kind!=0) || (r->mode>CheatRead && r->mode!=6)) return -1;
    if (r->mode==6) return 1;
    WaterRules *w=s->water;
    if (r->mode==CheatRead) {
        if(!w)return rate?100:0;
        switch(r->id){case 76:return w->hot;case 77:return w->pressure;case 78:return (w->distance>>r->kind)&1;
        case 79:return w->boiler;case 82:return (w->unlimited_meals>>r->kind)&1u;
        case 86:return (w->keep_meals>>r->kind)&1;case 87:return w->clean_trays;
        case 89:return w->hunger_rate;case 115:return (int32_t)((r->kind?w->ironing_multiplier:w->laundry_multiplier)*100.0f);
        case 117:return w->remote_clothes;default:return (w->freeze>>r->kind)&1;}
    }
    if (r->mode!=CheatDisable && rate && !cheat_valid_rate(r->amount))return -1;
    if (r->mode==CheatPreview)return 1;
    if(!w && r->mode==CheatDisable)return rate?100:0;
    if(!w && !(w=ensure_water(s)))return -1;
    const uint32_t value=r->mode==CheatDisable?(rate?100:0):(rate?r->amount:1);
    switch(r->id){
    case 76:w->hot=value;break;case 77:w->pressure=value;break;case 78:w->distance=(w->distance&~(1u<<r->kind))|(value<<r->kind);break;
    case 82:w->unlimited_meals=(w->unlimited_meals & ~(1u<<r->kind))|(value<<r->kind);break;
    case 79:w->boiler=value;break;case 86:w->keep_meals=(w->keep_meals&~(1u<<r->kind))|(value<<r->kind);break;case 87:w->clean_trays=value;break;
    case 89:w->hunger_rate=value;break;
    case 115:if(r->kind)w->ironing_multiplier=(float)value/100.0f;else w->laundry_multiplier=(float)value/100.0f;break;
    case 117:w->remote_clothes=value;break;default:w->freeze=(w->freeze&~(1u<<r->kind))|(value<<r->kind);break;
    }
    water_limits(w);
    return (int32_t)value;
}

static bool global_zone(HeatZone z) {return z.x0==-1 && z.y0==-1 && z.x1==-1 && z.y1==-1;}

static bool valid_zone(HeatZone z,int32_t width,int32_t height) {
    return global_zone(z) || (z.x0>=0 && z.y0>=0 && z.x1>=z.x0 && z.y1>=z.y0 && z.x1<width && z.y1<height);
}

static bool same_zone(HeatZone a,HeatZone b) {
    return a.x0==b.x0 && a.x1==b.x1 && a.y0==b.y0 && a.y1==b.y1;
}

static HeatZone *heat_zones(WaterRules *w) {
    return w->zone_storage?w->zone_storage:w->zones;
}

// The caller holds zone_guard. Allocation failure leaves all active rules intact.
static bool append_zone(WaterRules *w,HeatZone zone) {
    if(w->zone_count>=InlineHeatZones && w->zone_count>=w->zone_capacity){
        if(w->zone_count>=MaxSavedHeatZones)return false;
        const uint32_t cap=w->zone_count*2;
        HeatZone *next=AllocateNative((uint64_t)cap*sizeof(*next));
        if(!next)return false;
        HeatZone *prior=heat_zones(w);
        for(uint32_t i=0;i<w->zone_count;++i)next[i]=prior[i];
        if(w->zone_storage)FreeEventAllocation(w->zone_storage);
        w->zone_storage=next;w->zone_capacity=cap;
    }
    heat_zones(w)[w->zone_count++]=zone;
    return true;
}

uint16_t LocalTileTemperature(Byte *map,int32_t x,int32_t y);
static int32_t heat_zone_action(Byte *world,EnvironmentState *s,const CheatRequest *r) {
    if(r->kind || (r->mode>CheatRead && r->mode!=6))return -1;
    if(r->mode==6)return 1;
    const int32_t width=READ(int32_t,world,0x60),height=READ(int32_t,world,0x64);
    HeatZone z={r->left,r->top,r->right,r->bottom,r->amount};
    if(!world[0x45fb] || width<1 || height<1 || width>16384 || height>16384 || !valid_zone(z,width,height))return -1;
    /* A sample reports the effective value at one tile, not the saved lock
       for this exact rectangle. Reuse the game-facing temperature accessor. */
    if(r->mode==CheatRead && r->amount==UINT32_MAX) {
        Byte *map=world+0x3520;
        if(!s->tiles || READ(int32_t,map,0)!=width || READ(int32_t,map,4)!=height) return -1;
        const int32_t x=global_zone(z)?(width-1)/2:(z.x0+z.x1)/2;
        const int32_t y=global_zone(z)?(height-1)/2:(z.y0+z.y1)/2;
        uint16_t value=LocalTileTemperature(map,x,y);
        return value<=100?(int32_t)value:-1;
    }
    if(r->mode!=CheatDisable && r->mode!=CheatRead && z.temperature>50)return -1;
    int32_t cells=global_zone(z)?width*height:(z.x1-z.x0+1)*(z.y1-z.y0+1);
    if(r->mode==CheatPreview)return cells;
    WaterRules *w=s->water;
    if(!w && (r->mode==CheatRead || r->mode==CheatDisable))return r->mode==CheatRead?-1:0;
    if(!w && !(w=ensure_water(s)))return -1;
    lock_zones(w);
    HeatZone *zones=heat_zones(w);
    uint32_t i=0;
    while(i<w->zone_count && !same_zone(zones[i],z))++i;
    if(r->mode==CheatRead){int32_t result=i<w->zone_count?(int32_t)zones[i].temperature:-1;unlock_zones(w);return result;}
    if(i<w->zone_count){
        for(uint32_t j=i+1;j<w->zone_count;++j)zones[j-1]=zones[j];
        --w->zone_count;
    }else if(r->mode==CheatDisable)cells=0;
    if(r->mode!=CheatDisable){
        if(!append_zone(w,z))cells=-1;
    }
    unlock_zones(w);return cells;
}

static WaterRules *map_rules(Byte *map) {
    EnvironmentState *s=&CheatEnvironmentState;
    return s->water && s->world && map==s->world+0x3520 && Game && READ(Byte *,Game,0x198)==s->world &&
        s->tiles && READ(const Byte *,s->world,0x48e8)==s->tiles && s->world[0x45fb]?s->water:0;
}

uint16_t LocalTileTemperature(Byte *map,int32_t x,int32_t y) {
    WaterRules *w=map_rules(map);
    if(w && x>=0 && y>=0 && x<READ(int32_t,map,0) && y<READ(int32_t,map,4)){
        lock_zones(w);
        for(uint32_t n=w->zone_count;n;--n){
            HeatZone z=heat_zones(w)[n-1];
            if(global_zone(z) || (x>=z.x0 && x<=z.x1 && y>=z.y0 && y<=z.y1)){
                unlock_zones(w);return (uint16_t)z.temperature;
            }
        }
        unlock_zones(w);
    }
    return StockTileTemperature(map,x,y);
}

// Small selections are copied before publication. Large selections borrow the
// protected storage for the duration of the pass, avoiding per-frame allocations.
static HeatZone *view_zones(WaterRules *w,HeatZone *local,uint32_t *count) {
    *count=0;
    if(!w)return local;
    lock_zones(w);
    *count=w->zone_count;
    HeatZone *zones=heat_zones(w);
    if(*count>InlineHeatZones)return zones;
    for(uint32_t i=0;i<*count;++i)local[i]=zones[i];
    unlock_zones(w);
    return local;
}

void CommitLocalHeat(Byte *map,Byte *snapshot){
    WaterRules *w=map_rules(map);
    if(w && snapshot){
        uint16_t *cells=READ(uint16_t *,snapshot,0x38);
        const int32_t width=READ(int32_t,map,0),height=READ(int32_t,map,4);
        if(cells && width>0 && height>0 && width<=16384 && height<=16384){
            HeatZone local[InlineHeatZones];uint32_t count;
            HeatZone *zones=view_zones(w,local,&count);
            for(uint32_t i=0;i<count;++i){
                HeatZone z=zones[i];
                if(!valid_zone(z,width,height))continue;
                if(global_zone(z)){z.x0=z.y0=0;z.x1=width-1;z.y1=height-1;}
                for(int32_t y=z.y0;y<=z.y1;++y)
                    for(int32_t x=z.x0;x<=z.x1;++x)cells[(uint32_t)y*width+x]=(uint16_t)z.temperature;
            }
            if(zones!=local)unlock_zones(w);
        }
    }
    StockHeatCommit(map,snapshot);
}

uint32_t *RenderLightColor(uint32_t *result, float minutes) {
    const EnvironmentState *s = &CheatEnvironmentState;
    if (s->visual_light && Game && s->world && READ(Byte *, Game, 0x198) == s->world &&
        s->tiles && READ(const Byte *, s->world, 0x48e8) == s->tiles) {
        *result = s->visual_light == 1 ? StockDayColor : StockNightColor;
        return result;
    }
    return StockLightColor(result, minutes);
}

// WeatherLogItem.TimeStart and Duration use world minutes. TimeColdest is an
// absolute interpolation anchor. The original generator stores one item per
// block in its deque and marks QueuingItems dirty after a change.
static int32_t forecast_time(Byte *world,Byte *weather,const CheatRequest *r) {
    Byte **slots=READ(Byte **,weather,0x28);
    const uint64_t cap=READ(uint64_t,weather,0x30),first=READ(uint64_t,weather,0x38),n=READ(uint64_t,weather,0x40);
    if(!slots || !cap || (cap&(cap-1)) || !n || n>cap || n>65536)return -1;
    const double now=READ(double,world,0x80);
    if(!(now>=0 && now<14400000))return -1;
    Byte *head=slots[first&(cap-1)];
    if(!head)return -1;
    const float start=READ(float,head,0xc),old_span=READ(float,head,0x14);
    const float end=start+old_span;
    if(!(start<=now && old_span>0 && end>=now && end<16000000))return -1;
    if(r->mode==6)return 1;
    if(r->mode==CheatRead)return (int32_t)((double)end-now+0.5);
    if(r->mode==CheatDisable || r->amount>1440)return -1;
    // The native thermometer divides by Duration, including while paused.
    // Keep one elapsed minute for a zero request at the exact slot boundary.
    const float next_end=(float)(now+r->amount);
    const float next_start=next_end>start?start:next_end-1;
    const float next_span=next_end-next_start;
    const float anchor=READ(float,head,0x10);
    if(!(anchor>=-16000000 && anchor<32000000) || !(next_span>0))return -1;
    const float next_anchor=next_start+(anchor-start)*(next_span/old_span);
    if(!(next_anchor>=-16000000 && next_anchor<32000000))return -1;
    // Validate all old boundaries before modifying any of them. Rebuild the
    // future starts from the previous exact float endpoint, matching generation.
    float previous_end=end,shifted_end=next_end;
    for(uint64_t i=1;i<n;++i){
        Byte *item=slots[(first+i)&(cap-1)];
        if(!item)return -1;
        float old=READ(float,item,0xc),span=READ(float,item,0x14),cold=READ(float,item,0x10);
        if(old!=previous_end || !(span>0 && span<16000000) || !(cold>=-16000000 && cold<32000000) ||
           !(old+span>old && shifted_end+span>shifted_end && shifted_end+span<32000000))return -1;
        previous_end=old+span;shifted_end+=span;
    }
    if(r->mode!=CheatPreview){
        WRITE(float,head,0xc)=next_start;WRITE(float,head,0x10)=next_anchor;WRITE(float,head,0x14)=next_span;
        shifted_end=next_end;
        for(uint64_t i=1;i<n;++i){
            Byte *item=slots[(first+i)&(cap-1)];
            WRITE(float,item,0x10)+=shifted_end-READ(float,item,0xc);
            WRITE(float,item,0xc)=shifted_end;shifted_end+=READ(float,item,0x14);
        }
        weather[0x269]=1;
    }
    return 1;
}

static int32_t time_environment(Byte *world, EnvironmentState *s, const CheatRequest *r) {
    const uint32_t mode = r->mode;
    if (r->kind || (mode > CheatRead && mode != 6)) return -1;
    Byte *weather = READ(Byte *, world, 0x3598);
    switch (r->id) {
    case 144: case 145: {
        const uint32_t selected = r->id - 143;
        if (mode == CheatRead) return s->visual_light == selected;
        if (mode == CheatDisable) { if (s->visual_light == selected) s->visual_light = 0; }
        else if (mode == CheatApply || mode == CheatEnable) s->visual_light = selected;
        return 1;
    }
    case 146: {
        /* Keep the authoritative clock monotonic. All dates between now and
           the chosen operating day still pass through the native scheduler. */
        if (mode == 6) return 1;
        if (mode == CheatDisable) { s->until_minute = 0; return 1; }
        const double now=READ(double,world,0x80);
        if (!(now >= 0 && now < 14400000.0)) return -1;
        if (mode == CheatRead) return s->until_minute>now ? (int32_t)(s->until_minute/1440.0)+1 : 0;
        if (r->amount < 2 || r->amount > 9999) return -1;
        const double target=(double)(r->amount-1)*1440.0;
        if (target<=now) return -1;
        if(mode!=CheatPreview)s->until_minute=target;
        return 1;
    }
    case 147:
        if (mode == 6) return 1;
        if (mode == CheatRead) return (int32_t)s->temperature_plus_one - 1;
        if (mode == CheatDisable) { s->temperature_plus_one = 0; return 1; }
        if (!weather || !world[0x45fb] || r->amount > 50) return -1;
        if (mode != CheatPreview) s->temperature_plus_one = r->amount + 1;
        return 1;
    case 148: {
        if (!weather || READ(int32_t,world,0x4638)<1) return -1;
        const Byte *type=READ(const Byte *,weather,0);
        if(type==WeatherForecastTable)return forecast_time(world,weather,r);
        if(type!=WeatherOnTheFlyTable)return -1;
        if (mode == 6) return 1;
        const float warp = READ(float, world, 0x8c);
        if (!(warp > 0 && warp <= 1000)) return -1;
        const float left = READ(float, weather, 0x8c), total = READ(float, weather, 0x88);
        if (!(left >= 0 && left < 1e10f && total >= 0 && total < 1e10f)) return -1;
        if (mode == CheatRead) {
            const float mins = left * warp;
            return mins < 2147483520.0f ? (int32_t)(mins + 0.5f) : -1;
        }
        if (mode == CheatDisable || r->amount > 1440) return -1;
        const float next = (float)r->amount / warp;
        if (!(next < 1e10f)) return -1;
        if (mode != CheatPreview) {
            WRITE(float, weather, 0x88) = (total > left ? total - left : 0) + next;
            WRITE(float, weather, 0x8c) = next;
        }
        return 1;
    }
    case 149: {
        if (mode == 6) return 1;
        if (mode == CheatRead) return (int32_t)s->day_minutes;
        float *warp = (float *)(world + 0x8c);
        if (mode == CheatDisable) {
            if (s->day_minutes && *warp == 24.0f / s->day_minutes) *warp = s->prior_warp;
            s->day_minutes = 0;
            return 1;
        }
        if (!r->amount || r->amount > 1440 || !(*warp > 0 && *warp <= 1000)) return -1;
        if (mode != CheatPreview) {
            if (!s->day_minutes || *warp != 24.0f / s->day_minutes) s->prior_warp = *warp;
            s->day_minutes = r->amount;
            *warp = 24.0f / r->amount;
        }
        return 1;
    }
    case 150: {
        if (mode == 6) return 1;
        if (mode == CheatRead) return (int32_t)custom_speed_option(s->custom_speed);
        float *speed = (float *)(world + 0x88);
        if (mode == CheatDisable) {
            if (s->custom_speed && *speed == s->custom_speed) *speed = s->prior_speed;
            s->custom_speed = 0;
            return 1;
        }
        const float desired = custom_speed_value(r->amount);
        if (!desired || !(*speed >= 0 && *speed <= 1000)) return -1;
        if (mode != CheatPreview) {
            if (!s->custom_speed || (*speed > 0 && *speed != s->custom_speed))
                s->prior_speed = *speed > 0 ? *speed : 1;
            s->custom_speed = desired;
            if (*speed > 0) *speed = s->custom_speed;
        }
        return 1;
    }
    default: return -1;
    }
}

int32_t CheatEnvironment(const CheatRequest *request) {
    if (!request) return -1;
    Byte *world = Game ? READ(Byte *, Game, 0x198) : 0;
    if (!world) return -1;
    if (((request->id >= 76 && request->id <= 89) || (request->id>=106 && request->id<=108) || (request->id>=115 && request->id<=118) ||
         (request->id >= 144 && request->id <= 151)) && Game[0x3b80]) {
        WaitForPrisonUpdate(Game);
        if (READ(Byte *, Game, 0x198) != world) return -1;
    }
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
    case 76: case 77: case 78: case 79: case 81: case 82: case 86: case 87: case 89: return water_action(state, request);
    case 88:
        if(request->mode==CheatRead && !request->kind && request->amount>=UINT32_MAX-2u)
            return kitchen_assignments(world,request);
        return service_room_action(world,state,request);
    case 116: return service_room_action(world,state,request);
    case 106: case 107: case 108: case 118: return inmate_action(world,state,request);
    case 83: return refill_serving_tables(world,request);
    case 115: case 117: return water_action(state, request);
    case 80: return heat_zone_action(world,state,request);
    case 151: return finish_events(world,request);
    case 144: case 145: case 146: case 147: case 148: case 149: case 150: return time_environment(world, state, request);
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
    if(s->day_minutes){
        s->prior_warp=READ(float,world,0x8c);
        if(s->prior_warp>0&&s->prior_warp<=1000)WRITE(float,world,0x8c)=24.0f/s->day_minutes;
        else s->day_minutes=0;
    }
    if(s->custom_speed){
        const float speed=READ(float,world,0x88);
        if(speed>0&&speed<=1000){s->prior_speed=speed;WRITE(float,world,0x88)=s->custom_speed;}
        else if(speed==0)s->prior_speed=1;
        else s->custom_speed=0;
    }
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
    const uint32_t target_day=valid && s->until_minute>READ(double,world,0x80) ?
        (uint32_t)(s->until_minute/1440.0)+1 : 0;
    if(target_day || pf_load(root,'E',0,28,0))pf_save(root,'E',0,28,target_day);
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
    // Older saves omit these keys. Clear existing properties when a rule is disabled.
    const uint32_t values[]={valid?s->temperature_plus_one:0,valid?s->day_minutes:0,valid?custom_speed_option(s->custom_speed):0,
                             valid?s->visual_light:0};
    for(uint32_t i=0;i<4;++i)
        if(values[i]||pf_load(root,'E',0,6+i,0))pf_save(root,'E',0,6+i,values[i]);
    const WaterRules *w=valid?s->water:0;
    save_inmates(world,root,w,pending);
    save_service_rooms(world,root,w,pending);
    const uint32_t water_values[]={w?w->hot:0,w?w->pressure:100,w && w->distance==3,w?w->boiler:100,w && w->freeze==3};
    for(uint32_t i=0;i<5;++i){
        const uint32_t fallback=(i==1||i==3)?100:0;
        if(water_values[i]!=fallback||pf_load(root,'E',0,10+i,fallback)!=fallback)
            pf_save(root,'E',0,10+i,water_values[i]);
    }
    const uint32_t classes[]={w?w->distance:0,w?w->freeze:0};
    for(uint32_t i=0;i<2;++i)
        if(classes[i] || pf_load(root,'E',0,26+i,0))pf_save(root,'E',0,26+i,classes[i]);
    for(uint32_t i=0;i<2;++i){
        const uint32_t value=w?(i?w->clean_trays:(w->keep_meals==3)):0;
        if(value||pf_load(root,'E',0,16+i,0))pf_save(root,'E',0,16+i,value);
    }
    if((w && w->keep_meals) || pf_load(root,'E',0,29,0))pf_save(root,'E',0,29,w?w->keep_meals:0);
    const uint32_t hunger_rate=w?w->hunger_rate:100;
    if(hunger_rate!=100 || pf_load(root,'E',0,18,100)!=100)pf_save(root,'E',0,18,hunger_rate);
    const uint32_t unlimited=w?w->unlimited_meals:0;
    if(unlimited || pf_load(root,'E',0,19,0))pf_save(root,'E',0,19,unlimited);
    if((w&&w->remote_meals)||pf_load(root,'E',0,20,0))pf_save(root,'E',0,20,w?w->remote_meals:0);
    const uint32_t laundry[]={w?(uint32_t)(w->laundry_multiplier*100):100,w?w->fresh_clothes:0,w?w->remote_clothes:0,w && (w->inmate_default&KeepUniform)};
    for(unsigned i=0;i<4;++i){
        const uint32_t base=i?0:100;
        if(laundry[i]!=base || pf_load(root,'E',0,21+i,base)!=base)pf_save(root,'E',0,21+i,laundry[i]);
    }
    const uint32_t iron=w?(uint32_t)(w->ironing_multiplier*100):100;
    if(iron!=100 || laundry[0]!=100 || pf_load(root,'E',0,30,100)!=100)pf_save(root,'E',0,30,iron);
    HeatZone local[InlineHeatZones];uint32_t zone_count;
    WaterRules *zone_rules=valid?s->water:0;
    HeatZone *zones=view_zones(zone_rules,local,&zone_count);
    if(zone_count||pf_load(root,'E',0,15,0))pf_save(root,'E',0,15,zone_count);
    for(uint32_t i=0;i<zone_count;++i){
        const HeatZone z=zones[i];const uint32_t row=i+1;
        pf_save(root,'E',row,16,z.x0);pf_save(root,'E',row,17,z.y0);pf_save(root,'E',row,18,z.x1);
        pf_save(root,'E',row,19,z.y1);pf_save(root,'E',row,20,z.temperature);
    }
    if(zones!=local)unlock_zones(zone_rules);
}
void LoadEnvironmentSettings(Byte *world,void *root){
    EnvironmentState *s=&CheatEnvironmentState;
    s->world=world;s->tiles=0;s->clock=0;s->door_count=0;s->reveal=s->pause_events=s->hold_weather=s->highlight=false;
    s->until_minute=0;
    s->temperature_plus_one=s->day_minutes=s->visual_light=0;s->custom_speed=s->prior_speed=s->prior_warp=0;
    reset_water(s->water);
    if(!world||pf_load(root,'E',0,0,0)!=1)return;
    s->reveal=pf_load(root,'E',0,1,0)==1;s->pause_events=pf_load(root,'E',0,2,0)==1;
    s->hold_weather=pf_load(root,'E',0,3,0)==1;s->highlight=pf_load(root,'E',0,4,0)==1;
    load_inmates(s,root);
    load_service_rooms(s,root);
    const uint32_t temp=pf_load(root,'E',0,6,0),day=pf_load(root,'E',0,7,0),speed=pf_load(root,'E',0,8,0);
    if(temp<=51)s->temperature_plus_one=temp;
    if(day<=1440)s->day_minutes=day;
    const uint32_t target_day=pf_load(root,'E',0,28,0);
    if(target_day>=2 && target_day<=9999)s->until_minute=(double)(target_day-1)*1440.0;
    s->custom_speed=custom_speed_value(speed);
    const uint32_t light=pf_load(root,'E',0,9,0);
    if(light<=2)s->visual_light=light;
    const uint32_t hot=pf_load(root,'E',0,10,0),pressure=pf_load(root,'E',0,11,100),distance=pf_load(root,'E',0,12,0),
        boiler=pf_load(root,'E',0,13,100),freeze=pf_load(root,'E',0,14,0);
    const uint32_t range_classes=pf_load(root,'E',0,26,distance==1?3:0);
    const uint32_t freeze_classes=pf_load(root,'E',0,27,freeze==1?3:0);
    if((hot==1||(range_classes>0 && range_classes<=3)||(freeze_classes>0 && freeze_classes<=3)||(pressure!=100&&cheat_valid_rate(pressure))||
       (boiler!=100&&cheat_valid_rate(boiler))) && ensure_water(s)){
        WaterRules *w=s->water;w->hot=hot==1;w->distance=range_classes<=3?range_classes:0;w->freeze=freeze_classes<=3?freeze_classes:0;
        w->pressure=cheat_valid_rate(pressure)?pressure:100;w->boiler=cheat_valid_rate(boiler)?boiler:100;water_limits(w);
    }
    const uint32_t zcount=pf_load(root,'E',0,15,0);
    const uint32_t meals=pf_load(root,'E',0,16,0),trays=pf_load(root,'E',0,17,0);
    const uint32_t preserved=pf_load(root,'E',0,29,meals==1?3:0);
    if(((preserved>0 && preserved<=3)||trays==1) && ensure_water(s)){
        s->water->keep_meals=preserved<=3?preserved:0;s->water->clean_trays=trays==1;
    }
    const uint32_t hunger_rate=pf_load(root,'E',0,18,100);
    if(hunger_rate!=100 && cheat_valid_rate(hunger_rate) && ensure_water(s))s->water->hunger_rate=hunger_rate;
    const uint32_t unlimited=pf_load(root,'E',0,19,0);
    if(unlimited && unlimited<=3 && ensure_water(s))s->water->unlimited_meals=unlimited;
    if(pf_load(root,'E',0,20,0)==1 && ensure_water(s))s->water->remote_meals=1;
    const uint32_t laundry=pf_load(root,'E',0,21,100),fresh=pf_load(root,'E',0,22,0),
        remote=pf_load(root,'E',0,23,0),clean=pf_load(root,'E',0,24,0);
    const uint32_t iron=pf_load(root,'E',0,30,laundry);
    if(((laundry!=100 && cheat_valid_rate(laundry)) || (iron!=100 && cheat_valid_rate(iron)) || fresh==1 || remote==1 || clean==1) && ensure_water(s)){
        s->water->laundry_multiplier=cheat_valid_rate(laundry)?(float)laundry/100.0f:1.0f;
        s->water->ironing_multiplier=cheat_valid_rate(iron)?(float)iron/100.0f:1.0f;
        s->water->fresh_clothes=fresh==1;s->water->remote_clothes=remote==1;
        if(clean==1)s->water->inmate_default|=KeepUniform;
    }
    if(zcount && zcount<=MaxSavedHeatZones && ensure_water(s)){
        WaterRules *w=s->water;
        for(uint32_t row=1;row<=zcount;++row){
            HeatZone z={(int32_t)pf_load(root,'E',row,16,INT32_MIN),(int32_t)pf_load(root,'E',row,17,INT32_MIN),
                (int32_t)pf_load(root,'E',row,18,INT32_MIN),(int32_t)pf_load(root,'E',row,19,INT32_MIN),pf_load(root,'E',row,20,51)};
            if(z.temperature<=50 && valid_zone(z,16384,16384)){lock_zones(w);bool ok=append_zone(w,z);unlock_zones(w);if(!ok)break;}
        }
    }
    const uint32_t n=pf_load(root,'E',0,5,0);if(n>DoorLimit)return;
    if(n&&!s->doors)s->doors=AllocateNative(DoorLimit*sizeof(*s->doors));if(n&&!s->doors)return;
    for(uint32_t i=1;i<=n;++i){DoorOverride p={pf_load64(root,'E',i,0,UINT64_MAX),pf_load(root,'E',i,2,3),pf_load(root,'E',i,3,0)};
        if((uint32_t)p.handle==UINT32_MAX||(uint32_t)(p.handle>>32)>=1048576||p.prior>2||p.placed<1||p.placed>2)continue;
        s->doors[s->door_count++]=p;
    }
}
