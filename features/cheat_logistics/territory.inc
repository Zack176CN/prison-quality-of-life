/* The native gang manager serializes a sparse territory array indexed by room
   slot. Owner 0 is unclaimed, 1 is staff, and both gang modes use IDs 2..7. */
enum { TerritoryBan = 16, FirstColourBan = 32 };

/* Panel fields use red/blue/green. Native gang data uses red/green/blue. */
static unsigned territory_colour(unsigned field) {
    return field == 0 ? 0 : 3 - field;
}

float CheatRecruitmentIncrement(const Byte *recruiter,float stock) {
    const Byte *world=farm_world();
    if (!recruiter || !active_farm(world)) return stock;
    const unsigned mode=GET(uint32_t,world,0x4644);
    if (mode<1 || mode>4) return stock;
    const unsigned colour=GET(uint32_t,recruiter,0xef8)-(mode==1 ? 2u : 5u);
    if (colour>=3 || !CheatGangStrength[colour]) return stock;
    return stock*(float)(100+CheatGangStrength[colour])*0.01f;
}

static int32_t gang_strength(const CheatRequest *r) {
    if (r->kind >= 3) return -1;
    if (r->mode == 6) return 1;
    Byte *world = current_world();
    if (!world) return -1;
    int8_t *delta = &CheatGangStrength[territory_colour(r->kind)];
    if (r->mode == CheatRead) return active_farm(world) ? 100 + *delta : 100;
    if (r->mode != CheatApply && r->mode != CheatEnable && r->mode != CheatDisable) return -1;
    const uint32_t value = r->mode == CheatDisable ? 100 : r->amount;
    if (value > 200) return -1;
    if (!active_farm(world)) reset_farm(world, GET(const Byte *,world,0x48e8));
    *delta = (int8_t)((int)value - 100);
    return 1;
}

static int32_t gang_territory(const CheatRequest *r) {
    if (r->kind > 7) return -1;
    if (r->mode == 6) return 1;
    Byte *world = current_world();
    if (!world) return -1;
    if (r->kind != 1 && r->kind < 5) {
        const uint32_t flag = r->kind ? FirstColourBan << territory_colour(r->kind-2) : TerritoryBan;
        FarmRules *rules = &CheatFarmSettings;
        if (r->mode == CheatRead) return active_farm(world) && (rules->options & flag);
        if (r->mode != CheatApply && r->mode != CheatEnable && r->mode != CheatDisable) return -1;
        if (r->amount > 1 && r->mode != CheatDisable) return -1;
        if (!active_farm(world)) reset_farm(world,GET(const Byte *,world,0x48e8));
        if (r->mode == CheatDisable || !r->amount) rules->options &= ~flag;
        else rules->options |= flag;
        return 1;
    }
    const bool sample=r->mode==CheatRead && r->amount==UINT32_MAX;
    if (r->mode == CheatRead && !sample) return 0;
    if (!sample && r->mode != CheatApply && r->mode != CheatPreview) return -1;
    uint32_t signature=2166136261u;
    unsigned selected_owner=0;
    if (r->kind>=5) {
        const uint32_t mode=GET(uint32_t,world,0x4644);
        if (mode<1 || mode>4) return 0;
        selected_owner=(mode==1 ? 2u : 5u)+territory_colour(r->kind-5);
    }
    const Byte *manager = world + 0x11a0;
    const int32_t territory_count = GET(int32_t,manager,0x34);
    const int32_t room_count = GET(int32_t,world,0x449c);
    const int32_t count = territory_count < room_count ? territory_count : room_count;
    Byte *records = GET(Byte *,manager,0x38);
    const Byte *occupied = GET(const Byte *,manager,0x40);
    if (count < 0 || (count && (!records || !occupied))) return -1;
    int32_t changed = 0;
    for (int32_t i = 0; i < count; ++i) {
        if (!occupied[i]) continue;
        Byte *record = records + (size_t)i * 0x90;
        const uint32_t owner = GET(uint32_t,record,0x1c);
        const uint64_t room = GET(uint64_t,record,0);
        if (owner < 2 || owner > 7 || (selected_owner && owner!=selected_owner) || !valid_handle(room) ||
            (uint32_t)(room >> 32) != (uint32_t)i) continue;
        const Byte *target=FindNativeRoom(world,&room);
        if(!target)continue;
        if(sample) {
            const uint32_t type=GET(uint32_t,target,0x38);
            signature=(signature^(uint32_t)room^(uint32_t)i*31u^owner*769u^type*8191u)*16777619u;
            if(!r->flags && (uint32_t)changed==r->hours) {
                if(GET(uint64_t,target,0x30)!=room || target[0xc2] || !type || type>511 || i>0x7ffff)return -1;
                const uint32_t mode=GET(uint32_t,world,0x4644);
                const uint32_t colour=owner-(mode==1?2u:5u);
                if(mode<1 || mode>4 || colour>=3)return -1;
                return (int32_t)(((uint32_t)i<<12)|(territory_colour(colour)<<9)|type);
            }
        }
        if (r->mode == CheatApply) {
            WRITE(uint32_t,record,0x1c) = 0;
            WRITE(float,record,0x60) = 0;
            record[0x68] = 0;
            record[0x84] = 1;
        }
        ++changed;
    }
    if(sample)return r->flags==1?(int32_t)(signature&INT32_MAX):-1;
    return changed;
}

/* Both native paths retain the current World in R11. EBX and EAX are scratch
   at the challenger site. The eligibility site needs EAX for its threshold. */
#define TERRITORY_WORLD_OR(label) \
    "cmpq %r11, CheatFarmSettings(%rip)\n\tjne " label "\n\t" \
    "movq 0x48e8(%r11), %rbx\n\ttestq %rbx, %rbx\n\tjz " label "\n\t" \
    "cmpq %rbx, CheatFarmSettings+8(%rip)\n\tjne " label "\n\t"

/* Normalize only IDs from the current gang mode. Faction 1 is the guards. */
#define TERRITORY_SLOT_OR(faction, label) \
    "movl 0x4644(%r11), %ebx\n\tsubl $1, %ebx\n\tcmpl $3, %ebx\n\tja " label "\n\t" \
    "testl %ebx, %ebx\n\tlea -2(" faction "), %ebx\n\tjz 1f\n\tsubl $3,%ebx\n\t" \
    "1: cmpl $2, %ebx\n\tja " label "\n\t"

__attribute__((naked)) void CheatTerritoryChallenger(void) {
    __asm__("testb $0xf0, CheatFarmSettings+60(%rip)\n\tjz 3f\n\t"
            "cmpl $1, %r14d\n\tjbe 3f\n\t"
            TERRITORY_WORLD_OR("3f")
            "movl CheatFarmSettings+60(%rip), %eax\n\ttestb $16, %al\n\tjnz 2f\n\t"
            TERRITORY_SLOT_OR("%r14","3f")
            "shrl $5, %eax\n\tbtl %ebx, %eax\n\tjnc 3f\n\t"
            "2: jmp StockClearCaptureTimer\n\t"
            "3: movss 0x60(%rdi,%rsi), %xmm1\n\tjmp StockAccumulateCapture\n\t"
            ".globl CheatTerritoryChallengerEnd\nCheatTerritoryChallengerEnd:");
}

__attribute__((naked)) void CheatTerritoryStrength(void) {
    /* Preserve the DLC's Bone Breakers modifier and the native integer rounding.
       The special guard/room exclusions jump straight to StockCompareTerritory,
       bypassing this hook. Scaling only the threshold leaves headcounts intact.
       ceil(required * 100 / percent) avoids a phantom contestant in an empty room. */
    __asm__("cmpl $6, %ecx\n\tjne 2f\n\tmulss 0x14b4(%r10), %xmm0\n\t"
            "2: cvttss2si %xmm0, %eax\n\t"
            "cmpl $0, CheatGangStrength(%rip)\n\tje 4f\n\t"
            TERRITORY_WORLD_OR("4f")
            TERRITORY_SLOT_OR("%rcx","4f")
            "movd %eax, %xmm1\n\tleaq CheatGangStrength(%rip), %rax\n\t"
            "movsbl (%rax,%rbx), %ebx\n\tmovd %xmm1, %eax\n\t"
            "testl %ebx, %ebx\n\tjz 4f\n\taddl $100, %ebx\n\tjz 5f\n\t"
            "cmpl $0, (%r8)\n\tjle 5f\n\ttestl %eax, %eax\n\tjle 4f\n\t"
            "imulq $100, %rax, %rax\n\tleaq -1(%rax,%rbx), %rax\n\t"
            "movd %edx, %xmm1\n\txorl %edx,%edx\n\tdivq %rbx\n\tmovd %xmm1,%edx\n\t"
            "cmpq $0x7fffffff, %rax\n\tja 5f\n\t"
            "4: jmp StockCompareTerritory\n\t"
            "5: jmp StockNextTerritoryFaction\n\t"
            ".globl CheatTerritoryStrengthEnd\nCheatTerritoryStrengthEnd:");
}
#undef TERRITORY_WORLD_OR
#undef TERRITORY_SLOT_OR
