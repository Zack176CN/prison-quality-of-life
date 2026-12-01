/* Annual crops must preserve their original planting tile before waste hauling. */
#include <stdbool.h>
#include <stdint.h>

extern const uint8_t *Game;
extern void EndCropDamage(uint8_t *crop);
extern void RequestContinuousPlanting(uint8_t *crop);
extern const uint8_t *FindRoomAtTile(const uint8_t *world, int32_t x, int32_t y);
extern int (*const LockWorkQueue)(const uint8_t *lock);
extern int (*const UnlockWorkQueue)(const uint8_t *lock);

typedef struct {
    const uint8_t *const *items;
    int32_t capacity;
    int32_t count;
} TileJobs;

enum PlantingStatus {
    NO_TILE_JOB,
    MATCHING_INSTALL,
    OTHER_TILE_JOB,
};

static enum PlantingStatus planting_status(const uint8_t *world, int32_t cell, uint32_t kind) {
    const uint8_t *lock = world + 0x1b0;
    LockWorkQueue(lock);
    const TileJobs *const *tiles = *(const TileJobs *const *const *)(world + 0x1a0);
    const TileJobs *jobs = tiles ? tiles[cell] : 0;
    enum PlantingStatus status = NO_TILE_JOB;
    if (jobs) {
        for (int32_t index = 0; index < jobs->count; ++index) {
            const uint8_t *job = jobs->items[index];
            if (!job) continue;
            if (*(const int32_t *)(job + 0x20) == 2 && *(const uint32_t *)(job + 0x4c) == kind) {
                status = MATCHING_INSTALL;
                break;
            }
            status = OTHER_TILE_JOB;
        }
    }
    UnlockWorkQueue(lock);
    return status;
}

void FinishAnnualCropDamage(uint8_t *crop) {
    EndCropDamage(crop);

    const uint32_t kind = *(const uint32_t *)(crop + 0x40);
    uint32_t expected_room;
    if (kind - 0x175 <= 3) expected_room = 0x2d;  /* Vegetable allotment. */
    else if (kind - 0x17e <= 2) expected_room = 0x2f;  /* Farm field. */
    else return;
    if (!crop[0x1e8] || !crop[0x70] || crop[0x6c] || crop[0x276] ||
        !(*(const float *)(crop + 0x68) >= 1.0f) ||
        *(const uint64_t *)(crop + 0x98) != UINT64_MAX) return;

    const uint8_t *world = *(const uint8_t *const *)(Game + 0x198);
    if (!world || !world[0x46a8]) return;
    const float x = *(const float *)(crop + 0x48);
    const float y = *(const float *)(crop + 0x4c);
    const int32_t width = *(const int32_t *)(world + 0x60);
    const int32_t height = *(const int32_t *)(world + 0x64);
    if (!(x >= 0.0f && y >= 0.0f && x < (float)width && y < (float)height)) return;
    const int32_t column = (int32_t)x;
    const int32_t row = (int32_t)y;
    const uint8_t *room = FindRoomAtTile(world, column, row);
    if (!room || room[0xc2] || *(const uint32_t *)(room + 0x38) != expected_room) return;

    const int32_t cell = row * width + column;
    enum PlantingStatus status = planting_status(world, cell, kind);
    if (status == MATCHING_INSTALL) {
        crop[0x276] = 1;  /* Reuse the existing order and prevent a second request on pickup. */
        return;
    }
    if (status != NO_TILE_JOB) return;  /* Let existing construction or removal proceed as usual. */

    RequestContinuousPlanting(crop);
    if (planting_status(world, cell, kind) != MATCHING_INSTALL) {
        /* Stock sets this before the budget check. Failed orders can still retry on pickup. */
        crop[0x276] = 0;
    }
}
