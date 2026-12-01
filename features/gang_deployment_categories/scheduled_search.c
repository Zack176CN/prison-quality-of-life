/* Keep extended scheduled searches outside the vanilla CrisisData table. */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef uint8_t Byte;

typedef struct {
    char text[16];
    uint64_t length, capacity;
} NativeName;

typedef struct {
    uint32_t action, area, hour, last_run, frequency;
} SearchRule;

typedef struct {
    SearchRule *rules;
    int32_t capacity, count;
} SearchRules;

enum { LastStockArea = 9, LastGangArea = 13 };

_Static_assert(sizeof(SearchRule) == 20 && offsetof(SearchRules, count) == 12, "native search rules");

extern Byte *const Game;
extern bool NativeHasDlc(uint32_t id, bool enabled);
extern void *NativeAllocate(size_t size);
extern void NativeFree(void *address);
extern void NativeSaveSearchRules(void *section, const NativeName *name, const SearchRules *rules);
extern void NativeLoadSearchRules(void *section, const NativeName *name, SearchRules *rules);
extern void *FindNativeSearchSection(void *section, const NativeName *name);

static const NativeName GangSearchSection = { "QoLGangSearch", 13, 15 };

void ClampScheduledSearchArea(Byte *panel) {
    int32_t *area = (int32_t *)(panel + 0xc4);
    const Byte *world = Game ? *(Byte **)(Game + 0x198) : NULL;
    const uint32_t mode = world ? *(const uint32_t *)(world + 0x4644) : 0;
    const int32_t maximum = mode == 1 || (mode >= 2 && mode <= 4 && NativeHasDlc(10, true))
        ? LastGangArea : LastStockArea;
    if (*area > maximum) *area = maximum;
    if (*area < 0) *area = 0;
}

void SaveGangSearchRules(void *section, const NativeName *name, const SearchRules *rules) {
    int32_t stock_count = 0;
    for (int32_t i = 0; i < rules->count; ++i)
        stock_count += rules->rules[i].area <= LastStockArea;
    if (stock_count == rules->count) {
        NativeSaveSearchRules(section, name, rules);
        return;
    }
    SearchRules stock = { NULL, stock_count, 0 };
    if (stock_count) {
        stock.rules = NativeAllocate((size_t)stock_count * sizeof(SearchRule));
        for (int32_t i = 0; i < rules->count; ++i)
            if (rules->rules[i].area <= LastStockArea)
                stock.rules[stock.count++] = rules->rules[i];
    }
    NativeSaveSearchRules(section, name, &stock);
    if (stock.rules) NativeFree(stock.rules);
    /* Save the full ordered list here so native dispatch order survives reloads. */
    NativeSaveSearchRules(section, &GangSearchSection, rules);
}

void LoadGangSearchRules(void *section, const NativeName *name, SearchRules *rules) {
    if (FindNativeSearchSection(section, &GangSearchSection)) name = &GangSearchSection;
    NativeLoadSearchRules(section, name, rules);
}
