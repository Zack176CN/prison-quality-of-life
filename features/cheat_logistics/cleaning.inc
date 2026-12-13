/* The native floor-cleaning work item restores Cell::Con and refreshes that tile.
   A fire uses the same field for damage, so leave burning and burnt cells alone. */
extern bool NativeSolidMaterial(uint32_t material);
extern void NotifyCleanTile(Byte *world, int32_t x, int32_t y, bool neighbors, bool structure, bool utilities);
enum { MaximumMapTiles = 4096u * 4096u };
typedef enum { FloorRegions, TreeRegions, HarvestRegions, RegionTypes } RegionType;
typedef struct {
    Rectangle *regions;
    uint32_t count, capacity;
} MapRegions;
typedef struct {
    const Byte *world, *grid;
    MapRegions sources[RegionTypes], scratch;
} CleanRules;
extern CleanRules *CheatCleanRules;
/* The next three bytes after this word store independent gang strengths. */
extern uint32_t CheatRegionFlags;
extern void *AllocateCleanRules(size_t size);
extern void FreeRegionBuffer(void *buffer);

static CleanRules *region_state(void) {
    if (!CheatCleanRules) {
        CleanRules *rules = AllocateCleanRules(sizeof(*rules));
        if (!rules) return NULL;
        rules->world = rules->grid = NULL;
        for (unsigned i = 0; i < RegionTypes; ++i) rules->sources[i] = (MapRegions){0};
        rules->scratch = (MapRegions){0};
        CheatCleanRules = rules;
    }
    return CheatCleanRules;
}

static bool reserve_regions(MapRegions *list, uint32_t needed) {
    if (needed <= list->capacity) return true;
    if (needed > MaximumMapTiles) return false;
    uint32_t capacity = list->capacity ? list->capacity * 2 : 8;
    if (capacity < needed) capacity = needed;
    if (capacity > MaximumMapTiles) capacity = MaximumMapTiles;
    Rectangle *buffer = AllocateCleanRules((size_t)capacity * sizeof(*buffer));
    if (!buffer) return false;
    for (unsigned i = 0; i < list->count; ++i) buffer[i] = list->regions[i];
    if (list->regions) FreeRegionBuffer(list->regions);
    list->regions = buffer;
    list->capacity = capacity;
    return true;
}

static unsigned region_flags(const CleanRules *rules) {
    unsigned flags=0;
    for (unsigned i=0;i<RegionTypes;++i) if (rules->sources[i].count) flags |= 1u << i;
    return flags;
}

static bool floor_job_material(const Byte *tile) {
    const uint32_t material = GET(uint32_t, tile, 0x18);
    if (material == 8 && !valid_handle(GET(uint64_t, tile, 0x50))) return false;
    return material != 0x1d && material != 0x31 && material != 0x32 &&
           material - 0x35u > 4 && material - 0x8eu > 4 && !NativeSolidMaterial(material);
}

static bool floor_without_fire(Byte *world, const Byte *tile) {
    const int32_t count = GET(int32_t, tile, 0x5c);
    const uint64_t *handles = GET(const uint64_t *, tile, 0x60);
    const Byte *present = GET(const Byte *, tile, 0x68);
    if (count < 0 || count > GET(int32_t, tile, 0x58) || (count && (!handles || !present))) return false;
    for (int32_t i = 0; i < count; ++i) {
        if (!present[i]) continue;
        const Byte *object = ResolveObject(world, &handles[i]);
        if (object && GET(uint32_t, object, 0x40) == 0xa0) return false;
    }
    return true;
}

static bool clean_bounds(const Byte *world, const CheatRequest *r, Rectangle *area) {
    if (r->left == -1 && r->top == -1 && r->right == -1 && r->bottom == -1) {
        *area = (Rectangle){0, 0, GET(int32_t, world, 0x60) - 1, GET(int32_t, world, 0x64) - 1};
        return true;
    }
    *area = bounds(r);
    return selected_area(world, r);
}

static bool clean_active(const Byte *world) {
    return world && CheatRegionFlags && CheatCleanRules && CheatCleanRules->world == world &&
           CheatCleanRules->grid == GET(const Byte *, world, 0x48e8);
}

/* Called after ordinary dirt, water and droppings update the condition. Fire, building
   damage, and terrain replacement retain their own updates and thresholds. */
void CheatMaintainCleanFloor(Byte *tile) {
    const Byte *world = farm_world();
    if (!(CheatRegionFlags & 1) || !clean_active(world)) return;
    const uintptr_t grid = (uintptr_t)CheatCleanRules->grid, at = (uintptr_t)tile;
    const int32_t width = GET(int32_t, world, 0x60), height = GET(int32_t, world, 0x64);
    if (width <= 2 || height <= 2 || width > 4096 || height > 4096 || at < grid ||
        at - grid >= (size_t)width * height * 0xe0 || (at - grid) % 0xe0) return;
    const uint32_t slot = (uint32_t)((at-grid)/0xe0);
    const int32_t x = (int32_t)(slot % width), y = (int32_t)(slot / width);
    if (x == 0 || y == 0 || x == width-1 || y == height-1) return;
    const float condition = GET(float, tile, 0x28);
    if (!(condition >= 0 && condition < 100)) return;
    for (unsigned i = 0; i < CheatCleanRules->sources[FloorRegions].count; ++i) {
        Rectangle r = CheatCleanRules->sources[FloorRegions].regions[i];
        if (x < r.left || x > r.right || y < r.top || y > r.bottom) continue;
        if (floor_job_material(tile) && floor_without_fire((Byte *)world, tile)) WRITE(float, tile, 0x28) = 100;
        return;
    }
}

static int32_t clean_floors_now(const CheatRequest *r) {
    if (r->kind) return -1;
    if (r->mode == 6) return 1;
    if (r->mode == CheatRead) return 0;
    if (r->mode != CheatApply && r->mode != CheatPreview) return -1;
    Byte *world = current_world();
    if (!world || !GET(Byte *, world, 0x48f0)) return -1;
    const int32_t width = GET(int32_t, world, 0x60), height = GET(int32_t, world, 0x64);
    Rectangle area;
    if (!clean_bounds(world, r, &area)) return -1;
    Byte *grid = GET(Byte *, world, 0x48e8);
    int32_t changed = 0;
    for (int32_t y = area.top; y <= area.bottom; ++y) {
        if (y == 0 || y == height - 1) continue;
        for (int32_t x = area.left; x <= area.right; ++x) {
            if (x == 0 || x == width - 1) continue;
            Byte *tile = grid + ((size_t)y * width + x) * 0xe0;
            const float condition = GET(float, tile, 0x28);
            if (!(condition >= 0 && condition < 100) || !floor_job_material(tile) ||
                !floor_without_fire(world, tile)) continue;
            ++changed;
            if (r->mode == CheatApply) {
                WRITE(float, tile, 0x28) = 100.0f;
                NotifyCleanTile(world, x, y, false, false, false);
            }
        }
    }
    return changed;
}

/* Ground cargo in storage/exports/waste collection remains on its existing
   collection route. Organic waste and food scraps can be compost inputs. */
static int32_t clear_ground_waste(const CheatRequest *r) {
    int32_t changed=clean_floors_now(r);
    if (changed<0 || (r->mode!=CheatApply && r->mode!=CheatPreview)) return changed;
    Byte *world=current_world();
    Rectangle area;
    if (!world || !clean_bounds(world,r,&area)) return -1;
    const int limit=GET(int32_t,world,0x44b4);
    if (limit<0 || limit>0x400000) return changed;
    for (int slot=0;slot<limit && slot<GET(int32_t,world,0x44b4);++slot) {
        Byte *const *objects=GET(Byte **,world,0x44b8);
        const Byte *present=GET(Byte *,world,0x44c0);
        if (!objects || !present) break;
        const Byte *object=present[slot] ? objects[slot] : NULL;
        if (!usable(object)) continue;
        const unsigned kind=GET(uint32_t,object,0x40);
        if ((kind!=Garbage && kind!=0x1f0) || GET(uint64_t,object,0x98)!=UINT64_MAX ||
            object[0x6e] || !in_rectangle(object,area)) continue;
        const uint64_t handle=GET(uint64_t,object,0x38);
        if (!valid_handle(handle) || (unsigned)(handle >> 32)!=(unsigned)slot) continue;
        const Jobs *jobs=IndexObjectJobs(world+0x1d8,(uint32_t)handle);
        if (jobs && jobs->count>0) continue;
        if (kind==Garbage) {
            const Byte *room=FindRoomAtTile(world,(int)GET(float,object,0x48),(int)GET(float,object,0x4c));
            const unsigned room_type=room ? GET(uint32_t,room,0x38) : 0;
            if (room_type==GarbageRoom || room_type==Exports || room_type==Deliveries || room_type==0x0b) continue;
        }
        if (r->mode==CheatApply) {
            RemoveSupplyCrate(world,&handle);
            if (ResolveObject(world,&handle)) continue;
        }
        ++changed;
    }
    return changed;
}

static bool clean_intersection(Rectangle a, Rectangle b, Rectangle *hit) {
    *hit=(Rectangle){a.left>b.left?a.left:b.left,a.top>b.top?a.top:b.top,
                     a.right<b.right?a.right:b.right,a.bottom<b.bottom?a.bottom:b.bottom};
    return hit->left<=hit->right && hit->top<=hit->bottom;
}

static bool append_clean(MapRegions *out,Rectangle r) {
    if (r.left>r.right || r.top>r.bottom) return true;
    if (!reserve_regions(out,out->count+1)) return false;
    out->regions[out->count++]=r;
    return true;
}

static int32_t set_map_regions(const CheatRequest *r, RegionType type) {
    if (r->kind) return -1;
    if (r->mode==6) return 1;
    Byte *world=current_world();
    Rectangle area, hit;
    if (!world || !clean_bounds(world,r,&area)) return -1;
    const int32_t tiles=(area.right-area.left+1)*(area.bottom-area.top+1);
    if (r->mode==CheatPreview) {
        if (type!=FloorRegions) return tiles;
        /* Clean tiles can become dirty later. Include every interior tile that
           the persistent rule will cover, even if it needs no immediate work. */
        Rectangle interior={1,1,GET(int32_t,world,0x60)-2,GET(int32_t,world,0x64)-2};
        return clean_intersection(area,interior,&hit) ? (hit.right-hit.left+1)*(hit.bottom-hit.top+1) : 0;
    }
    const bool active=clean_active(world);
    MapRegions *regions=active ? &CheatCleanRules->sources[type] : NULL;
    const unsigned old=regions ? regions->count : 0;
    if (r->mode==CheatRead) {
        for (unsigned i=0;i<old;++i) if(clean_intersection(regions->regions[i],area,&hit)) return 1;
        return 0;
    }
    const bool remove=r->mode==CheatDisable || (r->mode==CheatApply && !r->amount);
    if (!remove && r->mode!=CheatEnable && r->mode!=CheatApply) return -1;
    if (!remove && r->amount>1) return -1;
    if (type == FloorRegions && !remove && !GET(Byte *,world,0x48f0)) return -1;
    if (remove && !old) return 0;
    CleanRules *rules=region_state();
    if (!rules) return -1;
    MapRegions *next=&rules->scratch;
    next->count=0;
    bool covered=false;
    for (unsigned i=0;i<old;++i) {
        Rectangle prior=regions->regions[i];
        if (!clean_intersection(prior,area,&hit)) {
            if (!append_clean(next,prior)) return -1;
        } else if (remove) {
            if (!append_clean(next,(Rectangle){prior.left,prior.top,prior.right,hit.top-1}) ||
                !append_clean(next,(Rectangle){prior.left,hit.bottom+1,prior.right,prior.bottom}) ||
                !append_clean(next,(Rectangle){prior.left,hit.top,hit.left-1,hit.bottom}) ||
                !append_clean(next,(Rectangle){hit.right+1,hit.top,prior.right,hit.bottom})) return -1;
        } else if (!equal_area(hit,prior) || equal_area(hit,area)) {
            if (!append_clean(next,prior)) return -1;
            covered |= equal_area(hit,area);
        }
    }
    if (!remove && !covered && !append_clean(next,area)) return -1;
    if (!active) for (unsigned i=0;i<RegionTypes;++i) rules->sources[i].count=0;
    rules->world=world;
    rules->grid=GET(const Byte *,world,0x48e8);
    regions=&rules->sources[type];
    MapRegions previous=*regions;
    *regions=*next;
    *next=previous;
    next->count=0;
    CheatRegionFlags=region_flags(CheatCleanRules);
    if (type != FloorRegions) return remove ? 1 : tiles;
    if (!remove) {
        CheatRequest clean=*r;
        clean.mode=CheatApply;
        return clean_floors_now(&clean);
    }
    return 1;
}
