/* Isolated speculative logic-bridge planner for Steam 10630057. */
#include <stddef.h>
#include <stdint.h>

extern uint8_t *GamePointer;
extern void *ArenaPointer;
extern uint32_t (*GetCurrentTid)(void);
extern void *(*GetHeap)(void);
extern void *(*AllocHeap)(void *, uint32_t, size_t);
extern void *(*CreateEventAImport)(void *, int, int, const char *);
extern void *(*CreateThreadImport)(void *, size_t, uint32_t (*)(void *), void *, uint32_t, uint32_t *);
extern int (*CloseHandleImport)(void *);
extern uint32_t (*WaitImport)(void *, uint32_t);
extern int (*SetEventImport)(void *);
extern int (*AffinityImport)(void *, uintptr_t *, uintptr_t *);
extern void StockWorldStep(void *world, float delta);

enum {
    MAX_WORKERS = 4,
    MAX_CELLS = 262144,
    MASK_BYTES = MAX_CELLS / 8,
    CELL_STRIDE = 40,
    IDLE = 0,
    QUEUED = 1,
    READY = 2,
    EDGE = 3,
    FAILED = 4
};

struct Counters {
    uint64_t attempts;
    uint64_t commits;
    uint64_t fallbacks;
    uint64_t snapshots;
    uint64_t submitted;
    uint64_t completed;
    uint64_t edges;
    uint64_t rejected_topology;
    uint64_t validated_cells;
    uint64_t written_cells;
    uint64_t workers;
    uint64_t busy_at_step;
    uint32_t worker_tids[MAX_WORKERS];
    uint64_t worker_completed[MAX_WORKERS];
};

struct Arena;

struct Worker {
    struct Arena *arena;
    void *event;
    uint32_t online;
    uint32_t state;
    uint32_t seed;
    uint32_t count;
    uint32_t inactive_count;
    uint32_t index;
    uint32_t order[MAX_CELLS];
    uint32_t inactive[MAX_CELLS];
    uint8_t seen[MASK_BYTES];
};

struct Arena {
    struct Counters counters;
    uint32_t owner;
    uint32_t active;
    uint32_t worker_count;
    uint32_t seed_count;
    uint32_t refresh;
    uint32_t seeds[MAX_WORKERS];
    uint8_t *world;
    uint8_t *grid;
    uint32_t width;
    uint32_t height;
    uint8_t *snapshot_world;
    uint8_t *snapshot_grid;
    uint32_t snapshot_width;
    uint32_t snapshot_height;
    uint8_t topology[MAX_CELLS];
    struct Worker jobs[MAX_WORKERS];
};

static void bump(uint64_t *counter, uint64_t count)
{
    __atomic_fetch_add(counter, count, __ATOMIC_RELAXED);
}

static void clear_seen(struct Worker *job, uint32_t cells)
{
    volatile uint8_t *seen = job->seen;
    for (uint32_t i = 0, bytes = (cells + 7) >> 3; i < bytes; ++i)
        seen[i] = 0;
}

static void consider(struct Worker *job, uint32_t cell)
{
    uint8_t mask = (uint8_t)(1u << (cell & 7));
    uint8_t *mark = job->seen + (cell >> 3);
    if (*mark & mask)
        return;
    *mark |= mask;
    if (job->arena->topology[cell])
        job->order[job->count++] = cell;
    else
        job->inactive[job->inactive_count++] = cell;
}

static uint32_t plan(struct Worker *job)
{
    const uint32_t width = job->arena->snapshot_width;
    const uint32_t height = job->arena->snapshot_height;
    clear_seen(job, width * height);
    job->count = 0;
    job->inactive_count = 0;
    consider(job, job->seed);
    for (uint32_t next = 0; next < job->count; ++next) {
        uint32_t cell = job->order[next];
        uint32_t x = cell % width;
        uint32_t y = cell / width;
        /* The stock out-of-bounds helper touches a sentinel and thread state. */
        if (!x || !y || x + 1 == width || y + 1 == height)
            return EDGE;
        consider(job, cell - 1);
        consider(job, cell - width);
        consider(job, cell + width);
        consider(job, cell + 1);
    }
    return READY;
}

static uint32_t worker_entry(void *argument)
{
    struct Worker *job = argument;
    for (;;) {
        if (WaitImport(job->event, UINT32_MAX) != 0) {
            __atomic_store_n(&job->online, 0, __ATOMIC_RELEASE);
            __atomic_store_n(&job->state, FAILED, __ATOMIC_RELEASE);
            return 0;
        }
        if (__atomic_load_n(&job->state, __ATOMIC_ACQUIRE) != QUEUED)
            continue;
        uint32_t result = plan(job);
        bump(&job->arena->counters.completed, 1);
        bump(&job->arena->counters.worker_completed[job->index], 1);
        if (result == EDGE)
            bump(&job->arena->counters.edges, 1);
        __atomic_store_n(&job->state, result, __ATOMIC_RELEASE);
    }
}

static uint32_t worker_limit(void)
{
    uintptr_t process_mask = 0;
    uintptr_t system_mask = 0;
    if (!AffinityImport((void *)(intptr_t)-1, &process_mask, &system_mask))
        return 0;
    uint32_t logical = 0;
    while (process_mask) {
        process_mask &= process_mask - 1;
        ++logical;
    }
    if (logical <= 3)
        return 0;
    uint32_t proposed = logical - 3;
    return proposed < MAX_WORKERS ? proposed : MAX_WORKERS;
}

static struct Arena *open_arena(uint32_t owner)
{
    uint32_t limit = worker_limit();
    if (!limit)
        return 0;
    struct Arena *arena = AllocHeap(GetHeap(), 8, sizeof(*arena));
    if (!arena)
        return 0;
    arena->owner = owner;
    for (uint32_t index = 0; index < limit; ++index) {
        struct Worker *job = arena->jobs + index;
        job->arena = arena;
        job->index = index;
        job->event = CreateEventAImport(0, 0, 0, 0);
        if (!job->event)
            break;
        job->online = 1;
        uint32_t tid = 0;
        void *thread = CreateThreadImport(0, 0, worker_entry, job, 0, &tid);
        if (!thread) {
            job->online = 0;
            CloseHandleImport(job->event);
            job->event = 0;
            break;
        }
        arena->counters.worker_tids[index] = tid;
        CloseHandleImport(thread);
        ++arena->worker_count;
    }
    arena->counters.workers = arena->worker_count;
    __atomic_store_n(&ArenaPointer, arena, __ATOMIC_RELEASE);
    return arena;
}

static uint32_t same_layout(const struct Arena *arena)
{
    return arena->snapshot_world == arena->world && arena->snapshot_grid == arena->grid &&
           arena->snapshot_width == arena->width && arena->snapshot_height == arena->height;
}

static void sync_layout(struct Arena *arena, uint8_t *world)
{
    uint8_t *grid = *(uint8_t **)(world + 0xBB0);
    uint32_t width = *(uint32_t *)(world + 0x60);
    uint32_t height = *(uint32_t *)(world + 0x64);
    if (!width || !height || width > MAX_CELLS || height > MAX_CELLS / width)
        grid = 0;
    if (arena->world != world || arena->grid != grid || arena->width != width || arena->height != height) {
        arena->world = world;
        arena->grid = grid;
        arena->width = width;
        arena->height = height;
        arena->seed_count = 0;
        arena->refresh = 0;
    }
}

static void queue_snapshot(struct Arena *arena)
{
    if (!arena->refresh || !arena->seed_count || !arena->grid)
        return;
    for (uint32_t i = 0; i < arena->worker_count; ++i) {
        if (__atomic_load_n(&arena->jobs[i].state, __ATOMIC_ACQUIRE) == QUEUED) {
            bump(&arena->counters.busy_at_step, 1);
            return;
        }
    }
    for (uint32_t i = 0, cells = arena->width * arena->height; i < cells; ++i)
        arena->topology[i] = arena->grid[(size_t)i * CELL_STRIDE + 3] != 0;
    arena->snapshot_world = arena->world;
    arena->snapshot_grid = arena->grid;
    arena->snapshot_width = arena->width;
    arena->snapshot_height = arena->height;
    arena->refresh = 0;
    bump(&arena->counters.snapshots, 1);
    for (uint32_t i = 0; i < arena->seed_count; ++i) {
        struct Worker *job = arena->jobs + i;
        if (!__atomic_load_n(&job->online, __ATOMIC_ACQUIRE))
            continue;
        job->seed = arena->seeds[i];
        __atomic_store_n(&job->state, QUEUED, __ATOMIC_RELEASE);
        if (SetEventImport(job->event))
            bump(&arena->counters.submitted, 1);
        else {
            uint32_t pending = QUEUED;
            __atomic_compare_exchange_n(&job->state, &pending, FAILED, 0,
                                        __ATOMIC_ACQ_REL, __ATOMIC_RELAXED);
        }
    }
}

void WorldStep(void *world, float delta)
{
    uint32_t owner = GetCurrentTid();
    struct Arena *arena = __atomic_load_n(&ArenaPointer, __ATOMIC_ACQUIRE);
    if (!arena && world && GamePointer && *(void **)(GamePointer + 0x198) == world)
        arena = open_arena(owner);
    if (arena && arena->owner == owner && arena->active) {
        uint32_t previous = arena->active;
        arena->active = 2;
        StockWorldStep(world, delta);
        arena->active = previous;
        return;
    }
    if (!arena || !arena->worker_count || arena->owner != owner || !world ||
        !GamePointer || *(void **)(GamePointer + 0x198) != world) {
        StockWorldStep(world, delta);
        return;
    }
    sync_layout(arena, world);
    queue_snapshot(arena);
    arena->active = 1;
    StockWorldStep(world, delta);
    arena->active = 0;
}

static uint32_t find_seed(struct Arena *arena, uint32_t seed)
{
    uint32_t i = 0;
    while (i < arena->seed_count && arena->seeds[i] != seed)
        ++i;
    if (i == arena->seed_count && i < arena->worker_count) {
        arena->seeds[i] = seed;
        ++arena->seed_count;
        arena->refresh = 1;
    }
    return i;
}

static int use_plan(struct Arena *arena, const uint8_t *bridge)
{
    uint8_t *world = arena->world;
    if (!GamePointer || *(uint8_t **)(GamePointer + 0x198) != world ||
        !arena->grid || *(uint8_t **)(world + 0xBB0) != arena->grid ||
        *(uint32_t *)(world + 0x60) != arena->width || *(uint32_t *)(world + 0x64) != arena->height)
        return 0;
    float x = *(const float *)(bridge + 0x48);
    float y = *(const float *)(bridge + 0x4C);
    if (!(x > -1.0f && y > -1.0f && x < (float)arena->width && y < (float)arena->height))
        return 0;
    uint32_t seed = (uint32_t)((int32_t)y) * arena->width + (uint32_t)((int32_t)x);
    uint32_t i = find_seed(arena, seed);
    if (i >= arena->seed_count || !same_layout(arena))
        return 0;
    struct Worker *job = arena->jobs + i;
    if (__atomic_load_n(&job->state, __ATOMIC_ACQUIRE) != READY || job->seed != seed)
        return 0;

    volatile uint8_t *grid = arena->grid;
    for (uint32_t j = 0; j < job->count; ++j) {
        if (!grid[(size_t)job->order[j] * CELL_STRIDE + 3])
            goto topology_changed;
    }
    for (uint32_t j = 0; j < job->inactive_count; ++j) {
        if (grid[(size_t)job->inactive[j] * CELL_STRIDE + 3])
            goto topology_changed;
    }
    bump(&arena->counters.validated_cells, job->count + job->inactive_count);
    uint8_t signal = *(const int32_t *)(bridge + 0x270) > 0 ? 1 : 0xFF;
    for (uint32_t j = 0; j < job->count; ++j)
        grid[(size_t)job->order[j] * CELL_STRIDE + 7] = signal;
    bump(&arena->counters.written_cells, job->count);
    return 1;

topology_changed:
    arena->refresh = 1;
    bump(&arena->counters.rejected_topology, 1);
    return 0;
}

int TryCommit(void *bridge)
{
    struct Arena *arena = __atomic_load_n(&ArenaPointer, __ATOMIC_ACQUIRE);
    if (!arena || !bridge || arena->owner != GetCurrentTid() || arena->active != 1)
        return 0;
    bump(&arena->counters.attempts, 1);
    if (use_plan(arena, bridge)) {
        bump(&arena->counters.commits, 1);
        return 1;
    }
    bump(&arena->counters.fallbacks, 1);
    return 0;
}
