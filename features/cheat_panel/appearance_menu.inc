enum {
    AppearanceSmaller = 750, AppearanceLarger, AppearanceReset, AppearanceSave, AppearanceCancel,
    AppearanceColorHit,
};

static Rect appearance_menu_box(SuiteLayout layout) {
    const Rect panel = layout.panel;
    const int32_t width = dock_min(panel.width - 20, 398), height = dock_min(panel.height - 12, 249);
    return (Rect){panel.x + (panel.width - width) / 2, panel.y + (panel.height - height) / 2, width, height};
}

static Rect appearance_row(Rect box, uint32_t row) {
    return (Rect){box.x + 12, box.y + 40 + (int32_t)row * 31, box.width - 24, 27};
}

static Rect appearance_value(Rect row) {
    const int32_t split = row.width / 2;
    return (Rect){row.x + split, row.y, row.width - split, row.height};
}

static Rect appearance_footer(Rect box) {
    return (Rect){box.x + 12, box.y + box.height - 36, box.width - 24, 27};
}

static uint32_t appearance_hit(SuiteLayout layout, int32_t x, int32_t y) {
    const Rect box = appearance_menu_box(layout), footer = appearance_footer(box);
    const Rect font = appearance_value(appearance_row(box, 0));
    if (contains(equal_button(font, 3, 0), x, y)) return AppearanceSmaller;
    if (contains(equal_button(font, 3, 2), x, y)) return AppearanceLarger;
    for (uint32_t i = 0; i < AppearanceColors; ++i)
        if (contains(appearance_value(appearance_row(box, i + 1)), x, y)) return AppearanceColorHit + i;
    if (contains(equal_button(footer, 3, 0), x, y)) return AppearanceReset;
    if (contains(equal_button(footer, 3, 1), x, y)) return AppearanceCancel;
    if (contains(equal_button(footer, 3, 2), x, y)) return AppearanceSave;
    return Blocked;
}

static bool activate_appearance(uint32_t hit) {
    if (hit == OpenAppearance) {
        appearance_open();
        return true;
    }
    if (!CheatAppearance.open) return false;
    if (hit >= AppearanceColorHit && hit < AppearanceColorHit + AppearanceColors) {
        CheatAppearance.channel = hit - AppearanceColorHit;
        CheatAppearance.digits = 0;
        CheatAppearance.save_failed = false;
        return true;
    }
    CheatAppearance.channel = AppearanceColors;
    uint32_t *font = &CheatAppearance.draft.font;
    switch (hit) {
        case AppearanceSmaller: if (*font > FontMin) --*font; break;
        case AppearanceLarger: if (*font < FontMax) ++*font; break;
        case AppearanceReset: CheatAppearance.draft = default_appearance; CheatAppearance.save_failed = false; break;
        case AppearanceSave: appearance_save(); break;
        case AppearanceCancel: appearance_close(); break;
    }
    return true;
}

static bool appearance_keys(void) {
    if (KeysPressed[0x1b]) { appearance_close(); return true; }
    if (KeysPressed[0x0d]) {
        if (CheatAppearance.channel < AppearanceColors) CheatAppearance.channel = AppearanceColors;
        else appearance_save();
        return true;
    }
    if (CheatAppearance.channel >= AppearanceColors) return false;
    uint32_t *color = &CheatAppearance.draft.colors[CheatAppearance.channel];
    uint32_t rgb = *color & 0xffffffu;
    if (KeysPressed[0x08]) {
        if (CheatAppearance.digits) --CheatAppearance.digits;
        rgb >>= 4;
    } else {
        uint32_t digit = 0;
        while (digit < 10 && !KeysPressed['0' + digit] && !KeysPressed[0x60 + digit]) ++digit;
        if (digit == 10)
            while (digit < 16 && !KeysPressed['A' + digit - 10]) ++digit;
        if (digit == 16) return false;
        if (CheatAppearance.digits == 0) rgb = 0;
        if (CheatAppearance.digits == 6) return true;
        rgb = (rgb << 4) | digit;
        ++CheatAppearance.digits;
    }
    *color = 0xff000000u | rgb;
    return true;
}

static void draw_appearance_button(SuiteLayout layout) {
    const Rect box = appearance_button(layout);
    surface_button(box, U"", CheatAppearance.open, true, false, 14);
    const int32_t x = box.x + box.width / 2, y = box.y + box.height / 2;
    quad((Rect){x - 5, y - 5, 10, 10}, Ink);
    quad((Rect){x - 9, y - 2, 18, 4}, Ink);
    quad((Rect){x - 2, y - 9, 4, 18}, Ink);
    quad((Rect){x - 2, y - 2, 4, 4}, Shade);
}

static void draw_appearance_menu(SuiteLayout layout) {
    static const Caption names[] = {
        {U"Font size", U"字号"}, {U"Background", U"背景色"}, {U"Text", U"文字色"}, {U"Selection", U"选中色"},
    };
    const Rect box = appearance_menu_box(layout), footer = appearance_footer(box);
    frame_surface(box);
    fit_label((Rect){box.x + 12, box.y + 5, box.width - 24, 29},
              chinese() ? U"外观设置" : U"Appearance", Ink, 17, true);
    for (uint32_t i = 0; i < COUNT(names); ++i) {
        const Rect row = appearance_row(box, i), value = appearance_value(row);
        fit_label((Rect){row.x, row.y, value.x - row.x, row.height}, caption(&names[i]), Ink, 14, true);
        if (!i) {
            uint32_t font[5], *out = font;
            copy_count(&out, CheatAppearance.draft.font);
            *out = 0;
            surface_button(equal_button(value, 3, 0), U"-", false, CheatAppearance.draft.font > FontMin, false, 17);
            fit_label(equal_button(value, 3, 1), font, Ink, 14, false);
            surface_button(equal_button(value, 3, 2), U"+", false, CheatAppearance.draft.font < FontMax, false, 17);
        } else {
            uint32_t rgb[8] = {'#', 0};
            const uint32_t color = CheatAppearance.draft.colors[i - 1];
            static const uint32_t hex[] = U"0123456789ABCDEF";
            for (uint32_t j = 0; j < 6; ++j) rgb[j + 1] = hex[(color >> (20 - 4 * j)) & 15u];
            surface_button(value, rgb, CheatAppearance.channel == i - 1, true, false, 14);
            quad((Rect){value.x + 6, value.y + 5, 16, 17}, Ink);
            // Draw the raw color, even if it equals one of the theme roles.
            const uint32_t pixel = render_color(color);
            DrawQuad draw = (DrawQuad)(*(const uintptr_t *const *)Font)[0xa8 / 8];
            draw(Font, (float)(value.x + 7), (float)(value.y + 6), 14.0f, 15.0f, &pixel, &pixel, &pixel, &pixel);
        }
    }
    const uint32_t *hint = CheatAppearance.save_failed ?
        (chinese() ? U"保存失败，可重试。" : U"Could not save. Try again.") :
        (chinese() ? U"点击色值，输入六位 RGB 十六进制。" : U"Select a color and type six RGB hex digits.");
    fit_label((Rect){box.x + 12, footer.y - 28, box.width - 24, 25}, hint,
              CheatAppearance.save_failed ? WarningInk : MutedInk, 12, true);
    surface_button(equal_button(footer, 3, 0), chinese() ? U"恢复默认" : U"Defaults", false, true, false, 13);
    surface_button(equal_button(footer, 3, 1), caption(&cancel_label), false, true, false, 13);
    surface_button(equal_button(footer, 3, 2), caption(&apply_label), false, true, false, 13);
}
