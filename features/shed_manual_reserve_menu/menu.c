/* Build and handle stock-style Shed reserve buttons. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t Byte;

typedef struct {
    union { char local[16]; const char *external; } data;
    uint64_t length, capacity;
} NativeName;

typedef struct {
    const uint32_t *characters;
    uint64_t reserved, length, capacity;
} WideText;

extern Byte *const Game;
extern const NativeName GameLanguage;
extern void AppendContextItem(void *menu, const NativeName *name, int32_t type, const WideText *caption);
extern void CopyNativeCaption(void *destination, const WideText *source, uint64_t start, uint64_t count);
extern bool FarmPurchasePolicyEnabled(void);
extern bool FarmSeedPolicyEnabled(void);
extern uint32_t ReadManualFertilizerReserve(const Byte *world);
extern uint32_t ReadManualSeedReserve(const Byte *world);
extern int32_t ReadShedManualFertilizerSetting(const Byte *shed);
extern int32_t ReadShedManualSeedSetting(const Byte *shed);
extern void CycleShedManualFertilizerSetting(Byte *shed);
extern void CycleShedManualSeedSetting(Byte *shed);

enum { Shed = 0x179, NativeButton = 1, NameOffset = 0x70, CaptionOffset = 0x30 };
static const NativeName fertilizer_key = {{.local = "QOLFRES"}, 7, 15};
static const NativeName seed_key = {{.local = "QOLSRES"}, 7, 15};

#define FIELD(type, source, offset) (*(type const *)((source) + (offset)))

static const Byte *current_world(void) {
    return Game ? FIELD(const Byte *, Game, 0x198) : NULL;
}

static bool can_configure(const Byte *shed) {
    return shed && FIELD(uint32_t, shed, 0x40) == Shed && shed[0x1e8] &&
           !shed[0x6c] && !shed[0x70] && !FIELD(uint32_t, shed, 0xa8);
}

static bool chinese_language(void) {
    const char tag[] = "simplifiedchinese";
    if (GameLanguage.length != sizeof(tag) - 1 || GameLanguage.capacity < 16 || !GameLanguage.data.external) return false;
    for (size_t i = 0; i < sizeof(tag) - 1; ++i)
        if (GameLanguage.data.external[i] != tag[i]) return false;
    return true;
}

static uint32_t *write_text(uint32_t *buffer, const uint32_t *text) {
    while (*text) *buffer++ = *text++;
    return buffer;
}

static WideText reserve_caption(uint32_t buffer[48], const Byte *world, const Byte *shed, bool seed) {
    const bool chinese = chinese_language();
    const int32_t local = seed ? ReadShedManualSeedSetting(shed) : ReadShedManualFertilizerSetting(shed);
    const bool inherited = local < 0;
    uint32_t value = inherited ? (seed ? ReadManualSeedReserve(world) : ReadManualFertilizerReserve(world)) : (uint32_t)local;
    if (value > 100) value = 100;

    const uint32_t *prefix = chinese ? (seed ? U"种子人工备用：" : U"肥料人工备用：") :
                                      (seed ? U"Seed reserve: " : U"Fertilizer reserve: ");
    uint32_t *next = write_text(buffer, prefix);
    if (value >= 100) *next++ = '1';
    if (value >= 10) *next++ = '0' + value / 10 % 10;
    *next++ = '0' + value % 10;
    if (chinese) {
        next = write_text(next, seed ? U" 粒" : U" 袋");
        next = write_text(next, inherited ? U"（政策）" : U"（本屋）");
    } else {
        next = write_text(next, inherited ? U" (Policy)" : U" (Shed)");
    }
    *next = 0;
    const uint64_t length = (uint64_t)(next - buffer);
    return (WideText){buffer, 0, length, length};
}

static void append_reserve(void *menu, const Byte *world, const Byte *shed, bool seed) {
    uint32_t buffer[48];
    const WideText caption = reserve_caption(buffer, world, shed, seed);
    AppendContextItem(menu, seed ? &seed_key : &fertilizer_key, NativeButton, &caption);
}

void AppendShedReserveButtons(void *menu, const Byte *shed) {
    if (!menu || !can_configure(shed)) return;
    const Byte *world = current_world();
    if (!world) return;
    if (FarmPurchasePolicyEnabled()) append_reserve(menu, world, shed, false);
    if (FarmSeedPolicyEnabled()) append_reserve(menu, world, shed, true);
}

static bool button_matches(const NativeName *name, const NativeName *key) {
    if (name->length != key->length || name->capacity != key->capacity) return false;
    for (uint64_t i = 0; i <= key->length; ++i)
        if (name->data.local[i] != key->data.local[i]) return false;
    return true;
}

bool HandleShedReserveClick(Byte *shed, Byte *button) {
    if (!shed || FIELD(uint32_t, shed, 0x40) != Shed || !button ||
        FIELD(int32_t, button, 0x10) != NativeButton) return false;
    const NativeName *name = (const NativeName *)(button + NameOffset);
    const bool seed = button_matches(name, &seed_key);
    if (!seed && !button_matches(name, &fertilizer_key)) return false;
    const Byte *world = current_world();
    if (!world || !can_configure(shed) || !(seed ? FarmSeedPolicyEnabled() : FarmPurchasePolicyEnabled())) return true;

    if (seed) CycleShedManualSeedSetting(shed);
    else CycleShedManualFertilizerSetting(shed);
    uint32_t buffer[48];
    const WideText caption = reserve_caption(buffer, world, shed, seed);
    CopyNativeCaption(button + CaptionOffset, &caption, 0, UINT64_MAX);
    return true;
}
