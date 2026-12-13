/* Receive the existing product only after World has assigned its normal handle. */
enum { StorageShelf = 0x191, StorageRoom = 0x0b, PantryRoom = 0x30 };
typedef struct { Byte **items; int32_t capacity, count; } ShelfList;
extern uintptr_t RegisterHarvestProduce(Byte *world, Byte *produce, int32_t slot);
extern int32_t FindHarvestShelfSlot(Byte *, uint32_t, uint32_t, uint32_t, uint32_t, int32_t);

static void store_on_nearest_shelf(Byte *world, Byte *produce) {
    const Byte *shelf_definition = definition(StorageShelf);
    const ShelfList *types = GET(const ShelfList *, world, 0x4568);
    if (!shelf_definition || !types) return;
    const int32_t slots = GET(int32_t, shelf_definition, 0x7c);
    const ShelfList list = types[StorageShelf];
    if (slots <= 0 || slots > MaximumShedSlots || !list.items || list.count <= 0 || list.count > list.capacity ||
        list.count > GET(int32_t, world, 0x44b4)) return;
    const uint64_t product_handle = GET(uint64_t, produce, 0x38);
    if (!valid_handle(product_handle) || ResolveObject(world, &product_handle) != produce || produce[0x6e]) return;
    const Jobs *jobs = IndexObjectJobs(world + 0x1d8, (uint32_t)product_handle);
    if (jobs && jobs->count) return;
    Byte *best = NULL;
    int32_t best_slot = -1;
    float nearest = 0;
    for (int32_t i = 0; i < list.count; ++i) {
        Byte *shelf = list.items[i];
        if (!usable(shelf) || GET(uint32_t, shelf, 0x40) != StorageShelf || !shelf[0x1e8] || shelf[0x6e] ||
            GET(uint32_t, shelf, 0xa8) || !(GET(float, shelf, 0x68) <= 0.9f)) continue;
        const float x = GET(float, shelf, 0x48), y = GET(float, shelf, 0x4c);
        if (!(x >= 0 && x < GET(int32_t, world, 0x60) && y >= 0 && y < GET(int32_t, world, 0x64))) continue;
        const float dx = x - GET(float, produce, 0x48), dy = y - GET(float, produce, 0x4c);
        const float distance = dx*dx + dy*dy;
        if (best && distance >= nearest) continue;
        const uint64_t shelf_handle = GET(uint64_t, shelf, 0x38);
        if (!valid_handle(shelf_handle) || ResolveObject(world, &shelf_handle) != shelf) continue;
        const Byte *room = FindRoomAtTile(world, (int32_t)x, (int32_t)y);
        if (!room || room[0xc2]) continue;
        const uint32_t room_type = GET(uint32_t, room, 0x38);
        if (room_type != StorageRoom && room_type != PantryRoom) continue;
        /* The stock StorageShelf intake always prefers its first empty slot,
           even when supplied another index. Check that very slot for reservations. */
        const uint64_t *contents = (const uint64_t *)(shelf + 0xd8);
        int32_t first = 0;
        while (first < slots && valid_handle(contents[first])) ++first;
        if (first == slots || FindHarvestShelfSlot(shelf, GET(uint32_t, produce, 0x40),
            GET(uint32_t, produce, 0x44), 1, first, first) != first) continue;
        best = shelf;
        best_slot = first;
        nearest = distance;
    }
    if (best) PutShedStack(best, &product_handle, best_slot);
}

static bool harvest_source_selected(const Byte *world, const Byte *plant) {
    if (!(CheatRegionFlags & (1u << HarvestRegions)) || !plant || !clean_active(world)) return false;
    const uint32_t kind=GET(uint32_t,plant,0x40);
    if (kind - 0x175u > 3 && kind - 0x17au > 6) return false;
    const MapRegions *areas=&CheatCleanRules->sources[HarvestRegions];
    for (unsigned i=0;i<areas->count;++i) if (in_rectangle(plant,areas->regions[i])) return true;
    return false;
}

uintptr_t CheatStoreHarvest(Byte *world, Byte *produce, int32_t slot, const Byte *plant) {
    const bool store=harvest_source_selected(world,plant);
    uintptr_t result = RegisterHarvestProduce(world, produce, slot);
    if (store && farm_world() == world && clean_active(world)) store_on_nearest_shelf(world, produce);
    return result;
}
