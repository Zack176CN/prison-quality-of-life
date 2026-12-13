enum { Surface = 0xff252b30u, Edge = 0xff53606au, Shade = 0xff303a42u,
       Hovered = 0xff4c5d6au, Selected = 0xff48687eu, Ink = 0xfff4f7f9u,
       MutedInk = 0xffbfccd3u, AccentInk = 0xffb8ddf2u, GoodInk = 0xffbceabcu,
       WarningInk = 0xffffce96u };
enum { AppearanceMagic = 0x41514c51, AppearanceVersion = 1, FontMin = 12, FontDefault = 14, FontMax = 18 };
enum { AppearanceBackground, AppearanceText, AppearanceSelection, AppearanceColors };
typedef struct {
    uint32_t colors[AppearanceColors];
    uint32_t font;
} Appearance;
typedef struct {
    uint32_t magic, version;
    Appearance appearance;
} AppearanceRecord;
typedef struct {
    Appearance current, draft;
    uint32_t channel, digits;
    bool loaded, open, save_failed;
} AppearanceState;
_Static_assert(sizeof(AppearanceState) == 44 && sizeof(AppearanceRecord) == 24, "cheat appearance layout");

extern AppearanceState CheatAppearance;
/* The profile record stores RGB. The renderer accepts packed ABGR. */
static const Appearance default_appearance = {{0xff302b25u, 0xfff9f7f4u, 0xff7e6848u}, FontDefault};
static const uint16_t appearance_filename[] = u"qol-cheats-appearance.dat";

static void read_appearance(void) {
    if (CheatAppearance.loaded) return;
    CheatAppearance.loaded = true;
    CheatAppearance.current = default_appearance;
    AppearanceRecord record;
    if (!read_profile_record(appearance_filename, &record, sizeof(record)) ||
        record.magic != AppearanceMagic || record.version != AppearanceVersion ||
        record.appearance.font < FontMin || record.appearance.font > FontMax) return;
    for (uint32_t i = 0; i < AppearanceColors; ++i)
        if ((record.appearance.colors[i] >> 24) != 255u) return;
    CheatAppearance.current = record.appearance;
}

static const Appearance *current_appearance(void) {
    return CheatAppearance.open ? &CheatAppearance.draft : &CheatAppearance.current;
}

static void appearance_open(void) {
    read_appearance();
    CheatAppearance.draft = CheatAppearance.current;
    CheatAppearance.channel = AppearanceColors;
    CheatAppearance.digits = 0;
    CheatAppearance.open = true;
    CheatAppearance.save_failed = false;
}

static void appearance_close(void) {
    CheatAppearance.open = false;
    CheatAppearance.channel = AppearanceColors;
}

static void appearance_save(void) {
    const AppearanceRecord record = {AppearanceMagic, AppearanceVersion, CheatAppearance.draft};
    CheatAppearance.save_failed = !write_profile_record(appearance_filename, &record, sizeof(record));
    if (CheatAppearance.save_failed) return;
    CheatAppearance.current = CheatAppearance.draft;
    appearance_close();
}

static uint32_t mix_color(uint32_t first, uint32_t second, uint32_t percent) {
    uint32_t mixed = 0xff000000u;
    for (uint32_t bit = 0; bit <= 16; bit += 8) {
        const uint32_t a = (first >> bit) & 255u, b = (second >> bit) & 255u;
        mixed |= ((a * (100u - percent) + b * percent + 50u) / 100u) << bit;
    }
    return mixed;
}

static uint32_t render_color(uint32_t rgb) {
    return (rgb & 0xff00ff00u) | ((rgb & 0x000000ffu) << 16) | ((rgb & 0x00ff0000u) >> 16);
}

static uint32_t appearance_paint(uint32_t color) {
    if (!CheatAppearance.loaded) return color;
    const Appearance *appearance = current_appearance();
    const uint32_t bg = appearance->colors[AppearanceBackground], ink = appearance->colors[AppearanceText];
    const uint32_t selected = appearance->colors[AppearanceSelection];
    if (bg == default_appearance.colors[AppearanceBackground] &&
        ink == default_appearance.colors[AppearanceText] &&
        selected == default_appearance.colors[AppearanceSelection]) return color;
    switch (color) {
        case Surface: return render_color(bg);
        case Ink: return render_color(ink);
        case Selected: return render_color(selected);
        case Shade: return render_color(mix_color(bg, ink, 8));
        case Hovered: return render_color(mix_color(bg, selected, 65));
        case Edge: return render_color(mix_color(bg, ink, 30));
        case MutedInk: return render_color(mix_color(ink, bg, 23));
        case AccentInk: return render_color(mix_color(ink, bg, 12));
        case GoodInk: return render_color(mix_color(ink, render_color(GoodInk), 25));
        case WarningInk: return render_color(mix_color(ink, render_color(WarningInk), 30));
        default: return color;
    }
}

static int32_t appearance_size(int32_t size, int32_t height) {
    if (CheatAppearance.loaded) size += (int32_t)current_appearance()->font - FontDefault;
    // Miniature captions still need to fit their line at the smallest user setting.
    // Keep measurement, painting and button hit regions on the same scale.
    const int32_t limit = height > 11 ? height - 3 : 8;
    return dock_clamp(size, limit < 11 ? limit : 11, limit);
}
