option casemap:none

EXTERN Animate:PROC
EXTERN Water:PROC
EXTERN WateringArea:PROC
EXTERN Game:QWORD
EXTERN ResolveObject:PROC
EXTERN ResolveRoom:PROC
EXTERN GrowthStageAllowsFertilizing:PROC
EXTERN InstallObject:PROC
EXTERN FertilizerInstalled:PROC
EXTERN FinishInstallation:PROC
EXTERN RemoveObject:PROC
EXTERN ChangeCrateCount:PROC
EXTERN CancelJob:PROC
EXTERN FindShedStock:PROC
IFDEF POLICY_KIND
EXTERN FinishSprinklerReservation:PROC
EXTERN CanUseIdleShedBinding:PROC
ENDIF
EXTERN FreeVector:PROC
IFDEF POLICY_KIND
EXTERN FarmPriorityWaterOpcode:BYTE
ENDIF

_TEXT SEGMENT

PUBLIC StartWatering
StartWatering PROC
    ; Stock update reaches this branch once on an eligible spray activation.
    mov dword ptr [rbx + 244h], 0
    mov byte ptr [rbx + 250h], 1
    mov rcx, rbx
    call Water
    mov rcx, rbx
    call FertilizeSpray
    jmp Animate
StartWatering ENDP

PUBLIC FertilizeSpray
FertilizeSpray PROC
    sub rsp, 68h
    mov [rsp + 38h], rcx
    mov rax, Game
    mov rax, [rax + 198h]
IFDEF POLICY_KIND
    mov edx, [rax + 46B4h]
    dec edx
    cmp edx, 1
    ja end_area
ENDIF
    mov [rsp + 40h], rax
    xor eax, eax
    mov [rsp + 48h], rax
    mov [rsp + 50h], rax
    lea rdx, [rsp + 48h]
    call WateringArea
    mov rax, [rsp + 48h]
    mov [rsp + 58h], rax
    mov eax, [rsp + 54h]
    mov [rsp + 60h], eax

area_loop:
    cmp dword ptr [rsp + 60h], 0
    jle free_area
    mov rax, [rsp + 58h]
    mov r8d, [rax]
    mov r9d, [rax + 4]
    mov rcx, [rsp + 40h]
    mov rdx, [rsp + 38h]
    call FertilizeTile
    add qword ptr [rsp + 58h], 0Ch
    dec dword ptr [rsp + 60h]
    jmp area_loop

free_area:
    mov rcx, [rsp + 48h]
    test rcx, rcx
    je end_area
    call FreeVector
end_area:
    add rsp, 68h
    ret
FertilizeSpray ENDP

PUBLIC FertilizeTile
FertilizeTile PROC
    sub rsp, 0B8h
    cmp r8d, [rcx + 60h]
    jae end_tile
    cmp r9d, [rcx + 64h]
    jae end_tile
IFDEF POLICY_KIND
    mov eax, [rcx + 46B4h]
    mov r10d, 174h              ; Policy: compost.
    cmp eax, 1
    je save_policy_kind
    cmp eax, 2
    jne end_tile                ; Off or an unknown policy value.
    mov r10d, 1AAh              ; Policy: high-quality fertilizer.
save_policy_kind:
    mov [rsp + 9Ch], r10d
ENDIF
    mov [rsp + 38h], rcx          ; Active World.
    mov [rsp + 40h], rdx          ; Sprinkler causing this spray.
    mov [rsp + 94h], r8d
    mov [rsp + 98h], r9d
    mov eax, [rcx + 60h]
    imul eax, r9d
    add eax, r8d
    cdqe
    imul rdx, rax, 0E0h
    add rdx, [rcx + 48E8h]
    mov [rsp + 48h], rdx
IFDEF POLICY_KIND
    mov dword ptr [rsp + 20h], 1 ; Only an actual pulse may install a dose.
ENDIF
    call FindWateredCrop
    test rax, rax
    je end_tile
    mov [rsp + 50h], rax

    mov rcx, [rsp + 48h]
    call ResolveRoom
    test rax, rax
    je end_tile
    cmp byte ptr [rax + 0C2h], 0
    jne end_tile
    mov rcx, [rsp + 50h]
    mov rdx, [rcx + 268h]
    test rdx, rdx
    je end_tile
    mov edx, [rdx + 28h]          ; Native crop's required room type.
    cmp [rax + 38h], edx
    jne end_tile
    call GrowthStageAllowsFertilizing
    test al, al
    je end_tile

    mov rcx, [rsp + 38h]
    mov rdx, [rsp + 50h]
    add rdx, 248h
    call ResolveObject
    test rax, rax
    jne end_tile

    mov rcx, [rsp + 38h]
    mov edx, [rsp + 94h]
    mov r8d, [rsp + 98h]
    call FindLocalFertilizerPlan
IFDEF POLICY_KIND
    cmp eax, -1                 ; A new sprinkler dose needs no existing plan.
    je save_strict_plan
    cmp FarmPriorityWaterOpcode, 0E9h
    sete r9b
    movzx r9d, r9b
    test r9d, r9d
    jnz check_equivalent_plan
    cmp eax, -2                 ; Ordinary unclaimed work stays native without Priority.
    jne end_tile
check_equivalent_plan:
    mov rcx, [rsp + 38h]
    mov edx, [rsp + 94h]
    mov r8d, [rsp + 98h]
    call FindEquivalentFertilizerPlan
    test eax, eax
    js end_tile
    cmp edx, [rsp + 9Ch]
    jne end_tile
save_strict_plan:
    mov [rsp + 88h], eax
    mov [rsp + 8Ch], edx
    mov r8d, [rsp + 9Ch]
    mov rcx, [rsp + 38h]         ; Equivalent-plan resolution may clobber World in RCX.
ELSE
    cmp eax, -2
    je end_tile
    mov [rsp + 88h], eax
    mov [rsp + 8Ch], edx
    mov r8d, edx
    test r8d, r8d
    jne use_plan_kind
IFDEF QUALITY_FIRST
    mov r8d, 1AAh                ; Pick premium stock first for a sprinkler's own application.
ELSE
    mov r8d, 174h
    mov edx, 1AAh
    cmp dword ptr [rcx + 46B4h], 2
    cmove r8d, edx
ENDIF
use_plan_kind:
ENDIF
    mov rdx, [rsp + 40h]
    mov r9, [rsp + 50h]
IFDEF POLICY_KIND
    mov eax, [rsp + 88h]
    mov [rsp + 20h], eax        ; Exact native plan ID, or -1 for an application without a job.
ENDIF
    call FindShedStock
    test rax, rax
    je end_tile
    mov [rsp + 58h], rax
    mov rdx, [rax + 38h]
    mov [rsp + 60h], rdx          ; Copy the source handle for safe removal.
    mov edx, [rax + 40h]
    cmp edx, 2
    jne loose_stock
    cmp dword ptr [rax + 23Ch], 0
    jle end_tile
    mov edx, [rax + 238h]
loose_stock:
    cmp edx, 174h
    je valid_stock
    cmp edx, 1AAh
    jne end_tile
valid_stock:
IFDEF POLICY_KIND
    ; The old stock resolver can return other-kind stock as a compatibility fallback.
    cmp edx, [rsp + 9Ch]
    jne end_tile
ELSE
    mov eax, [rsp + 8Ch]
    test eax, eax
    je place_dose
    cmp eax, edx
    jne end_tile
ENDIF

place_dose:
    mov [rsp + 90h], edx
    mov qword ptr [rsp + 68h], -1
    mov qword ptr [rsp + 78h], 0
    mov dword ptr [rsp + 7Ch], 3F800000h
    mov dword ptr [rsp + 28h], edx
    mov byte ptr [rsp + 30h], 0   ; Silent stock install.
    lea rax, [rsp + 78h]
    mov [rsp + 20h], rax
    lea rdx, [rsp + 68h]
    mov rcx, [rsp + 38h]
    add rcx, 0E4h
    mov r8d, [rsp + 94h]
    mov r9d, [rsp + 98h]
    call InstallObject
    mov rcx, [rsp + 38h]
    lea rdx, [rsp + 68h]
    call ResolveObject
    test rax, rax
    je end_tile
    mov [rsp + 70h], rax
    mov edx, [rsp + 90h]
    cmp dword ptr [rax + 40h], edx
    jne rollback_dose

    ; The single new dose must be linked by the stock installation callback
    ; before taking a unit from the native Shed.
    mov rcx, [rsp + 50h]
    mov qword ptr [rcx + 248h], -1
    mov rcx, rax
    call FertilizerInstalled
    mov rcx, [rsp + 50h]
    mov rdx, [rsp + 68h]
    cmp [rcx + 248h], rdx
    jne rollback_dose

    mov rcx, [rsp + 38h]
    mov edx, [rsp + 94h]
    mov r8d, [rsp + 98h]
IFDEF POLICY_KIND
    cmp dword ptr [rsp + 88h], 0
    jl recheck_new_dose
    cmp FarmPriorityWaterOpcode, 0E9h
    sete r9b
    movzx r9d, r9b
    call FindEquivalentFertilizerPlan
    jmp compare_plan
recheck_new_dose:
ENDIF
    call FindLocalFertilizerPlan
IFDEF POLICY_KIND
compare_plan:
ENDIF
    cmp eax, [rsp + 88h]
    jne rollback_dose
    cmp edx, [rsp + 8Ch]
    jne rollback_dose

    mov rcx, [rsp + 70h]
    call FinishInstallation
    mov rcx, [rsp + 58h]
    cmp dword ptr [rcx + 40h], 2
    jne consume_loose
    mov edx, -1
    call ChangeCrateCount
    jmp finish_plan

consume_loose:
    mov rcx, [rsp + 38h]
    lea rdx, [rsp + 60h]
    call RemoveObject

finish_plan:
IFDEF POLICY_KIND
    mov rcx, [rsp + 38h]
    mov edx, [rsp + 94h]
    mov r8d, [rsp + 98h]
    mov r9d, [rsp + 90h]
    call FinishSprinklerReservation
ENDIF
    mov edx, [rsp + 88h]
    test edx, edx
    js end_tile
    mov rcx, [rsp + 38h]
    add rcx, 0E8h
    call CancelJob
    jmp end_tile

rollback_dose:
    mov rcx, [rsp + 50h]
    mov rdx, [rsp + 68h]
    cmp [rcx + 248h], rdx
    jne remove_dose
    mov qword ptr [rcx + 248h], -1
remove_dose:
    mov rcx, [rsp + 38h]
    lea rdx, [rsp + 68h]
    call RemoveObject
end_tile:
    add rsp, 0B8h
    ret
FertilizeTile ENDP

PUBLIC FindWateredCrop
FindWateredCrop PROC
    sub rsp, 68h
    mov [rsp + 38h], rcx
    mov [rsp + 40h], rdx
    mov [rsp + 58h], r8d
    mov [rsp + 5Ch], r9d
IFDEF POLICY_KIND
    movzx eax, byte ptr [rsp + 90h]  ; Fifth argument: require current watering timestamp.
    mov [rsp + 60h], eax
ENDIF
    xor eax, eax
    mov [rsp + 48h], rax
    mov [rsp + 50h], eax

object_loop:
    mov rdx, [rsp + 40h]
    mov eax, [rsp + 50h]
    cmp eax, [rdx + 5Ch]
    jge found_crop
    inc dword ptr [rsp + 50h]
    mov rcx, [rdx + 68h]
    cmp byte ptr [rcx + rax], 0
    je object_loop
    mov rdx, [rdx + 60h]
    lea rdx, [rdx + rax*8]
    mov rcx, [rsp + 38h]
    call ResolveObject
    test rax, rax
    je object_loop
    mov ecx, [rax + 40h]
    cmp ecx, 174h
    je existing_fertilizer
    cmp ecx, 1AAh
    je existing_fertilizer
    lea edx, [rcx - 175h]
    cmp edx, 3
    jbe possible_crop
    lea edx, [rcx - 17Eh]
    cmp edx, 2
    ja object_loop

possible_crop:
    cmp byte ptr [rax + 1E8h], 1
    jne object_loop
    cmp byte ptr [rax + 6Ch], 0
    jne object_loop
    cmp byte ptr [rax + 70h], 0
    jne object_loop
    cmp dword ptr [rax + 68h], 0
    jne object_loop
    cvttss2si edx, dword ptr [rax + 48h]
    cmp edx, [rsp + 58h]
    jne object_loop
    cvttss2si edx, dword ptr [rax + 4Ch]
    cmp edx, [rsp + 5Ch]
    jne object_loop
IFDEF POLICY_KIND
    cmp dword ptr [rsp + 60h], 0
    je qualifying_crop
ENDIF
    ; Native watering has just written this game minute into LastWateredTime.
    mov rcx, [rsp + 38h]
    cvtsd2ss xmm0, qword ptr [rcx + 80h]
    ucomiss xmm0, dword ptr [rax + 25Ch]
    jp object_loop
    jne object_loop
IFDEF POLICY_KIND
qualifying_crop:
ENDIF
    cmp qword ptr [rsp + 48h], 0
    jne blocked_tile
    mov [rsp + 48h], rax
    jmp object_loop

existing_fertilizer:
    cmp byte ptr [rax + 1E8h], 0
    je object_loop
blocked_tile:
    xor eax, eax
    jmp end_crop
found_crop:
    mov rax, [rsp + 48h]
end_crop:
    add rsp, 68h
    ret
FindWateredCrop ENDP

PUBLIC FindLocalFertilizerPlan
FindLocalFertilizerPlan PROC
    ; Keep native work already carrying an assignment or a material handle.
    ; Return one unclaimed install ID/type, -1 for none, or -2 for conflict.
    mov eax, [rcx + 60h]
    imul eax, r8d
    add eax, edx
    mov r10, [rcx + 1A0h]
    mov r9d, edx
    xor edx, edx
    test r10, r10
    je no_plan
    movsxd rax, eax
    mov r10, [r10 + rax*8]
    test r10, r10
    je no_plan
    movsxd rax, dword ptr [r10 + 0Ch]
    test rax, rax
    jle no_plan
    mov r10, [r10]
    lea rax, [r10 + rax*8]
    mov [rsp + 8], rax
    mov dword ptr [rsp + 10h], -1

plan_loop:
    mov r11, [r10]
    cmp dword ptr [r11 + 20h], 2
    jne next_plan
    cmp [r11 + 24h], r9d
    jne next_plan
    cmp [r11 + 28h], r8d
    jne next_plan
    mov eax, [r11 + 4Ch]
    cmp eax, 174h
    je fertilizer_plan
    cmp eax, 1AAh
    jne next_plan
fertilizer_plan:
    test edx, edx
    jne blocked_plan
    cmp qword ptr [r11 + 70h], -1
    jne blocked_plan
    cmp qword ptr [r11 + 78h], -1
    jne blocked_plan
    cmp qword ptr [r11 + 80h], -1
    jne blocked_plan
    cmp qword ptr [r11 + 0B8h], -1
    jne blocked_plan
    cmp qword ptr [r11 + 0C0h], -1
    jne blocked_plan
    mov edx, eax
    mov eax, [r11 + 18h]
    mov [rsp + 10h], eax
next_plan:
    add r10, 8
    cmp r10, [rsp + 8]
    jb plan_loop
    mov eax, [rsp + 10h]
    ret
blocked_plan:
    mov eax, -2
    ret
no_plan:
    mov eax, -1
    ret
FindLocalFertilizerPlan ENDP

IFDEF POLICY_KIND
PUBLIC FindEquivalentFertilizerPlan
FindEquivalentFertilizerPlan PROC
    sub rsp, 48h
    mov [rsp + 20h], rcx
    mov qword ptr [rsp + 28h], 0
    mov [rsp + 30h], r9b        ; Priority may also fulfill a fresh automatic plan.
    mov eax, [rcx + 60h]
    imul eax, r8d
    add eax, edx
    mov r10, [rcx + 1A0h]
    test r10, r10
    jz keep_plan
    cdqe
    mov r10, [r10 + rax * 8]
    test r10, r10
    jz keep_plan
    movsxd rax, dword ptr [r10 + 0Ch]
    test rax, rax
    jle keep_plan
    mov r10, [r10]
    lea r9, [r10 + rax * 8]
inspect_plan:
    mov r11, [r10]
    cmp dword ptr [r11 + 20h], 2
    jne advance_plan
    cmp [r11 + 24h], edx
    jne advance_plan
    cmp [r11 + 28h], r8d
    jne advance_plan
    mov eax, [r11 + 4Ch]
    cmp eax, 174h
    je matching_plan
    cmp eax, 1AAh
    jne advance_plan
matching_plan:
    cmp qword ptr [rsp + 28h], 0  ; Conflicting fertilizer plans stay native.
    jne keep_plan
    cmp word ptr [r11 + 40h], 0  ; Native HighPri / PlayerPri.
    jne keep_plan
    cmp byte ptr [r11 + 43h], 0  ; Native PlayerIssued.
    jne keep_plan
    cmp byte ptr [r11 + 58h], 0  ; Native InProg is independent of the assignment handles.
    jne keep_plan
    cmp dword ptr [r11 + 5Ch], 0  ; Native WorkDone.
    jne keep_plan
    cmp qword ptr [r11 + 70h], -1
    jne keep_plan
    cmp qword ptr [r11 + 78h], -1
    jne keep_plan
    cmp qword ptr [r11 + 80h], -1
    jne keep_plan
    cmp qword ptr [r11 + 0B8h], -1
    jne keep_plan
    mov [rsp + 28h], r11
advance_plan:
    add r10, 8
    cmp r10, r9
    jb inspect_plan
    mov rdx, [rsp + 28h]
    test rdx, rdx
    jz keep_plan
    cmp qword ptr [rdx + 0C0h], -1
    jne resolve_material
    cmp byte ptr [rsp + 30h], 0
    je keep_plan
    mov r11, rdx
    jmp same_plan
resolve_material:
    add rdx, 0C0h
    mov rcx, [rsp + 20h]
    call ResolveObject
    test rax, rax
    jz keep_plan
    cmp dword ptr [rax + 40h], 2
    jne keep_plan
    cmp dword ptr [rax + 23Ch], 0
    jle keep_plan
    cmp qword ptr [rax + 98h], -1
    je inspect_loose_material
    cmp byte ptr [rsp + 30h], 0
    je keep_plan
    mov rcx, [rsp + 20h]
    mov rdx, [rsp + 28h]
    call CanUseIdleShedBinding  ; Same job, same shed, and no active native use of the box.
    test al, al
    jz keep_plan
    mov r11, [rsp + 28h]
    jmp same_plan
inspect_loose_material:
    cmp byte ptr [rax + 1E8h], 1
    jne keep_plan
    cmp byte ptr [rax + 6Ch], 0
    jne keep_plan
    cmp byte ptr [rax + 70h], 0
    jne keep_plan
    mov r11, [rsp + 28h]
    mov edx, [r11 + 4Ch]
    cmp [rax + 238h], edx
    jne keep_plan
    cmp byte ptr [rsp + 30h], 0
    jne same_plan
    movss xmm1, dword ptr [rax + 240h]  ; Stock LastAccess, in game minutes.
    xorps xmm2, xmm2
    ucomiss xmm1, xmm2
    jbe keep_plan
    mov rcx, [rsp + 20h]
    cvtsd2ss xmm0, qword ptr [rcx + 80h]
    subss xmm0, xmm1
    mov eax, 44B40000h            ; One full game day without access.
    movd xmm2, eax
    ucomiss xmm0, xmm2
    jb keep_plan
same_plan:
    mov edx, [r11 + 4Ch]
    mov eax, [r11 + 18h]
    add rsp, 48h
    ret
keep_plan:
    xor edx, edx
    mov eax, -2
    add rsp, 48h
    ret
FindEquivalentFertilizerPlan ENDP
ENDIF

_TEXT ENDS
END
