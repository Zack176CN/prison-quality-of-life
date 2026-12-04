enum {
    InmateFormApply = 700, InmateFormTermMode, InmateFormTermAmount,
    InmateFormServedMode, InmateFormServedAmount, InmateFormTrait,
    InmateFormTraitMode, InmateFormGang, InmateFormRank,
    InmateEditTerm = 1, InmateEditServed = 2,
};

static const Caption inmate_term_modes[] = {
    {U"Keep", U"不变"}, {U"Set", U"设置"}, {U"Shorten", U"减刑"}, {U"Extend", U"加刑"},
};
static const Caption inmate_trait_modes[] = {{U"Keep", U"不变"}, {U"Add", U"添加"}, {U"Remove", U"移除"}};
static const Caption inmate_gangs[] = {
    {U"Keep", U"不变"}, {U"Leave", U"退出"}, {U"Red", U"红帮"}, {U"Blue", U"蓝帮"}, {U"Green", U"绿帮"},
};
static const Caption inmate_ranks[] = {
    {U"Member", U"普通成员"}, {U"Lieutenant", U"帮派副手"}, {U"Leader", U"帮派首领"},
};

static CheatRequest inmate_gang_read(uint32_t field) {
    return (CheatRequest){51, CheatRead, 0, field, -1, -1, -1, -1, CheatPanelState.inmate, 0, 0};
}

static bool inmate_catalog_release(void) { return (catalog_selected_flags() & 16u) != 0; }
static bool inmate_catalog_row(uint32_t row) {
    const uint32_t action = catalog_current_action();
    if (!action) return true;
    if (inmate_catalog_release()) return false;
    return action == 50 ? row == 3 : action == 51 ? row == 4 : row < 3;
}

static bool inmate_form_pending(void) {
    const ExtendedState *state = CheatExtendedState;
    return (inmate_catalog_row(0) && (CheatPanelState.security || state->term_mode || state->edit_served)) ||
           (inmate_catalog_row(3) && state->trait_operation) ||
           (inmate_catalog_row(4) && (state->gang_choice || state->edit_gang_rank));
}

static void inmate_form_apply(void) {
    ExtendedState *state = CheatExtendedState;
    CheatRequest pending[3];
    unsigned count = 0;
    const uint64_t target = CheatPanelState.inmate;
    const Byte *const world = current_world();
    int32_t changed = 0;
    if (!world || target == UINT64_MAX || target != state->inmate || !inmate_form_pending()) return;
    state->result = -1;
    state->wrote = true;
    if (inmate_catalog_row(4) && (state->gang_choice || state->edit_gang_rank)) {
        const CheatRequest current_gang = inmate_gang_read(0), current_rank = inmate_gang_read(1);
        const int32_t old_gang = RunExtendedCheat(&current_gang), old_rank = RunExtendedCheat(&current_rank);
        if (old_gang < 0 || old_rank < 0) return;
        const uint32_t gang = state->gang_choice ? state->gang_choice - 1u : (uint32_t)old_gang;
        const uint32_t rank = state->edit_gang_rank ? state->gang_rank :
            (gang != (uint32_t)old_gang ? 0u : (uint32_t)old_rank);
        pending[count++] = (CheatRequest){51, CheatPreview, gang, 0, -1, -1, -1, -1, target, 0, rank};
    }
    if (inmate_catalog_row(3) && state->trait_operation) {
        const uint32_t trait = ext_draft(50)->choice;
        if (!trait) return;
        pending[count++] = (CheatRequest){50, CheatPreview, trait, 0, -1, -1, -1, -1, target, 0,
                                         (uint32_t)state->trait_operation - 1};
    }
    if (inmate_catalog_row(0) && (CheatPanelState.security || state->term_mode || state->edit_served)) {
        const uint32_t category = CheatPanelState.security ? security[CheatPanelState.security - 1].value : 0;
        pending[count++] = (CheatRequest){17, CheatPreview, category, state->term_amount,
            state->term_mode, state->edit_served, -1, -1, target, state->served_amount, CheatInmateEditForm};
    }
    for (unsigned i = 0; i < count; ++i) {
        const int32_t checked = CheatPeopleCount(0)>0 ? CheatApplyPeople(&pending[i],0) : pending[i].id == 17 ? RunCheat(&pending[i]) : RunExtendedCheat(&pending[i]);
        if (checked < 0 || current_world() != world) return;
    }
    // Gang membership can involve a native join that rejects a request. Run it
    // first, before writing the already validated trait and sentence fields.
    for (unsigned i = 0; i < count; ++i) {
        pending[i].mode = CheatApply;
        const int32_t actual = CheatPeopleCount(0)>0 ? CheatApplyPeople(&pending[i],0) : pending[i].id == 17 ? RunCheat(&pending[i]) : RunExtendedCheat(&pending[i]);
        if (actual < 0) {
            refresh_extended(52);
            state->result = changed ? -2 : -1;
            return;
        }
        changed += actual;
        if (pending[i].id == 51) {
            state->gang_choice = 0;
            state->edit_gang_rank = false;
        } else if (pending[i].id == 50) state->trait_operation = 0;
        else {
            state->term_mode = 0;
            state->edit_served = false;
            CheatPanelState.security = 0;
        }
    }
    refresh_extended(52);
    state->result = changed;
}

static Rect inmate_form_row(SuiteLayout layout, uint32_t row) {
    const Rect pane = layout.detail, footer = button_row(layout);
    if (catalog_current_action() == 50 && row == 3) row = 0;
    else if (catalog_current_action() == 51 && row == 4) row = 0;
    const int32_t top = pane.y + 76;
    const int32_t pitch = dock_min(33, (footer.y - top - 22) / 5);
    return (Rect){pane.x, top + (int32_t)row * pitch, pane.width, pitch - 3};
}

static Rect inmate_form_part(SuiteLayout layout, uint32_t row, uint32_t part) {
    Rect box = inmate_form_row(layout, row);
    const int32_t title = box.width < 300 ? 64 : 84;
    if (!part) { box.width = title; return box; }
    box.x += title;
    box.width -= title;
    if (row == 2) return box;
    return equal_button(box, 2, part - 1);
}

enum { InmateScopeFirst = 730 };
static Rect inmate_scope_row(SuiteLayout layout) {
    if (inmate_catalog_release()) return (Rect){layout.detail.x,layout.detail.y+142,layout.detail.width,24};
    const uint32_t action=catalog_current_action();
    const Rect last=inmate_form_row(layout,action==50||action==51?0:2);
    return (Rect){last.x,last.y+last.height+6,last.width,24};
}
static uint32_t inmate_form_hit(SuiteLayout layout, int32_t x, int32_t y) {
    const ExtendedState *state = CheatExtendedState;
    const uint32_t *unit = suite_number_unit(17);
    const Rect footer = button_row(layout);
    if (contains(inmate_button(layout), x, y)) return ExtendedPickInmate;
    const TextButtons scopes=scope_buttons(inmate_scope_row(layout),12);
    for(uint32_t i=0;i<3;++i) if(contains(scopes.boxes[i],x,y)) return InmateScopeFirst+i;
    if (inmate_catalog_release())
        return contains(footer, x, y) ? ReleaseInmate : Blocked;
    if (contains(equal_button(footer, 2, 0), x, y))
        return inmate_form_pending() ? InmateFormApply : Blocked;
    if (!catalog_current_action() && contains(equal_button(footer, 2, 1), x, y)) return ReleaseInmate;
    if (inmate_catalog_row(0) && contains(inmate_form_part(layout, 0, 1), x, y)) return InmateFormTermMode;
    if (inmate_catalog_row(0) && state->term_mode && contains(inmate_form_part(layout, 0, 2), x, y))
        return extended_number_hit(inmate_form_part(layout, 0, 2), unit, x, y, InmateFormTermAmount);
    if (inmate_catalog_row(1) && contains(inmate_form_part(layout, 1, 1), x, y)) return InmateFormServedMode;
    if (inmate_catalog_row(1) && state->edit_served && contains(inmate_form_part(layout, 1, 2), x, y))
        return extended_number_hit(inmate_form_part(layout, 1, 2), unit, x, y, InmateFormServedAmount);
    if (inmate_catalog_row(2) && contains(inmate_form_part(layout, 2, 1), x, y)) return OpenOptions;
    if (inmate_catalog_row(3) && contains(inmate_form_part(layout, 3, 1), x, y)) return InmateFormTrait;
    if (inmate_catalog_row(3) && contains(inmate_form_part(layout, 3, 2), x, y)) return InmateFormTraitMode;
    const CheatRequest lookup = inmate_gang_read(0);
    const int32_t gang = RunExtendedCheat(&lookup);
    if (gang < 0) return Blocked;
    if (inmate_catalog_row(4) && contains(inmate_form_part(layout, 4, 1), x, y)) return InmateFormGang;
    if (inmate_catalog_row(4) && (state->gang_choice ? state->gang_choice > 1 : gang > 0) &&
        contains(inmate_form_part(layout, 4, 2), x, y)) return InmateFormRank;
    return Blocked;
}

static bool activate_inmate_form(SuiteLayout layout, uint32_t hit) {
    if(hit>=InmateScopeFirst&&hit<InmateScopeFirst+3) {
        personnel_ui_begin_selection(0,0,hit-InmateScopeFirst+1);
        return true;
    }
    if (hit < InmateFormApply || hit > InmateFormRank) return false;
    ExtendedState *state = CheatExtendedState;
    state->edit = 0;
    state->wrote = false;
    switch (hit) {
        case InmateFormApply: inmate_form_apply(); break;
        case InmateFormTermMode:
            state->term_mode = (uint8_t)((state->term_mode + 1u) % COUNT(inmate_term_modes));
            if (state->term_mode == InmateSetTerm && state->status[0] >= 0)
                state->term_amount = ((uint32_t)state->status[0] + 99u) / 100u;
            else if (state->term_mode) state->term_amount = 1;
            break;
        case InmateFormTermAmount: state->edit = InmateEditTerm; break;
        case InmateFormServedMode:
            state->edit_served = !state->edit_served;
            if (state->edit_served && state->status_extra >= 0)
                state->served_amount = (uint32_t)state->status_extra / 100u;
            break;
        case InmateFormServedAmount: state->edit = InmateEditServed; break;
        case InmateFormTrait: search_open(selector_box(layout), 50); break;
        case InmateFormTraitMode:
            state->trait_operation = (uint8_t)((state->trait_operation + 1u) % COUNT(inmate_trait_modes));
            break;
        case InmateFormGang:
            state->gang_choice = (uint8_t)((state->gang_choice + 1u) % COUNT(inmate_gangs));
            if (state->gang_choice == 1) state->edit_gang_rank = false;
            break;
        case InmateFormRank:
            if (!state->edit_gang_rank) state->gang_rank = 0;
            else if (++state->gang_rank >= COUNT(inmate_ranks)) state->gang_rank = 0;
            state->edit_gang_rank = true;
            break;
    }
    return true;
}

static bool inmate_form_keys(void) {
    ExtendedState *state = CheatExtendedState;
    uint32_t *value = (state->edit & 3u) == InmateEditTerm ? &state->term_amount : &state->served_amount;
    if (KeysPressed[0x2e]) *value = 0;
    else if (KeysPressed[0x08]) *value /= 10u;
    else {
        uint32_t digit = 0;
        while (digit < 10 && !KeysPressed['0' + digit] && !KeysPressed[0x60 + digit]) ++digit;
        if (digit == 10) return false;
        if (state->edit < 4) *value = digit;
        else if (*value <= (10000u - digit) / 10u) *value = *value * 10u + digit;
    }
    state->edit |= 4u;
    return true;
}

static void draw_inmate_form(SuiteLayout layout) {
    const ExtendedState *state = CheatExtendedState;
    const Rect pane = layout.detail, picker = inmate_button(layout);
    fit_label((Rect){pane.x, pane.y, pane.width, 24}, catalog_title(catalog_current_action(), caption(&actions[16].title)), Ink, 17, true);
    surface_button(picker, caption(&pick_inmate), false, true, false, 13);
    uint32_t name[96], length;
    const int32_t category = inmate_preview(name, COUNT(name), CheatPanelState.inmate, &length);
    if (category >= 0) {
        name[length] = 0;
        fit_label((Rect){pane.x, pane.y + 26, picker.x - pane.x - 3, 24}, name, AccentInk, 13, true);
    } else {
        const bool missing = CheatPanelState.inmate != UINT64_MAX;
        const uint32_t *message = missing ? caption(&inmate_missing) :
            (chinese() ? U"未选择囚犯" : U"No prisoner selected");
        fit_label((Rect){pane.x, pane.y + 26, picker.x - pane.x - 3, 24},
                  message, missing ? WarningInk : MutedInk, 13, true);
    }
    if (state->status[0] >= 0 && state->status_extra >= 0) {
        uint32_t status[68], *out = status;
        copy_text(&out, chinese() ? U"现判处 " : U"Current total ");
        copy_hundredths(&out, (uint32_t)state->status[0]);
        copy_text(&out, chinese() ? U" 年，已服 " : U" yr  ·  Served ");
        copy_hundredths(&out, (uint32_t)state->status_extra);
        copy_text(&out, chinese() ? U" 年" : U" yr");
        *out = 0;
        fit_label((Rect){pane.x, pane.y + 51, pane.width, 22}, status, MutedInk, 12, true);
    }
    const Rect range=inmate_scope_row(layout);
    const TextButtons scopes=scope_buttons(range,12);
    for(uint32_t i=0;i<3;++i) surface_button(scopes.boxes[i],caption(&scope_labels[i]),false,true,false,scopes.font);
    uint32_t count_text[64],*tail=count_text;
    copy_text(&tail,chinese()?U"已选囚犯 ":U"Selected prisoners: ");
    const int32_t selected_count=CheatPeopleCount(0);
    copy_count(&tail,selected_count>0?(uint32_t)selected_count:CheatPanelState.inmate!=UINT64_MAX?1:0);
    *tail=0;
    fit_label((Rect){range.x,range.y+25,range.width,17},count_text,AccentInk,11,true);
    if (inmate_catalog_release()) {
        fit_label((Rect){pane.x, pane.y + 85, pane.width, 55}, caption(&release_explain), MutedInk, 13, true);
        surface_button(button_row(layout), caption(&release_inmate), false, category >= 0 && category != 6, false, 14);
        return;
    }
    static const Caption captions[] = {
        {U"Sentence", U"总刑期"}, {U"Served", U"已服刑期"}, {U"Security", U"安保等级"},
        {U"Trait", U"特质"}, {U"Gang", U"帮派"},
    };
    for (uint32_t i = 0; i < COUNT(captions); ++i) {
        if (!inmate_catalog_row(i)) continue;
        fit_label(inmate_form_part(layout, i, 0), caption(&captions[i]), MutedInk, 13, true);
    }
    uint32_t buffer[64];
    if (inmate_catalog_row(0)) {
    surface_button(inmate_form_part(layout, 0, 1), caption(&inmate_term_modes[state->term_mode]),
                   state->term_mode != 0, true, false, 13);
    if (state->term_mode) {
        uint32_t *out = buffer;
        copy_count(&out, state->term_amount);
        *out = 0;
        draw_numeric_field(inmate_form_part(layout, 0, 2), buffer, suite_number_unit(17),
                           (state->edit & 3u) == InmateEditTerm, true);
    }
    surface_button(inmate_form_part(layout, 1, 1), caption(&inmate_term_modes[state->edit_served]),
                   state->edit_served, true, false, 13);
    if (state->edit_served) {
        uint32_t *out = buffer;
        copy_count(&out, state->served_amount);
        *out = 0;
        draw_numeric_field(inmate_form_part(layout, 1, 2), buffer, suite_number_unit(17),
                           (state->edit & 3u) == InmateEditServed, true);
    }
    const uint32_t *security_text = caption(fixed_choice(17, CheatPanelState.security));
    if (!CheatPanelState.security) for (uint32_t i = 0; i < COUNT(security); ++i) {
        if ((int32_t)security[i].value == category) security_text = caption(&security[i].title);
    }
    surface_button(inmate_form_part(layout, 2, 1), security_text,
                   CheatPanelState.security != 0, category >= 0, true, 13);
    }
    if (inmate_catalog_row(3)) {
    const uint32_t trait = ext_draft(50)->choice;
    const uint32_t *trait_name = extended_choice_name(50, trait, buffer, COUNT(buffer)) ? buffer :
        (chinese() ? U"搜索特质…" : U"Search traits…");
    surface_button(inmate_form_part(layout, 3, 1), trait_name, false, true, true, 13);
    surface_button(inmate_form_part(layout, 3, 2), caption(&inmate_trait_modes[state->trait_operation]),
                   state->trait_operation != 0, true, false, 13);
    }
    if (inmate_catalog_row(4)) {
    const CheatRequest gang_lookup = inmate_gang_read(0), rank_lookup = inmate_gang_read(1);
    const int32_t actual_gang = RunExtendedCheat(&gang_lookup), actual_rank = RunExtendedCheat(&rank_lookup);
    const uint32_t shown_gang = state->gang_choice ? state->gang_choice : actual_gang > 0 ? (uint32_t)actual_gang + 1 : 0;
    surface_button(inmate_form_part(layout, 4, 1),
        actual_gang < 0 ? (chinese() ? U"不可用" : U"Unavailable") : caption(&inmate_gangs[shown_gang]),
        state->gang_choice != 0, actual_gang >= 0, false, 13);
    if (actual_gang >= 0 && shown_gang > 1) {
        const uint32_t shown_rank = state->edit_gang_rank ? state->gang_rank :
            (state->gang_choice || actual_rank < 0 ? 0u : (uint32_t)actual_rank);
        surface_button(inmate_form_part(layout, 4, 2), caption(&inmate_ranks[shown_rank]),
                       state->edit_gang_rank, true, false, 13);
    }
    }
    const Rect footer = button_row(layout);
    const Rect feedback = {pane.x, footer.y - 21, pane.width, 20};
    if (state->wrote) {
        const uint32_t *message = state->result == -2 ?
            (chinese() ? U"已应用部分修改，剩余项目可重试。" : U"Some changes applied. Retry remaining fields.") :
            state->result < 0 ? caption(&failed_hint) : (chinese() ? U"已应用囚犯设置" : U"Prisoner settings applied");
        fit_label(feedback, message, state->result < 0 ? WarningInk : GoodInk, 12, true);
    }
    else if (state->edit) fit_label(feedback, caption(&edit), AccentInk, 12, true);
    surface_button(equal_button(footer, 2, 0), caption(&apply_label), false, category >= 0 && inmate_form_pending(), false, 14);
    if (!catalog_current_action()) surface_button(equal_button(footer, 2, 1), caption(&release_inmate), false, category >= 0 && category != 6, false, 14);
}
