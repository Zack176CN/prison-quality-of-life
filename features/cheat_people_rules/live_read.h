#ifndef QOL_PEOPLE_SAMPLE
#define QOL_PEOPLE_SAMPLE
#include "../cheat_panel/request.h"
typedef struct {
    uint64_t identity;
    double total, change;
    uint32_t eligible, low, high, personal, global;
    uint32_t held[5];
} PeopleSample;
extern int32_t CheatPeopleSnapshot(const CheatRequest *,PeopleSample *);
#endif
