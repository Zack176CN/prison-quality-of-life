option casemap:none

EXTERN Game:QWORD
EXTERN OriginalPlantJob:PROC
EXTERN ResolveObject:PROC
EXTERN FindRoomAtTile:PROC
EXTERN WaterTile:PROC
EXTERN FindShedStock:PROC
EXTERN FertilizeTile:PROC
EXTERN FindLocalFertilizerPlan:PROC
EXTERN SprinklerRange:DWORD
EXTERN WorkingDamageLimit:DWORD
EXTERN WaterPressureThreshold:DWORD
IFDEF POLICY_TIMING
EXTERN FarmAutomationHookOpcode:BYTE
EXTERN FarmPriorityWaterOpcode:BYTE
EXTERN ReadFarmAutomationInterval:PROC
ENDIF

_TEXT SEGMENT

PUBLIC ScheduleFertilizer
ScheduleFertilizer PROC
    sub rsp, 68h
    mov [rsp + 20h], rcx          ; Crop pointer.
    mov [rsp + 28h], edx          ; Fertilizer selected by native policy.
    mov eax, [rcx + 40h]
    lea r8d, [rax - 175h]
    cmp r8d, 3
    jbe supported_crop
    lea r8d, [rax - 17Eh]
    cmp r8d, 2
    ja original_job
supported_crop:
    cmp byte ptr [rcx + 1E8h], 1  ; A live, planted crop.
    jne original_job
    cmp byte ptr [rcx + 6Ch], 0
    jne original_job
    cmp byte ptr [rcx + 70h], 0
    jne original_job
    mov rax, Game
    test rax, rax
    jz original_job
    mov rax, [rax + 198h]
    test rax, rax
    jz original_job
    mov [rsp + 30h], rax          ; This crop's world.
    cvttss2si r8d, dword ptr [rcx + 48h]
    cvttss2si r9d, dword ptr [rcx + 4Ch]
    cmp r8d, [rax + 60h]
    jae original_job
    cmp r9d, [rax + 64h]
    jae original_job
    mov [rsp + 38h], r8d
    mov [rsp + 3Ch], r9d

    ; World time is counted in minutes. Both automatic paths share the 06:00 anchor.
IFDEF POLICY_TIMING
    mov dword ptr [rsp + 44h], 720
    cmp FarmAutomationHookOpcode, 0F8h
    jne load_phase
    call ReadFarmAutomationInterval
    lea edx, [rax - 30]
    cmp edx, 1410
    ja load_phase
    mov [rsp + 44h], eax
load_phase:
    mov rax, [rsp + 30h]
    cvttsd2si eax, qword ptr [rax + 80h]
    test eax, eax
    js original_job
    sub eax, 360
    cdq
    mov r8d, [rsp + 44h]
    idiv r8d
    test edx, edx
    jns phase_ready
    add edx, r8d
phase_ready:
    mov rcx, [rsp + 20h]
ELSE
    cvttsd2si eax, qword ptr [rax + 80h]
    cmp eax, 7FFFFE97h
    ja original_job
    add eax, 360
    xor edx, edx
    mov r8d, 720
    div r8d
ENDIF
    mov [rsp + 40h], edx
IFDEF POLICY_TIMING
    mov eax, 60
    cmp r8d, 120
    jge check_spray_window
    mov eax, r8d
    shr eax, 1
check_spray_window:
    cmp edx, eax
ELSE
    cmp edx, 60
ENDIF
    jb check_active_spray

    ; One unfertilized crop grows by at most 2 units per native game minute.
    ; Leave sufficient headroom for the next cycle before suppressing a job.
IFDEF POLICY_TIMING
    mov eax, [rsp + 44h]
    inc eax
ELSE
    mov eax, 721
ENDIF
    sub eax, edx
    add eax, eax
    cvtsi2ss xmm0, eax
    mov rax, [rcx + 268h]
    test rax, rax
    jz original_job
    movss xmm1, dword ptr [rax]
    subss xmm1, dword ptr [rcx + 244h]
    ucomiss xmm1, xmm0
    jbe original_job
    jmp check_room

check_active_spray:
    ; The first two minutes allow for update order. After that, a crop which
    ; has not just received water remains eligible for native worker orders.
    cmp edx, 2
    jb check_room
    mov rax, [rsp + 30h]
    cvtsd2ss xmm0, qword ptr [rax + 80h]
    ucomiss xmm0, dword ptr [rcx + 25Ch]
    jne original_job
    jp original_job

check_room:
    mov rcx, [rsp + 30h]
    mov edx, [rsp + 38h]
    mov r8d, [rsp + 3Ch]
    call FindRoomAtTile
    test rax, rax
    jz original_job
    cmp byte ptr [rax + 0C2h], 0
    jne original_job
    mov rcx, [rsp + 20h]
    mov rdx, [rcx + 268h]
    test rdx, rdx
    jz original_job
    mov edx, [rdx + 28h]
    cmp [rax + 38h], edx
    jne original_job

    ; An existing explicit or assigned work order belongs to the base game.
    mov rcx, [rsp + 30h]
    mov edx, [rsp + 38h]
    mov r8d, [rsp + 3Ch]
    call FindLocalFertilizerPlan
    cmp eax, -1
    jne original_job
    mov rcx, [rsp + 30h]
    mov edx, [rsp + 38h]
    mov r8d, [rsp + 3Ch]
    call FindNearbySprinkler
    test rax, rax
    jz original_job
    mov [rsp + 48h], rax

    cmp dword ptr [rsp + 40h], 60
    jae check_stock
    cmp byte ptr [rax + 250h], 0
    je check_first_update
    mov rcx, [rsp + 30h]
    mov rdx, [rsp + 20h]
    cvtsd2ss xmm0, qword ptr [rcx + 80h]
    ucomiss xmm0, dword ptr [rdx + 25Ch]
    jp original_job
    jne original_job
    ; Handles fertilizer delivered after the cycle's first spray. The shared
    ; supplier and application code still consume one unit after success only.
    mov rdx, rax
    mov r8d, [rsp + 38h]
    mov r9d, [rsp + 3Ch]
    call FertilizeTile
    mov rcx, [rsp + 30h]
    mov rdx, [rsp + 20h]
    add rdx, 248h
    call ResolveObject
    test rax, rax
    jnz deferred
    jmp original_job

check_first_update:
    cmp dword ptr [rsp + 40h], 2
    jae original_job
check_stock:
IFDEF POLICY_TIMING
    ; Let the shared job gate limit the number of plots waiting for a pulse.
    cmp FarmPriorityWaterOpcode, 0E9h
    je original_job
ENDIF
    mov rcx, [rsp + 30h]
    mov rdx, [rsp + 48h]
    mov r8d, [rsp + 28h]
    mov r9, [rsp + 20h]
    call FindShedStock
    test rax, rax
IFDEF POLICY_TIMING
    jz original_job
    mov edx, [rax + 40h]
    cmp edx, 2
    jne stock_kind_ready
    mov edx, [rax + 238h]
stock_kind_ready:
    cmp edx, [rsp + 28h]
    je deferred
ELSE
    jnz deferred
ENDIF

original_job:
    mov rcx, [rsp + 20h]
    mov edx, [rsp + 28h]
    add rsp, 68h
    jmp OriginalPlantJob
deferred:
    add rsp, 68h
    ret
ScheduleFertilizer ENDP

PUBLIC FindNearbySprinkler
FindNearbySprinkler PROC
IFDEF POLICY_TIMING
    xor r9d, r9d
    jmp FindNearbySprinklerForPulse
FindNearbySprinkler ENDP

PUBLIC FindNearbySprinklerForPulse
FindNearbySprinklerForPulse PROC
ENDIF
    sub rsp, 68h
    mov [rsp + 20h], rcx
    mov [rsp + 28h], edx
    mov [rsp + 2Ch], r8d
IFDEF POLICY_TIMING
    mov [rsp + 50h], r9b          ; Require a device whose current pulse has not run.
ENDIF
    lea eax, [r8 - 2]
    mov [rsp + 30h], eax
next_row:
    mov eax, [rsp + 30h]
    mov ecx, [rsp + 2Ch]
    add ecx, 2
    cmp eax, ecx
    jg no_sprinkler
    mov rdx, [rsp + 20h]
    cmp eax, [rdx + 64h]
    jae advance_row
    imul eax, dword ptr [rdx + 60h]
    mov [rsp + 34h], eax
    mov eax, [rsp + 28h]
    sub eax, 2
    mov [rsp + 38h], eax
next_tile:
    mov eax, [rsp + 38h]
    mov ecx, [rsp + 28h]
    add ecx, 2
    cmp eax, ecx
    jg advance_row
    mov rcx, [rsp + 20h]
    cmp eax, [rcx + 60h]
    jae advance_tile
    add eax, [rsp + 34h]
    cdqe
    imul rdx, rax, 0E0h
    add rdx, [rcx + 48E8h]
    mov [rsp + 40h], rdx
    mov dword ptr [rsp + 3Ch], 0
next_object:
    mov rdx, [rsp + 40h]
    mov eax, [rsp + 3Ch]
    cmp eax, [rdx + 5Ch]
    jge advance_tile
    inc dword ptr [rsp + 3Ch]
    mov rcx, [rdx + 68h]
    cmp byte ptr [rcx + rax], 0
    je next_object
    mov rdx, [rdx + 60h]
    lea rdx, [rdx + rax * 8]
    mov rcx, [rsp + 20h]
    call ResolveObject
    test rax, rax
    jz next_object
    cmp dword ptr [rax + 40h], 18Bh ; Native outdoor sprayer factory case.
    jne next_object
IFDEF POLICY_TIMING
    cmp byte ptr [rax + 1E8h], 1
    jne next_object
    cmp byte ptr [rsp + 50h], 0
    je check_sprinkler_range
    cmp byte ptr [rax + 250h], 0
    jne next_object

check_sprinkler_range:
ENDIF
    ; Replicate the exact start and exclusive end of native WateringArea.
    movss xmm2, SprinklerRange
    movss xmm0, dword ptr [rax + 48h]
    movaps xmm1, xmm0
    subss xmm1, xmm2
    cvttss2si ecx, xmm1
    mov edx, [rsp + 28h]
    cmp edx, ecx
    jl next_object
    addss xmm0, xmm2
    cvtsi2ss xmm1, edx
    ucomiss xmm0, xmm1
    jbe next_object
    movss xmm0, dword ptr [rax + 4Ch]
    movaps xmm1, xmm0
    subss xmm1, xmm2
    cvttss2si ecx, xmm1
    mov edx, [rsp + 2Ch]
    cmp edx, ecx
    jl next_object
    addss xmm0, xmm2
    cvtsi2ss xmm1, edx
    ucomiss xmm0, xmm1
    jbe next_object

    mov [rsp + 48h], rax
    mov rcx, [rsp + 20h]
    mov rdx, rax
    call CanSprinklerWater
    test eax, eax
    jz next_object
    mov rax, [rsp + 48h]
    add rsp, 68h
    ret
advance_tile:
    inc dword ptr [rsp + 38h]
    jmp next_tile
advance_row:
    inc dword ptr [rsp + 30h]
    jmp next_row
no_sprinkler:
    xor eax, eax
    add rsp, 68h
    ret
IFDEF POLICY_TIMING
FindNearbySprinklerForPulse ENDP
ELSE
FindNearbySprinkler ENDP
ENDIF

PUBLIC CanSprinklerWater
CanSprinklerWater PROC
    sub rsp, 48h
    cmp byte ptr [rdx + 6Ch], 0
    jne unavailable
    cmp byte ptr [rdx + 70h], 0
    jne unavailable
    cmp dword ptr [rdx + 0A8h], 0
    jne unavailable
    cmp byte ptr [rdx + 252h], 0
    jne unavailable
    movss xmm0, WorkingDamageLimit
    ucomiss xmm0, dword ptr [rdx + 68h]
    jb unavailable
    cmp byte ptr [rcx + 45F1h], 0
    je available
    cmp byte ptr [rdx + 251h], 0   ; Last native water readiness.
    je unavailable
    cvttss2si r8d, dword ptr [rdx + 4Ch]
    cvttss2si edx, dword ptr [rdx + 48h]
    lea rcx, [rcx + 1628h]
    call WaterTile
    ; Read the same pressure components as native readiness, without writing
    ; water consumption or repeating the weather/random-state update.
    movss xmm0, dword ptr [rax + 18h]
    movss xmm1, dword ptr [rax + 14h]
    mulss xmm0, xmm0
    mulss xmm1, xmm1
    addss xmm0, xmm1
    ucomiss xmm0, WaterPressureThreshold
    jb unavailable
available:
    mov eax, 1
    add rsp, 48h
    ret
unavailable:
    xor eax, eax
    add rsp, 48h
    ret
CanSprinklerWater ENDP

_TEXT ENDS
END
