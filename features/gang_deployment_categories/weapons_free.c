/* Apply the emergency order to the combatant's current target. */
#include <stdbool.h>
#include <stdint.h>

typedef uint8_t Byte;
enum { WeaponsFree = 1, Prisoner = 0x6d };

extern Byte *const Game;
extern uint32_t GangCrisisMask(Byte *world, uint32_t action);
extern const Byte *NativeWeaponsSector(Byte *map, int32_t x, int32_t y);
extern const Byte *NativeWeaponsResolveActor(Byte *world, const Byte *handle);
extern bool NativeFreeFireTarget(const Byte *unused, const Byte *target);
extern const Byte *NativeWeaponSelection(const Byte *actor, int32_t *kind);
extern const Byte *NativeScopedWeaponSelection(const Byte *actor, int32_t *kind);

static Byte *current_world(void) {
    return Game ? *(Byte **)(Game + 0x198) : 0;
}

static bool target_sector_enabled(Byte *world, const Byte *target, uint32_t mask) {
    if (!mask || !target || *(const uint32_t *)(target + 0x40) != Prisoner) return false;
    const int32_t x = (int32_t)*(const float *)(target + 0x48);
    const int32_t y = (int32_t)*(const float *)(target + 0x4c);
    const Byte *sector = NativeWeaponsSector(world + 0x1d10, x, y);
    return sector && (*(const uint32_t *)(sector + 0x1cc) & mask) != 0;
}

static bool gang_free_fire_target(const Byte *target) {
    Byte *world = current_world();
    return target_sector_enabled(world, target, GangCrisisMask(world, WeaponsFree));
}

bool GangFreeFireAttack(const Byte *unused, const Byte *target) {
    return gang_free_fire_target(target) || NativeFreeFireTarget(unused, target);
}

uint32_t GangFreeFireForCurrentTarget(const Byte *actor, uint32_t native_stance, uint32_t offset) {
    Byte *world = current_world();
    const uint32_t mask = GangCrisisMask(world, WeaponsFree);
    if (!mask) return native_stance;
    const Byte *target = NativeWeaponsResolveActor(world, actor + offset);
    return target_sector_enabled(world, target, mask) ? native_stance | 0x100 : native_stance;
}

const Byte *GangFreeFireCombatWeapon(const Byte *actor, int32_t *kind, const Byte *target) {
    if (gang_free_fire_target(target)) return NativeScopedWeaponSelection(actor, kind);
    return NativeWeaponSelection(actor, kind);
}
