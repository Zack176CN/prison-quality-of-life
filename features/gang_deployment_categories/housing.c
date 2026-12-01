/* Use the game's existing room vectors, scoring, and gang admission checks. */
#include <stdbool.h>
#include <stdint.h>

typedef uint8_t Byte;
typedef struct {
    Byte **rooms;
    int32_t capacity, count;
} RoomVector;
_Static_assert(sizeof(RoomVector) == 16, "Native room vector layout");

enum {
    GangSectors = 0xe0,
    FormerGangSector = 0x40000000,
    Prisoner = 0x6d,
    ConsumeRoom = 1,
    RequireGangRoom = 2,
};

extern Byte *const Game;
extern bool NativeCanEnterGangArea(uint32_t mask, const Byte *prisoner);
extern Byte *NativeChooseHousing(void *unused, Byte *prisoner, RoomVector *rooms, uint32_t flags);
extern bool NativeEquivalentHousing(const Byte *prisoner, Byte *current, Byte *candidate);
extern Byte *NativeRoomSector(Byte *room);
extern Byte *NativeAssignedHousing(const Byte *prisoner);
extern Byte *NativeRoomFromTile(const Byte *tile);
extern uint32_t NativePrisonerHomeTier(uint32_t legalTier);
extern bool NativeRoomTierMatches(const Byte *sector, uint32_t tier);

#define VALUE(type, base, offset) (*(type *)((base) + (offset)))

static const Byte *world(void) {
    return Game ? VALUE(Byte *, Game, 0x198) : 0;
}

static uint32_t mode(void) {
    const Byte *currentWorld = world();
    return currentWorld ? VALUE(uint32_t, currentWorld, 0x4644) : 0;
}

uint32_t GangHousingFactionMask(const Byte *prisoner) {
    if (!prisoner || VALUE(uint32_t, prisoner, 0x40) != Prisoner) return 0;
    const uint32_t active = mode();
    if (active < 1 || active > 4) return 0;
    const uint32_t group = VALUE(uint32_t, prisoner, 0xef8) - (active == 1 ? 2u : 5u);
    return group < 3 ? 0x20u << group : 0;
}

Byte *SelectGangHousingCandidate(Byte *prisoner, RoomVector *rooms, uint32_t consume) {
    if (!rooms || !rooms->rooms || rooms->count < 1) return 0;
    const uint32_t faction = GangHousingFactionMask(prisoner);
    if (!faction) return 0;
    const uint32_t reason = VALUE(uint32_t, prisoner, 0xab4);
    const uint32_t flags = RequireGangRoom | faction | (consume ? ConsumeRoom : 0);
    Byte *room = NativeChooseHousing(0, prisoner, rooms, flags);
    // The stock chooser can mark a rejected room as unsuitable. A preference
    // check must leave a prisoner's current valid assignment and reason intact.
    if (!consume || !room) VALUE(uint32_t, prisoner, 0xab4) = reason;
    return room;
}

uint32_t ManualGangHousingAdmission(uint32_t mask, const Byte *prisoner) {
    const uint32_t active = mode();
    if (!(mask & GangSectors) || active < 1 || active > 4) return 2; // Continue the original policy.
    if (!prisoner || VALUE(uint32_t, prisoner, 0x40) != Prisoner) return 0;
    if (mask & GangHousingFactionMask(prisoner)) return 1;
    return !VALUE(uint32_t, prisoner, 0xef8) && (mask & FormerGangSector) &&
        (VALUE(uint32_t, prisoner, 0xd38) & FormerGangSector);
}

bool CanEnterGangHousing(uint32_t mask, const Byte *prisoner) {
    const uint32_t admission = ManualGangHousingAdmission(mask, prisoner);
    return admission == 2 ? NativeCanEnterGangArea(mask, prisoner) : admission != 0;
}

bool KeepEquivalentGangHousing(const Byte *prisoner, Byte *current, Byte *candidate) {
    const uint32_t active = mode();
    if (current && candidate && active >= 1 && active <= 4) {
        const Byte *currentSector = NativeRoomSector(current);
        const Byte *candidateSector = NativeRoomSector(candidate);
        if (currentSector && candidateSector) {
            const uint32_t currentMask = VALUE(uint32_t, currentSector, 0x1cc);
            const uint32_t candidateMask = VALUE(uint32_t, candidateSector, 0x1cc);
            const uint32_t faction = GangHousingFactionMask(prisoner);
            if ((currentMask & GangSectors) && !ManualGangHousingAdmission(currentMask, prisoner)) return false;
            if ((candidateMask & faction) && !(currentMask & faction)) return false;
        }
    }
    // The stock comparator preserves ordinary rooms and same-tier equivalent moves.
    return NativeEquivalentHousing(prisoner, current, candidate);
}

bool ShouldEscortGangHousing(const Byte *prisoner, Byte *previousRoom) {
    const Byte *currentWorld = world();
    if (!previousRoom || !currentWorld || !prisoner) return false;
    const uint32_t active = VALUE(uint32_t, currentWorld, 0x4644);
    if (active < 1 || active > 4) return false;
    Byte *newRoom = NativeAssignedHousing(prisoner);
    if (!newRoom || previousRoom == newRoom) return false;
    const Byte *oldSector = NativeRoomSector(previousRoom);
    const Byte *newSector = NativeRoomSector(newRoom);
    if (!oldSector || !newSector) return false;
    const uint32_t oldMask = VALUE(uint32_t, oldSector, 0x1cc);
    const uint32_t newMask = VALUE(uint32_t, newSector, 0x1cc);
    const uint32_t faction = GangHousingFactionMask(prisoner);
    const bool restricted = (oldMask & GangSectors) && !CanEnterGangHousing(oldMask, prisoner);
    const bool preferred = (newMask & faction) && !(oldMask & faction);
    if (!restricted && !preferred) return false;
    const uint32_t tier = NativePrisonerHomeTier(VALUE(uint32_t, prisoner, 0xa34));
    if (!NativeRoomTierMatches(oldSector, tier)) return false;

    // This path has an ordinary stock route. Submit an escort only if the actor
    // is outside the assigned room, then let the original dispatcher deduplicate.
    const int32_t width = VALUE(int32_t, currentWorld, 0x60);
    const int32_t height = VALUE(int32_t, currentWorld, 0x64);
    const float x = VALUE(float, prisoner, 0x48), y = VALUE(float, prisoner, 0x4c);
    const Byte *tiles = VALUE(Byte *, currentWorld, 0x48e8);
    if (!tiles || !(x >= 0 && x < width && y >= 0 && y < height)) return false;
    const uint64_t index = (uint64_t)(int32_t)y * (uint32_t)width + (int32_t)x;
    return NativeRoomFromTile(tiles + index * 0xe0) != newRoom;
}

/* The stock score uses the DLC mask slots in both gang modes. */
__attribute__((naked)) void NormalizeClassicHousingGangEdx(void) {
    __asm__("leal -2(%rdx), %eax\n\t"
            "cmpl $2, %eax\n\t"
            "ja 1f\n\t"
            "mov Game(%rip), %rax\n\t"
            "test %rax, %rax\n\t"
            "jz 1f\n\t"
            "mov 0x198(%rax), %rax\n\t"
            "test %rax, %rax\n\t"
            "jz 1f\n\t"
            "cmpl $1, 0x4644(%rax)\n\t"
            "jne 1f\n\t"
            "addl $3, %edx\n\t"
            "1: ret");
}

/* The main allocator holds room counts in EDX and R8–R11 at this site. */
__attribute__((naked)) void NormalizeClassicHousingGangEax(void) {
    __asm__("leal -2(%rax), %ecx\n\t"
            "cmpl $2, %ecx\n\t"
            "ja 1f\n\t"
            "mov Game(%rip), %rcx\n\t"
            "test %rcx, %rcx\n\t"
            "jz 1f\n\t"
            "mov 0x198(%rcx), %rcx\n\t"
            "test %rcx, %rcx\n\t"
            "jz 1f\n\t"
            "cmpl $1, 0x4644(%rcx)\n\t"
            "jne 1f\n\t"
            "addl $3, %eax\n\t"
            "1: ret");
}
