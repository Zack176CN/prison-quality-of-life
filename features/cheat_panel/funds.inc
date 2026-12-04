/* The balance form reads the same native ledger as the home shortcuts. */

static uint32_t extended_digit(void) {
    uint32_t digit = 0;
    while (digit < 10 && !KeysPressed['0' + digit] && !KeysPressed[0x60 + digit]) ++digit;
    return digit;
}

static int32_t funds_draft_value(const FundsDraft *draft) {
    return draft->negative ? -(int32_t)draft->magnitude : (int32_t)draft->magnitude;
}

enum { FundsRestoreLock = 720 };

enum FundsRow { FundsCurrentRow, FundsAmountRow, FundsActionsRow, FundsLockRow,
                FundsFloorRow, FundsFloorActionsRow, FundsFeedbackRow };

static Rect funds_row(SuiteLayout layout, enum FundsRow index) {
    static const uint8_t offsets[] = {24, 53, 80, 111, 143, 169, 197};
    Rect row = layout.detail;
    const int32_t available = dock_min(224, row.height);
    row.y += offsets[index] * available / 224;
    row.height = dock_min(24, available / 8);
    return row;
}

enum { FundsPresetFirst = 2080, FundsPresetCount = 4 };
static const uint32_t funds_presets[] = {10000, 20000, 50000, 100000};
static Rect funds_preset_rect(SuiteLayout layout, uint32_t i) {
    Rect row = funds_row(layout, FundsActionsRow);
    row.y += (int32_t)(i / 2) * 28;
    return equal_button(row, 2, i % 2);
}
static bool funds_enabled(const CheatBalance *balance, uint32_t kind) {
    if (kind == FundsLock) return catalog_current_action() == CheatFunds ? balance->mode == BalanceFree : balance->mode != BalanceMinimum;
    if (balance->mode == BalanceLocked) return false;
    const FundsDraft *draft = &CheatExtendedState->funds[kind == FundsMinimum];
    if (!draft->entered || draft->magnitude > FundsAmountLimit) return false;
    const int32_t amount = funds_draft_value(draft);
    if (kind == FundsMinimum)
        return amount <= balance->current || cheat_valid_balance_target(balance->current, (float)amount);
    if (kind == FundsSet)
        return cheat_valid_balance_target(balance->current, (float)amount) &&
            cheat_valid_balance_change(*balance, (float)amount);
    if (amount <= 0) return false;
    return cheat_valid_balance_change(*balance, balance->current + (float)(kind == FundsDeposit ? amount : -amount));
}

static uint32_t funds_hit(SuiteLayout layout, int32_t x, int32_t y) {
    CheatBalance balance;
    if (!read_cheat_balance(&balance)) return Blocked;
    if (catalog_current_action() == CheatFunds) {
        const uint32_t kind = catalog_selected_kind();
        const bool minimum = kind == FundsMinimum;
        if (kind != FundsLock && balance.mode != BalanceLocked) {
            const uint32_t hit = extended_number_hit(field_value(funds_row(layout, FundsAmountRow)), U"$", x, y,
                minimum ? ExtendedFundsFloor : ExtendedFundsAmount);
            if (hit) return hit;
        }
        if (kind == FundsDeposit || kind == FundsWithdraw)
            for (uint32_t i = 0; i < FundsPresetCount; ++i)
                if (contains(funds_preset_rect(layout, i), x, y)) return FundsPresetFirst + i;
        const Rect footer = button_row(layout);
        if (contains(equal_button(footer, 2, 0), x, y))
            return funds_enabled(&balance, kind) ? ExtendedFundsHit + kind : Blocked;
        const bool active = kind == FundsLock ? balance.mode == BalanceLocked : minimum && balance.mode == BalanceMinimum;
        if (active && contains(equal_button(footer, 2, 1), x, y))
            return minimum ? ExtendedFundsStopFloor : FundsRestoreLock;
        return Blocked;
    }
    const Rect actions = funds_row(layout, FundsActionsRow);
    for (uint32_t i = FundsDeposit; i <= FundsSet; ++i)
        if (contains(equal_button(actions, 3, i), x, y))
            return funds_enabled(&balance, i) ? ExtendedFundsHit + i : Blocked;
    if (contains(funds_row(layout, FundsLockRow), x, y))
        return funds_enabled(&balance, FundsLock) ? ExtendedFundsHit + FundsLock : Blocked;
    if (balance.mode == BalanceLocked) return Blocked;
    const uint32_t amount = extended_number_hit(field_value(funds_row(layout, FundsAmountRow)), U"$",
                                                x, y, ExtendedFundsAmount);
    if (amount) return amount;
    const uint32_t minimum = extended_number_hit(field_value(funds_row(layout, FundsFloorRow)), U"$",
                                                 x, y, ExtendedFundsFloor);
    if (minimum) return minimum;
    const Rect floor = funds_row(layout, FundsFloorActionsRow);
    if (contains(balance.mode == BalanceMinimum ? equal_button(floor, 2, 0) : floor, x, y))
        return funds_enabled(&balance, FundsMinimum) ? ExtendedFundsHit + FundsMinimum : Blocked;
    if (balance.mode == BalanceMinimum && contains(equal_button(floor, 2, 1), x, y))
        return ExtendedFundsStopFloor;
    return Blocked;
}

static bool activate_funds(uint32_t hit) {
    ExtendedState *state = CheatExtendedState;
    CheatBalance balance;
    state->edit = 0;
    state->wrote = false;
    if (!read_cheat_balance(&balance)) return true;
    if (hit >= FundsPresetFirst && hit < FundsPresetFirst + FundsPresetCount) {
        const uint32_t kind = catalog_selected_kind();
        if (kind != FundsDeposit && kind != FundsWithdraw) return true;
        const FundsDraft original = state->funds[0];
        state->funds[0] = (FundsDraft){funds_presets[hit - FundsPresetFirst], false, true};
        const bool allowed = funds_enabled(&balance, kind);
        state->funds[0] = original;
        state->result = -1;
        if (allowed) {
            const CheatRequest request = {.id = CheatFunds, .mode = CheatApply,
                .kind = kind, .amount = funds_presets[hit - FundsPresetFirst]};
            state->result = RunExtendedCheat(&request);
        }
        state->wrote = true;
        return true;
    }
    if (hit == ExtendedFundsAmount || hit == ExtendedFundsFloor) {
        if (balance.mode != BalanceLocked)
            state->edit = hit == ExtendedFundsAmount ? EditFundsAmount : EditFundsMinimum;
        return true;
    }
    const bool stop_lock = hit == FundsRestoreLock;
    const bool stop_floor = hit == ExtendedFundsStopFloor;
    const uint32_t kind = stop_floor ? FundsMinimum : stop_lock ? FundsLock : hit - ExtendedFundsHit;
    if (stop_floor ? balance.mode != BalanceMinimum : stop_lock ? balance.mode != BalanceLocked : !funds_enabled(&balance, kind)) return true;
    const bool disable = stop_floor || stop_lock || (catalog_current_action() != CheatFunds && kind == FundsLock && balance.mode == BalanceLocked);
    const CheatRequest request = {
        .id = CheatFunds, .mode = disable ? CheatDisable : CheatApply, .kind = kind,
        .amount = kind == FundsLock ? 0 : (uint32_t)funds_draft_value(&state->funds[kind == FundsMinimum]),
    };
    state->result = RunExtendedCheat(&request);
    state->wrote = true;
    return true;
}

static bool funds_keys(void) {
    ExtendedState *state = CheatExtendedState;
    FundsDraft *draft = &state->funds[(state->edit & 3u) == EditFundsMinimum];
    const uint32_t digit = extended_digit();
    if (KeysPressed[0x2e]) *draft = (FundsDraft){0};
    else if (KeysPressed[0xbd] || KeysPressed[0x6d]) {
        if (!(state->edit & EditTyped)) *draft = (FundsDraft){0};
        draft->negative = !draft->negative;
    } else if (KeysPressed[0x08]) {
        draft->magnitude /= 10;
        draft->entered = true;
    } else if (digit < 10) {
        if (!(state->edit & EditTyped)) *draft = (FundsDraft){digit, false, true};
        else if (draft->magnitude < 100000000u) draft->magnitude = draft->magnitude * 10 + digit;
        draft->entered = true;
    } else return false;
    state->edit |= EditTyped;
    state->wrote = false;
    return true;
}

static void write_funds_money(uint32_t **out, float value) {
    if (value < 0) *(*out)++ = '-';
    *(*out)++ = '$';
    const float magnitude = value < 0 ? -value : value;
    if (magnitude < 16777216.0f) {
        uint64_t scale = 100;
        uint64_t units = (uint64_t)((double)magnitude * scale + 0.5);
        while (scale < UINT64_C(1000000000) && (float)((double)units / scale) != magnitude) {
            scale *= 10;
            units = (uint64_t)((double)magnitude * scale + 0.5);
        }
        copy_count(out, (uint32_t)(units / scale));
        const uint64_t fractional = units % scale;
        if (fractional) {
            *(*out)++ = '.';
            for (uint64_t place = scale / 10; place; place /= 10)
                *(*out)++ = '0' + (uint32_t)(fractional / place % 10);
        }
        return;
    }

    /* Larger native float balances are whole dollars. Expand all their integer
       digits without narrowing the balance to a fixed-width integer first. */
    union { float number; uint32_t bits; } binary = {.number = magnitude};
    uint32_t significand = (binary.bits & 0x7fffffu) | 0x800000u;
    uint8_t digits[39];
    uint32_t count = 0;
    while (significand) {
        digits[count++] = (uint8_t)(significand % 10);
        significand /= 10;
    }
    const uint32_t shift = (binary.bits >> 23) - 150;
    for (uint32_t i = 0; i < shift; ++i) {
        uint32_t carry = 0;
        for (uint32_t d = 0; d < count; ++d) {
            const uint32_t doubled = digits[d] * 2u + carry;
            digits[d] = (uint8_t)(doubled % 10);
            carry = doubled / 10;
        }
        if (carry) digits[count++] = (uint8_t)carry;
    }
    while (count) *(*out)++ = '0' + digits[--count];
}

static void draw_funds_input(Rect row, const uint32_t *label, const FundsDraft *draft, bool editing, bool enabled) {
    const Rect input = field_value(row);
    fit_label((Rect){row.x, row.y, input.x - row.x, row.height}, label, MutedInk, 12, true);
    uint32_t text[32], *out = text;
    if (draft->negative) *out++ = '-';
    if (draft->entered) copy_count(&out, draft->magnitude);
    *out = 0;
    draw_numeric_field(input, text, U"$", editing, enabled);
}

static void draw_funds_detail(SuiteLayout layout) {
    const Rect pane = layout.detail;
    fit_label((Rect){pane.x, pane.y, pane.width, 24}, catalog_title(CheatFunds, extended_title(CheatFunds)), Ink, 17, true);
    CheatBalance balance;
    if (!read_cheat_balance(&balance)) {
        fit_label(funds_row(layout, FundsCurrentRow), chinese() ? U"余额不可用" : U"Balance unavailable",
                  MutedInk, 13, true);
        return;
    }
    const ExtendedState *state = CheatExtendedState;
    const bool locked = balance.mode == BalanceLocked, minimum = balance.mode == BalanceMinimum;
    uint32_t value[72], *out = value;
    write_funds_money(&out, balance.current);
    *out = 0;
    const Rect amount_row = funds_row(layout, FundsCurrentRow);
    const Rect amount = field_value(amount_row);
    fit_label((Rect){amount_row.x, amount_row.y, amount.x - amount_row.x, amount_row.height},
              chinese() ? U"当前余额" : U"Balance", MutedInk, 13, true);
    fit_label(amount, value, AccentInk, 15, true);

    if (catalog_current_action() == CheatFunds) {
        const uint32_t kind = catalog_selected_kind();
        if (kind != FundsLock)
            draw_funds_input(funds_row(layout, FundsAmountRow), kind == FundsMinimum ?
                (chinese() ? U"最低余额" : U"Minimum balance") : (chinese() ? U"自定义金额" : U"Custom amount"),
                &state->funds[kind == FundsMinimum],
                (state->edit & 3u) == (kind == FundsMinimum ? EditFundsMinimum : EditFundsAmount), !locked);
        if (kind == FundsDeposit || kind == FundsWithdraw) {
            for (uint32_t i = 0; i < FundsPresetCount; ++i) {
                uint32_t text[24], *out = text;
                *out++ = kind == FundsDeposit ? '+' : 0x2212;
                const uint32_t amount = funds_presets[i];
                copy_count(&out, amount / 1000);
                copy_text(&out, U",000");
                *out = 0;
                surface_button(funds_preset_rect(layout, i), text, false, !locked, false, 13);
            }
        }
        const Rect footer = button_row(layout);
        const bool active = kind == FundsLock ? locked : kind == FundsMinimum && minimum;
        surface_button(equal_button(footer, 2, 0), caption(&apply_label), false, funds_enabled(&balance, kind), false, 14);
        if (kind == FundsLock || kind == FundsMinimum)
            surface_button(equal_button(footer, 2, 1), chinese() ? U"取消应用" : U"Cancel applied", false, active, false, 14);
        const uint32_t *message = NULL;
        if (state->wrote) message = state->result < 0 ? caption(&failed_hint) :
            (chinese() ? U"已更新余额设置" : U"Balance settings updated");
        else if (locked || minimum) {
            out = value;
            copy_text(&out, locked ? (chinese() ? U"锁定余额 " : U"Locked at ") : (chinese() ? U"当前保底 " : U"Minimum "));
            write_funds_money(&out, balance.target); *out = 0; message = value;
        }
        if (message) fit_label(funds_row(layout, FundsActionsRow), message,
            state->wrote && state->result < 0 ? WarningInk : MutedInk, 12, true);
        return;
    }
    draw_funds_input(funds_row(layout, FundsAmountRow), chinese() ? U"金额" : U"Amount", &state->funds[0],
                     (state->edit & 3u) == EditFundsAmount, !locked);
    static const Caption commands[] = {{U"Add", U"增加"}, {U"Subtract", U"减少"}, {U"Set to", U"设为"}};
    const Rect actions = funds_row(layout, FundsActionsRow);
    for (uint32_t i = FundsDeposit; i <= FundsSet; ++i)
        surface_button(equal_button(actions, 3, i), caption(&commands[i]), false, funds_enabled(&balance, i), false, 13);

    surface_button(funds_row(layout, FundsLockRow),
                   locked ? (chinese() ? U"解除余额锁定" : U"Unlock balance") :
                            (chinese() ? U"锁定当前余额" : U"Lock current balance"), locked, !minimum, false, 13);
    draw_funds_input(funds_row(layout, FundsFloorRow), chinese() ? U"保底金额" : U"Minimum", &state->funds[1],
                     (state->edit & 3u) == EditFundsMinimum, !locked);
    const Rect floor = funds_row(layout, FundsFloorActionsRow);
    surface_button(minimum ? equal_button(floor, 2, 0) : floor,
                   minimum ? (chinese() ? U"更新保底" : U"Update minimum") :
                             (chinese() ? U"启用余额保底" : U"Enable minimum balance"),
                   false, funds_enabled(&balance, FundsMinimum), false, 12);
    if (minimum)
        surface_button(equal_button(floor, 2, 1), chinese() ? U"关闭保底" : U"Disable minimum",
                       false, true, false, 12);

    const uint32_t *message = NULL;
    uint32_t ink = GoodInk;
    out = value;
    if (state->wrote && state->result < 0) {
        message = caption(&failed_hint);
        ink = WarningInk;
    } else if (locked || minimum) {
        copy_text(&out, locked ? (chinese() ? U"余额已锁定在  " : U"Balance locked at  ") :
                                (chinese() ? U"当前保底  " : U"Active minimum  "));
        write_funds_money(&out, balance.target);
        *out = 0;
        message = value;
    } else if (state->edit) {
        message = chinese() ? U"输入整数金额，负数可用于设定余额。" : U"Enter whole dollars. Set to accepts negative values.";
        ink = MutedInk;
    }
    if (message) fit_label(funds_row(layout, FundsFeedbackRow), message, ink, 12, true);
}
