/* Reuse the crop's native perennial lifecycle and the gatherer's own scan. */
enum { RepeatHarvest = 125, RepeatFruit = 126, DryCropGrowth = 127, CollectorRange = 128, CollectorNoCooldown = 129,
       FarmUtilities = 130, StoreProduce = 131, FruitFlag = 1, WaterFlag = 4, FirstPowerModel = 1u << 10, AllPowerModels = 15u << 10,
       RailNoCooldown = 1u << 14, SprinklerNoCooldown = 1u << 15, RailRangeShift = 16, RailRangeMask = 15u << RailRangeShift,
       DryVegetables = 0x100, DryFieldCrops = 0x200, EmptyScanSlots = 3 };
typedef struct { uint64_t handle; uint32_t minute, generation; } EmptyScan;
typedef struct {
    const Byte *world, *grid;
    float scythe_radius_delta, scythe_width_delta;
    uint32_t regrow, range[4], immediate[3], generation, options;
    EmptyScan empty[EmptyScanSlots];
} FarmRules;
_Static_assert(sizeof(FarmRules) == 112 && offsetof(FarmRules, scythe_radius_delta) == 16, "farm rule state layout");
_Static_assert(offsetof(FarmRules, options) == 60, "sprinkler water rule layout");
extern FarmRules CheatFarmSettings;
extern int8_t CheatGangStrength[3];

static bool active_farm(const Byte *world) {
    return world && world == CheatFarmSettings.world && CheatFarmSettings.grid &&
           CheatFarmSettings.grid == GET(const Byte *, world, 0x48e8);
}

static const Byte *farm_world(void) {
    return Game && !Game[0xe4f] ? GET(const Byte *, Game, 0x198) : NULL;
}

static void reset_farm(const Byte *world, const Byte *grid) {
    FarmRules *s = &CheatFarmSettings;
    s->world = world;
    s->grid = grid;
    s->scythe_radius_delta = s->scythe_width_delta = 0;
    s->regrow = s->options = 0;
    for (unsigned i = 0; i < 3; ++i) CheatGangStrength[i] = 0;
    for (unsigned i = 0; i < 4; ++i) s->range[i] = CheatRateUnit;
    for (unsigned i = 0; i < 3; ++i) s->immediate[i] = 0;
    ++s->generation;
}

static void bind_scythe_radius(void) {
    FarmRules *s = &CheatFarmSettings;
    s->scythe_radius_delta = 2.0f * (float)(s->range[3] / CheatRateUnit - 1);
    s->scythe_width_delta = 2.0f * s->scythe_radius_delta;
}

static int32_t CheatFarmRule(const CheatRequest *r) {
    if ((r->id == RepeatFruit && r->kind != 0) ||
        (r->id == CollectorRange && r->kind >= 5) || (r->id == CollectorNoCooldown && r->kind >= 5) ||
        ((r->id == RepeatHarvest || r->id == DryCropGrowth) && r->kind > 1) || (r->id == FarmUtilities && r->kind > 4) || (r->id != RepeatHarvest && r->id != RepeatFruit && r->id != DryCropGrowth &&
         r->id != CollectorRange && r->id != CollectorNoCooldown && r->id != FarmUtilities)) return -1;
    if (r->mode == 6) return 1;
    Byte *world = current_world();
    if (!world) return -1;
    FarmRules *s = &CheatFarmSettings;
    const uint32_t normal = r->id == CollectorRange ? CheatRateUnit : 0;
    if (r->id == CollectorRange && r->kind == 4) {
        if (r->mode == CheatRead)
            return active_farm(world) ? (int32_t)((((s->options & RailRangeMask) >> RailRangeShift) + 1) * CheatRateUnit) : CheatRateUnit;
        if (r->mode != CheatApply && r->mode != CheatEnable && r->mode != CheatDisable) return -1;
        const uint32_t rate = r->mode == CheatDisable ? CheatRateUnit : r->amount;
        if (!cheat_valid_rate(rate)) return -1;
        if (!active_farm(world)) reset_farm(world,GET(const Byte *,world,0x48e8));
        s->options=(s->options & ~RailRangeMask) | ((rate / CheatRateUnit - 1) << RailRangeShift);
        ++s->generation;
        return 1;
    }
    const unsigned bit=(r->id == CollectorNoCooldown && r->kind >= 3) ? (RailNoCooldown << (r->kind-3)) : r->id == RepeatHarvest ? 1u << r->kind : r->id == RepeatFruit ? FruitFlag :
                       r->id == FarmUtilities ? (r->kind == 1 ? WaterFlag : FirstPowerModel << (r->kind ? r->kind - 1 : 0)) : r->id == DryCropGrowth ? (DryVegetables << r->kind) : 0;
    uint32_t *field = r->id == RepeatHarvest ? &s->regrow : bit ? &s->options :
                      r->id == CollectorRange ? &s->range[r->kind] : &s->immediate[r->kind];
    if (r->mode == CheatRead) return active_farm(world) ? (bit ? (*field & bit) == bit : (int32_t)*field) : (int32_t)normal;
    if (r->mode != CheatApply && r->mode != CheatEnable && r->mode != CheatDisable) return -1;
    uint32_t value = r->mode == CheatDisable ? normal : r->amount;
    if (r->id == CollectorRange ? !cheat_valid_rate(value) : value > 1) return -1;
    if (!active_farm(world)) reset_farm(world, GET(const Byte *, world, 0x48e8));
    if (bit) *field = value ? *field | bit : *field & ~bit;
    else *field = value;
    if (r->id == CollectorRange && r->kind == 3) bind_scythe_radius();
    ++s->generation;
    return 1;
}

static unsigned annual_crop_group(const Byte *crop) {
    const unsigned kind = GET(uint32_t,crop,0x40);
    if (kind-0x175u <= 3) return 1;
    return kind-0x17eu <= 2 ? 2 : 0;
}

/* The native fertilizer and growth calculations follow the dry-soil check. */
bool CheatGrowDryCrop(const Byte *crop) {
    return crop && active_farm(farm_world()) &&
           (CheatFarmSettings.options & (DryVegetables * annual_crop_group(crop))) != 0;
}

bool CheatRegrowsAfterHarvest(const Byte *crop) {
    return CheatFarmSettings.regrow && active_farm(farm_world()) && crop && crop[0x1e8] &&
           !crop[0x6c] && !crop[0x70] && (CheatFarmSettings.regrow & annual_crop_group(crop));
}

/* Finishing a harvest always runs before the stock stage update. Give the
   fruit tree a new mature transition so its usual work reservation still runs. */
void CheatResetPerennial(Byte *crop) {
    const float *growth = GET(const float *, crop, 0x268);
    float next = growth[0];
    if ((CheatFarmSettings.options & FruitFlag) && active_farm(farm_world()) && usable(crop) && crop[0x1e8] &&
        GET(uint32_t, crop, 0x40) - 0x17au <= 3 && growth[1] > 0) {
        next += growth[1];
        WRITE(uint32_t, crop, 0x270) = 3;
    }
    WRITE(float, crop, 0x244) = next;
}

extern void NativeElectricalDeviceUpdate(Byte *device, float dt);
extern bool NativeFarmDeviceStored(const Byte *device);

void CheatUpdateFarmPower(Byte *device, float dt) {
    NativeElectricalDeviceUpdate(device, dt);
    if (device[0x239] || !(CheatFarmSettings.options & AllPowerModels) || !active_farm(farm_world()) ||
        !farm_device(device) || NativeFarmDeviceStored(device)) return;
    const unsigned kind = GET(uint32_t, device, 0x40);
    const unsigned model = kind == Scythe ? 2 : kind == Harvester ? 3 : kind - BasicCollector;
    if (model < 4 && (CheatFarmSettings.options & (FirstPowerModel << model))) device[0x239] = 1;
}

float CheatFarmDeviceRadius(uint32_t kind) {
    const unsigned field = kind == BasicCollector ? 0 : kind == Sprinkler ? 2 : kind == Scythe ? 3 : 1;
    const float base = kind == BasicCollector ? 2.5f : field >= 2 ? 2.0f : 5.0f;
    if (!active_farm(farm_world())) return base;
    return base * (float)(CheatFarmSettings.range[field] / CheatRateUnit);
}

/* NativeScanCollector passes each storable object to callback->vtable[2].
   The same native scan performs the active priority, range and slot checks. */
typedef struct WorkProbe WorkProbe;
typedef void (*VisitCrop)(WorkProbe *, Byte *const *);
struct WorkProbe { VisitCrop *methods; bool found; };
typedef struct { void *unused[7]; WorkProbe *callback; } ScanVisitor;
extern void NativeScanCollector(const Byte *device, const ScanVisitor *visitor);
typedef struct { uint64_t *items; int32_t capacity, count; } FarmHandles;
extern void NearbyFarmObjects(Byte *world, int32_t x, int32_t y, float radius,
                              FarmHandles *found, int32_t type, bool duplicates);
extern void FreeFarmObjects(void *storage);

static void found_collectible(WorkProbe *probe, Byte *const *crop) {
    if (crop && *crop) probe->found = true;
}

static bool collector_has_work(const Byte *device) {
    VisitCrop methods[3];
    methods[2] = found_collectible;
    WorkProbe probe = {methods, false};
    ScanVisitor visitor;
    visitor.callback = &probe;
    NativeScanCollector(device, &visitor);
    return probe.found;
}

static bool scythe_has_work(Byte *world, int32_t x, int32_t y) {
    FarmHandles nearby = {0};
    NearbyFarmObjects(world, x, y, CheatFarmDeviceRadius(Scythe), &nearby, -1, true);
    bool ready = false;
    for (int32_t i = 0; nearby.items && i < nearby.count && i < nearby.capacity && !ready; ++i) {
        const Byte *plant = ResolveObject(world, &nearby.items[i]);
        if (!usable(plant)) continue;
        const uint32_t kind = GET(uint32_t, plant, 0x40);
        if ((kind - 0x175u > 3 && kind - 0x17eu > 2) || !plant[0x1e8] || GET(int32_t, plant, 0x278) > 0) continue;
        const float *growth = GET(const float *, plant, 0x268);
        ready = growth && GET(float, plant, 0x244) >= growth[0] + growth[1];
    }
    if (nearby.items) FreeFarmObjects(nearby.items);
    return ready;
}

/* Native rail coverage tests the device's actual route.  The object type index
   limits a no-work probe to edible plants without a per-frame whole-world walk. */
extern const Byte NativeRailInterface;
extern bool NativeRailCoverage(const Byte *,float,float,float,float);
typedef struct { Byte **items; int32_t capacity,count; } FarmTypeList;

/* Ask the stock route solver about the nearest physical lane as well as the
   crop's own lane. This keeps the same route length and collision checks when
   only the extended cutter edge reaches the crop. */
static bool rail_covers_work(const Byte *device,float left,float top,float width,float height) {
    const Byte *mover=device+0x250;
    if (NativeRailCoverage(mover,left,top,width,height)) return true;
    const int increase=(CheatFarmSettings.options & RailRangeMask) >> RailRangeShift;
    const Byte *def=definition(Harvester);
    const int base=def ? GET(int32_t,def,0x40) : 0;
    if (!increase || base<=0 || base>4096) return false;
    const int extra=base*increase,before=(base+extra)/2-base/2;
    const float dy=GET(float,device,0x58);
    const bool along_x=dy>=1.0e-6f || dy<=-1.0e-6f;
    /* Clamp the crop rectangle's perpendicular coordinate to the original
       blade's edge. An obstacle is then tested down the actual machine lane. */
    const float low=GET(float,device,along_x ? 0x268 : 0x26c);
    const float pos=along_x ? left : top, size=along_x ? width : height;
    const float required=pos+size<=low ? low-(pos+size)+1 : pos>=low+base ? low+base-pos-1 : 0;
    if (required==0 || required>before || -required>extra-before) return false;
    return NativeRailCoverage(mover,along_x ? left+required : left,along_x ? top : top+required,width,height);
}

static bool rail_has_work(Byte *world,const Byte *device) {
    const FarmTypeList *types=GET(const FarmTypeList *,world,0x4568);
    if (!types || ObjectDefinitionCount<=0x180) return false;
    /* AutoHarvester's second RTTI vtable is its route-coverage interface. */
    const Byte *mover=device+0x250;
    if (GET(const Byte *,mover,0)!=&NativeRailInterface) return false;
    const uint64_t room_a=GET(uint64_t,device,0x270),room_b=GET(uint64_t,device,0x278);
    for (unsigned kind=0x175;kind<=0x180;++kind) {
        if (kind==Shed) continue;
        const FarmTypeList list=types[kind];
        if (!list.items || list.count<0 || list.count>list.capacity || list.count>GET(int32_t,world,0x44b4)) continue;
        for (int i=0;i<list.count;++i) {
            const Byte *plant=list.items[i];
            if (!usable(plant) || GET(uint32_t,plant,0x40)!=kind || !plant[0x1e8] || plant[0x275] ||
                GET(int32_t,plant,0x278)>0) continue;
            const float *growth=GET(const float *,plant,0x268);
            const float x=GET(float,plant,0x48),y=GET(float,plant,0x4c);
            if (!growth || !(GET(float,plant,0x244)>=growth[0]+growth[1]) ||
                !(x>=0 && y>=0 && x<GET(int32_t,world,0x60) && y<GET(int32_t,world,0x64))) continue;
            const Byte *room=FindRoomAtTile(world,(int)x,(int)y);
            if (!room || (GET(uint64_t,room,0x30)!=room_a && GET(uint64_t,room,0x30)!=room_b)) continue;
            float left,top,width,height;
            CheatNativeFootprint(plant,&left,&top,&width,&height);
            if (width>0 && height>0 && rail_covers_work(device,left,top,width,height)) return true;
        }
    }
    return false;
}

/* Stock 628F30 irrigates these seven crop species on the enumerated square.
   Its successful write gives the crop 720 minutes of water. A later cycle
   can start early only when a real planted crop inside this footprint is due. */
static bool sprinkler_has_work(Byte *world,const Byte *device,int x,int y,double now) {
    const Byte *grid=GET(const Byte *,world,0x48e8);
    const int width=GET(int32_t,world,0x60),height=GET(int32_t,world,0x64);
    int radius=(int)CheatFarmDeviceRadius(Sprinkler);
    if (width<=0 || height<=0 || width>4096 || height>4096 || radius<1 || radius>20) return false;
    const int top=y>=radius ? y-radius : 0, left=x>=radius ? x-radius : 0;
    const float end_x=GET(float,device,0x48)+radius,end_y=GET(float,device,0x4c)+radius;
    for (int row=top;row<end_y && row<height;++row) {
        for (int column=left;column<end_x && column<width;++column) {
            const Byte *tile=grid+((size_t)row*width+column)*0xe0;
            const int count=GET(int32_t,tile,0x5c);
            const uint64_t *handles=GET(const uint64_t *,tile,0x60);
            const Byte *present=GET(const Byte *,tile,0x68);
            if (!handles || !present || count<0 || count>GET(int32_t,tile,0x58)) continue;
            for (int n=0;n<count;++n) {
                if (!present[n]) continue;
                const Byte *plant=ResolveObject(world,&handles[n]);
                if (usable(plant) && plant[0x1e8] && annual_crop_group(plant) &&
                    (plant[0x258] || now-GET(float,plant,0x25c)>=720.0)) return true;
            }
        }
    }
    return false;
}

bool CheatFarmDeviceCanRestart(const Byte *device) {
    Byte *world = (Byte *)farm_world();
    const uint32_t kind = GET(uint32_t, device, 0x40);
    const uint32_t field = kind == Scythe ? 2 : kind - BasicCollector;
    if (!active_farm(world)) return false;
    const bool enabled=kind==Sprinkler ? (CheatFarmSettings.options & SprinklerNoCooldown)!=0 :
                       kind==Harvester ? (CheatFarmSettings.options & RailNoCooldown)!=0 :
                       field<3 && CheatFarmSettings.immediate[field];
    if (!enabled || !farm_device(device)) return false;
    const float x = GET(float, device, 0x48), y = GET(float, device, 0x4c);
    if (!(x >= 0 && y >= 0 && x < GET(int32_t, world, 0x60) && y < GET(int32_t, world, 0x64)) ||
        !ready_device(world, device, kind, (int32_t)x, (int32_t)y)) return false;
    const double now = GET(double, world, 0x80);
    if (!(now >= 0 && now < UINT32_MAX)) return false;
    const uint64_t handle = GET(uint64_t, device, 0x38);
    EmptyScan *empty = &CheatFarmSettings.empty[(handle ^ (handle >> 32)) % EmptyScanSlots];
    if (empty->generation == CheatFarmSettings.generation && empty->handle == handle &&
        empty->minute == (uint32_t)now) return false;
    bool work = kind == Sprinkler ? sprinkler_has_work(world,device,(int)x,(int)y,now) :
                kind == Harvester ? rail_has_work(world,device) : kind == Scythe ? scythe_has_work(world, (int32_t)x, (int32_t)y) : collector_has_work(device);
    if (!work)
        *empty = (EmptyScan){handle, (uint32_t)now, CheatFarmSettings.generation};
    return work;
}


/* Native movement tests obstacles on its physical cross-section before reaching
   this crop-only visitor. Extend only its two outer edges, in the same order
   as the original ascending lateral cells. The route and clearance stay intact. */
typedef void (*VisitRailTile)(void *, Byte *);
void CheatVisitRailCropTile(void *visitor, Byte *tile, const Byte *device, unsigned index) {
    VisitRailTile visit = (*(VisitRailTile **)visitor)[2];
    visit(visitor,tile);
    const uint32_t increase=(CheatFarmSettings.options & RailRangeMask) >> RailRangeShift;
    if (!increase || !active_farm(farm_world())) return;
    const Byte *def=definition(Harvester);
    if (!def) return;
    const int width=GET(int32_t,def,0x40);
    if (width <= 0 || width > 4096 || (index && index != (unsigned)width-1)) return;
    Byte *world=(Byte *)farm_world();
    Byte *grid=GET(Byte *,world,0x48e8);
    const int map_width=GET(int32_t,world,0x60), map_height=GET(int32_t,world,0x64);
    if (map_width<=0 || map_height<=0 || map_width>4096 || map_height>4096) return;
    const uintptr_t offset=(uintptr_t)tile-(uintptr_t)grid;
    if (offset >= (size_t)map_width*map_height*0xe0 || offset%0xe0) return;
    const unsigned slot=(unsigned)(offset/0xe0);
    const int x=slot % map_width,y=slot / map_width;
    const float dy=GET(float,device,0x58);
    /* The stock cross-section divides axes at abs(direction.y) >= 1e-6 (stock B1B104). */
    const bool along_x=dy>=1.0e-6f || dy<=-1.0e-6f;
    const int extra=width*(int)increase;
    const int before=(width+extra)/2-width/2;
    for (int side=-1;side<=1;side+=2) {
        if ((side<0 && index) || (side>0 && index!=(unsigned)width-1)) continue;
        const int end=side<0 ? before : extra-before;
        for (int i=1;i<=end;++i) {
            const int nx=x+(along_x ? side*i : 0), ny=y+(along_x ? 0 : side*i);
            if (nx<0 || ny<0 || nx>=map_width || ny>=map_height) break;
            visit(visitor,grid+((size_t)ny*map_width+nx)*0xe0);
        }
    }
}
