/* Extend the native Custom Sector brush with a separate, optional gang mask. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t Byte;
typedef struct {
    union { char text[16]; const char *long_text; } data;
    uint64_t length, capacity;
} NativeName;
typedef struct { const uint32_t *text; uint64_t reserved, length, capacity; } WideText;
typedef struct { int32_t mode; float value; } Coordinate;
typedef struct {
    int32_t type, id;
    Coordinate x, y, width, height;
    NativeName name, caption;
} Descriptor;
typedef struct Entry { Descriptor *item; struct Entry *next, *previous; } Entry;
typedef struct {
    float width, height;
    Byte other[0x68];
    Entry *head, *tail;
    int32_t count, generation, next_id;
} Layout;
typedef struct {
    Byte *panel;
    Byte choices[4];
    uint32_t mask;
    bool edited;
} Editor;

_Static_assert(sizeof(Descriptor) == 0x68 && offsetof(Layout, next_id) == 0x88, "native dialog descriptors");
_Static_assert(sizeof(Editor) == 24, "custom sector editor state");

extern Editor CustomGangEditor;
extern Byte *const Game;
extern const NativeName GameLanguage;
extern void *const LanguageLibrary;
extern bool NativeHasDlc(uint32_t id, bool enabled);
extern void *NativeAllocate(size_t size);
extern Descriptor *NativeInitializeControl(Descriptor *control);
extern void NativeApplyLayout(Byte *panel, Layout *layout, float scale);
extern Byte *NativeFindControl(Byte *panel, const NativeName *name);
extern void NativeWindowInput(Byte *panel, const Byte *event);
extern const WideText *NativeTranslate(void *unused, const NativeName *name);
extern void AssignWideCaption(void *destination, const WideText *source, uint64_t start, uint64_t count);
extern void NativeSetSectorClass(Byte *sector, int32_t category, const Byte *tiers);
extern void NativeSetSectorGangMask(Byte *sector, uint32_t mask);
extern bool NativeGangSectorAllowed(Byte *sector);

#define NAME(s) {{.text = s}, sizeof(s) - 1, 15}
#define FIELD(type, base, offset) (*(type *)((base) + (offset)))

static const NativeName Checks[] = {
    NAME("QoLSectorRed"), NAME("QoLSectorGreen"), NAME("QoLSectorBlue"), NAME("QoLSectorAll"),
};
static const NativeName Labels[] = {
    NAME("QoLSectRedName"), NAME("QoLSectGreenLbl"), NAME("QoLSectBlueLbl"), NAME("QoLSectAllLbl"),
};
static const NativeName Localized[2][3] = {
    {NAME("gang_red"), NAME("gang_green"), NAME("gang_blue")},
    {NAME("gang_vipers"), NAME(""), NAME("gang_jackals")},
};

static bool name_equal(const NativeName *left, const NativeName *right) {
    if (left->length != right->length) return false;
    const char *a = left->capacity < 16 ? left->data.text : left->data.long_text;
    const char *b = right->capacity < 16 ? right->data.text : right->data.long_text;
    if (!a || !b) return false;
    for (uint64_t i = 0; i < right->length; ++i)
        if (a[i] != b[i]) return false;
    return true;
}

static uint32_t gang_mode(void) {
    const Byte *world = Game ? FIELD(Byte *, Game, 0x198) : NULL;
    return world ? FIELD(uint32_t, world, 0x4644) : 0;
}

static bool show_gangs(uint32_t mode) {
    return mode == 1 || (mode >= 2 && mode <= 4 && NativeHasDlc(10, true));
}

static void set_gang_caption(Byte *control, uint32_t mode, uint32_t index) {
    NativeName chinese = NAME("");
    chinese.length = chinese.capacity = 17;
    *((const char *volatile *)&chinese.data.long_text) = "simplifiedchinese";
    const bool cn = name_equal(&GameLanguage, &chinese);
    static const uint32_t fallbacks[2][2][4][19] = {
        {{U"Red", U"Green", U"Blue", U"All Gangs"}, {U"红帮", U"绿帮", U"蓝帮", U"所有帮派"}},
        {{U"The Vipers", U"The Bone Breakers", U"The Jackals", U"All Gangs"},
         {U"毒蛇帮", U"碎骨帮", U"豺狼帮", U"所有帮派"}},
    };
    const uint32_t *letters = fallbacks[mode != 1][cn][index];
    uint64_t length = 0;
    while (letters[length]) ++length;
    const WideText fallback = {letters, 0, length, length < 4 ? 4 : length};
    const WideText *text = &fallback;
    if (index < 3 && LanguageLibrary) {
        NativeName bonebreakers = NAME("");
        bonebreakers.length = bonebreakers.capacity = 17;
        *((const char *volatile *)&bonebreakers.data.long_text) = "gang_bonebreakers";
        const NativeName *key = mode != 1 && index == 1 ? &bonebreakers : &Localized[mode != 1][index];
        const WideText *local = NativeTranslate(NULL, key);
        if (local && local->length) text = local;
    }
    AssignWideCaption(control + 0x30, text, 0, UINT64_MAX);
}

static void add_control(Layout *layout, const Descriptor *model, const NativeName *name, int32_t type, float y) {
    Descriptor *item = NativeInitializeControl(NativeAllocate(sizeof(*item)));
    item->type = type;
    item->id = layout->next_id++;
    item->x = model->x;
    item->y = (Coordinate){model->y.mode, y};
    item->width = model->width;
    item->height = model->height;
    item->name = *name;
    Entry *entry = NativeAllocate(sizeof(*entry));
    *entry = (Entry){item, NULL, layout->tail};
    layout->tail->next = entry;
    layout->tail = entry;
    ++layout->count;
    ++layout->generation;
}

void LayoutCustomGangSector(Byte *panel, Layout *layout, float scale) {
    const uint32_t mode = gang_mode();
    if (!layout || !layout->tail || !show_gangs(mode)) {
        CustomGangEditor = (Editor){0};
        NativeApplyLayout(panel, layout, scale);
        return;
    }
    const Descriptor *check_model = NULL, *caption_model = NULL;
    bool controls_added = false;
    static const NativeName check_key = NAME("MinSec");
    static const NativeName caption_key = NAME("MinSecCaption");
    for (const Entry *entry = layout->head; entry; entry = entry->next) {
        if (name_equal(&entry->item->name, &check_key)) check_model = entry->item;
        if (name_equal(&entry->item->name, &caption_key)) caption_model = entry->item;
        if (name_equal(&entry->item->name, &Checks[0])) controls_added = true;
    }
    if (!check_model || !caption_model) {
        NativeApplyLayout(panel, layout, scale);
        return;
    }
    if (CustomGangEditor.panel != panel || !FIELD(Byte, Game, 0xc68 + 0x235))
        CustomGangEditor = (Editor){.panel = panel};
    if (!controls_added) {
        const float start = layout->height + 2.0f;
        layout->height += 100.0f;
        for (uint32_t i = 0; i < 4; ++i) {
            const float y = start + 24.0f * i;
            add_control(layout, check_model, &Checks[i], 5, y);
            add_control(layout, caption_model, &Labels[i], 3, y);
        }
    }
    NativeApplyLayout(panel, layout, scale);
    for (uint32_t i = 0; i < 4; ++i) {
        Byte *control = NativeFindControl(panel, &Checks[i]);
        if (!control || FIELD(int32_t, control, 0x10) != 5) continue;
        FIELD(Byte *, control, 0x98) = &CustomGangEditor.choices[i];
        FIELD(Byte, control, 0x28) = 1;
        Byte *caption = NativeFindControl(panel, &Labels[i]);
        if (caption && FIELD(int32_t, caption, 0x10) == 3) set_gang_caption(caption, mode, i);
    }
}

void ClickCustomGangSector(Byte *panel, const Byte *event) {
    Editor *editor = &CustomGangEditor;
    const bool active = editor->panel == panel && Game;
    const Byte old_all = editor->mask == 0xe0;
    NativeWindowInput(panel, event);
    // Consume only the change event emitted by the stock checkbox, once per click.
    if (!active || FIELD(int32_t, event, 0) != 15) return;
    uint32_t mask = 0;
    if (old_all != editor->choices[3]) {
        const Byte all = editor->choices[3] != 0;
        for (uint32_t i = 0; i < 3; ++i) editor->choices[i] = all;
    }
    for (uint32_t i = 0; i < 3; ++i)
        if (editor->choices[i]) mask |= 0x20u << i;
    editor->choices[3] = mask == 0xe0;
    if (mask != editor->mask) {
        editor->mask = mask;
        editor->edited = true;
    }
}

void ApplyCustomGangSector(Byte *sector, int32_t category, const Byte *tiers) {
    NativeSetSectorClass(sector, category, tiers);
    const Editor *editor = &CustomGangEditor;
    if (!Game || !FIELD(Byte, Game, 0xc68 + 0x235) || !editor->edited || !show_gangs(gang_mode())) return;
    const uint32_t stock = FIELD(uint32_t, sector, 0x1cc);
    const uint32_t combined = (stock & ~0xe0u) | editor->mask;
    if (stock != combined && (!editor->mask || NativeGangSectorAllowed(sector)))
        NativeSetSectorGangMask(sector, combined);
}
