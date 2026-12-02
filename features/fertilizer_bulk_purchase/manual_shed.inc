/* Checked-out units remain part of the originating shed's reorder balance. */

uint32_t ReadManualFertilizerReserve(const Byte *world) {
    return world && world == CurrentWorld() ? StateFor((Byte *)world)->manualFertilizer : InitialManualFertilizer;
}

uint32_t ReadManualSeedReserve(const Byte *world) {
    return world && world == CurrentWorld() ? StateFor((Byte *)world)->manualSeed : InitialManualSeeds;
}

void SetManualFertilizerReserve(Byte *world, uint32_t units) {
    if (world && world == CurrentWorld() && units <= MaxManualReserve) StateFor(world)->manualFertilizer = units;
}

void SetManualSeedReserve(Byte *world, uint32_t units) {
    if (world && world == CurrentWorld() && units <= MaxManualReserve) StateFor(world)->manualSeed = units;
}

bool ShedManualPolicyActive(uint32_t kind) {
    return (FertilizerKind(kind) && FarmPurchasePolicyEnabled()) ||
           (SeedRoom(kind) && FarmSeedPolicyEnabled());
}

static ShedSetting *FindShedSetting(const OrderState *state, uint64_t shed) {
    for (uint32_t i = 0; i < state->shedSettingCount; ++i) {
        if (state->shedSettings[i].shed == shed) return &state->shedSettings[i];
    }
    return NULL;
}

static int EnsureShedSettingStorage(OrderState *state) {
    if (!state->shedSettings) state->shedSettings = AllocateNative(MaxShedSettings * sizeof(ShedSetting));
    return state->shedSettings != NULL;
}

static int32_t LocalReserve(const OrderState *state, const Byte *shed, bool fertilizer) {
    const ShedSetting *setting = FindShedSetting(state, Handle(shed));
    return !setting ? -1 : fertilizer ? setting->fertilizer : setting->seeds;
}

static bool CurrentShed(const Byte *shed, Byte *world) {
    return world && InstalledShed(shed) && ResolveObject(world, (const uint64_t *)(shed + 0x38)) == shed;
}

static int32_t ReadShedSetting(const Byte *shed, bool fertilizer) {
    Byte *world = CurrentWorld();
    return CurrentShed(shed, world) ? LocalReserve(StateFor(world), shed, fertilizer) : -1;
}

int32_t ReadShedManualFertilizerSetting(const Byte *shed) { return ReadShedSetting(shed, true); }
int32_t ReadShedManualSeedSetting(const Byte *shed) { return ReadShedSetting(shed, false); }

static void CycleShedSetting(Byte *shed, bool fertilizer) {
    Byte *world = CurrentWorld();
    if (!CurrentShed(shed, world)) return;
    OrderState *state = StateFor(world);
    ShedSetting *setting = FindShedSetting(state, Handle(shed));
    if (!setting) {
        if (state->shedSettingCount == MaxShedSettings) {
            uint32_t retained = 0;
            for (uint32_t i = 0; i < state->shedSettingCount; ++i) {
                const ShedSetting *entry = &state->shedSettings[i];
                if (InstalledShed(ResolveObject(world, &entry->shed))) state->shedSettings[retained++] = *entry;
            }
            state->shedSettingCount = retained;
        }
        if (state->shedSettingCount >= MaxShedSettings || !EnsureShedSettingStorage(state)) return;
        setting = &state->shedSettings[state->shedSettingCount++];
        *setting = (ShedSetting){Handle(shed), -1, -1};
    }
    int32_t *current = fertilizer ? &setting->fertilizer : &setting->seeds;
    const int32_t value = *current;
    *current = value < 0 ? 0 : value < 10 ? 10 : value < 25 ? 25 : value < 50 ? 50 : value < 100 ? 100 : -1;
    if (setting->fertilizer == -1 && setting->seeds == -1)
        *setting = state->shedSettings[--state->shedSettingCount];
}

void CycleShedManualFertilizerSetting(Byte *shed) { CycleShedSetting(shed, true); }
void CycleShedManualSeedSetting(Byte *shed) { CycleShedSetting(shed, false); }

static uint32_t ManualReserveTarget(const OrderState *state, const Byte *shed, uint32_t kind) {
    const bool fertilizer = FertilizerKind(kind);
    const int32_t local = LocalReserve(state, shed, fertilizer);
    return local >= 0 ? (uint32_t)local : fertilizer ? state->manualFertilizer : state->manualSeed;
}

static uint32_t LoanedShedUnits(const OrderState *state, uint64_t shed, uint32_t kind) {
    uint32_t count = 0;
    for (uint32_t i = 0; i < state->loanCount; ++i) {
        const ShedLoan *loan = &state->loans[i];
        if (loan->shed == shed && loan->kind == kind) ++count;
    }
    return count;
}

static int32_t LoanIndex(const OrderState *state, uint64_t unit) {
    for (uint32_t i = 0; i < state->loanCount; ++i) {
        if (state->loans[i].unit == unit) return (int32_t)i;
    }
    return -1;
}

static void RemoveShedLoan(OrderState *state, uint32_t index) {
    state->loans[index] = state->loans[--state->loanCount];
}

static bool EnsureShedLoanStorage(OrderState *state) {
    if (!state->loans) state->loans = AllocateNative(MaxShedLoans * sizeof(ShedLoan));
    return state->loans != NULL;
}

static uint32_t StoredSupply(const Byte *world, const Byte *shed, uint32_t kind,
                             const Byte *before, uint32_t *prior) {
    const Byte *definition = Definition(Shed);
    const uint32_t slots = definition ? FIELD(const uint32_t, definition, 0x7c) : 0;
    if (!slots || slots > ShedSlotLimit) return 0;
    const uint64_t owner = Handle(shed);
    const uint64_t *handles = (const uint64_t *)(shed + 0xd8);
    uint32_t quantity = 0;
    for (uint32_t slot = 0; slot < slots; ++slot) {
        uint32_t previous = 0;
        while (previous < slot && handles[previous] != handles[slot]) ++previous;
        if (previous < slot) continue;
        const Byte *stock = ResolveObject((Byte *)world, &handles[slot]);
        if (!stock || FIELD(const uint64_t, stock, 0x98) != owner) continue;
        if (stock == before && prior) *prior = quantity;
        const uint32_t units = SupplyCargoUnits(stock, kind);
        if (units > UINT32_MAX - quantity) return UINT32_MAX;
        quantity += units;
    }
    return quantity;
}

static uint32_t ManualShedShare(const OrderState *state, const Byte *shed, uint32_t kind, uint64_t total) {
    const uint32_t target = ManualReserveTarget(state, shed, kind);
    const uint32_t mode = FIELD(const uint32_t, state->world, 0x46b4);
    const bool usedBySprinkler = FertilizerKind(kind)
        ? SprinklerFertilizeOpcode == 0xe9 && mode == (kind == Compost ? CompostMode : PremiumMode)
        : FarmSeedPolicyEnabled();
    /* During shortages keep at least half available to an enabled sprinkler. */
    const uint64_t share = usedBySprinkler ? total / 2 : total;
    return target < share ? target : (uint32_t)share;
}

uint32_t ShedAutomationUnits(Byte *world, const Byte *shed, const Byte *cargo, uint32_t kind) {
    const uint32_t units = SupplyCargoUnits(cargo, kind);
    if (!units || !world || world != CurrentWorld() || !InstalledShed(shed) ||
        !ShedManualPolicyActive(kind)) return units;
    const OrderState *state = StateFor(world);
    const uint32_t issued = LoanedShedUnits(state, Handle(shed), kind);
    uint32_t before = UINT32_MAX;
    const uint32_t stored = StoredSupply(world, shed, kind, cargo, &before);
    if (before == UINT32_MAX) return 0;
    const uint32_t share = ManualShedShare(state, shed, kind, (uint64_t)stored + issued);
    if (share <= issued || share - issued <= before) return units;
    const uint32_t reserved = share - issued - before;
    return units > reserved ? units - reserved : 0;
}

bool ReadShedReserveSummary(const Byte *shed, uint32_t totals[6]) {
    Byte *world = CurrentWorld();
    if ((!FarmPurchasePolicyEnabled() && !FarmSeedPolicyEnabled()) || !CurrentShed(shed, world)) return false;
    const Byte *definition = Definition(Shed);
    const uint32_t slots = definition ? FIELD(const uint32_t, definition, 0x7c) : 0;
    if (!slots || slots > ShedSlotLimit) return false;
    for (uint32_t i = 0; i < 6; ++i) totals[i] = 0;
    const uint64_t shedHandle = Handle(shed);
    const OrderState *state = StateFor(world);
    uint64_t kinds = 0;
    for (uint32_t slot = 0; slot < slots; ++slot) {
        const Byte *cargo = ResolveObject(world, (const uint64_t *)(shed + 0xd8 + 8 * slot));
        if (!cargo || FIELD(const uint64_t, cargo, 0x98) != shedHandle) continue;
        const uint32_t type = Kind(cargo);
        const uint32_t kind = type == 2 || (type == 1 && !cargo[0x23d])
            ? FIELD(const uint32_t, cargo, 0x238) : type;
        if (ShedManualPolicyActive(kind)) kinds |= UINT64_C(1) << (kind - Compost);
    }
    for (uint32_t i = 0; i < state->loanCount; ++i) {
        const ShedLoan *loan = &state->loans[i];
        if (loan->shed == shedHandle) kinds |= UINT64_C(1) << (loan->kind - Compost);
    }
    for (; kinds; kinds &= kinds - 1) {
        const uint32_t kind = Compost + (uint32_t)__builtin_ctzll(kinds);
        const uint32_t stored = StoredSupply(world, shed, kind, NULL, NULL);
        const uint32_t issued = LoanedShedUnits(state, shedHandle, kind);
        const uint32_t share = ManualShedShare(state, shed, kind, (uint64_t)stored + issued);
        const uint32_t manual = share > issued ? share - issued : 0;
        uint32_t *category = totals + (FertilizerKind(kind) ? 0 : 3);
        category[0] += stored - manual;
        category[1] += manual;
        category[2] += issued;
    }
    return true;
}

static bool CanCheckOut(Byte *world, const Byte *worker, const Byte *job, const Byte *shed, uint32_t kind,
                        uint32_t unitsAlreadyRemoved) {
    if (!world || world != CurrentWorld() || !job || !InstalledShed(shed) ||
        !ShedManualPolicyActive(kind) || (worker && !ValidHandle(Handle(worker)))) return false;
    const uint32_t jobKind = FIELD(const uint32_t, job, 0x4c);
    const int32_t jobId = FIELD(const int32_t, job, 0x18);
    const int32_t x = FIELD(const int32_t, job, 0x24), y = FIELD(const int32_t, job, 0x28);
    if (FIELD(const uint32_t, job, 0x20) != InstallObjectJob || jobId < 0 || jobKind != kind ||
        x < 0 || y < 0 || x >= FIELD(const int32_t, world, 0x60) || y >= FIELD(const int32_t, world, 0x64)) return false;
    OrderState *state = StateFor(world);
    const uint32_t target = ManualReserveTarget(state, shed, kind);
    if (!target || state->loanCount >= MaxShedLoans) return false;
    uint32_t used = 0;
    const uint64_t shedHandle = Handle(shed);
    const uint64_t workerHandle = worker ? Handle(worker) : NoHandle;
    for (uint32_t i = 0; i < state->loanCount; ++i) {
        const ShedLoan *loan = &state->loans[i];
        if ((worker && loan->worker == workerHandle) || loan->job == jobId ||
            (loan->kind == kind && loan->x == x && loan->y == y)) return false;
        if (loan->shed == shedHandle && loan->kind == kind && ++used >= target) return false;
    }
    const uint64_t stored = (uint64_t)StoredSupply(world, shed, kind, NULL, NULL) + unitsAlreadyRemoved;
    if (!stored) return false;
    const uint32_t share = ManualShedShare(state, shed, kind, stored + used);
    return used < share || (!used && stored == 1);
}

bool ShedCheckoutAllowed(Byte *world, const Byte *worker, const Byte *job, const Byte *shed, uint32_t kind) {
    return CanCheckOut(world, worker, job, shed, kind, 0);
}

bool RegisterShedCheckout(Byte *world, const Byte *worker, const Byte *job, const Byte *shed,
                          uint64_t sourceHandle, uint64_t unitHandle, uint32_t kind) {
    if (!worker || !ValidHandle(sourceHandle) || !ValidHandle(unitHandle) ||
        !CanCheckOut(world, worker, job, shed, kind, 1)) return false;
    OrderState *state = StateFor(world);
    const Byte *cargo = ResolveObject(world, &unitHandle);
    if (!cargo || SupplyCargoUnits(cargo, kind) != 1 || LoanIndex(state, unitHandle) >= 0 ||
        !EnsureShedLoanStorage(state)) return false;
    state->loans[state->loanCount++] = (ShedLoan){Handle(shed), Handle(worker), unitHandle,
                                                 FIELD(const int32_t, job, 0x18), kind,
                                                 FIELD(const int32_t, job, 0x24), FIELD(const int32_t, job, 0x28)};
    return true;
}

bool MayUseShedLoan(Byte *world, const Byte *worker, const Byte *job, uint64_t unitHandle) {
    if (!world || world != CurrentWorld()) return true;
    const OrderState *state = StateFor(world);
    const int32_t index = LoanIndex(state, unitHandle);
    if (index < 0) return true;
    const ShedLoan *loan = &state->loans[index];
    return worker && job && Handle(worker) == loan->worker && FIELD(const int32_t, job, 0x18) == loan->job &&
           FIELD(const uint32_t, job, 0x20) == InstallObjectJob && FIELD(const uint32_t, job, 0x4c) == loan->kind &&
           FIELD(const int32_t, job, 0x24) == loan->x && FIELD(const int32_t, job, 0x28) == loan->y;
}

void CompleteShedCheckout(Byte *world, uint64_t unitHandle) {
    if (!world || world != CurrentWorld()) return;
    OrderState *state = StateFor(world);
    const int32_t index = LoanIndex(state, unitHandle);
    if (index >= 0) RemoveShedLoan(state, (uint32_t)index);
}

bool BeginShedLoanCancellation(Byte *world, int32_t job, uint64_t unitHandle) {
    if (!world || world != CurrentWorld()) return false;
    OrderState *state = StateFor(world);
    const int32_t index = LoanIndex(state, unitHandle);
    if (index < 0 || state->loans[index].job != job) return false;
    state->nextLoanCheck = 0;
    return true;
}

static const Byte *LookupShedLoanJob(Byte *world, int32_t jobId) {
    const Byte *index = world + 0xe8 + 0x180;
    const Byte *node = NULL;
    LookupFarmJobNode(index, &node, &jobId);
    if (!node || node == FIELD(const Byte *, index, 8)) return NULL;
    const Byte *job = FIELD(const Byte *, node, 0x18);
    return job && FIELD(const int32_t, job, 0x18) == jobId ? job : NULL;
}

static bool StoreReturnedLoan(Byte *world, Byte *shed, const Byte *cargo, const ShedLoan *loan) {
    const uint32_t subtype = FIELD(const uint32_t, cargo, 0x44);
    const int32_t slot = FindShedSlot(shed, loan->kind, subtype, 1);
    if (slot < 0) return false;
    if (Kind(cargo) == 2) return PutShedStack(shed, &loan->unit, slot);

    /* Native checkout hands staff an opened one-item Box. Shed slots merge
     * stored stacks, so close the Box as one physical stock unit on return. */
    Byte *stack = SpawnSupplyCrate(NULL, (float)Tile(shed, 0x48), (float)Tile(shed, 0x4c), loan->kind, 1);
    if (!stack) return false;
    const uint64_t handle = Handle(stack);
    if (!ValidHandle(handle)) return false;
    FIELD(uint32_t, stack, 0x44) = subtype;
    if (Kind(stack) != 2 || SupplyCargoUnits(stack, loan->kind) != 1 || !PutShedStack(shed, &handle, slot)) {
        RemoveSupplyCrate(world, &handle);
        return false;
    }
    RemoveSupplyCrate(world, &loan->unit);
    return true;
}

static void ReturnDetachedShedLoans(OrderState *state) {
    Byte *world = state->world;
    for (uint32_t i = 0; i < state->loanCount;) {
        const ShedLoan *loan = &state->loans[i];
        Byte *shed = ResolveObject(world, &loan->shed);
        Byte *cargo = ResolveObject(world, &loan->unit);
        if (!InstalledShed(shed) || !cargo || !SupplyCargoUnits(cargo, loan->kind)) {
            RemoveShedLoan(state, i);
            continue;
        }
        uint64_t carrier = FIELD(const uint64_t, cargo, 0x98);
        if (carrier == loan->shed) {
            RemoveShedLoan(state, i);
            continue;
        }
        if (!ValidHandle(carrier) || carrier == loan->worker) {
            const Byte *job = LookupShedLoanJob(world, loan->job);
            Byte *worker = ResolveObject(world, &loan->worker);
            const bool active = job && worker && FIELD(const int32_t, worker, 0x320) == loan->job &&
                                MayUseShedLoan(world, worker, job, loan->unit) &&
                                FIELD(const uint64_t, job, 0xc0) == loan->unit;
            if (!active && carrier == loan->worker && worker && FIELD(const uint64_t, worker, 0x318) == loan->unit) {
                DropReturnedSupply(worker, true);
                cargo = ResolveObject(world, &loan->unit);
                if (!cargo) {
                    RemoveShedLoan(state, i);
                    continue;
                }
                carrier = FIELD(const uint64_t, cargo, 0x98);
            }
            if (!active && !ValidHandle(carrier) && StoreReturnedLoan(world, shed, cargo, loan)) {
                RemoveShedLoan(state, i);
                continue;
            }
        }
        ++i;
    }
}
