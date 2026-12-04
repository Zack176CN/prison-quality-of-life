#ifndef QOL_CHEAT_AREA_BATCH_H
#define QOL_CHEAT_AREA_BATCH_H

#include <stdbool.h>
#include <stdint.h>
#include "../cheat_panel/request.h"

enum CheatMapScope { CheatPoint = 1, CheatRectangle = 2, CheatWholeMap = 3 };

typedef struct {
    uint64_t signature;
    uint32_t targets, units, skipped;
} CheatBatchResult;

static inline bool CheatValidTarget(uint64_t handle) {
    return (uint32_t)handle != UINT32_MAX && (uint32_t)(handle >> 32) != UINT32_MAX;
}

static inline bool CheatWithin(const CheatRequest *request, float x, float y) {
    return x >= (float)request->left && x < (float)request->right + 1.0f &&
           y >= (float)request->top && y < (float)request->bottom + 1.0f;
}

static inline bool CheatObjectWithin(const CheatRequest *request, uint32_t scope, uint64_t handle, float x, float y) {
    return scope == CheatPoint && CheatValidTarget(request->target) ? handle == request->target : CheatWithin(request, x, y);
}

typedef struct {
    int32_t point[2], rectangle[4];
    uint64_t target;
    uint32_t valid;
} CheatSelectionSnapshot;
extern bool CheatAreaExportSelection(uint32_t id, CheatSelectionSnapshot *snapshot);
extern bool CheatAreaImportSelection(uint32_t id, const CheatSelectionSnapshot *snapshot);

extern void CheatNativeFootprint(const uint8_t *object, float *left, float *top, float *width, float *height);

static inline bool CheatPlacedWithin(const CheatRequest *request, uint32_t scope, uint64_t handle,
                                      const uint8_t *object) {
    const float x = *(const float *)(object + 0x48), y = *(const float *)(object + 0x4c);
    if (scope == CheatPoint && CheatValidTarget(request->target)) return handle == request->target;
    if (CheatWithin(request, x, y)) return true;
    if (scope != CheatPoint && scope != CheatRectangle) return false;
    float left, top, width, height;
    CheatNativeFootprint(object, &left, &top, &width, &height);
    return width > 0.0f && height > 0.0f && left < (float)request->right + 1.0f &&
        top < (float)request->bottom + 1.0f && left + width > (float)request->left &&
        top + height > (float)request->top;
}

static inline void CheatBatchRecord(CheatBatchResult *result, uint64_t handle, uint32_t units) {
    const uint64_t prime = UINT64_C(1099511628211);
    result->signature = ((result->signature ^ handle) * prime ^ units) * prime;
    ++result->targets;
    result->units = UINT32_MAX - result->units < units ? UINT32_MAX : result->units + units;
}

#endif
