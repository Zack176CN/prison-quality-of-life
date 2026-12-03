/* Summarize the expanded Shed's stock while retaining native seed names. */
#include <stdbool.h>
#include <stdint.h>

typedef uint8_t Byte;

typedef struct {
    union { char inline_text[16]; const char *long_text; } value;
    uint64_t length, capacity;
} NativeName;

typedef struct {
    union { uint32_t inline_text[4]; const uint32_t *long_text; } value;
    uint64_t length, capacity;
} WideText;

#define FIELD(type, object, offset) (*(type const *)((object) + (offset)))

extern void RenderNativeStock(const Byte *object, const Byte *definition, void *tooltip, bool show_capacity);
extern const Byte *ResolveShedCargo(const Byte *world, const uint64_t *id);
extern void AppendStyledShedTooltipLine(void *tooltip, const WideText *line, int32_t style);
extern const WideText *FindShedTranslation(void *unused, const NativeName *key);
extern const Byte *Game;
extern const void *LanguageLibrary;
extern const NativeName GameLanguage;
extern const char CompostNameKey[], PremiumNameKey[];
extern const int32_t ShedFertilizerCapacity;
extern bool ReadShedReserveSummary(const Byte *shed, uint32_t totals[6]);

enum { SHED = 0x179, COMPOST = 0x174, PREMIUM = 0x1aa, MAX_SLOTS = 34, LINE_CAPACITY = 92 };

static bool chinese(void) {
    static const char name[] = "simplifiedchinese";
    if (GameLanguage.length != sizeof(name) - 1 || GameLanguage.capacity < 16) return false;
    const char *language = GameLanguage.value.long_text;
    if (!language) return false;
    for (unsigned i = 0; i < sizeof(name) - 1; ++i) {
        if (language[i] != name[i]) return false;
    }
    return true;
}

static void fertilizer_label(uint32_t *text, unsigned *length, bool premium, bool use_chinese) {
    if (!use_chinese && LanguageLibrary) {
        const uint64_t size = premium ? sizeof("object_HighQualityFertilizer") - 1 : sizeof("object_CompostFertilizer") - 1;
        const NativeName key = {{.long_text = premium ? PremiumNameKey : CompostNameKey}, size, size};
        const WideText *name = FindShedTranslation(0, &key);
        if (name && name->length && name->length <= LINE_CAPACITY - 28) {
            const uint32_t *letters = name->capacity < 4 ? name->value.inline_text : name->value.long_text;
            if (letters) {
                for (unsigned i = 0; i < name->length; ++i) text[(*length)++] = letters[i];
                return;
            }
        }
    }
    const uint32_t *label = use_chinese ? (premium ? U"优质肥料" : U"堆肥") :
                                             (premium ? U"High Quality Fertilizer" : U"Compost Fertilizer");
    while (*label) text[(*length)++] = *label++;
}

static void append_units(uint32_t *text, unsigned *length, uint64_t units) {
    uint32_t digits[20];
    unsigned count = 0;
    do {
        digits[count++] = '0' + (uint32_t)(units % 10);
        units /= 10;
    } while (units);
    while (count) text[(*length)++] = digits[--count];
}

static void append_stock(void *tooltip, uint64_t units, bool premium, bool use_chinese) {
    uint32_t text[LINE_CAPACITY];
    unsigned length = 0;
    fertilizer_label(text, &length, premium, use_chinese);
    text[length++] = use_chinese ? U'：' : ':';
    if (!use_chinese) text[length++] = ' ';
    append_units(text, &length, units);
    text[length++] = '/';
    append_units(text, &length, (uint32_t)ShedFertilizerCapacity);
    text[length] = 0;
    const WideText line = {{.long_text = text}, length, LINE_CAPACITY - 1};
    AppendStyledShedTooltipLine(tooltip, &line, 1);
}

static void append_reserve(void *tooltip, const uint32_t totals[3], bool seeds, bool use_chinese) {
    uint32_t text[LINE_CAPACITY];
    unsigned length = 0;
    const uint32_t *labels[3] = {
        use_chinese ? (seeds ? U"种子  设备 " : U"肥料  设备 ") :
                      (seeds ? U"Seeds  Device " : U"Fertilizer  Device "),
        use_chinese ? U"  人工 " : U"  Manual ",
        use_chinese ? U"  已领 " : U"  Issued ",
    };
    for (unsigned i = 0; i < 3; ++i) {
        for (const uint32_t *letter = labels[i]; *letter; ++letter) text[length++] = *letter;
        append_units(text, &length, totals[i]);
    }
    text[length] = 0;
    const WideText line = {{.long_text = text}, length, LINE_CAPACITY - 1};
    AppendStyledShedTooltipLine(tooltip, &line, 1);
}

static bool shed_stock(const Byte *world, const Byte *object, int32_t slot,
                       uint32_t *kind, int32_t *units) {
    const uint64_t *handles = (const uint64_t *)(object + 0xd8);
    for (int32_t previous = 0; previous < slot; ++previous) {
        if (handles[previous] == handles[slot]) return false;
    }
    const Byte *cargo = ResolveShedCargo(world, handles + slot);
    if (!cargo || FIELD(uint64_t, cargo, 0x98) != FIELD(uint64_t, object, 0x38)) return false;
    const uint32_t type = FIELD(uint32_t, cargo, 0x40);
    *units = type == 2 ? FIELD(int32_t, cargo, 0x23c) : 1;
    *kind = type == 2 || (type == 1 && !cargo[0x23d]) ? FIELD(uint32_t, cargo, 0x238) : type;
    return *units > 0;
}

int32_t SumShedSeedRow(const Byte *object, const Byte *definition, uint32_t product, int32_t current_slot) {
    const Byte *world = Game ? FIELD(Byte *, Game, 0x198) : 0;
    const int32_t slots = FIELD(int32_t, definition, 0x7c);
    if (!world || current_slot < 0 || current_slot >= slots || slots > MAX_SLOTS) return 0;

    uint32_t kind;
    int32_t units;
    if (!shed_stock(world, object, current_slot, &kind, &units) || kind != product) return 0;
    int64_t total = units;
    for (int32_t slot = 0; slot < slots; ++slot) {
        if (slot == current_slot || !shed_stock(world, object, slot, &kind, &units) || kind != product) continue;
        if (slot < current_slot) return 0;
        total += units;
    }
    return total <= INT32_MAX ? (int32_t)total : INT32_MAX;
}

void RenderExpandedShedStock(const Byte *object, const Byte *definition, void *tooltip, bool show_capacity) {
    RenderNativeStock(object, definition, tooltip, show_capacity);
    if (FIELD(uint32_t, object, 0x40) != SHED) return;
    const Byte *world = Game ? FIELD(Byte *, Game, 0x198) : 0;
    const int32_t slots = FIELD(int32_t, definition, 0x7c);
    uint64_t compost = 0, premium = 0;
    if (world && slots > 0 && slots <= MAX_SLOTS) {
        for (int32_t i = 0; i < slots; ++i) {
            uint32_t kind;
            int32_t units;
            if (!shed_stock(world, object, i, &kind, &units)) continue;
            if (kind == COMPOST) compost += (uint32_t)units;
            if (kind == PREMIUM) premium += (uint32_t)units;
        }
    }
    const bool use_chinese = chinese();
    append_stock(tooltip, compost, false, use_chinese);
    append_stock(tooltip, premium, true, use_chinese);
    uint32_t totals[6];
    if (ReadShedReserveSummary(object, totals)) {
        append_reserve(tooltip, totals, false, use_chinese);
        append_reserve(tooltip, totals + 3, true, use_chinese);
    }
}
