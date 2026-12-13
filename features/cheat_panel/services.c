#include "request.h"

typedef uint8_t Byte;

extern Byte *const Game;
extern const uint32_t CheatAvailable;
extern void WaitForPrisonUpdate(Byte *game);
extern int32_t CheatConstruction(const CheatRequest *request);
extern int32_t CheatLogistics(const CheatRequest *request);
extern int32_t CheatPersonnel(const CheatRequest *request);
extern int32_t CheatEnvironment(const CheatRequest *request);
extern int32_t CheatEconomyRule(const CheatRequest *request);
extern int32_t CheatPowerRule(const CheatRequest *request);
extern int32_t CheatPeopleRule(const CheatRequest *request);

int32_t RunExtendedCheat(const CheatRequest *request) {
    if (!request || request->id < 27 || request->id > 151 || request->mode > 6) return -1;
    Byte *game = Game;
    if (!game || game[0xe4f]) return -1;
    Byte *world = *(Byte **)(game + 0x198);
    if (!world) return -1;
    if (request->mode <= CheatDisable && game[0x3b80]) WaitForPrisonUpdate(game);
    if (game != Game || game[0xe4f] || world != *(Byte **)(game + 0x198)) return -1;
    if (request->id > 57) {
#define SYSTEM(code, target, flags, count, en, zh) if (request->id == code) return request->kind < count ? target(request) : -1;
#define OPTION(id, index, category, type, mode, en, zh)
#include "systems.inc"
#undef SYSTEM
#undef OPTION
        return -1;
    }
    if (request->id >= 48) return CheatPeopleRule(request);
    if (request->id >= 31 && request->id <= 43) return CheatPowerRule(request);
    return CheatEconomyRule(request);
}

int32_t RunCheat(const CheatRequest *request) {
    if (!request || request->id == 0 || request->id > 25 || request->mode > CheatUpdate ||
        !(CheatAvailable & (UINT32_C(1) << request->id))) return -1;

    Byte *game = Game;
    if (!game || game[0xe4f]) return -1;
    Byte *world = *(Byte **)(game + 0x198);
    if (!world) return -1;
    if (request->mode <= CheatDisable && game[0x3b80]) WaitForPrisonUpdate(game);
    if (game != Game || *(Byte **)(game + 0x198) != world || game[0xe4f]) return -1;

    if (request->id <= 7) return CheatConstruction(request);
    if (request->id <= 12) return CheatLogistics(request);
    if (request->id <= 19) return CheatPersonnel(request);
    return CheatEnvironment(request);
}
