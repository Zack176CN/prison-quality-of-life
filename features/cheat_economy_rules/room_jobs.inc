/* Only the sector maintenance tick needs a grandfathered schedule. The
   deployment UI still uses the selected (or stock) cap when adding posts. */
struct ProtectedJobRoom {
    uint32_t room_uid, room_slot, posts;
};

/* EAX is the stock count. The eligible capacity clamp also marks an
   area-derived zero in bit 32 for these two maintenance callers. */
extern uint64_t NativeRoomJobs(Byte *sector);
extern Byte *NativeSectorWorkRoom(Byte *sector);

int32_t EconomyRoomJobLimit(int32_t native) {
    const Rules *s = active();
    return s && s->room_job_limit ? (int32_t)s->room_job_limit : native;
}

static bool reserve_job_floors(Rules *s, uint32_t count) {
    if (count <= s->job_floor_capacity) return true;
    if (count > MaxCellSlots) return false;
    uint32_t capacity = 16;
    while (capacity < count) capacity *= 2;
    struct ProtectedJobRoom *next = AllocateEconomy(capacity * sizeof(*next));
    if (!next) return false;
    for (uint32_t i = 0; i < capacity; ++i)
        next[i] = i < s->job_floor_capacity ? s->job_floors[i] : (struct ProtectedJobRoom){0};
    if (s->job_floors) FreeEconomy(s->job_floors);
    s->job_floors = next;
    s->job_floor_capacity = capacity;
    return true;
}

static Byte *schedule_sector(const Byte *world, uint32_t index) {
    const int32_t count = AT(int32_t,world,0x1f24);
    const Byte *used = AT(const Byte *,world,0x1f30);
    Byte *const *items = AT(Byte *const *,world,0x1f28);
    if (count <= 0 || index >= (uint32_t)count || !used || !items || !used[index]) return 0;
    Byte *sector = items[index];
    return sector && AT(uint32_t,sector,0x30) == index ? sector : 0;
}

/* Capture only rooms whose existing schedule actually exceeds the restored
   stock limit. Other sectors keep their normal response to future map edits. */
static bool remember_work_schedules(Rules *s) {
    const int32_t count = AT(int32_t,s->world,0x1f24);
    if (count < 0 || count > MaxCellSlots) return false;
    for (uint32_t i = 0; i < s->job_floor_capacity; ++i) s->job_floors[i].posts = 0;
    for (int32_t i = 0; i < count; ++i) {
        Byte *sector = schedule_sector(s->world,(uint32_t)i);
        const int32_t posts = sector ? AT(int32_t,sector,0x15c) : 0;
        if (posts < 1 || posts > 100) continue;
        const uint64_t raw = NativeRoomJobs(sector);
        if (!raw || (uint32_t)raw >= (uint32_t)posts) continue;
        Byte *room = NativeSectorWorkRoom(sector);
        if (!room) continue;
        if (!reserve_job_floors(s,(uint32_t)i + 1)) return false;
        s->job_floors[i] = (struct ProtectedJobRoom){
            AT(uint32_t,room,0x30), AT(uint32_t,room,0x34), (uint32_t)posts
        };
    }
    return true;
}

int32_t EconomyScheduledJobLimit(Byte *sector) {
    const uint64_t raw = NativeRoomJobs(sector);
    const int32_t limit = (int32_t)(uint32_t)raw;
    Rules *s = active();
    if (!s || !sector) return limit;
    const uint32_t id = AT(uint32_t,sector,0x30);
    if (!raw) {
        if (id < s->job_floor_capacity) s->job_floors[id].posts = 0;
        return 0;
    }
    const uint32_t scheduled = AT(uint32_t,sector,0x15c);
    if (scheduled > 100) return limit;
    if (s->room_job_limit) return scheduled > (uint32_t)limit ? (int32_t)scheduled : limit;
    if (id >= s->job_floor_capacity) return limit;
    struct ProtectedJobRoom *kept = &s->job_floors[id];
    if (!kept->posts) return limit;
    if (scheduled <= (uint32_t)limit) {
        kept->posts = 0;
        return limit;
    }
    Byte *room = NativeSectorWorkRoom(sector);
    if (!room || AT(uint32_t,room,0x30) != kept->room_uid ||
        AT(uint32_t,room,0x34) != kept->room_slot) {
        kept->posts = 0;
        return limit;
    }
    if (scheduled < kept->posts) kept->posts = scheduled;
    return kept->posts > (uint32_t)limit ? (int32_t)kept->posts : limit;
}

static int32_t change_room_jobs(Rules *s, const CheatRequest *r) {
    if (r->kind) return -1;
    if (r->mode == CheatRead) return s->room_job_limit ? (int32_t)s->room_job_limit : -1;
    if (r->mode == CheatDisable) {
        const uint32_t previous = s->room_job_limit;
        if (previous && Game[0x3b80]) WaitForEconomyUpdate(Game);
        s->room_job_limit = 0;
        if (previous && !remember_work_schedules(s)) {
            s->room_job_limit = previous;
            return -1;
        }
        return 1;
    }
    if ((r->mode != CheatApply && r->mode != CheatEnable) || r->amount < 1 || r->amount > 100) return -1;
    s->room_job_limit = r->amount;
    return 1;
}

static void job_floor_key(char key[12], uint32_t row, char field) {
    cell_key(key,row,field);
    key[1] = 'J';
}

static void save_room_jobs(const Rules *s, void *root) {
    QolSaveInt(root,"QWorkRoomLimit",s ? s->room_job_limit : 0);
    int32_t rows = 0;
    if (s && !s->room_job_limit) for (uint32_t i = 0; i < s->job_floor_capacity; ++i) {
        const struct ProtectedJobRoom *kept = &s->job_floors[i];
        if (!kept->posts) continue;
        char key[12];
        job_floor_key(key,rows,'S'); QolSaveInt(root,key,(int32_t)i);
        job_floor_key(key,rows,'U'); QolSaveInt(root,key,(int32_t)kept->room_uid);
        job_floor_key(key,rows,'R'); QolSaveInt(root,key,(int32_t)kept->room_slot);
        job_floor_key(key,rows,'N'); QolSaveInt(root,key,(int32_t)kept->posts);
        ++rows;
    }
    QolSaveInt(root,"QWorkPostRows",rows);
}

static void load_room_jobs(Rules *s,void *root) {
    const int32_t limit = QolLoadInt(root,"QWorkRoomLimit",0);
    s->room_job_limit = limit > 0 && limit <= 100 ? (uint32_t)limit : 0;
    const int32_t rows = QolLoadInt(root,"QWorkPostRows",0);
    if (s->room_job_limit || rows < 1 || rows > MaxCellSlots) return;
    for (int32_t i = 0; i < rows; ++i) {
        char key[12];
        job_floor_key(key,i,'S'); const int32_t id = QolLoadInt(root,key,-1);
        job_floor_key(key,i,'U'); const int32_t uid = QolLoadInt(root,key,-1);
        job_floor_key(key,i,'R'); const int32_t slot = QolLoadInt(root,key,-1);
        job_floor_key(key,i,'N'); const int32_t posts = QolLoadInt(root,key,0);
        if (id < 0 || id >= MaxCellSlots || uid == -1 || slot < 0 || slot >= MaxCellSlots ||
            posts < 1 || posts > 100) continue;
        if (!reserve_job_floors(s,(uint32_t)id+1)) return;
        s->job_floors[id] = (struct ProtectedJobRoom){(uint32_t)uid,(uint32_t)slot,(uint32_t)posts};
    }
}
