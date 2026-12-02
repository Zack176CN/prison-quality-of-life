/* Steam x64 10630057: native Agricultural Policy controls. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../farm_automation_interval/cadence.h"

typedef struct {
    union { char inline_text[16]; const char *long_text; } value;
    uint64_t length, capacity;
} NativeName;

typedef struct {
    int32_t mode;
    float value;
} Coordinate;

typedef struct {
    int32_t type, id;
    Coordinate x, y, width, height;
    NativeName name, caption;
} Descriptor;

typedef struct Entry {
    Descriptor *value;
    struct Entry *next, *previous;
} Entry;

typedef struct {
    uint8_t fields[0x70];
    Entry *head, *tail;
    int32_t count, generation, next_id;
} Layout;

typedef struct {
    const uint32_t *characters;
    uint64_t reserved, length, capacity;
} WideText;

typedef struct {
    uint8_t *control;
    float x, y;
} ControlPosition;

_Static_assert(sizeof(Descriptor) == 0x68 && offsetof(Descriptor, name) == 0x28, "native dialog layout");
_Static_assert(sizeof(Entry) == 0x18 && offsetof(Layout, next_id) == 0x88, "native dialog list");
_Static_assert(offsetof(ControlPosition, y) == 0x0c, "native control draw position");

extern void *AllocateNative(size_t size);
extern Descriptor *InitializeControl(Descriptor *control);
extern void ApplyReportLayout(void *report, Layout *layout, float scale);
extern uint8_t *FindReportControl(void *report, const NativeName *name);
extern int32_t CompareNativeName(const NativeName *name, const char *text);
extern void AssignWideCaption(void *destination, const WideText *source, uint64_t start, uint64_t count);
extern void DrawNativePolicyRuler(uint8_t *slider, const ControlPosition *position);
extern void DrawNativeRulerLabel(const WideText *text, float x, float y, const uint32_t *ink,
                                float size, const WideText *measured_text);
extern void HandleNativeSliderInput(uint8_t *slider, const uint8_t *event);
extern void *DestroyNativeSlider(uint8_t *slider, uint32_t flags);
extern void AddNativeDropdownOption(uint8_t *dropdown, const WideText *text, int32_t value, bool enabled);
extern void SelectNativeDropdownOption(uint8_t *dropdown, int32_t value);
extern void *DestroyNativeDropdown(uint8_t *dropdown, uint32_t flags);
extern void *AllocateSliderState(size_t size);
extern void FreeSliderState(void *state);
extern uint32_t ReadAutoFertilizerThreshold(const void *world);
extern void SetAutoFertilizerThreshold(void *world, uint32_t value);
extern uint32_t ReadAutoFertilizerInterval(const void *world);
extern void SetAutoFertilizerInterval(void *world, uint32_t minutes);
extern uint32_t ReadManualFertilizerReserve(const void *world);
extern void SetManualFertilizerReserve(void *world, uint32_t amount);
extern uint32_t ReadAutoSeedPurchaseAmount(const void *world);
extern void SetAutoSeedPurchaseAmount(void *world, uint32_t amount);
extern uint32_t ReadAutoSeedPurchaseInterval(const void *world);
extern void SetAutoSeedPurchaseInterval(void *world, uint32_t minutes);
extern uint32_t ReadManualSeedReserve(const void *world);
extern void SetManualSeedReserve(void *world, uint32_t amount);
extern int32_t ReadFarmAutomationInterval(void);
extern void SetFarmAutomationInterval(int32_t minutes);
extern bool FarmPurchasePolicyEnabled(void);
extern bool FarmAutomationPolicyEnabled(void);
extern bool FarmSeedPolicyEnabled(void);
extern uint8_t *const Game;
extern const NativeName GameLanguage;
extern const uint32_t NativeRulerInk;
extern const uintptr_t NativeSliderVtableWithLocator[5];
extern const uintptr_t NativeDropdownVtableWithLocator[6];

typedef enum {
    FertilizerPurchase, SeedPurchase, FertilizerReserve, SeedReserve,
} SliderKind;

typedef struct {
    uintptr_t table[5];  /* Stock RTTI locator followed by the four native virtual methods. */
    uint8_t *slider, *label;
    void *world;
    int32_t raw_value;
    uint32_t preview;
    bool dragging;
    uint8_t kind;
} SliderState;

static const NativeName slider_name = {{.inline_text = "AutoFertOrder"}, 13, 15};
static const NativeName label_name = {{.inline_text = "AutoFertLabel"}, 13, 15};
static const NativeName frequency_name = {{.inline_text = "AutoFertFreq"}, 12, 15};
static const NativeName frequency_label_name = {{.inline_text = "AutoFertFreqLbl"}, 15, 15};
static const NativeName automation_name = {{.inline_text = "AutoFarmFreq"}, 12, 15};
static const NativeName automation_label_name = {{.inline_text = "AutoFarmFreqLbl"}, 15, 15};
static const NativeName seed_slider_name = {{.inline_text = "AutoSeedOrder"}, 13, 15};
static const NativeName seed_label_name = {{.inline_text = "AutoSeedLabel"}, 13, 15};
static const NativeName seed_frequency_name = {{.inline_text = "AutoSeedFreq"}, 12, 15};
static const NativeName seed_frequency_label_name = {{.inline_text = "AutoSeedFreqLbl"}, 15, 15};
static const NativeName fertilizer_reserve_name = {{.inline_text = "FertReserve"}, 11, 15};
static const NativeName fertilizer_reserve_label_name = {{.inline_text = "FertReserveLbl"}, 14, 15};
static const NativeName seed_reserve_name = {{.inline_text = "SeedReserve"}, 11, 15};
static const NativeName seed_reserve_label_name = {{.inline_text = "SeedReserveLbl"}, 14, 15};

static const struct {
    int32_t minutes;
    uint32_t english[17], chinese[17];
} intervals[] = {
    {MinimumFarmInterval, U"Every 30 minutes", U"每 30 分钟"},
    {FarmMinutesPerHour, U"Every 1 hour", U"每 1 小时"},
    {120, U"Every 2 hours", U"每 2 小时"},
    {240, U"Every 4 hours", U"每 4 小时"},
    {480, U"Every 8 hours", U"每 8 小时"},
    {720, U"Every 12 hours", U"每 12 小时"},
    {1440, U"Daily", U"每天"},
    {2880, U"Every 2 days", U"每 2 天"},
    {4320, U"Every 3 days", U"每 3 天"},
    {7200, U"Every 5 days", U"每 5 天"},
    {10080, U"Every 7 days", U"每 7 天"},
};

typedef struct {
    uintptr_t table[6];  /* Native RTTI locator followed by five native methods. */
    void *world;
} FrequencyState;

typedef enum {
    FertilizerFrequency, SeedFrequency, AutomationFrequency,
} FrequencyKind;

enum {
    NativeInputSlider = 7, NativeDropdown = 8, NativeIntegerBinding = 2, Scaled = 2,
    Press = 0, Drag = 1, Release = 2, LeftButton = 0,
    FertilizerMinimum = 100, FertilizerMaximum = 2000, FertilizerStep = 10, FertilizerOffEnd = 20,
    SeedMaximum = 100, ManualReserveMaximum = 100,
};

static bool is_name(const NativeName *name, const char *text, size_t length) {
    if (name->length != length) return false;
    const char *value = name->capacity < 16 ? name->value.inline_text : name->value.long_text;
    if (!value) return false;
    for (size_t index = 0; index < length; ++index)
        if (value[index] != text[index]) return false;
    return true;
}

int32_t MatchAutoPurchaseCaption(const NativeName *name, const char *stock_caption) {
    /* Join the report's left-aligned, full-contrast native policy caption group. */
    if (is_name(name, label_name.value.inline_text, label_name.length) ||
        is_name(name, frequency_label_name.value.inline_text, frequency_label_name.length) ||
        is_name(name, seed_label_name.value.inline_text, seed_label_name.length) ||
        is_name(name, seed_frequency_label_name.value.inline_text, seed_frequency_label_name.length) ||
        is_name(name, fertilizer_reserve_label_name.value.inline_text, fertilizer_reserve_label_name.length) ||
        is_name(name, seed_reserve_label_name.value.inline_text, seed_reserve_label_name.length) ||
        is_name(name, automation_label_name.value.inline_text, automation_label_name.length)) return 0;
    return CompareNativeName(name, stock_caption);
}

static void *current_world(void) {
    return Game ? *(void *const *)(Game + 0x198) : NULL;
}

static void append_control(Layout *layout, int32_t type, const NativeName *name,
                           Coordinate x, Coordinate width, float y, float height) {
    Descriptor *control = InitializeControl(AllocateNative(sizeof(*control)));
    control->type = type;
    control->id = layout->next_id++;
    control->x = x;
    control->y = (Coordinate){Scaled, y};
    control->width = width;
    control->height = (Coordinate){Scaled, height};
    control->name = *name;

    Entry *entry = AllocateNative(sizeof(*entry));
    entry->value = control;
    entry->next = NULL;
    entry->previous = layout->tail;
    layout->tail->next = entry;
    layout->tail = entry;
    ++layout->count;
    ++layout->generation;
}

static void append_ruler(Layout *layout, const Descriptor *caption, const Descriptor *frequency,
                         Coordinate width, float top, const NativeName *label, const NativeName *ruler) {
    const float row_height = frequency->height.value;
    const float caption_offset = caption->y.value - frequency->y.value;
    append_control(layout, caption->type, label, caption->x, caption->width,
                   top + caption_offset, caption->height.value);
    append_control(layout, NativeInputSlider, ruler, frequency->x, width,
                   top + 0.10f * row_height, 0.55f * row_height);
}

static void append_frequency(Layout *layout, const Descriptor *caption, const Descriptor *frequency,
                             float top, const NativeName *label, const NativeName *dropdown) {
    const float caption_offset = caption->y.value - frequency->y.value;
    append_control(layout, caption->type, label, caption->x, caption->width,
                   top + caption_offset, caption->height.value);
    append_control(layout, NativeDropdown, dropdown, frequency->x, frequency->width,
                   top, frequency->height.value);
}

void AddAutoPurchaseLayout(void *report, Layout *layout, float scale) {
    const Descriptor *farm_bottom = NULL, *visitation = NULL, *visitation_slider = NULL,
                     *other = NULL, *frequency = NULL, *frequency_caption = NULL;
    bool has_added_controls = false;
    if (layout && layout->tail && layout->count > 0) {
        for (Entry *entry = layout->head; entry; entry = entry->next) {
            const Descriptor *item = entry->value;
            if (is_name(&item->name, "FarmSearchTargets", sizeof("FarmSearchTargets") - 1))
                farm_bottom = item;
            else if (is_name(&item->name, "VisitationPolicyTitle", sizeof("VisitationPolicyTitle") - 1))
                visitation = item;
            else if (is_name(&item->name, "VisitationSlider", sizeof("VisitationSlider") - 1))
                visitation_slider = item;
            else if (is_name(&item->name, "OtherPolicyTitle", sizeof("OtherPolicyTitle") - 1))
                other = item;
            else if (is_name(&item->name, "FarmSearchFrequency", sizeof("FarmSearchFrequency") - 1))
                frequency = item;
            else if (is_name(&item->name, "FarmSearchFrequencyCaption", sizeof("FarmSearchFrequencyCaption") - 1))
                frequency_caption = item;
            else
                has_added_controls |= is_name(&item->name, slider_name.value.inline_text, slider_name.length) ||
                                      is_name(&item->name, seed_slider_name.value.inline_text, seed_slider_name.length) ||
                                      is_name(&item->name, automation_name.value.inline_text, automation_name.length);
        }
    }
    const bool fertilizer = FarmPurchasePolicyEnabled();
    const bool seeds = FarmSeedPolicyEnabled();
    const bool automation = FarmAutomationPolicyEnabled();
    const bool has_ruler = fertilizer || seeds;
    const float ruler_end_padding = 280.0f;
    if ((has_ruler || automation) && !has_added_controls && farm_bottom && visitation && other && frequency && frequency_caption &&
        farm_bottom->y.mode == Scaled && farm_bottom->height.mode == Scaled &&
        visitation->y.mode == Scaled && other->y.mode == Scaled &&
        (!has_ruler || (visitation_slider && visitation_slider->width.mode == Scaled &&
                        visitation_slider->width.value > ruler_end_padding)) &&
        frequency->type == NativeDropdown && frequency->y.mode == Scaled && frequency->height.mode == Scaled &&
        frequency_caption->y.mode == Scaled && frequency_caption->height.mode == Scaled &&
        farm_bottom->y.value > frequency->y.value) {
        const float pitch = farm_bottom->y.value - frequency->y.value;
        const float row_height = frequency->height.value;
        const float threshold_top = farm_bottom->y.value + pitch;
        const float ruler_label_padding = 80.0f;
        const float ruler_pitch = pitch + ruler_label_padding;
        const float frequency_top = threshold_top + ruler_pitch;
        const float fertilizer_reserve_top = frequency_top + pitch;
        const float seeds_top = fertilizer ? fertilizer_reserve_top + ruler_pitch : threshold_top;
        const float seed_frequency_top = seeds_top + ruler_pitch;
        const float seed_reserve_top = seed_frequency_top + pitch;
        const float automation_top = seeds ? seed_reserve_top + ruler_pitch : seeds_top;
        const float old_visitation = visitation->y.value;
        const float old_other = other->y.value;
        /* Preserve the usual gap between the last control and the next section. */
        const float last_row_top = automation ? automation_top : seeds ? seed_reserve_top : fertilizer_reserve_top;
        const float section_gap = automation ? pitch : ruler_pitch;
        const float clear_visitation_top = last_row_top + row_height + section_gap;
        const float visitation_shift = clear_visitation_top > old_visitation ? clear_visitation_top - old_visitation : 0.0f;
        const float other_padding = has_ruler ? 450.0f : 0.0f;
        for (Entry *entry = layout->head; entry; entry = entry->next) {
            Coordinate *y = &entry->value->y;
            if (y->mode != Scaled || y->value < old_visitation) continue;
            y->value += visitation_shift + (y->value >= old_other ? other_padding : 0.0f);
        }
        if (has_ruler) {
            const Coordinate ruler_width = {Scaled, visitation_slider->width.value - ruler_end_padding};
            if (fertilizer) {
                append_ruler(layout, frequency_caption, frequency, ruler_width, threshold_top, &label_name, &slider_name);
                append_frequency(layout, frequency_caption, frequency, frequency_top, &frequency_label_name, &frequency_name);
                append_ruler(layout, frequency_caption, frequency, ruler_width, fertilizer_reserve_top,
                             &fertilizer_reserve_label_name, &fertilizer_reserve_name);
            }
            if (seeds) {
                append_ruler(layout, frequency_caption, frequency, ruler_width, seeds_top, &seed_label_name, &seed_slider_name);
                append_frequency(layout, frequency_caption, frequency, seed_frequency_top,
                                 &seed_frequency_label_name, &seed_frequency_name);
                append_ruler(layout, frequency_caption, frequency, ruler_width, seed_reserve_top,
                             &seed_reserve_label_name, &seed_reserve_name);
            }
        }
        if (automation)
            append_frequency(layout, frequency_caption, frequency, automation_top, &automation_label_name, &automation_name);
    }
    ApplyReportLayout(report, layout, scale);
}

static void set_wide_caption(uint8_t *label, const uint32_t *text, size_t length) {
    /* WideText uses inline storage for up to three characters. All captions here are longer. */
    const WideText input = {text, 0, length, length};
    AssignWideCaption(label + 0x30, &input, 0, UINT64_MAX);
}

static size_t write_amount(uint32_t *output, uint32_t amount) {
    uint32_t place = 1;
    while (amount / place >= 10) place *= 10;
    size_t length = 0;
    do {
        output[length++] = '0' + amount / place;
        amount %= place;
        place /= 10;
    } while (place);
    return length;
}

static void format_slider_amount(uint8_t *label, uint32_t amount, SliderKind kind) {
    const bool chinese = is_name(&GameLanguage, "simplifiedchinese", 17);
    const bool seed = kind == SeedPurchase || kind == SeedReserve;
    const bool reserve = kind == FertilizerReserve || kind == SeedReserve;
    const uint32_t *prefix;
    if (kind == FertilizerReserve) prefix = chinese ? U"小屋肥料人工备用量：" : U"Manual fertilizer reserve: ";
    else if (kind == SeedReserve) prefix = chinese ? U"每种种子人工备用量：" : U"Seed reserve per type: ";
    else if (seed) prefix = chinese ? U"自动购买种子：" : U"Auto-buy seeds: ";
    else prefix = chinese ? U"每次购买肥料：" : U"Fertilizer per order: ";
    uint32_t buffer[48];
    size_t length = 0;
    while (*prefix) buffer[length++] = *prefix++;

    const uint32_t *suffix;
    if (amount || reserve) {
        length += write_amount(buffer + length, amount);
        suffix = seed ? (chinese ? U" 粒" : U"") : (chinese ? U" 袋" : U" bags");
    } else {
        suffix = chinese ? U"关闭" : U"Off";
    }
    while (*suffix) buffer[length++] = *suffix++;
    buffer[length] = 0;
    set_wide_caption(label, buffer, length);
}

static void format_frequency_caption(uint8_t *label, FrequencyKind kind) {
    const bool chinese = is_name(&GameLanguage, "simplifiedchinese", 17);
    const uint32_t *text;
    if (kind == SeedFrequency) text = chinese ? U"种子购买频率" : U"Seed purchase frequency";
    else if (kind == AutomationFrequency) text = chinese ? U"自动装置频率" : U"Automation Interval";
    else text = chinese ? U"肥料补货频率" : U"Fertilizer restock frequency";
    size_t length = 0;
    while (text[length]) ++length;
    set_wide_caption(label, text, length);
}

static void add_frequency_option(uint8_t *dropdown, const uint32_t *text, int32_t minutes) {
    size_t length = 0;
    while (text[length]) ++length;
    const WideText option = {text, 0, length, length > 15 ? length : 15};
    AddNativeDropdownOption(dropdown, &option, minutes, true);
}

static void add_frequency_options(uint8_t *dropdown, FrequencyKind kind) {
    const bool chinese = is_name(&GameLanguage, "simplifiedchinese", 17);
    if (kind == AutomationFrequency)
        add_frequency_option(dropdown, chinese ? U"原版频率" : U"Original timing", 0);
    if (kind != FertilizerFrequency) {
        for (size_t i = 0; i < 2; ++i)
            add_frequency_option(dropdown, chinese ? intervals[i].chinese : intervals[i].english, intervals[i].minutes);
        for (uint32_t hours = 2; hours <= MaximumFarmInterval / FarmMinutesPerHour; ++hours) {
            uint32_t text[16];
            size_t length = 0;
            const uint32_t *prefix = chinese ? U"每 " : U"Every ";
            while (*prefix) text[length++] = *prefix++;
            length += write_amount(text + length, hours);
            const uint32_t *suffix = chinese ? U" 小时" : U" hours";
            while (*suffix) text[length++] = *suffix++;
            text[length] = 0;
            add_frequency_option(dropdown, text, (int32_t)(hours * FarmMinutesPerHour));
        }
        return;
    }
    for (size_t i = 0; i < sizeof(intervals) / sizeof(*intervals); ++i) {
        add_frequency_option(dropdown, chinese ? intervals[i].chinese : intervals[i].english, intervals[i].minutes);
    }
}

static FrequencyState *frequency_state(uint8_t *dropdown) {
    const uintptr_t *table = *(const uintptr_t **)dropdown;
    return (FrequencyState *)(table - 1);
}

void *DestroyAutoPurchaseFrequency(uint8_t *dropdown, uint32_t flags) {
    FrequencyState *state = frequency_state(dropdown);
    *(const uintptr_t **)dropdown = NativeDropdownVtableWithLocator + 1;
    FreeSliderState(state);
    return DestroyNativeDropdown(dropdown, flags);
}

void SelectAutoPurchaseFrequency(uint8_t *dropdown, int32_t minutes) {
    void *world = current_world();
    if (world && world == frequency_state(dropdown)->world && (uint32_t)minutes != ReadAutoFertilizerInterval(world)) {
        for (size_t i = 0; i < sizeof(intervals) / sizeof(*intervals); ++i) {
            if (minutes == intervals[i].minutes) {
                SetAutoFertilizerInterval(world, (uint32_t)minutes);
                break;
            }
        }
    }
    SelectNativeDropdownOption(dropdown, minutes);
}

static void select_automation_frequency(uint8_t *dropdown, int32_t minutes) {
    void *world = current_world();
    if (world && world == frequency_state(dropdown)->world && (minutes == 0 || ValidFarmInterval((uint32_t)minutes))) {
        if (minutes != ReadFarmAutomationInterval()) SetFarmAutomationInterval(minutes);
        SelectNativeDropdownOption(dropdown, minutes);
    }
}

static void select_seed_frequency(uint8_t *dropdown, int32_t minutes) {
    void *world = current_world();
    if (world && world == frequency_state(dropdown)->world && ValidFarmInterval((uint32_t)minutes)) {
        if ((uint32_t)minutes != ReadAutoSeedPurchaseInterval(world))
            SetAutoSeedPurchaseInterval(world, (uint32_t)minutes);
        SelectNativeDropdownOption(dropdown, minutes);
    }
}

static void initialize_frequency(void *report, void *world, FrequencyKind kind) {
    const NativeName *name = kind == SeedFrequency ? &seed_frequency_name :
                            kind == AutomationFrequency ? &automation_name : &frequency_name;
    const NativeName *label_name = kind == SeedFrequency ? &seed_frequency_label_name :
                                  kind == AutomationFrequency ? &automation_label_name : &frequency_label_name;
    uint8_t *dropdown = FindReportControl(report, name);
    uint8_t *label = FindReportControl(report, label_name);
    if (!dropdown || !label || *(const int32_t *)(dropdown + 0x10) != NativeDropdown) return;
    const uintptr_t *table = *(const uintptr_t **)dropdown;
    const uintptr_t selected = kind == SeedFrequency ? (uintptr_t)&select_seed_frequency :
                               kind == AutomationFrequency ? (uintptr_t)&select_automation_frequency :
                               (uintptr_t)&SelectAutoPurchaseFrequency;
    FrequencyState *state = table[4] == selected ? frequency_state(dropdown) : NULL;
    if (!state) {
        state = AllocateSliderState(sizeof(*state));
        if (!state) return;
        for (size_t i = 0; i < sizeof(state->table) / sizeof(*state->table); ++i)
            state->table[i] = NativeDropdownVtableWithLocator[i];
        state->table[1] = (uintptr_t)&DestroyAutoPurchaseFrequency;
        state->table[5] = selected;
        add_frequency_options(dropdown, kind);
        *(const uintptr_t **)dropdown = state->table + 1;
    }
    state->world = world;
    format_frequency_caption(label, kind);
    dropdown[0x28] = world != NULL;
    if (!world) return;
    if (kind == SeedFrequency) SelectNativeDropdownOption(dropdown, (int32_t)ReadAutoSeedPurchaseInterval(world));
    else if (kind == AutomationFrequency) SelectNativeDropdownOption(dropdown, ReadFarmAutomationInterval());
    else SelectNativeDropdownOption(dropdown, (int32_t)ReadAutoFertilizerInterval(world));
}

static uint32_t read_slider_amount(SliderKind kind, const void *world) {
    if (!world) return 0;
    if (kind == SeedReserve) return ReadManualSeedReserve(world);
    if (kind == FertilizerReserve) return ReadManualFertilizerReserve(world);
    if (kind == SeedPurchase) return ReadAutoSeedPurchaseAmount(world);
    return ReadAutoFertilizerThreshold(world);
}

static void set_slider_amount(SliderKind kind, void *world, uint32_t amount) {
    if (kind == SeedReserve) SetManualSeedReserve(world, amount);
    else if (kind == FertilizerReserve) SetManualFertilizerReserve(world, amount);
    else if (kind == SeedPurchase) SetAutoSeedPurchaseAmount(world, amount);
    else SetAutoFertilizerThreshold(world, amount);
}

static int32_t slider_maximum(SliderKind kind) {
    if (kind == FertilizerPurchase) return FertilizerMaximum;
    if (kind == SeedPurchase) return SeedMaximum;
    return ManualReserveMaximum;
}

static void refresh_from_world(SliderState *state, void *world) {
    state->world = world;
    state->dragging = false;
    state->preview = read_slider_amount(state->kind, world);
    state->raw_value = (int32_t)state->preview;
    format_slider_amount(state->label, state->preview, state->kind);
}

static uint32_t nearest_slider_amount(int32_t raw, SliderKind kind) {
    if (kind != FertilizerPurchase) {
        if (raw <= 0) return 0;
        const int32_t maximum = slider_maximum(kind);
        return (uint32_t)(raw > maximum ? maximum : raw);
    }
    if (raw <= FertilizerOffEnd) return 0;
    if (raw < FertilizerMinimum) return FertilizerMinimum;
    if (raw > FertilizerMaximum) return FertilizerMaximum;
    return (uint32_t)((raw + FertilizerStep / 2) / FertilizerStep * FertilizerStep);
}

static SliderState *slider_state(uint8_t *slider) {
    uint8_t *raw = *(uint8_t **)(slider + 0xa0);
    return (SliderState *)(raw - offsetof(SliderState, raw_value));
}

void RenderAutoPurchaseSlider(uint8_t *slider, const ControlPosition *position) {
    if (!position || position->control != slider) return;
    /* Use the scalar ruler from the Ingredients report and label every second tick. */
    DrawNativePolicyRuler(slider, position);
    static const uint32_t values[][6][5] = {
        {U"0", U"400", U"800", U"1200", U"1600", U"2000"},
        {U"0", U"20", U"40", U"60", U"80", U"100"},
    };
    static const uint8_t lengths[][6] = {{1, 3, 3, 4, 4, 4}, {1, 2, 2, 2, 2, 3}};
    const bool small_scale = slider_state(slider)->kind != FertilizerPurchase;
    const float width = *(const float *)(slider + 0x20);
    const float height = *(const float *)(slider + 0x24);
    const float y = position->y + 1.095f * height;
    const float size = 0.88f * height;
    for (size_t i = 0; i < sizeof(lengths[0]) / sizeof(*lengths[0]); ++i) {
        const WideText mark = {values[small_scale][i], 0, lengths[small_scale][i], 4};
        const float x = position->x + (float)i * (width * 0.2f);
        DrawNativeRulerLabel(&mark, x, y, &NativeRulerInk, size, &mark);
    }
}

void *DestroyAutoPurchaseSlider(uint8_t *slider, uint32_t flags) {
    SliderState *state = slider_state(slider);
    *(const uintptr_t **)(slider + 0x00) = NativeSliderVtableWithLocator + 1;
    *(int32_t **)(slider + 0xa0) = NULL;
    FreeSliderState(state);
    return DestroyNativeSlider(slider, flags);
}

void TrackAutoPurchaseSlider(uint8_t *slider, const uint8_t *event) {
    if (!event || *(const uint32_t *)(event + 4) != LeftButton) return;
    SliderState *state = slider_state(slider);
    void *world = current_world();
    if (world != state->world) refresh_from_world(state, world);
    if (!world) return;
    const uint32_t type = *(const uint32_t *)event;
    if (type == Press) state->dragging = true;
    if (!state->dragging) return;
    if (type == Press || type == Drag) {
        const int32_t before = state->raw_value;
        HandleNativeSliderInput(slider, event);
        if (state->raw_value == before) return;
        const uint32_t preview = nearest_slider_amount(state->raw_value, state->kind);
        if (preview != state->preview) {
            state->preview = preview;
            format_slider_amount(state->label, preview, state->kind);
        }
    } else if (type == Release) {
        state->dragging = false;
        state->raw_value = (int32_t)state->preview;
        if (state->preview != read_slider_amount(state->kind, world))
            set_slider_amount(state->kind, world, state->preview);
    }
}

static void initialize_slider(void *report, void *world, SliderKind kind,
                              const NativeName *slider_name, const NativeName *label_name) {
    uint8_t *slider = FindReportControl(report, slider_name);
    uint8_t *label = FindReportControl(report, label_name);
    if (slider && label && *(const int32_t *)(slider + 0x10) == NativeInputSlider) {
        const uintptr_t *vtable = *(const uintptr_t **)slider;
        SliderState *state = vtable[2] == (uintptr_t)&TrackAutoPurchaseSlider ? slider_state(slider) : NULL;
        if (!state) {
            state = AllocateSliderState(sizeof(*state));
            if (state) {
                state->table[0] = NativeSliderVtableWithLocator[0];
                state->table[1] = (uintptr_t)&DestroyAutoPurchaseSlider;
                state->table[2] = (uintptr_t)&RenderAutoPurchaseSlider;
                state->table[3] = (uintptr_t)&TrackAutoPurchaseSlider;
                state->table[4] = NativeSliderVtableWithLocator[4];
                *(int32_t *)(slider + 0x98) = NativeIntegerBinding;
                *(int32_t **)(slider + 0xa0) = &state->raw_value;
                *(int32_t *)(slider + 0xa8) = 0;
                *(int32_t *)(slider + 0xac) = slider_maximum(kind);
                *(uintptr_t **)slider = state->table + 1;
            } else {
                /* Native slider type 0 is unbound, preventing an input dereference. */
                slider[0x28] = 0;
                label[0x28] = 0;
            }
        }
        if (state) {
            state->slider = slider;
            state->label = label;
            state->kind = kind;
            refresh_from_world(state, world);
        }
    }
}

uint8_t *InitializeAutoPurchaseReport(void *report, const NativeName *original_name) {
    void *world = current_world();
    if (FarmPurchasePolicyEnabled()) {
        initialize_frequency(report, world, FertilizerFrequency);
        initialize_slider(report, world, FertilizerPurchase, &slider_name, &label_name);
        initialize_slider(report, world, FertilizerReserve, &fertilizer_reserve_name, &fertilizer_reserve_label_name);
    }
    if (FarmSeedPolicyEnabled()) {
        initialize_slider(report, world, SeedPurchase, &seed_slider_name, &seed_label_name);
        initialize_frequency(report, world, SeedFrequency);
        initialize_slider(report, world, SeedReserve, &seed_reserve_name, &seed_reserve_label_name);
    }
    if (FarmAutomationPolicyEnabled()) initialize_frequency(report, world, AutomationFrequency);
    return FindReportControl(report, original_name);
}
