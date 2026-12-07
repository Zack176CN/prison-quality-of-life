#include <stdint.h>
extern uint8_t *Game;
extern void WaitForPrisonUpdate(uint8_t *game);
extern void BindCheatDomains(uint8_t *world);
extern uint64_t CheatBindingPending;
void ArmCheatBinding(uint8_t *world, void *root) {
    (void)root;
    CheatBindingPending = world != 0;
}

/* Domains keep their own pending flag. This is also invoked with the panel
   closed, so restore never depends on the user opening a particular page. */
void BindCheatSettings(void) {
    if (!CheatBindingPending) return;
    uint8_t *game = Game;
    if (!game || game[0xe4f]) return;
    uint8_t *world = *(uint8_t **)(game + 0x198);
    if (!world || !*(void **)(world + 0x48e8) ||
        *(int32_t *)(world + 0x60) <= 0 || *(int32_t *)(world + 0x64) <= 0) return;
    if (game[0x3b80]) WaitForPrisonUpdate(game);
    if (Game != game || game[0xe4f] || *(uint8_t **)(game + 0x198) != world) return;
    BindCheatDomains(world);
    CheatBindingPending = 0;
}
