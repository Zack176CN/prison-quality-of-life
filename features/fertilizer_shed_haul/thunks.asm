option casemap:none

EXTERN Game:QWORD
EXTERN ContinueRoleCheck:PROC
EXTERN ContinueStoreCreation:PROC
EXTERN ContinueFarmRole:PROC
EXTERN AllowFarmWork:PROC
EXTERN FindMaterialJob:PROC
EXTERN IndexMaterialJobs:PROC
EXTERN FindRoomAtTile:PROC
EXTERN ResolveObject:PROC
EXTERN FindFarmShedSlot:PROC
EXTERN RouteAllocatedFarmMaterial:PROC
EXTERN TestNativeWorkEligibility:PROC
EXTERN HasBoundFertilizer:PROC
EXTERN RouteBoundFertilizer:PROC
EXTERN BoundFarmDeliveryMatches:PROC

ShedType EQU 179h
CompostType EQU 174h
PremiumFertilizerType EQU 1AAh
WorkmanType EQU 68h
FarmerType EQU 173h
GardenWorkerType EQU 72h
GuardType EQU 69h
DogHandlerType EQU 78h
StorageRoom EQU 0Bh
DeliveriesRoom EQU 0Ch
VegetableRoom EQU 2Dh
FarmingRoom EQU 2Fh
StoreInObjectJob EQU 5
SearchObjectJob EQU 11
StockSearchLead EQU 120
FarmerFallbackAge EQU 135

_TEXT SEGMENT

PUBLIC RouteFertilizerToFarm
RouteFertilizerToFarm PROC FRAME
    sub rsp, 58h
    .allocstack 58h
    .endprolog
    mov [rsp + 20h], rcx
    call HasBoundFertilizer
    mov [rsp + 48h], eax
    test eax, eax
    jnz check_material
    ; Unbound native crop requests retain their original room priority.
    mov rcx, [rsp + 20h]
    call RouteAllocatedFarmMaterial

check_material:
    mov rcx, [rsp + 20h]
    test rcx, rcx
    jz route_done
    cmp byte ptr [rcx + 6Ch], 0
    jne route_done
    cmp byte ptr [rcx + 6Eh], 0
    jne route_done
    cmp byte ptr [rcx + 70h], 0
    jne route_done
    cmp dword ptr [rcx + 0A8h], 0
    jne route_done
    cmp dword ptr [rsp + 48h], 0
    jne find_source_room
    call CheckFertilizerKind
    test eax, eax
    jz route_done

find_source_room:
    mov rax, qword ptr Game
    test rax, rax
    jz route_done
    mov rcx, [rax + 198h]
    test rcx, rcx
    jz route_done
    mov [rsp + 28h], rcx
    mov rax, [rsp + 20h]
    cvttss2si edx, dword ptr [rax + 48h]
    cvttss2si r8d, dword ptr [rax + 4Ch]
    call FindRoomAtTile
    test rax, rax
    jz route_done
    cmp dword ptr [rax + 38h], DeliveriesRoom
    je check_source_room
    ; Fast Deliveries can place a paid Shed order in native Storage.
    cmp dword ptr [rsp + 48h], 0
    je route_done
    cmp dword ptr [rax + 38h], StorageRoom
    jne route_done
check_source_room:
    cmp byte ptr [rax + 0C2h], 0
    jne route_done

    mov rcx, [rsp + 28h]
    add rcx, 0E8h
    mov rdx, [rsp + 20h]
    call FindMaterialJob
    cmp eax, -1
    je find_shed
    mov rcx, [rsp + 28h]
    mov rdx, [rsp + 20h]
    call CanCoexistWithSearch
    test al, al
    jz route_done

find_shed:
    mov rcx, [rsp + 28h]
    cmp dword ptr [rsp + 48h], 0
    je find_unbound_shed
    mov rdx, [rsp + 20h]
    call RouteBoundFertilizer
    jmp route_done

find_unbound_shed:
    mov eax, [rcx + 449Ch]
    test eax, eax
    jle route_done
    mov [rsp + 34h], eax
    mov dword ptr [rsp + 30h], 0
    mov rax, [rcx + 44A0h]
    mov [rsp + 38h], rax
    mov rax, [rcx + 44A8h]
    mov [rsp + 40h], rax

next_room:
    mov eax, [rsp + 30h]
    cmp eax, [rsp + 34h]
    jge route_done
    inc dword ptr [rsp + 30h]
    mov rcx, [rsp + 40h]
    cmp byte ptr [rcx + rax], 0
    je next_room
    mov rcx, [rsp + 38h]
    mov rcx, [rcx + rax*8]
    test rcx, rcx
    jz next_room
    cmp byte ptr [rcx + 0C2h], 0
    jne next_room
    cmp dword ptr [rcx + 34h], eax
    jne next_room
    mov eax, [rcx + 38h]
    cmp eax, FarmingRoom
    je store_in_room
    cmp eax, VegetableRoom
    jne next_room

store_in_room:
    mov rdx, [rsp + 20h]
    ; This native call checks the receiving Shed's real slot and reservations.
    call FindFarmShedSlot
    test al, al
    jz next_room

route_done:
    add rsp, 58h
    ret
RouteFertilizerToFarm ENDP

PUBLIC CanCoexistWithSearch
CanCoexistWithSearch PROC FRAME
    sub rsp, 38h
    .allocstack 38h
    .endprolog
    mov [rsp + 20h], rcx
    mov rax, [rdx + 38h]
    mov [rsp + 28h], rax
    mov edx, eax
    add rcx, 1D8h               ; Native WorkQueue source-object index.
    call IndexMaterialJobs
    test rax, rax
    jz search_conflict
    mov r9d, [rax + 0Ch]
    test r9d, r9d
    jle search_conflict
    mov r10, [rax]
    mov rdx, [rsp + 28h]
    xor r8d, r8d

check_reservation:
    mov rax, [r10]
    cmp qword ptr [rax + 0C0h], rdx
    jne next_reservation
    cmp dword ptr [rax + 20h], SearchObjectJob
    jne search_conflict
    cmp byte ptr [rax + 58h], 0
    jne search_conflict
    cmp dword ptr [rax + 5Ch], 0 ; Native work already done.
    jne search_conflict
    cmp qword ptr [rax + 78h], -1
    jne search_conflict
    cmp qword ptr [rax + 80h], -1
    jne search_conflict
    mov r8d, 1

next_reservation:
    add r10, 8
    dec r9d
    jnz check_reservation
    test r8d, r8d
    jz search_conflict
    mov rcx, [rsp + 20h]
    call SearchStaffPresent
    xor eax, 1
    jmp search_decided

search_conflict:
    xor eax, eax

search_decided:
    add rsp, 38h
    ret
CanCoexistWithSearch ENDP

PUBLIC SearchStaffPresent
SearchStaffPresent PROC
    mov r9d, [rcx + 44B4h]
    test r9d, r9d
    jle no_search_staff
    mov r10, [rcx + 44B8h]
    mov r11, [rcx + 44C0h]
    xor edx, edx

check_staff:
    cmp edx, r9d
    jge no_search_staff
    cmp byte ptr [r11 + rdx], 0
    je next_staff
    mov rax, [r10 + rdx*8]
    test rax, rax
    jz next_staff
    mov ecx, [rax + 40h]
    cmp ecx, GuardType
    je have_search_staff
    ; The native job accepts a handler, not their dog.
    cmp ecx, DogHandlerType
    je have_search_staff

next_staff:
    inc edx
    jmp check_staff

have_search_staff:
    mov eax, 1
    ret

no_search_staff:
    xor eax, eax
    ret
SearchStaffPresent ENDP

PUBLIC MarkFertilizerJobTime
MarkFertilizerJobTime PROC
    ; Existing store-job constructor, after target and material were set.
    mov rcx, rbp
    call FertilizerShedJob
    test rax, rax
    jz native_job_id
    movsd xmm0, qword ptr [rax + 80h]
    mov eax, StockSearchLead
    cvtsi2sd xmm1, eax
    subsd xmm0, xmm1
    ; Keep the native search-age term large enough to reach distant jobs.
    movsd qword ptr [rbp + 38h], xmm0

native_job_id:
    mov [rsp + 78h], rbp
    mov eax, [r14 + 58h]
    jmp ContinueStoreCreation
MarkFertilizerJobTime ENDP

PUBLIC FertilizerHaulerRole
FertilizerHaulerRole PROC
    cmp dword ptr [rsi + 20h], StoreInObjectJob
    jne native_role
    cmp dword ptr [rbx + 40h], WorkmanType
    je native_role
    cmp byte ptr [rsi + 58h], 0
    jne native_role
    mov rcx, rsi
    call FertilizerShedJob
    test rax, rax
    jz native_role
    cmp dword ptr [rbx + 40h], FarmerType
    jne refuse_role
    movsd xmm0, qword ptr [rax + 80h]
    subsd xmm0, qword ptr [rsi + 38h]
    mov eax, StockSearchLead
    cvtsi2sd xmm1, eax
    ucomisd xmm0, xmm1
    jb native_role
    mov eax, FarmerFallbackAge
    cvtsi2sd xmm1, eax
    ucomisd xmm0, xmm1
    jb refuse_role

native_role:
    ; The stock predicate obtains World itself and uses the unmodified job.
    mov rdx, rsi
    call TestNativeWorkEligibility
    jmp ContinueRoleCheck
refuse_role:
    xor eax, eax
    jmp ContinueRoleCheck
FertilizerHaulerRole ENDP

PUBLIC AllowWorkmanAtFarmShed
AllowWorkmanAtFarmShed PROC
    cmp r10d, WorkmanType
    jne native_farm_role
    cmp dword ptr [rsi + 20h], StoreInObjectJob
    jne native_farm_role
    mov rcx, rsi
    call FertilizerShedJob
    test rax, rax
    jnz allow_farm_shed
    mov r10d, [rbx + 40h]

native_farm_role:
    cmp r10d, FarmerType
    jmp ContinueFarmRole
allow_farm_shed:
    jmp AllowFarmWork
AllowWorkmanAtFarmShed ENDP

PUBLIC AllowBoundFlowerShedWork
AllowBoundFlowerShedWork PROC
    cmp dword ptr [rsi + 20h], StoreInObjectJob
    jne native_flower_role
    cmp r10d, WorkmanType
    je check_bound_flower
    cmp r10d, FarmerType
    jne native_flower_role
check_bound_flower:
    ; Bound deliveries share the stock age gate checked before this native branch.
    mov rcx, rsi
    call FertilizerShedJob
    test rax, rax
    jnz allow_bound_flower
    mov r10d, [rbx + 40h]
native_flower_role:
    cmp r10d, GardenWorkerType
    jmp ContinueFarmRole
allow_bound_flower:
    jmp AllowFarmWork
AllowBoundFlowerShedWork ENDP

PUBLIC FertilizerShedJob
FertilizerShedJob PROC FRAME
    sub rsp, 38h
    .allocstack 38h
    .endprolog
    mov [rsp + 20h], rcx
    mov rax, qword ptr Game
    test rax, rax
    jz not_fertilizer_job
    mov rax, [rax + 198h]
    test rax, rax
    jz not_fertilizer_job
    mov [rsp + 28h], rax
    lea rdx, [rcx + 70h]
    mov rcx, rax
    call ResolveObject
    test rax, rax
    jz not_fertilizer_job
    cmp dword ptr [rax + 40h], ShedType
    jne not_fertilizer_job
    mov rcx, [rsp + 28h]
    mov rdx, [rsp + 20h]
    add rdx, 0C0h
    call ResolveObject
    test rax, rax
    jz not_fertilizer_job
    mov [rsp + 30h], rax
    mov rcx, rax
    mov rdx, [rsp + 20h]
    add rdx, 70h
    call BoundFarmDeliveryMatches
    test eax, eax
    jnz farm_delivery_job
    mov rcx, [rsp + 30h]
    call CheckFertilizerKind
    test eax, eax
    jz not_fertilizer_job
farm_delivery_job:
    mov rax, [rsp + 28h]
    add rsp, 38h
    ret

not_fertilizer_job:
    xor eax, eax
    add rsp, 38h
    ret
FertilizerShedJob ENDP

PUBLIC CheckFertilizerKind
CheckFertilizerKind PROC
    mov eax, [rcx + 40h]
    cmp eax, 2                  ; Native stack, measured in actual fertilizer units.
    jne check_loose_bag
    cmp dword ptr [rcx + 23Ch], 0
    jle wrong_kind
    mov eax, [rcx + 238h]
    jmp fertilizer_type
check_loose_bag:
    cmp eax, 1                  ; Single new delivery before construction.
    jne fertilizer_type
    cmp byte ptr [rcx + 23Dh], 0
    jne wrong_kind
    mov eax, [rcx + 238h]
fertilizer_type:
    cmp eax, CompostType
    je fertilizer_kind_done
    cmp eax, PremiumFertilizerType
    je fertilizer_kind_done
wrong_kind:
    xor eax, eax
fertilizer_kind_done:
    ret
CheckFertilizerKind ENDP

_TEXT ENDS
END
