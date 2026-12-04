#include <stdbool.h>
#include "../cheat_panel/request.h"

extern int32_t RunExtendedCheat(const CheatRequest *request);

bool CheatPanelAddFunds(int32_t amount) {
    if (!amount || amount < -FundsAmountLimit || amount > FundsAmountLimit) return false;
    const CheatRequest request = {
        .id = CheatFunds, .mode = CheatApply,
        .kind = amount > 0 ? FundsDeposit : FundsWithdraw,
        .amount = (uint32_t)(amount > 0 ? amount : -amount),
    };
    return RunExtendedCheat(&request) == 1;
}
