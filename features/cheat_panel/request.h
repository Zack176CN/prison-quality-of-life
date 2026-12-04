#ifndef QOL_CHEAT_REQUEST_H
#define QOL_CHEAT_REQUEST_H

#include <float.h>
#include <stdint.h>

enum CheatRequestMode {
    CheatApply = 0,
    CheatPreview = 1,
    CheatEnable = 2,
    CheatDisable = 3,
    CheatRead = 4,
    CheatUpdate = 5,
};

enum {
    CheatFunds = 27,
    FundsDeposit = 0, FundsWithdraw, FundsSet, FundsLock, FundsMinimum, FundsRead,
    FundsAmountLimit = 16777216,
    CheatRateUnit = 100, CheatRateMax = 10 * CheatRateUnit,
};

enum CheatBalanceMode { BalanceFree, BalanceLocked, BalanceMinimum };

enum { CheatInmateEditForm = 6 };
enum { InmateKeepTerm, InmateSetTerm, InmateShortenTerm, InmateExtendTerm };

typedef struct {
    float current, target;
    enum CheatBalanceMode mode;
} CheatBalance;

static inline int cheat_valid_rate(uint32_t percent) {
    return percent >= CheatRateUnit && percent <= CheatRateMax && percent % CheatRateUnit == 0;
}

static inline int cheat_valid_balance(float value) {
    return value >= -FLT_MAX && value <= FLT_MAX;
}

static inline int cheat_valid_balance_change(CheatBalance balance, float next) {
    return cheat_valid_balance(next) && next != balance.current &&
        (balance.mode != BalanceMinimum || next >= balance.target);
}

static inline int cheat_valid_balance_target(float current, float target) {
    /* The game records a signed whole-dollar amount for each transaction. */
    const double difference = (double)target - current;
    return difference < (double)INT32_MAX + 0.5 && difference > (double)INT32_MIN - 0.5;
}

typedef struct {
    uint32_t id, mode, kind, amount;
    int32_t left, top, right, bottom;
    uint64_t target;
    uint32_t hours, flags;
} CheatRequest;

_Static_assert(sizeof(CheatRequest) == 48, "cheat callback ABI");

#endif
