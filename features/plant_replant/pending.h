#ifndef PAQOL_REPLANT_PENDING_H
#define PAQOL_REPLANT_PENDING_H

#include <stddef.h>
#include <stdint.h>

typedef struct ReplantIntent {
    uint64_t room_handle;
    uint64_t old_plant_handle;
    int32_t x;
    int32_t y;
    uint32_t species;
    uint32_t reserved;
} ReplantIntent;

enum ReplantResult {
    REPLANT_RETAIN,
    REPLANT_COMPLETE,
    REPLANT_CANCEL,
};

enum { REPLANT_CANCELLED = 1 };

int replant_pending_retry(void *world, const ReplantIntent *intent);
int replant_pending_footprint(const void *world, const ReplantIntent *intent,
                              int32_t *left, int32_t *top, int32_t *width, int32_t *height);
int replant_pending_record(void *world, int32_t x, int32_t y, uint64_t room_handle,
                           uint32_t species, uint64_t old_plant_handle);
int replant_pending_cancel(void *world, int32_t x, int32_t y);
void replant_pending_mark_cancelled(void *world, int32_t x, int32_t y, uint64_t old_plant_handle);
void replant_pending_cancel_area(void *world, int32_t x, int32_t y, int32_t width, int32_t height);
int replant_pending_is_cancelled(const void *world, int32_t x, int32_t y, uint64_t old_handle);
int replant_pending_owns_old(const void *world, uint64_t old_handle);
void replant_pending_step(void *world);
void replant_pending_reset(void *world);
void replant_pending_forget(void *world);
size_t replant_pending_limit(const void *world);
size_t replant_pending_export(const void *world, ReplantIntent *out, size_t capacity);
int replant_pending_import(void *world, const ReplantIntent *records, size_t count);

#ifdef ENABLE_SPRINKLER_SEED
enum { REPLANT_SEED_WAIT = 2, REPLANT_SEED_TIME_SHIFT = 2 };

typedef struct SprinklerSeedSite {
    int32_t x;
    int32_t y;
    int32_t planting_job;
    uint64_t assigned_material;
} SprinklerSeedSite;

int replant_pending_peek(const void *world, int32_t x, int32_t y, ReplantIntent *out);
int replant_pending_seed_cancelled_at(const void *world, int32_t x, int32_t y);
uint64_t replant_pending_room_mask(const void *world, uint64_t room_handle);
uint64_t replant_queued_room_mask(const void *world, uint64_t room_handle);
int replant_native_seed_plan(const void *world, int32_t x, int32_t y, ReplantIntent *out);
int replant_pending_seed_site(const void *world, const ReplantIntent *intent, SprinklerSeedSite *site,
                              uint64_t planting_handle);
int replant_pending_wait_for_seed(const void *world, const ReplantIntent *intent, uint32_t minute);
#endif

#endif
