#ifndef QOL_FARM_AUTOMATION_CADENCE_H
#define QOL_FARM_AUTOMATION_CADENCE_H

#include <stdbool.h>
#include <stdint.h>

enum {
    FarmMinutesPerHour = 60, MinimumFarmInterval = 30, MaximumFarmInterval = 24 * FarmMinutesPerHour,
    SprinklerAnchor = 6 * FarmMinutesPerHour, StockSprinklerInterval = 12 * FarmMinutesPerHour,
};

static inline bool ValidFarmInterval(uint32_t minutes) {
    return minutes == MinimumFarmInterval ||
           (minutes >= FarmMinutesPerHour && minutes <= MaximumFarmInterval && minutes % FarmMinutesPerHour == 0);
}

static inline int32_t SprinklerActiveMinutes(int32_t period) {
    return period < 2 * FarmMinutesPerHour ? period / 2 : FarmMinutesPerHour;
}

static inline int32_t SprinklerPhase(int32_t minute, int32_t period) {
    const int32_t phase = (minute - SprinklerAnchor) % period;
    return phase < 0 ? phase + period : phase;
}

#endif
