option casemap:none

EXTERN FindRoomAtTile:PROC
EXTERN CollectRoomObjects:PROC
EXTERN ResolveObject:PROC
EXTERN FindMaterialJob:PROC
EXTERN ShedAutomationUnits:PROC
EXTERN FreeObjectList:PROC
EXTERN ObjectDefinitions:QWORD
EXTERN ObjectDefinitionCount:DWORD

_TEXT SEGMENT

; RCX world, RDX sprinkler, R8D preferred fertilizer type, R9 optional crop.
; RAX returns a fertilizer object, RDX its shed, and R8D its slot index.
PUBLIC FindShedFertilizer
FindShedFertilizer PROC FRAME
    push rbx
    .pushreg rbx
    push rsi
    .pushreg rsi
    push rdi
    .pushreg rdi
    push r12
    .pushreg r12
    push r13
    .pushreg r13
    push r14
    .pushreg r14
    push r15
    .pushreg r15
    sub rsp, 50h
    .allocstack 50h
    .endprolog

    xor eax, eax
    mov [rsp + 20h], rax         ; Stock room object list.
    mov [rsp + 28h], rax
    mov [rsp + 30h], rax         ; First usable fertilizer of the other type.
    mov [rsp + 38h], rax
    mov [rsp + 40h], rax
    test rcx, rcx
    jz return_result
    test r9, r9
    cmovne rdx, r9
    test rdx, rdx
    jz return_result
    mov rbx, rcx
    mov r14d, r8d
    cvttss2si r8d, dword ptr [rdx + 4Ch]
    cvttss2si edx, dword ptr [rdx + 48h]
    call FindRoomAtTile
    test rax, rax
    jz return_result
    cmp byte ptr [rax + 0C2h], 0
    jne return_result
    mov rsi, rax

    cmp ObjectDefinitionCount, 17Ah
    jl return_result
    mov rax, ObjectDefinitions
    test rax, rax
    jz return_result
    mov eax, [rax + 179h * 198h + 7Ch]
    test eax, eax
    jle return_result
    cmp eax, 34                 ; Capacity of the native handle array before +1E8h.
    ja return_result
    mov [rsp + 44h], eax

    mov rcx, rbx
    lea rdx, [rsi + 30h]
    lea r8, [rsp + 20h]
    mov r9d, 179h               ; Native Shed.
    call CollectRoomObjects
    mov rdi, [rsp + 20h]
    test rdi, rdi
    jz return_result
    movsxd rcx, dword ptr [rsp + 2Ch]
    test ecx, ecx
    jle release_list
    lea rcx, [rdi + rcx*8]
    mov [rsp + 48h], rcx

next_shed:
    mov rcx, rbx
    mov rdx, rdi
    call ResolveObject
    add rdi, 8
    test rax, rax
    jz advance_shed
    cmp dword ptr [rax + 40h], 179h
    jne advance_shed
    cmp byte ptr [rax + 6Ch], 0
    jne advance_shed
    cmp byte ptr [rax + 70h], 0
    jne advance_shed
    cmp dword ptr [rax + 0A8h], 0
    jne advance_shed
    mov r13, rax
    mov rcx, rbx
    cvttss2si edx, dword ptr [rax + 48h]
    cvttss2si r8d, dword ptr [rax + 4Ch]
    call FindRoomAtTile
    cmp rax, rsi                ; Ignore a stale room membership entry.
    jne advance_shed
    xor r12d, r12d

next_slot:
    mov rcx, rbx
    lea rdx, [r13 + r12*8 + 0D8h]
    call ResolveObject
    test rax, rax
    jz advance_slot
    mov rcx, [r13 + 38h]
    cmp [rax + 98h], rcx
    jne advance_slot
    cmp byte ptr [rax + 6Ch], 0
    jne advance_slot
    cmp byte ptr [rax + 70h], 0
    jne advance_slot
    mov ecx, [rax + 40h]
    cmp ecx, 2                  ; A stock crate contains up to ten doses.
    jne inspect_kind
    cmp dword ptr [rax + 23Ch], 0
    jle advance_slot
    mov ecx, [rax + 238h]
inspect_kind:
    cmp ecx, 174h
    je check_quality
    cmp ecx, 1AAh
    jne advance_slot
check_quality:
    mov r15, rax
    cmp ecx, r14d
    je check_reservation
    cmp qword ptr [rsp + 30h], 0
    jne advance_slot
check_reservation:
    mov [rsp + 28h], ecx        ; Temporarily retain its kind after collection.
    lea rcx, [rbx + 0E8h]
    mov rdx, r15
    call FindMaterialJob
    cmp eax, -1
    jne advance_slot
    mov rcx, rbx
    mov rdx, r13
    mov r8, r15
    mov r9d, [rsp + 28h]
    call ShedAutomationUnits
    test eax, eax
    jz advance_slot
    mov [rsp + 30h], r15
    mov [rsp + 38h], r13
    mov [rsp + 40h], r12d
    cmp [rsp + 28h], r14d
    je release_list

advance_slot:
    inc r12d
    cmp r12d, [rsp + 44h]
    jl next_slot
advance_shed:
    cmp rdi, [rsp + 48h]
    jb next_shed

release_list:
    mov rcx, [rsp + 20h]
    call FreeObjectList
return_result:
    mov rax, [rsp + 30h]
    mov rdx, [rsp + 38h]
    mov r8d, [rsp + 40h]
    add rsp, 50h
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    ret
FindShedFertilizer ENDP

_TEXT ENDS
END
