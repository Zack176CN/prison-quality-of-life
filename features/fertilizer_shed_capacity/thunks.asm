option casemap:none

EXTERN Game:QWORD
EXTERN ObjectDefinitions:QWORD
EXTERN ObjectDefinitionCount:DWORD
EXTERN ResolveObject:PROC
EXTERN ScanSlots:PROC
EXTERN NoAcceptableSlot:PROC
EXTERN SlotWithinLimit:PROC
EXTERN NextSlot:PROC
EXTERN IntakeAnySlot:PROC
EXTERN IntakeRequestedSlot:PROC
EXTERN RejectIntake:PROC
EXTERN ShedMergeReturn:PROC
EXTERN ContinueMerge:PROC

ShedKind EQU 179h
CompostKind EQU 174h
PremiumKind EQU 1AAh
FertilizerCapacity EQU 2000

_TEXT SEGMENT

PUBLIC AdmissionLimit
AdmissionLimit PROC
    ; This is the stock virtual slot search. Keep its reservation checks.
    mov rcx, [rsp + 60h]
    cmp dword ptr [rcx + 40h], ShedKind
    jne slot_search
    cmp r15d, CompostKind
    je check_admission
    cmp r15d, PremiumKind
    jne slot_search
check_admission:
    mov edx, [rsp + 78h]
    xor r8d, r8d
    mov r9d, r15d
    call HasShedFertilizerRoom
    test al, al
    jz no_slot
slot_search:
    mov r11, [rsp + 60h]
    mov r10, Game
    jmp ScanSlots
no_slot:
    jmp NoAcceptableSlot
AdmissionLimit ENDP

PUBLIC ShedSlotLimit
ShedSlotLimit PROC
    mov eax, [rsp + 78h]
    add eax, r8d
    cmp dword ptr [r11 + 40h], ShedKind
    jne stock_slot_limit
    cmp r15d, CompostKind
    je fertilizer_slot_limit
    cmp r15d, PremiumKind
    jne stock_slot_limit
fertilizer_slot_limit:
    cmp eax, FertilizerCapacity
    jg skip_slot
    jmp SlotWithinLimit
stock_slot_limit:
    cmp eax, [r14 + 5Ch]
    jge skip_slot
    jmp SlotWithinLimit
skip_slot:
    jmp NextSlot
ShedSlotLimit ENDP

PUBLIC IntakeLimit
IntakeLimit PROC
    ; Recheck this fertilizer's total at commit after other possible deliveries.
    cmp dword ptr [rsi + 40h], ShedKind
    jne stock_intake
    mov rbx, r10                 ; World register; stock clears RBX next.
    mov rcx, r13
    call FertilizerUnits
    test eax, eax
    js invalid_intake
    jz continue_intake
    mov r9d, edx                 ; FertilizerUnits returns the resolved product in EDX.
    mov rcx, rsi
    mov edx, eax
    mov r8, r13
    call HasShedFertilizerRoom
    test al, al
    jz invalid_intake
continue_intake:
    mov r10, rbx
    mov edx, ShedKind            ; Stock still tests the destination kind below.
stock_intake:
    xor ebx, ebx
    cmp r15d, 3E8h
    jne exact_intake
    jmp IntakeAnySlot
exact_intake:
    jmp IntakeRequestedSlot
invalid_intake:
    jmp RejectIntake
IntakeLimit ENDP

PUBLIC MergeLimit
MergeLimit PROC
    mov r9d, [rax + 5Ch]
    lea rcx, ShedMergeReturn
    cmp [rsp + 38h], rcx
    jne resume_merge
    mov rcx, [rsp + 30h]         ; The caller's original RSI is the container.
    cmp dword ptr [rcx + 40h], ShedKind
    jne resume_merge
    mov rax, [rcx + 38h]
    cmp [rbp + 98h], rax         ; Existing stack belongs to this precise Shed.
    jne resume_merge
    mov eax, edx
    cmp eax, 2
    jne merge_kind
    mov eax, [rbx + 238h]
merge_kind:
    cmp eax, CompostKind
    je fertilizer_merge
    cmp eax, PremiumKind
    jne resume_merge
fertilizer_merge:
    mov r9d, FertilizerCapacity
resume_merge:
    cmp r8d, 2
    jmp ContinueMerge
MergeLimit ENDP

PUBLIC HasShedFertilizerRoom
HasShedFertilizerRoom PROC
    sub rsp, 68h
    test edx, edx
    jle too_full
    mov eax, FertilizerCapacity
    sub eax, edx
    js too_full
    mov [rsp + 54h], eax
    mov [rsp + 58h], r8          ; Ignore an exact incoming object already counted here.
    mov [rsp + 60h], r9d         ; Compost and premium each have their own 2,000-unit total.
    mov rax, [rcx + 38h]
    mov [rsp + 38h], rax         ; Shed UID and slot.
    lea rax, [rcx + 0D8h]
    mov [rsp + 48h], rax
    mov rax, Game
    mov rax, [rax + 198h]
    mov [rsp + 40h], rax

    cmp ObjectDefinitionCount, ShedKind
    jle too_full
    mov rax, ObjectDefinitions
    test rax, rax
    jz too_full
    mov eax, [rax + ShedKind * 198h + 7Ch]
    test eax, eax
    jle too_full
    cmp eax, 34
    ja too_full
    mov [rsp + 50h], eax

count_slot:
    mov rcx, [rsp + 40h]
    mov rdx, [rsp + 48h]
    call ResolveObject
    test rax, rax
    jz next_count
    mov rdx, [rsp + 38h]
    cmp [rax + 98h], rdx
    jne next_count
    cmp rax, [rsp + 58h]
    je next_count
    mov rcx, rax
    call FertilizerUnits
    cmp edx, [rsp + 60h]
    jne next_count
    test eax, eax
    js too_full
    sub [rsp + 54h], eax
    js too_full
next_count:
    add qword ptr [rsp + 48h], 8
    dec dword ptr [rsp + 50h]
    jne count_slot
    mov eax, 1
    jmp finish_count
too_full:
    xor eax, eax
finish_count:
    add rsp, 68h
    ret
HasShedFertilizerRoom ENDP

PUBLIC FertilizerUnits
FertilizerUnits PROC
    ; EDX returns the product kind. Bags count as one and Stacks carry a quantity.
    mov edx, [rcx + 40h]
    mov eax, 1
    cmp edx, 2
    je crate_units
    cmp edx, 1
    jne check_fertilizer
    cmp byte ptr [rcx + 23Dh], 0
    jne other_goods
    mov edx, [rcx + 238h]
    jmp check_fertilizer
crate_units:
    mov edx, [rcx + 238h]
    mov eax, [rcx + 23Ch]
check_fertilizer:
    cmp edx, CompostKind
    je done_units
    cmp edx, PremiumKind
    je done_units
other_goods:
    xor eax, eax
done_units:
    ret
FertilizerUnits ENDP

_TEXT ENDS
END
