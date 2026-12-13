#ifndef QOL_PEOPLE_H
#define QOL_PEOPLE_H
#include <stdint.h>
#include "../cheat_panel/request.h"
enum { PeopleSelectionSlots = 8 };
typedef struct {
    uint32_t slot, scope, group, mode;
    int32_t left, top, right, bottom;
    uint64_t target;
} PeopleSelectionRequest;
typedef struct {
    uint32_t slot, mode, group, hours;
    uint64_t needs;
    uint32_t hold, freeze;
} PeopleNeedRequest;
typedef struct {
    uint32_t slot, mode, group, freeze;
    uint64_t needs, held;
    const uint32_t *hours;
} PeopleNeedBatchRequest;
_Static_assert(sizeof(PeopleNeedBatchRequest)==40, "need batch ABI");
int32_t CheatPeopleNeedsBatch(const PeopleNeedBatchRequest *request);
typedef struct { uint32_t count, group; uint64_t *handles; } PeopleSelection;
typedef struct { uint64_t handle, frozen, satisfied, held; double *until; uint32_t reserved, padding; } PersonNeedPolicy;
typedef struct {
    const void *world, *tiles;
    double clock;
    uint64_t epoch;
    PeopleSelection selection[PeopleSelectionSlots];
    uint32_t policy_count, reserved;
    PersonNeedPolicy *policies;
    uint32_t capacity, padding;
} PeopleBatchState;
_Static_assert(sizeof(PeopleBatchState) == 184, "people batch state ABI");
int32_t CheatSelectPeople(const PeopleSelectionRequest *request);
int32_t CheatPeopleCount(uint32_t slot);
uint64_t CheatSelectedPerson(uint32_t slot, uint32_t index);
/* Snapshot live handles in selection order for the overlay. No actor addresses. */
int32_t CheatSelectedPeople(uint32_t slot, uint64_t *handles, uint32_t limit);
int32_t CheatApplyPeople(const CheatRequest *request, uint32_t slot);
int32_t CheatPeopleNeeds(const PeopleNeedRequest *request);
int32_t CheatPeopleCourses(const uint32_t *instances, uint32_t count, uint32_t mode, uint32_t force_pass);
int32_t CheatPeopleNeedActive(uint32_t group, uint32_t freeze);
uint64_t CheatPickPerson(const CheatRequest *request);
int32_t CheatCommitPeopleSelection(const CheatRequest *request,uint32_t scope);
#endif


