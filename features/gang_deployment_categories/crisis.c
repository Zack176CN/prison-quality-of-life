/* Extend the stock emergency category grid and keep gang selection separate from security. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t Byte;
typedef struct {
    union { char inline_text[16]; const char *long_text; } data;
    uint64_t length, capacity;
} NativeName;

enum {
    FirstGang = 14, GangCount = 4, ActionCount = 11, Prisoner = 0x6d,
    WeaponsFree = 1, SearchCells = 2, Shakedown = 3, Lockdown = 4, Bangup = 5, RollCall = 7, NarcoticSearch = 8,
};

typedef struct {
    Byte *world;
    Byte enabled[ActionCount];
} CrisisState;

extern CrisisState GangCrisisState;
extern Byte *const Game;
extern void *const Font;
extern bool NativeHasDlc(uint32_t id, bool enabled);
extern void BuildNativeCrisisGrid(Byte *panel);
extern void AppendNativeCrisisSector(Byte *panel, void *unused, uint32_t category);
extern Byte *FindNativeControl(Byte *panel, const NativeName *name);
extern void RegisterNativeCrisisIcon(Byte *iconBox, const NativeName *key, const NativeName *label,
                                    const NativeName *hint, uint32_t style);
extern void RunNativeCrisisAction(Byte *panel, uint32_t category, uint32_t enabled);
extern void SetNativePlaceMode(Byte *tool, uint32_t mode);
extern bool NativePointOverControl(int32_t control, int32_t x, int32_t y, int32_t width, int32_t height);
extern void NativeDrawCrisisRow(Byte *panel, const Byte *draw);
extern void DrawGangCategoryIcon(uint32_t group, float x, float y, float width, float height);
extern void NativeClickCrisisRow(Byte *panel, uint32_t category);
extern void NativeClearCrisisRows(Byte *panel);
extern void NativeWeaponsFreeNotification(Byte *world, uint32_t enabled);
extern void NativeCrisisEscalation(Byte *world, uint32_t action);
extern void NativeWriteCrisisSectors(Byte *world, void *section);
extern void NativeReadCrisisSectors(Byte *world, void *section, void *context);
extern void NativeCancelCrisisSearch(Byte *search, uint32_t flags);
extern void NativeBuildCrisisSearch(Byte *search, uint32_t category, bool cells, bool narcotics, int32_t region);
extern int32_t NativeSecurityTier(uint32_t category);
extern int32_t NativeCategorySector(uint32_t category);
extern Byte *NativeSectorAt(Byte *map, int32_t x, int32_t y);
extern void NativeResetDoor(Byte *door, Byte *actor);
extern Byte *NativePrisonerHome(const Byte *actor);
extern Byte *NativeRoomSector(Byte *room);
extern const Byte *NativeCrisisObject(Byte *world, const Byte *handle);
extern Byte *InsertSaveProperty(void *root, const NativeName *name);
extern const Byte *FindSaveProperty(void *root, const NativeName *name);

#define FIELD(type, base, offset) (*(type *)((base) + (offset)))
#define READ(type, base, offset) FIELD(const type, base, offset)
#define NAME(string) {{.inline_text = string}, sizeof(string) - 1, 15}

static const NativeName IconBox = NAME("IconBox");
static const NativeName EmptyName = NAME("");
static const NativeName SaveKey = NAME("QoLGangCrisis");
static const NativeName WeaponsSaveKey = NAME("QoLGangFreeFire");
static const NativeName ButtonKeys[GangCount] = {
    NAME("qol_crisis_0"), NAME("qol_crisis_1"), NAME("qol_crisis_2"), NAME("qol_crisis_3"),
};
static const NativeName GangLabels[2][GangCount] = {
    {NAME("gang_red"), NAME("gang_green"), NAME("gang_blue"), NAME("qol_all_gangs")},
    {NAME("gang_vipers"), NAME(""), NAME("gang_jackals"), NAME("qol_all_gangs")},
};

static Byte *current_world(void) { return Game ? FIELD(Byte *, Game, 0x198) : NULL; }

static uint32_t mode(const Byte *world) { return world ? READ(uint32_t, world, 0x4644) : 0; }

static bool supports_action(uint32_t action) {
    return action == WeaponsFree || action == SearchCells || action == Shakedown || action == Lockdown || action == Bangup ||
           action == RollCall || action == NarcoticSearch;
}

static bool classic_weapons_grid(const Byte *panel, const Byte *world) {
    return READ(uint32_t, panel, 0xc0) == WeaponsFree && mode(world) - 1 <= 3 &&
           (!NativeHasDlc(3, true) || !READ(Byte, world, 0x4715));
}

void AppendCrisisCategoryForMode(Byte *panel, void *unused, uint32_t category) {
    if (category < 2 || !classic_weapons_grid(panel, current_world()))
        AppendNativeCrisisSector(panel, unused, category);
}

static bool gang_category(uint32_t category) { return category - FirstGang < GangCount; }

static uint32_t category_mask(uint32_t category) {
    const uint32_t group = category - FirstGang;
    return group < 3 ? 0x20u << group : group == 3 ? 0xe0 : 0;
}

static CrisisState *state_for(Byte *world) {
    if (GangCrisisState.world != world) {
        GangCrisisState.world = world;
        for (uint32_t action = 0; action < ActionCount; ++action) GangCrisisState.enabled[action] = 0;
    }
    return &GangCrisisState;
}

uint32_t GangCrisisMask(Byte *world, uint32_t action) {
    if (!world || action >= ActionCount || !mode(world)) return 0;
    const Byte bits = state_for(world)->enabled[action];
    return bits & 8 ? 0xe0 : (uint32_t)bits << 5;
}

void ActivateScheduledGangCrisis(uint32_t action, uint32_t category) {
    Byte *world = current_world();
    if (world && supports_action(action) && gang_category(category))
        state_for(world)->enabled[action] |= (Byte)(1u << (category - FirstGang));
}

uint32_t GangCrisisLocksDoor(const Byte *door) {
    Byte *world = current_world();
    const uint32_t mask = GangCrisisMask(world, Lockdown);
    if (!mask) return 0;
    const Byte *sector = NativeSectorAt(world + 0x1d10, (int32_t)READ(float, door, 0x48),
                                      (int32_t)READ(float, door, 0x4c));
    return sector && (READ(uint32_t, sector, 0x1cc) & mask) != 0;
}

void KeepGangDoorLocked(Byte *door, Byte *actor) {
    if (!GangCrisisLocksDoor(door)) NativeResetDoor(door, actor);
}

bool GangCrisisMember(const Byte *world, const Byte *actor, uint32_t mask) {
    if (!mask || !actor || READ(uint32_t, actor, 0x40) != Prisoner) return false;
    const uint32_t game_mode = mode(world);
    if (game_mode < 1 || game_mode > 4) return false;
    const uint32_t group = READ(uint32_t, actor, 0xef8) - (game_mode == 1 ? 2 : 5);
    return group < 3 && (mask & (0x20u << group)) != 0;
}

uint32_t MatchCrisisGangCategory(const Byte *actor, uint32_t category) {
    return GangCrisisMember(current_world(), actor, category_mask(category));
}

uint32_t MatchCrisisGangSector(const Byte *sector, uint32_t category) {
    return sector && (READ(uint32_t, sector, 0x1cc) & category_mask(category));
}

uint32_t MatchCrisisGangRoom(Byte *room, uint32_t category) {
    Byte *world = current_world();
    if (!world) return 0;
    const uint32_t mask = category_mask(category);
    const Byte *owner = NativeCrisisObject(world, room + 0x60);
    if (owner && READ(uint32_t, owner, 0x40) == Prisoner) return GangCrisisMember(world, owner, mask);
    return MatchCrisisGangSector(NativeRoomSector(room), category);
}

static bool stock_bangup_applies(const Byte *world, const Byte *actor) {
    const Byte *stock = world + 0x44c8 + Bangup * 14;
    const int32_t tier = READ(int32_t, actor, 0xa34);
    if (stock[0]) return true;

    bool has_stock_scope = false;
    for (uint32_t category = 2; category < 12; ++category) {
        if (!stock[category]) continue;
        if (NativeSecurityTier(category) == tier) return true;
        has_stock_scope = true;
    }
    if (!has_stock_scope || READ(int32_t, actor, 0xa18) == -1 || READ(int32_t, actor, 0xa1c) == -1)
        return false;

    Byte *home = NativePrisonerHome(actor);
    const Byte *sector = home ? NativeRoomSector(home) : NULL;
    if (!sector) return false;
    const int32_t sector_tier = READ(int32_t, sector, 0x64);
    for (uint32_t category = 2; category < 12; ++category) {
        if (!stock[category]) continue;
        const int32_t selected_sector = NativeCategorySector(category);
        if (sector_tier == 10 ? READ(Byte, sector, 0x1bd + selected_sector) : sector_tier == selected_sector)
            return true;
    }
    return false;
}

uint32_t MatchCrisisGangBangup(const Byte *actor, uint32_t category, uint32_t enabling) {
    Byte *world = current_world();
    if (!MatchCrisisGangCategory(actor, category)) return 0;
    if (enabling) return 1;
    if (GangCrisisMember(world, actor, GangCrisisMask(world, Bangup))) return 0;
    return !stock_bangup_applies(world, actor);
}

uint32_t KeepGangBangupAfterStockClear(const Byte *actor) {
    Byte *world = current_world();
    return GangCrisisMember(world, actor, GangCrisisMask(world, Bangup));
}

void RebuildCrisisSearchWithGangs(Byte *search, uint32_t flags) {
    NativeCancelCrisisSearch(search, flags);
    Byte *world = current_world();
    if (!world || search != world + 0x21a0) return;
    static const Byte actions[] = {SearchCells, Shakedown, NarcoticSearch};
    for (uint32_t index = 0; index < sizeof(actions); ++index) {
        const uint32_t action = actions[index];
        const uint32_t mask = GangCrisisMask(world, action);
        if (mask == 0xe0) {
            NativeBuildCrisisSearch(search, FirstGang + 3, action == SearchCells, action == NarcoticSearch, -1);
        } else {
            for (uint32_t group = 0; group < 3; ++group)
                if (mask & (0x20u << group))
                    NativeBuildCrisisSearch(search, FirstGang + group, action == SearchCells, action == NarcoticSearch, -1);
        }
    }
}

void BuildGangCrisisGrid(Byte *panel) {
    BuildNativeCrisisGrid(panel);
    if (!panel || !supports_action(READ(uint32_t, panel, 0xc0))) return;
    Byte *world = current_world();
    const uint32_t game_mode = mode(world);
    if (!game_mode || game_mode > 4 || (game_mode != 1 && !NativeHasDlc(10, true))) return;
    if (classic_weapons_grid(panel, world))
        FIELD(Byte, world, 0x44c8 + WeaponsFree * 14) = READ(Byte, world, 0x4614) != 0;
    Byte *icon_box = FindNativeControl(panel, &IconBox);
    if (!icon_box || READ(int32_t, icon_box, 0x10) != 14) return;
    NativeName bonebreakers = NAME("");
    bonebreakers.length = bonebreakers.capacity = 17;
    *((const char *volatile *)&bonebreakers.data.long_text) = "gang_bonebreakers";
    for (uint32_t index = 0; index < GangCount; ++index) {
        AppendNativeCrisisSector(panel, NULL, FirstGang + index);
        const NativeName *label = game_mode != 1 && index == 1 ? &bonebreakers : &GangLabels[game_mode != 1][index];
        RegisterNativeCrisisIcon(icon_box, &ButtonKeys[index], label, &EmptyName, 0);
    }
}

static void native_rectangle(float x, float y, float w, float h, uint32_t color) {
    if (!Font) return;
    typedef void (*Draw)(void *, float, float, float, float,
                         const uint32_t *, const uint32_t *, const uint32_t *, const uint32_t *);
    void **vtable = *(void ***)Font;
    ((Draw)vtable[0xa8 / sizeof(void *)])(Font, x, y, w, h, &color, &color, &color, &color);
}

void DrawGangCrisisRow(Byte *panel, const Byte *draw) {
    const Byte *control = READ(Byte *, draw, 0);
    const int32_t row = READ(int32_t, control, 0x98);
    if (row < 0 || row >= READ(int32_t, panel, 0xd4)) return;
    const uint32_t category = READ(uint32_t *, panel, 0xc8)[row * 2];
    if (!gang_category(category)) {
        NativeDrawCrisisRow(panel, draw);
        return;
    }
    Byte *world = current_world();
    const uint32_t action = READ(uint32_t, panel, 0xc0);
    if (!world || !supports_action(action)) return;
    const uint32_t group = category - FirstGang;
    const float x = READ(float, draw, 8), y = READ(float, draw, 12);
    const float w = READ(float, control, 0x20), h = READ(float, control, 0x24);
    const bool selected = (state_for(world)->enabled[action] & (1u << group)) != 0;
    const bool hovered = NativePointOverControl(READ(int32_t, panel, 8), (int32_t)x, (int32_t)y, (int32_t)w, (int32_t)h);
    if (selected || hovered) native_rectangle(x - 1, y - 1, w + 2, h + 2, 0xffffffff);
    DrawGangCategoryIcon(group, x, y, w, h);
}

void ClickGangCrisisRow(Byte *panel, uint32_t category) {
    Byte *world = current_world();
    const bool gang = gang_category(category);
    const bool classic_weapons = classic_weapons_grid(panel, world);
    if (!gang && !classic_weapons) {
        NativeClickCrisisRow(panel, category);
        return;
    }
    const uint32_t action = READ(uint32_t, panel, 0xc0);
    void *session = Game ? FIELD(void *, Game, 0xf78) : NULL;
    if (!world || !session || !supports_action(action)) return;
    typedef bool (*IsAuthoritative)(void *);
    if (!((IsAuthoritative)(*(void ***)session)[7])(session)) return;
    SetNativePlaceMode(Game + 0xc68, 0);
    CrisisState *state = state_for(world);
    if (!gang) {
        if (category == 1) state->enabled[WeaponsFree] = 0;
        if (category < 2) {
            const bool enabled = category == 0 && !READ(Byte, world, 0x4614);
            FIELD(Byte, world, 0x4614) = enabled;
            FIELD(Byte, world, 0x44c8 + WeaponsFree * 14) = enabled;
            if (enabled) NativeCrisisEscalation(world, WeaponsFree);
            NativeWeaponsFreeNotification(world, 0);
        }
        return;
    }
    const Byte selected = (Byte)(1u << (category - FirstGang));
    const bool enabled = (state->enabled[action] & selected) == 0;
    state->enabled[action] ^= selected;
    if (action != WeaponsFree) RunNativeCrisisAction(panel, category, enabled);
}

void ClearGangCrisisRows(Byte *panel) {
    Byte *world = current_world();
    const uint32_t action = READ(uint32_t, panel, 0xc0);
    if (world && supports_action(action)) {
        CrisisState *state = state_for(world);
        const Byte enabled = state->enabled[action];
        state->enabled[action] = 0;
        if (action != WeaponsFree) {
            for (uint32_t index = 0; index < GangCount; ++index)
                if (enabled & (1u << index)) RunNativeCrisisAction(panel, FirstGang + index, false);
        }
    }
    NativeClearCrisisRows(panel);
}

void ClearStockCrisisRows(Byte *panel) {
    if (READ(uint32_t, panel, 0xc0) == WeaponsFree) NativeClearCrisisRows(panel);
    else ClearGangCrisisRows(panel);
}

static void write_scope(void *root, const NativeName *key, uint32_t packed) {
    Byte *property = packed && root ? InsertSaveProperty(root, key) : NULL;
    if (property) {
        FIELD(uint32_t, property, 0x20) = 1;
        FIELD(uint32_t, property, 0x24) = packed;
    }
}

static uint32_t read_scope(void *root, const NativeName *key) {
    const Byte *property = root ? FindSaveProperty(root, key) : NULL;
    return property && READ(uint32_t, property, 0x20) == 1 ? READ(uint32_t, property, 0x24) : 0;
}

void SaveGangCrisisSelection(Byte *world, void *section, void *root) {
    NativeWriteCrisisSectors(world, section);
    const CrisisState *state = state_for(world);
    uint32_t packed = 0;
    static const Byte actions[] = {SearchCells, Shakedown, Lockdown, Bangup, RollCall, NarcoticSearch};
    for (uint32_t index = 0; index < sizeof(actions); ++index)
        packed |= (uint32_t)state->enabled[actions[index]] << (index * 4);
    write_scope(root, &SaveKey, packed);
    write_scope(root, &WeaponsSaveKey, state->enabled[WeaponsFree]);
}

void LoadGangCrisisSelection(Byte *world, void *section, void *context, void *root) {
    NativeReadCrisisSectors(world, section, context);
    CrisisState *state = state_for(NULL);
    state->world = world;
    const uint32_t weapons_free = read_scope(root, &WeaponsSaveKey);
    if (weapons_free < 16) state->enabled[WeaponsFree] = (Byte)weapons_free;
    const uint32_t packed = read_scope(root, &SaveKey);
    static const Byte actions[] = {SearchCells, Shakedown, Lockdown, Bangup, RollCall, NarcoticSearch};
    if (packed >> (sizeof(actions) * 4)) return;
    for (uint32_t index = 0; index < sizeof(actions); ++index)
        state->enabled[actions[index]] = (packed >> (index * 4)) & 15;
    const uint32_t confinement = GangCrisisMask(world, Bangup);
    if (!confinement) return;
    const int32_t count = READ(int32_t, world, 0x44b4);
    Byte *const *actors = FIELD(Byte **, world, 0x44b8);
    const Byte *alive = READ(Byte *, world, 0x44c0);
    if (!actors || !alive) return;
    for (int32_t index = 0; index < count; ++index) {
        Byte *actor = alive[index] ? actors[index] : NULL;
        if (GangCrisisMember(world, actor, confinement)) FIELD(Byte, actor, 0xb48) = 1;
    }
}

__attribute__((naked)) void SaveGangCrisisFromWorld(void) {
    __asm__("mov %r14, %r8\n\tjmp SaveGangCrisisSelection");
}

__attribute__((naked)) void LoadGangCrisisFromWorld(void) {
    __asm__("mov %r13, %r9\n\tjmp LoadGangCrisisSelection");
}
