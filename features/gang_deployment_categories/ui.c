/* Add the active gangs as native prisoner sectors on the Deployment page. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    union { char inline_text[16]; const char *long_text; } value;
    uint64_t length, capacity;
} NativeName;

typedef struct {
    const uint32_t *characters;
    uint64_t reserved, length, capacity;
} WideName;

typedef struct {
    int32_t mode, subtype;
    uint32_t enabled;
} Entry;

typedef struct {
    Entry *items;
    int32_t capacity, count;
} Entries;

typedef struct {
    uint8_t fields[0xc0];
    int32_t kind, padding;
    Entries entries;
} Toolbar;

enum {
    DeploymentToolbar = 8, StaffOnlySector = 30, GangSegregation = 0x23,
    SwitchDeploymentPage = 9999, FirstGangBrush = 0x100, GangCount = 3, AllGangs = GangCount,
    Legacy = 1, FirstDlcMode = 2, LastDlcMode = 4,
};

_Static_assert(sizeof(Entry) == 12 && offsetof(Toolbar, entries) == 0xc8, "native deployment list");

extern uint8_t *const Game;
extern void *const Font;
extern const uint32_t GangDefinitions[];
extern const NativeName GameLanguage;
extern WideName GangTitleText;
extern bool NativeHasDlc(uint32_t id, bool enabled);
extern void *FindNativeControl(void *window, const NativeName *name);
extern int NativeInsertDeploymentEntry(Entries *entries, const Entry *entry, int position);
extern NativeName *JoinNativeName(NativeName *out, const char *prefix, const NativeName *suffix);
extern NativeName *InitializeNativeName(NativeName *out, const char *name);
extern const WideName *FindNativeTranslation(void *language, const NativeName *name);
extern void *FindNativeAtlasSprite(void *atlas, const NativeName *name);
extern void SelectNativeDeploymentTool(uint8_t *tool, int mode, int subtype);
extern void OpenNativeGangSegregation(uint8_t *tool);
extern void CloseNativeGangSegregation(uint8_t *tool);

static const struct {
    char key[20];
    char icon[24];
    uint32_t icon_length;
} GangLabels[][GangCount] = {
    {
        {"gang_red", "GangSymbol_Red", 14},
        {"gang_green", "GangSymbol_Green", 16},
        {"gang_blue", "GangSymbol_Blue", 15},
    },
    {
        {"gang_vipers", "GangSymbol_Vipers", 17},
        {"gang_bonebreakers", "GangSymbol_BoneBreakers", 23},
        {"gang_jackals", "GangSymbol_Jackals", 18},
    },
};

static const char AllGangsKey[] = "qol_all_gangs";

static bool is_name(const NativeName *name, const char *text, size_t length) {
    if (name->length != length) return false;
    const char *value = name->capacity < 16 ? name->value.inline_text : name->value.long_text;
    if (!value) return false;
    for (size_t index = 0; index < length; ++index)
        if (value[index] != text[index]) return false;
    return true;
}

static int group_index(int32_t subtype) {
    const uint32_t index = (uint32_t)subtype - FirstGangBrush;
    return index <= AllGangs ? (int)index : -1;
}

static int gang_mode(void) {
    const uint8_t *world = Game ? *(uint8_t **)(Game + 0x198) : NULL;
    return world ? *(const int32_t *)(world + 0x4644) : 0;
}

static uint32_t group_mask(int index) {
    return index == AllGangs ? 0xe0u : 0x20u << index;
}

void *AddGangDeploymentRows(Toolbar *toolbar, const NativeName *name) {
    if (toolbar && toolbar->kind == DeploymentToolbar && Game) {
        if (!Game[0xcc0]) {
            uint8_t *tool = Game + 0xc68;
            if (*(int32_t *)(tool + 0x74) == GangSegregation && group_index(*(int32_t *)(tool + 0x78)) >= 0)
                SelectNativeDeploymentTool(tool, -1, -1);
            return FindNativeControl(toolbar, name);
        }
        const int mode = gang_mode();
        if (mode == Legacy || (mode >= FirstDlcMode && mode <= LastDlcMode && NativeHasDlc(10, true))) {
            Entries *entries = &toolbar->entries;
            int position = 0;
            for (; position < entries->count; ++position) {
                const int32_t tool = entries->items[position].mode;
                if ((tool >= StaffOnlySector && tool <= GangSegregation) || tool == SwitchDeploymentPage) break;
            }
            for (int index = 0; index <= AllGangs; ++index) {
                const Entry entry = {GangSegregation, FirstGangBrush + index, 1};
                NativeInsertDeploymentEntry(entries, &entry, position + index);
            }
        }
    }
    return FindNativeControl(toolbar, name);
}

NativeName *BuildGangDeploymentLabel(NativeName *out, const char *prefix,
                                     const NativeName *suffix, int subtype) {
    const int index = group_index(subtype);
    if (index < 0) return JoinNativeName(out, prefix, suffix);
    return InitializeNativeName(out, index == AllGangs ? AllGangsKey : GangLabels[gang_mode() != Legacy][index].key);
}

const WideName *FindGangDeploymentTitle(void *language, const NativeName *name) {
    if (!is_name(name, AllGangsKey, sizeof(AllGangsKey) - 1)) return FindNativeTranslation(language, name);
    const bool chinese = is_name(&GameLanguage, "simplifiedchinese", 17);
    const uint64_t length = chinese ? 4 : 9;
    GangTitleText = (WideName){chinese ? U"所有帮派" : U"All Gangs", 0, length, length};
    return &GangTitleText;
}

static const char AllGangsSprite[] = "DeployGangSegregation";

static void *find_gang_sprite(void *atlas, uint32_t index) {
    const int variant = gang_mode() != Legacy;
    const char *text = index == AllGangs ? AllGangsSprite : GangLabels[variant][index].icon;
    const size_t length = index == AllGangs ? sizeof(AllGangsSprite) - 1 : GangLabels[variant][index].icon_length;
    NativeName icon;
    *((const char *volatile *)&icon.value.long_text) = text;
    icon.length = length;
    icon.capacity = 23;
    return FindNativeAtlasSprite(atlas, &icon);
}

void *FindGangDeploymentSprite(void *atlas, const NativeName *name, int subtype, int mode) {
    const int index = group_index(subtype);
    if (mode != GangSegregation || index < 0 || !Game) return FindNativeAtlasSprite(atlas, name);
    if (index != AllGangs && atlas != Game + 0xdc0) return NULL;
    void *sprite = find_gang_sprite(atlas, (uint32_t)index);
    return sprite ? sprite : FindNativeAtlasSprite(atlas, name);
}

void DrawGangCategoryIcon(uint32_t index, float x, float y, float width, float height) {
    if (!Game || !Font || index > AllGangs) return;
    const uint8_t *atlas = Game + 0xdc0;
    const uint8_t *sprite;
    if (index == AllGangs) {
        atlas = Game + 0xd40;
        sprite = find_gang_sprite((void *)atlas, index);
        if (!sprite) {
            atlas = Game + 0xdc0;
            sprite = find_gang_sprite((void *)atlas, index);
        }
    } else {
        sprite = find_gang_sprite((void *)atlas, index);
    }
    void *texture = *(void *const *)atlas;
    if (!sprite || !texture || *(const int32_t *)(atlas + 8) == -1 ||
        *(const int32_t *)(atlas + 12) == -1) return;
    const int32_t *rectangle = (const int32_t *)(sprite + 0x20);
    const float source_width = (float)rectangle[2], source_height = (float)rectangle[3];
    if (source_width <= 0 || source_height <= 0) return;
    const float scale = width * source_height < height * source_width
        ? width / source_width : height / source_height;
    const float w = source_width * scale, h = source_height * scale;
    const float *uv = (const float *)(atlas + 0x60);
    const float u = rectangle[0] * uv[0] + uv[2];
    const float du = source_width * uv[0] - 2 * uv[2];
    const float dv = source_height * uv[1] - 2 * uv[3];
    const float v = 1.0f - (rectangle[1] * uv[1] + uv[3]) - dv;
    const uint32_t stock_id = (gang_mode() == Legacy ? 2u : 5u) + index;
    const uint32_t tint = index == AllGangs ? 0xffffffff : GangDefinitions[stock_id * (0xc8 / sizeof(uint32_t))];
    typedef void (*Draw)(void *, void *, float, float, float, float, const uint32_t *,
                         float, float, float, float, float, bool, bool);
    void **vtable = *(void ***)Font;
    ((Draw)vtable[0x128 / sizeof(void *)])(Font, texture, x + (width - w) / 2, y + (height - h) / 2,
                                           w, h, &tint, 0, u, v, du, dv, true, false);
}

void ActivateGangBrush(uint8_t *tool) {
    const int index = group_index(*(int32_t *)(tool + 0x78));
    if (index < 0) OpenNativeGangSegregation(tool);
    else *(uint32_t *)(tool + 0x68) = group_mask(index);
}

void ReplaceOpenGangBrush(uint8_t *tool) {
    CloseNativeGangSegregation(tool);
    const int index = group_index(*(int32_t *)(tool + 0x78));
    if (index >= 0) *(uint32_t *)(tool + 0x68) = group_mask(index);
}

/* The original call sites hold the row offset or subtype in saved registers. */
__attribute__((naked)) void BuildGangDeploymentListLabel(void) {
    __asm__("mov 0xc8(%r13), %r11\n\t"
            "mov 4(%r11,%r12), %r9d\n\t"
            "jmp BuildGangDeploymentLabel");
}

__attribute__((naked)) void BuildGangDeploymentHoverLabel(void) {
    __asm__("mov -0x4c(%rbp), %r9d\n\t"
            "jmp BuildGangDeploymentLabel");
}

__attribute__((naked)) void FindGangDeploymentRowSprite(void) {
    __asm__("mov -0x80(%rbp), %r8d\n\t"
            "mov %edi, %r9d\n\t"
            "jmp FindGangDeploymentSprite");
}

/* Preserve the original stack argument and tint only our native emblem draw. */
__attribute__((naked)) void TintGangDeploymentIcon(void) {
    __asm__("mov %rdx, 0x38(%rsp)\n\t"
            "cmpl $8, 0xc0(%r13)\n\t"
            "jne 2f\n\t"
            "cmp $0x23, %edi\n\t"
            "jne 2f\n\t"
            "mov -0x80(%rbp), %eax\n\t"
            "sub $0x100, %eax\n\t"
            "cmp $2, %eax\n\t"
            "ja 2f\n\t"
            "lea 5(%rax), %edx\n\t"
            "mov Game(%rip), %rax\n\t"
            "test %rax, %rax\n\t"
            "je 2f\n\t"
            "mov 0x198(%rax), %rax\n\t"
            "test %rax, %rax\n\t"
            "je 2f\n\t"
            "cmpl $1, 0x4644(%rax)\n\t"
            "jne 1f\n\t"
            "sub $3, %edx\n\t"
            "1: imul $0xc8, %edx, %eax\n\t"
            "lea GangDefinitions(%rip), %rdx\n\t"
            "mov (%rdx,%rax), %eax\n\t"
            "mov 0x38(%rsp), %rdx\n\t"
            "mov %eax, (%rdx)\n\t"
            "2: mov 0x38(%rsp), %rdx\n\t"
            "ret");
}

/* ZF skips the ordinary security reset as the caller clears gang segregation. */
__attribute__((naked)) void TestGangBrushClear(void) {
    __asm__("cmpl $0x23, 0x74(%rdi)\n\t"
            "jne 1f\n\t"
            "mov 0x78(%rdi), %edx\n\t"
            "sub $0x100, %edx\n\t"
            "cmp $3, %edx\n\t"
            "ja 1f\n\t"
            "xor %edx, %edx\n\t"
            "ret\n\t"
            "1: mov $0, %edx\n\t"
            "cmpl $0, 0x64(%rax)\n\t"
            "ret");
}
