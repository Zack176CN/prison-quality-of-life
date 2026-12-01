/* Route members into the same Roll Call branches the game uses for security sectors. */
#include <stdbool.h>
#include <stdint.h>

typedef const uint8_t Byte;

extern Byte *Game;
extern uint32_t GangCrisisMask(Byte *world, uint32_t action);
extern bool GangCrisisMember(Byte *world, Byte *actor, uint32_t mask);
extern Byte *ResolveRollCallObject(Byte *world, const uint64_t *handle);
extern Byte *GetRollCallRoomSector(Byte *room);

enum { RollCall = 7, WorldOffset = 0x198, RoomOccupantOffset = 0x60, SectorGangMaskOffset = 0x1cc };

static Byte *CurrentWorld(void) {
    return Game ? *(Byte *const *)(Game + WorldOffset) : 0;
}

int GangRollCallActor(Byte *actor) {
    Byte *world = CurrentWorld();
    const uint32_t mask = world ? GangCrisisMask(world, RollCall) : 0;
    return mask && actor && GangCrisisMember(world, actor, mask);
}

int GangRollCallRoom(Byte *room) {
    Byte *world = CurrentWorld();
    const uint32_t mask = world ? GangCrisisMask(world, RollCall) : 0;
    if (!mask || !room) return 0;
    Byte *actor = ResolveRollCallObject(world, (const uint64_t *)(room + RoomOccupantOffset));
    if (actor && GangCrisisMember(world, actor, mask)) return 1;
    Byte *sector = GetRollCallRoomSector(room);
    return sector && (*(const uint32_t *)(sector + SectorGangMaskOffset) & mask) != 0;
}
