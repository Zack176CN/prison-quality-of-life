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
EXTERN ShedFertilizerCapacity:DWORD
EXTERN ShedFruitSeedCapacity:DWORD
EXTERN ShedCropSeedCapacity:DWORD

ShedKind EQU 179h
CompostKind EQU 174h
PremiumKind EQU 1AAh

_TEXT SEGMENT

PUBLIC AdmissionLimit
AdmissionLimit PROC
    ; This is the stock virtual slot search. Keep its reservation checks.
    mov rcx, [rsp + 60h]
    cmp dword ptr [rcx + 40h], ShedKind
    jne slot_search
    mov eax, r15d
    call CapacityForKind
    test eax, eax
    jz slot_search
    mov edx, [rsp + 78h]
    xor r8d, r8d
    mov r9d, r15d
    call HasShedStockRoom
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
    cmp dword ptr [r11 + 40h], ShedKind
    jne stock_slot_limit
    mov eax, r15d
    call CapacityForKind
    test eax, eax
    jz stock_slot_limit
    sub eax, [rsp + 78h]
    cmp eax, r8d
    jl skip_slot
    jmp SlotWithinLimit
stock_slot_limit:
    mov eax, [rsp + 78h]
    add eax, r8d
    cmp eax, [r14 + 5Ch]
    jge skip_slot
    jmp SlotWithinLimit
skip_slot:
    jmp NextSlot
ShedSlotLimit ENDP

PUBLIC IntakeLimit
IntakeLimit PROC
    ; Recheck this product's total at commit after other possible deliveries.
    cmp dword ptr [rsi + 40h], ShedKind
    jne stock_intake
    mov rbx, r10                 ; World register; stock clears RBX next.
    mov rcx, r13
    call StockUnits
    mov r9d, edx
    mov edx, eax
    mov eax, r9d
    call CapacityForKind
    test eax, eax
    jz continue_intake
    mov rcx, rsi
    mov r8, r13
    call HasShedStockRoom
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
    call CapacityForKind
    test eax, eax
    cmovnz r9d, eax
resume_merge:
    cmp r8d, 2
    jmp ContinueMerge
MergeLimit ENDP

PUBLIC HasShedStockRoom
HasShedStockRoom PROC
    sub rsp, 68h
    test edx, edx
    jle too_full
    mov eax, r9d
    call CapacityForKind
    sub eax, edx
    js too_full
    mov [rsp + 54h], eax
    mov [rsp + 58h], r8          ; Ignore an exact incoming object already counted here.
    mov [rsp + 60h], r9d         ; Count this exact product only.
    mov rax, [rcx + 38h]
    mov [rsp + 38h], rax         ; Shed UID and slot.
    lea rax, [rcx + 0D8h]
    mov [rsp + 30h], rax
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
    mov rdx, [rsp + 48h]
    mov rax, [rsp + 30h]
    mov r8, [rdx]
compare_previous_slot:
    cmp rax, rdx
    je resolve_slot
    cmp [rax], r8
    je next_count
    add rax, 8
    jmp compare_previous_slot
resolve_slot:
    mov rcx, [rsp + 40h]
    call ResolveObject
    test rax, rax
    jz next_count
    mov rdx, [rsp + 38h]
    cmp [rax + 98h], rdx
    jne next_count
    cmp rax, [rsp + 58h]
    je next_count
    mov rcx, rax
    call StockUnits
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
HasShedStockRoom ENDP

PUBLIC StockUnits
StockUnits PROC
    ; EDX returns the product kind. Bags count as one and Stacks carry a quantity.
    mov edx, [rcx + 40h]
    mov eax, 1
    cmp edx, 2
    je crate_units
    cmp edx, 1
    jne done_units
    cmp byte ptr [rcx + 23Dh], 0
    jne done_units
    mov edx, [rcx + 238h]
    ret
crate_units:
    mov edx, [rcx + 238h]
    mov eax, [rcx + 23Ch]
done_units:
    ret
StockUnits ENDP

PUBLIC CapacityForKind
CapacityForKind PROC
    ; Returns the Shed-only limit, or zero for products handled by the stock code.
    cmp eax, CompostKind
    je fertilizer
    cmp eax, PremiumKind
    je fertilizer
    cmp eax, 175h
    jb stock_capacity
    cmp eax, 178h
    jbe crop_seed
    cmp eax, 17Ah
    jb stock_capacity
    cmp eax, 17Dh
    jbe fruit_seed
    cmp eax, 180h
    jbe crop_seed
    cmp eax, 19Eh
    jb stock_capacity
    cmp eax, 1A2h
    jbe crop_seed
stock_capacity:
    xor eax, eax
    ret
fertilizer:
    mov eax, ShedFertilizerCapacity
    ret
fruit_seed:
    mov eax, ShedFruitSeedCapacity
    ret
crop_seed:
    mov eax, ShedCropSeedCapacity
    ret
CapacityForKind ENDP

_TEXT ENDS
END
