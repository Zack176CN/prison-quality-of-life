/* Add matching gang rooms to the existing periodic housing assignment pass. */
#include <stdbool.h>
#include <stdint.h>

typedef uint8_t Byte;
typedef struct {
    Byte **rooms;
    int32_t capacity, count;
} RoomVector;

enum { RegularCell = 1, Insane = 7, Shared = 0, AlternativeShared = 9, TierCount = 12 };

extern uint32_t GangHousingFactionMask(const Byte *actor);
extern Byte *SelectGangHousingCandidate(Byte *actor, RoomVector *native_rooms, uint8_t consume);
extern Byte *NativeHousingRoomSector(Byte *room);
extern bool NativeHousingSectorAllowed(const Byte *sector, int32_t tier);
extern bool NativeHousingTypeAllowed(int32_t room_type, int32_t desired_type);
extern bool NativeHousingCanMove(const Byte *actor);
extern bool NativeHousingGangAllowed(uint32_t sector_mask, const Byte *actor);

#define READ(type, base, offset) (*(const type *)((base) + (offset)))

static bool may_prefer_gang_room(Byte *actor, const Byte *sector, int32_t tier) {
    return (uint32_t)tier < TierCount && sector &&
        READ(uint32_t, sector, 0x1cc) == 0 &&
        READ(uint32_t, actor, 0xa30) == RegularCell &&
        READ(uint32_t, actor, 0xa34) != Insane &&
        !READ(Byte, actor, 0x30a) &&
        GangHousingFactionMask(actor) &&
        NativeHousingSectorAllowed(sector, tier) &&
        NativeHousingCanMove(actor);
}

static Byte *choose_preferred_room(Byte *actor, RoomVector *rooms, int32_t tier, uint8_t consume) {
    Byte *chosen = rooms[tier].count ? SelectGangHousingCandidate(actor, &rooms[tier], consume) : 0;
    if (chosen) return chosen;
    const int32_t shared = rooms[Shared].count ? Shared : AlternativeShared;
    if (shared == tier || !rooms[shared].count) return 0;
    return SelectGangHousingCandidate(actor, &rooms[shared], consume);
}

bool QueueGangHousingRecheck(Byte *actor, const Byte *sector, RoomVector *rooms, int32_t tier) {
    if (!NativeHousingGangAllowed(READ(uint32_t, sector, 0x1cc), actor)) return true;
    return may_prefer_gang_room(actor, sector, tier) && choose_preferred_room(actor, rooms, tier, 0);
}

/* Zero follows the stock flow, one keeps an existing valid home, and a room
   pointer goes to the stock commit and escort path. */
uintptr_t PickPreferredGangHousing(Byte *actor, Byte *current_room, RoomVector *rooms, int32_t tier) {
    if (!current_room ||
        !NativeHousingTypeAllowed(READ(int32_t, current_room, 0x38), RegularCell)) return 0;
    const Byte *sector = NativeHousingRoomSector(current_room);
    if (!may_prefer_gang_room(actor, sector, tier)) return 0;
    Byte *target = choose_preferred_room(actor, rooms, tier, 1);
    return target ? (uintptr_t)target : 1;
}
