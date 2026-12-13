/* Native terrain edits maintain the map's material counts, visuals and pathing. */
extern void NativeChangeTerrain(void *terrain, int32_t x, int32_t y, int32_t material, int32_t variant, bool update);

bool CheatBlockWildTree(int32_t x, int32_t y) {
    if (!(CheatRegionFlags & 2) || !clean_active(farm_world())) return false;
    const MapRegions *areas = &CheatCleanRules->sources[TreeRegions];
    for (unsigned i = 0; i < areas->count; ++i) {
        const Rectangle r = areas->regions[i];
        if (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom) return true;
    }
    return false;
}

static bool natural_material(unsigned material) {
    return material == 8 || material == 9 || (material >= 11 && material <= 15) ||
           material == 28 || material == 29 || material == 56;
}

static bool empty_ground(const Byte *tile) {
    if (valid_handle(GET(uint64_t, tile, 0x50)) || tile[0x30]) return false;
    const int32_t count = GET(int32_t, tile, 0x5c);
    const Byte *present = GET(const Byte *, tile, 0x68);
    if (count < 0 || count > GET(int32_t, tile, 0x58) || (count && !present)) return false;
    for (int32_t i = 0; i < count; ++i)
        if (present[i]) return false;
    return true;
}

static int32_t set_natural_ground(const CheatRequest *r) {
    if (r->kind > 3) return -1;
    if (r->mode == 6) return 1;
    /* Optional read-only breakdown. No additional scans during drawing. */
    if (r->mode == CheatRead && r->amount<UINT32_MAX-3u) return 0;
    if (r->mode != CheatRead && r->mode != CheatPreview && r->mode != CheatApply) return -1;
    Byte *world = current_world();
    Rectangle area;
    if (!world || !clean_bounds(world, r, &area) || !GET(Byte *, world, 0x48f0)) return -1;
    const int32_t width = GET(int32_t, world, 0x60), height = GET(int32_t, world, 0x64);
    const unsigned target = r->kind == 0 ? 28 : r->kind == 1 ? 11 : r->kind == 2 ? 29 : 56;
    Byte *grid = GET(Byte *, world, 0x48e8);
    if (!grid || width<=0 || height<=0) return -1;
    if(r->mode==CheatRead && r->amount==UINT32_MAX) {
        const int32_t rows=area.bottom-area.top+1, columns=area.right-area.left+1;
        const int32_t outside_y=(area.top==0)+(area.bottom==height-1 && height>1);
        const int32_t outside_x=(area.left==0)+(area.right==width-1 && width>1);
        return outside_y*columns + (rows-outside_y)*outside_x;
    }
    int32_t changed = 0, skipped[4]={0};
    for (int32_t y = area.top; y <= area.bottom; ++y) {
        if (y == 0 || y == height - 1) { skipped[0]+=area.right-area.left+1; continue; }
        for (int32_t x = area.left; x <= area.right; ++x) {
            if (x == 0 || x == width - 1) { ++skipped[0]; continue; }
            Byte *tile = grid + ((size_t)y * width + x) * 0xe0;
            const unsigned before = GET(uint32_t, tile, 0x18);
            if (before == target) { ++skipped[1]; continue; }
            if (r->mode==CheatRead && r->amount==UINT32_MAX-1u) continue;
            if (!natural_material(before)) { ++skipped[2]; continue; }
            if (r->mode==CheatRead && r->amount==UINT32_MAX-2u) continue;
            if (!empty_ground(tile)) { ++skipped[3]; continue; }
            if (r->mode == CheatApply) {
                NativeChangeTerrain(world + 0xe4, x, y, (int32_t)target, 0, true);
                if (GET(uint32_t, tile, 0x18) != target) continue;
            }
            ++changed;
        }
    }
    return r->mode==CheatRead ? skipped[UINT32_MAX-r->amount] : changed;
}

enum { OrdinaryTree=55, Bush=54, TreeStump=0x12e, FallenTree=0x200, FallenTreeBig=0x201,
       SelectTree=1, SelectBush=2, SelectStump=4, SelectFallen=8 };

static unsigned surface_obstacle(unsigned type) {
    switch (type) {
        case OrdinaryTree: return SelectTree;
        case Bush: return SelectBush;
        case TreeStump: return SelectStump;
        case FallenTree: case FallenTreeBig: return SelectFallen;
        default: return 0;
    }
}

static int32_t remove_surface_obstacles(const CheatRequest *r) {
    if (r->kind > 1) return -1;
    if (r->mode == 6) return 1;
    if (r->mode == CheatRead) return 0;
    if (r->mode != CheatPreview && r->mode != CheatApply) return -1;
    const uint32_t selected=r->kind ? r->flags : SelectTree|SelectBush;
    if (!selected || selected>(SelectTree|SelectBush|SelectStump|SelectFallen)) return -1;
    Byte *world = current_world();
    Rectangle area;
    if (!world || !clean_bounds(world, r, &area)) return -1;
    const int32_t count = GET(int32_t, world, 0x44b4);
    if (count < 0 || count > 0x400000) return -1;
    int32_t changed = 0;
    for (int32_t i = 0; i < count; ++i) {
        Byte *const *objects = GET(Byte **, world, 0x44b8);
        const Byte *present = GET(const Byte *, world, 0x44c0);
        if (!objects || !present || i >= GET(int32_t, world, 0x44b4)) break;
        const Byte *object = present[i] ? objects[i] : NULL;
        if (!usable(object) || !in_rectangle(object, area)) continue;
        const unsigned type = GET(uint32_t, object, 0x40);
        const uint64_t handle = GET(uint64_t, object, 0x38);
        const unsigned category=surface_obstacle(type);
        if (!(category&selected) || (category<=SelectBush && !object[0x1e8]) ||
            GET(uint64_t,object,0x98)!=UINT64_MAX) continue;
        const Jobs *jobs=IndexObjectJobs(world+0x1d8,(uint32_t)handle);
        if (jobs && jobs->count>0) continue;
        if (!valid_handle(handle) || (uint32_t)(handle >> 32) != (uint32_t)i) continue;
        if (r->mode == CheatApply) {
            RemoveSupplyCrate(world, &handle);
            if (ResolveObject(world, &handle)) continue;
        }
        ++changed;
    }
    return changed;
}
