/* Reserve outdoor watering for a working device that can reach this crop in time. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../farm_automation_interval/cadence.h"

typedef uint8_t Byte;
#define READ(type, object, offset) (*(type const *)((object) + (offset)))

extern Byte *const Game;
extern const Byte NativeSprinklerCadenceOpcode;
extern const float SprinklerRange;
extern int CanSprinklerWater(Byte *world, Byte *sprinkler);
extern uint32_t ReadFarmAutomationInterval(void);

static bool in_coverage(float origin, int32_t tile) {
    return tile >= (int32_t)(origin - SprinklerRange) && (float)tile < origin + SprinklerRange;
}

bool ReserveSprinklerWatering(Byte *sprinkler, Byte *crop) {
    Byte *world = Game ? READ(Byte *, Game, 0x198) : NULL;
    const uint32_t kind = READ(uint32_t, crop, 0x40);
    if (!world || (kind - 0x175 > 3 && kind - 0x17e > 2) ||
        !crop[0x1e8] || crop[0x6c] || crop[0x70] || !sprinkler[0x1e8]) return false;

    const int32_t x = (int32_t)READ(float, crop, 0x48), y = (int32_t)READ(float, crop, 0x4c);
    if (!in_coverage(READ(float, sprinkler, 0x48), x) || !in_coverage(READ(float, sprinkler, 0x4c), y) ||
        !CanSprinklerWater(world, sprinkler)) return false;

    const double now = READ(double, world, 0x80);
    const double last_water = READ(float, crop, 0x25c);
    if (!(now >= 0 && now < INT32_MAX - 1440 && last_water <= now && last_water >= 0)) return false;

    const uint32_t minutes = NativeSprinklerCadenceOpcode == 0xf8 ? ReadFarmAutomationInterval() : 0;
    const int32_t period = ValidFarmInterval(minutes) ? (int32_t)minutes : StockSprinklerInterval;
    const int32_t active = SprinklerActiveMinutes(period);
    const int32_t phase = SprinklerPhase((int32_t)now, period);
    if (phase < active && now - last_water <= 1) return true;
    if (phase >= 2 && phase < active) return false;

    const int32_t wait = phase < 2 ? 1 : period - phase + 1;
    if (now - last_water + wait >= 1440 || (phase >= active && sprinkler[0x250])) return false;
    *(float *)(crop + 0x250) = (float)wait;
    return true;
}
