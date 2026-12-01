/* Native top-bar control and civilian employee counters for Steam x64 10630057. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char name[16];
    uint64_t length;
    uint64_t capacity;
} ShortString;

typedef struct {
    int32_t mode;
    float value;
} Coordinate;

typedef struct {
    int32_t type, id;
    Coordinate x, y, width, height;
    ShortString name, caption;
} Control;

typedef struct Entry {
    Control *value;
    struct Entry *next, *previous;
} Entry;

typedef struct {
    uint8_t window_fields[0x70];
    Entry *head, *tail;
    int32_t count, generation, next_id;
} Layout;

typedef struct {
    const uint32_t *characters;
    uint64_t reserved;
    uint64_t length;
    uint64_t capacity;
} WideStringView;

typedef struct {
    uint16_t kind;
    uint32_t english[17];
    uint32_t chinese[17];
} Role;

_Static_assert(sizeof(Control) == 0x68 && offsetof(Control, name) == 0x28, "Native layout control");
_Static_assert(sizeof(Entry) == 0x18 && offsetof(Layout, next_id) == 0x88, "Native layout list");
_Static_assert(sizeof(WideStringView) == 0x20, "Native UTF-32 string view");

extern void *AllocateNative(size_t size);
extern Control *InitializeControl(Control *control);
extern void ApplyTopBarLayout(void *window, Layout *layout, float scale);
extern void DrawHudBackground(void *window, int32_t x, int32_t y, int32_t width, int32_t height);
extern void DrawHudCount(void *window, int32_t x, int32_t y, int32_t width, int32_t height,
                         int32_t icon, int32_t count, int32_t capacity, bool red, bool role_icon);
extern void AppendTooltipLine(void *tooltip, const WideStringView *line, uint32_t rgba, float size);
extern bool IsActorIncapacitated(const uint8_t *actor);
extern bool CanTakeStaffBreak(uint32_t kind);
extern uint64_t (*const GetTickCount64Native)(void);
extern const uint8_t *Game;
extern const uint8_t *ObjectDefinitions;
extern const int32_t ObjectDefinitionCount;
extern const ShortString GameLanguage;

enum {
    SCALED = 2,
    ENTITY = 1 << 1,
    STAFF = 1 << 8,
    GUARD = 1 << 15,
    WORKMAN_SPRITE = 854,
    CACHE_INTERVAL_MS = 500,
    LINE_CAPACITY = 144,
};

/* Native hired positions from materials.txt and materials_dlc.txt. Transfer
   drivers, dogs, outside instructors and security details have no entry. */
static const Role roles[] = {
    {0x68, U"Workmen", U"工人"},
    {0x71, U"Cooks", U"厨师"},
    {0x6e, U"Doctors", U"医生"},
    {0x73, U"Janitors", U"清洁工"},
    {0x72, U"Gardeners", U"园丁"},
    {0x173, U"Farmers", U"农民"},
    {0x6f, U"Orderlies", U"护理员"},
    {0x84, U"Wardens", U"监狱长"},
    {0x85, U"Chiefs", U"安保主管"},
    {0x86, U"Foremen", U"工头"},
    {0x87, U"Psychologists", U"心理学家"},
    {0x88, U"Psychiatrists", U"精神科医生"},
    {0x89, U"Accountants", U"会计"},
    {0x8a, U"Lawyers", U"律师"},
};

static const char staff_name[] = "StaffOverview";

enum Activity {
    BUSY, RESTING, AVAILABLE, INCAPACITATED, ON_STRIKE, NEEDS_BREAK, ACTIVITY_COUNT,
};

typedef struct {
    uint32_t busy, needs_break, resting, available;
} RoleActivity;

typedef struct {
    uint32_t status[ACTIVITY_COUNT];
    RoleActivity by_role[sizeof(roles) / sizeof(*roles)];
} StaffActivity;

typedef struct {
    const uint8_t *world;
    const uint8_t *definitions;
    uint64_t sampled_at;
    double world_clock;
    int32_t definition_count;
    uint32_t total;
    uint32_t role_totals[sizeof(roles) / sizeof(*roles)];
    StaffActivity activity;
    bool staff_needs;
} StaffHudSnapshot;

_Static_assert(sizeof(StaffHudSnapshot) == 352, "Native staff HUD writable state");
extern StaffHudSnapshot StaffHudCache;

static const uint32_t activity_names[ACTIVITY_COUNT][2][22] = {
    [BUSY] = {U"Busy", U"忙碌"},
    [RESTING] = {U"Resting", U"休息中"},
    [AVAILABLE] = {U"On standby", U"待命"},
    [INCAPACITATED] = {U"Incapacitated", U"无法行动"},
    [ON_STRIKE] = {U"On strike", U"罢工中"},
    [NEEDS_BREAK] = {U"Needs a break", U"需要休息"},
};

static bool has_name(const Control *control, const char *name, size_t length) {
    if (control->name.capacity >= sizeof(control->name.name) || control->name.length != length) return false;
    for (size_t index = 0; index < length; ++index) {
        if (control->name.name[index] != name[index]) return false;
    }
    return true;
}

static void insert_staff_control(Layout *layout) {
    Control *guards = NULL;
    Control *prisoners = NULL;
    if (layout->count < 2 || layout->count > 64 || !layout->tail) return;
    Entry *entry = layout->head;
    for (int32_t index = 0; index < layout->count && entry; ++index, entry = entry->next) {
        Control *control = entry->value;
        if (!control || has_name(control, staff_name, sizeof(staff_name) - 1)) return;
        if (has_name(control, "Guards", 6)) guards = control;
        if (has_name(control, "Prisoners", 9)) prisoners = control;
    }
    if (!guards || !prisoners || guards->type != prisoners->type || guards->x.mode != SCALED ||
        prisoners->x.mode != SCALED || guards->width.mode != SCALED || prisoners->width.mode != SCALED ||
        guards->y.mode != prisoners->y.mode || guards->y.value != prisoners->y.value ||
        guards->height.mode != prisoners->height.mode || guards->height.value != prisoners->height.value) return;

    const float gap = prisoners->x.value - guards->x.value - guards->width.value;
    const float right = prisoners->x.value + prisoners->width.value;
    const float width = (right - guards->x.value - 2.0f * gap) / 3.0f;
    if (!(guards->x.value >= 0.0f && right <= 10000.0f && gap >= 0.0f && width >= 600.0f)) return;

    Control *staff = InitializeControl(AllocateNative(sizeof(*staff)));
    Entry *last = AllocateNative(sizeof(*last));
    staff->type = guards->type;
    staff->id = layout->next_id++;
    staff->x.mode = SCALED;
    staff->x.value = guards->x.value + width + gap;
    staff->y = guards->y;
    staff->width.mode = SCALED;
    staff->width.value = width;
    staff->height = guards->height;
    staff->name.length = sizeof(staff_name) - 1;
    for (size_t index = 0; index < sizeof(staff_name); ++index) staff->name.name[index] = staff_name[index];
    guards->width.value = width;
    prisoners->x.value = staff->x.value + width + gap;
    prisoners->width.value = right - prisoners->x.value;

    last->value = staff;
    last->next = NULL;
    last->previous = layout->tail;
    layout->tail->next = last;
    layout->tail = last;
    ++layout->count;
    ++layout->generation;
}

void AddStaffLayout(void *window, Layout *layout, float scale) {
    StaffHudCache.world = NULL;
    insert_staff_control(layout);
    ApplyTopBarLayout(window, layout, scale);
}

static const uint8_t *current_world(void) {
    return Game ? *(const uint8_t *const *)(Game + 0x198) : NULL;
}

static const int32_t *staff_counts(const uint8_t *world) {
    return world ? *(const int32_t *const *)(world + 0x618) : NULL;
}

static bool eligible_role(uint32_t kind) {
    if (kind >= (uint32_t)ObjectDefinitionCount) return false;
    const uint32_t flags = *(const uint32_t *)(ObjectDefinitions + 0x198 * kind + 0x98);
    return (flags & (ENTITY | STAFF | GUARD)) == (ENTITY | STAFF);
}

static uint32_t role_count(const int32_t *counts, uint32_t kind) {
    if (!eligible_role(kind)) return 0;
    const int32_t count = counts[kind];
    return count > 0 ? (uint32_t)count : 0;
}

uint32_t CountStaff(void) {
    const int32_t *counts = staff_counts(current_world());
    if (!counts || !ObjectDefinitions || ObjectDefinitionCount <= 0) return 0;
    uint32_t total = 0;
    for (size_t index = 0; index < sizeof(roles) / sizeof(*roles); ++index) {
        total += role_count(counts, roles[index].kind);
    }
    return total;
}

static bool simplified_chinese(void) {
    static const char locale[] = "simplifiedchinese";
    if (GameLanguage.length != sizeof(locale) - 1 || GameLanguage.capacity < sizeof(GameLanguage.name)) return false;
    const char *name = *(const char *const *)GameLanguage.name;
    if (!name) return false;
    for (size_t index = 0; index < sizeof(locale) - 1; ++index) {
        if (name[index] != locale[index]) return false;
    }
    return true;
}

static int role_index(uint32_t kind) {
    if (kind < 0x68 || (kind > 0x8a && kind != 0x173)) return -1;
    for (size_t index = 0; index < sizeof(roles) / sizeof(*roles); ++index) {
        if (roles[index].kind == kind) return (int)index;
    }
    return -1;
}

/* Shared fields used by the stock cooks, janitors, gardeners and farmers HUD.
   A civilian is counted once in the main group, in descending priority below. */
static enum Activity primary_activity(const uint8_t *actor, bool on_break, bool has_staff_component) {
    if (IsActorIncapacitated(actor)) return INCAPACITATED;
    if (has_staff_component && actor[0xa89]) return ON_STRIKE;
    if (on_break || *(const int32_t *)(actor + 0x330)) return RESTING;
    if ((*(const int32_t *)(actor + 0x324) != -1 && *(const int32_t *)(actor + 0x328) != -1) ||
        *(const int32_t *)(actor + 0x320) != -1) return BUSY;
    return AVAILABLE;
}

static void gather_activity(const uint8_t *world, bool staff_needs, StaffActivity *result) {
    const int32_t count = *(const int32_t *)(world + 0x44b4);
    const uint8_t *const *actors = *(const uint8_t *const *const *)(world + 0x44b8);
    const uint8_t *occupied = *(const uint8_t *const *)(world + 0x44c0);
    if (count <= 0 || !actors || !occupied) return;

    for (int32_t slot = 0; slot < count; ++slot) {
        const uint8_t *actor = occupied[slot] ? actors[slot] : NULL;
        if (!actor) continue;
        const uint32_t kind = *(const uint32_t *)(actor + 0x40);
        const int role = role_index(kind);
        if (role < 0 || !eligible_role(kind) || !(*(const float *)(actor + 0x68) < 1.0f)) continue;
        const bool has_staff_component = actor[0x1f1] != 0;
        const bool on_break = has_staff_component && actor[0xa79];
        const enum Activity state = primary_activity(actor, on_break, has_staff_component);
        RoleActivity *detail = &result->by_role[role];
        if (state == BUSY) {
            ++detail->busy;
        } else if (state == RESTING) {
            ++detail->resting;
        } else if (state == AVAILABLE) {
            ++detail->available;
        } else {
            ++result->status[state];
        }
        if (staff_needs && (state == BUSY || state == AVAILABLE) && has_staff_component &&
            actor[0xa78] && CanTakeStaffBreak(kind)) {
            ++detail->needs_break;
        }
    }
}

/* The renderer and its same-frame hover share one snapshot. Fetch the usual
   role counters every draw and scan active actor slots at most twice a second
   while the world, staff census and needs setting are stable. */
static void update_snapshot(void) {
    StaffHudSnapshot *snapshot = &StaffHudCache;
    const uint8_t *world = current_world();
    const int32_t *counts = staff_counts(world);
    if (!counts || !ObjectDefinitions || ObjectDefinitionCount <= 0) {
        snapshot->world = NULL;
        snapshot->total = 0;
        snapshot->activity.status[AVAILABLE] = 0;
        return;
    }

    const double world_clock = *(const double *)(world + 0x80);
    const bool staff_needs = world[0x46e9] != 0;
    bool changed = world != snapshot->world || ObjectDefinitions != snapshot->definitions ||
                   ObjectDefinitionCount != snapshot->definition_count || staff_needs != snapshot->staff_needs ||
                   world_clock < snapshot->world_clock;
    uint32_t total = 0;
    for (size_t index = 0; index < sizeof(roles) / sizeof(*roles); ++index) {
        const uint32_t count = role_count(counts, roles[index].kind);
        changed |= count != snapshot->role_totals[index];
        snapshot->role_totals[index] = count;
        total += count;
    }

    const uint64_t now = GetTickCount64Native();
    if (changed || now - snapshot->sampled_at >= CACHE_INTERVAL_MS) {
        snapshot->activity = (StaffActivity){0};
        if (total) gather_activity(world, staff_needs, &snapshot->activity);
        /* During setup, an actor can appear before its role census is published. */
        uint32_t *status = snapshot->activity.status;
        for (size_t index = 0; index < sizeof(roles) / sizeof(*roles); ++index) {
            RoleActivity *role = &snapshot->activity.by_role[index];
            uint32_t remaining = snapshot->role_totals[index];
            if (role->available > remaining) role->available = remaining;
            remaining -= role->available;
            if (role->resting > remaining) role->resting = remaining;
            remaining -= role->resting;
            if (role->busy > remaining) role->busy = remaining;
            if (role->needs_break > role->busy + role->available) role->needs_break = role->busy + role->available;
            status[AVAILABLE] += role->available;
            status[RESTING] += role->resting;
            status[BUSY] += role->busy;
            status[NEEDS_BREAK] += role->needs_break;
        }
        snapshot->sampled_at = now;
    }
    snapshot->world = world;
    snapshot->definitions = ObjectDefinitions;
    snapshot->world_clock = world_clock;
    snapshot->definition_count = ObjectDefinitionCount;
    snapshot->total = total;
    snapshot->staff_needs = staff_needs;
}

void DrawStaffTile(void *window, int32_t x, int32_t y, int32_t width, int32_t height) {
    update_snapshot();
    DrawHudBackground(window, x, y, width, height);
    DrawHudCount(window, x, y, width, height, WORKMAN_SPRITE, (int32_t)StaffHudCache.activity.status[AVAILABLE],
                 (int32_t)StaffHudCache.total, false, true);
}

static uint32_t *put_text(uint32_t *tail, const uint32_t *input, const uint32_t *limit) {
    while (tail < limit && *input) *tail++ = *input++;
    return tail;
}

static uint32_t *put_count(uint32_t *tail, uint32_t count) {
    *tail++ = ':';
    *tail++ = ' ';
    uint32_t digits[10];
    size_t digit_count = 0;
    do {
        digits[digit_count++] = '0' + count % 10;
        count /= 10;
    } while (count);
    while (digit_count) *tail++ = digits[--digit_count];
    return tail;
}

static void add_line(void *tooltip, const uint32_t *text, size_t length, uint32_t rgba, float size) {
    const WideStringView line = {text, 0, length, LINE_CAPACITY - 1};
    AppendTooltipLine(tooltip, &line, rgba, size);
}

static void add_count(void *tooltip, const uint32_t *caption, uint32_t count, uint32_t rgba, float size) {
    uint32_t text[LINE_CAPACITY];
    uint32_t *tail = put_text(text, caption, text + LINE_CAPACITY - 13);
    tail = put_count(tail, count);
    *tail = 0;
    add_line(tooltip, text, (size_t)(tail - text), rgba, size);
}

static void add_heading(void *tooltip, const uint32_t *caption) {
    size_t length = 0;
    while (caption[length]) ++length;
    add_line(tooltip, caption, length, 0xff00ffff, 17.0f);
}

static uint32_t *put_stat(uint32_t *tail, const uint32_t *name, uint32_t count, const uint32_t *end) {
    return put_count(put_text(tail, name, end), count);
}

static void add_activity_line(void *tooltip, const uint32_t *name, uint32_t total, const RoleActivity *role, bool chinese) {
    uint32_t text[LINE_CAPACITY];
    const uint32_t *const end = text + LINE_CAPACITY;
    const uint32_t *const separator = U"  |  ";
    /* Role name, five 32-bit counts, four separators and the actual labels. */
    _Static_assert(LINE_CAPACITY >= 16 + 5 * 12 + 4 * 5 + 4 + 13 + 7 + 10 + 1, "Staff activity row size");
    uint32_t *tail = text;
    if (name) {
        tail = put_stat(tail, name, total, end);
        tail = put_text(tail, separator, end);
    }
    tail = put_stat(tail, activity_names[BUSY][chinese], role->busy, end);
    if (name) {
        tail = put_text(tail, separator, end);
        tail = put_stat(tail, activity_names[NEEDS_BREAK][chinese], role->needs_break, end);
    }
    tail = put_text(tail, separator, end);
    tail = put_stat(tail, activity_names[RESTING][chinese], role->resting, end);
    tail = put_text(tail, separator, end);
    tail = put_stat(tail, activity_names[AVAILABLE][chinese], role->available, end);
    *tail = 0;
    add_line(tooltip, text, (size_t)(tail - text), 0xffffffff, 16.0f);
}

void ShowStaffTooltip(void *tooltip) {
    const StaffHudSnapshot *snapshot = &StaffHudCache;
    const bool chinese = simplified_chinese();
    add_count(tooltip, chinese ? U"其他员工" : U"Other staff", snapshot->world ? snapshot->total : 0, 0xff00ffff, 20.0f);
    if (!snapshot->world) return;

    const uint32_t *status = snapshot->activity.status;
    const RoleActivity summary = {status[BUSY], status[NEEDS_BREAK], status[RESTING], status[AVAILABLE]};
    add_activity_line(tooltip, NULL, 0, &summary, chinese);
    add_count(tooltip, activity_names[NEEDS_BREAK][chinese], summary.needs_break,
              summary.needs_break ? 0xff00ffff : 0xffffffff, 15.0f);
    for (enum Activity state = INCAPACITATED; state <= ON_STRIKE; ++state) {
        if (status[state]) add_count(tooltip, activity_names[state][chinese], status[state], 0xffffffff, 15.0f);
    }

    add_heading(tooltip, chinese ? U"按岗位统计" : U"By role");
    for (size_t index = 0; index < sizeof(roles) / sizeof(*roles); ++index) {
        const Role *role = &roles[index];
        const uint32_t count = snapshot->role_totals[index];
        if (count) {
            add_activity_line(tooltip, chinese ? role->chinese : role->english, count, &snapshot->activity.by_role[index], chinese);
        }
    }
}
