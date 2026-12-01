OPTION CASEMAP:NONE

EXTERN Game:QWORD
EXTERN QueueFertilizerExactly:PROC
EXTERN MakeTransactionKey:PROC
EXTERN ObjectKeyPrefix:BYTE
EXTERN AddTransaction:PROC
EXTERN FreeString:PROC
EXTERN BindFertilizerOrder:PROC
EXTERN GetFarmOrderDefinition:PROC

MaximumOrderQuantity EQU 2000
MaximumPending EQU 2147483647 - MaximumOrderQuantity

.code

; RCX World, EDX exact crop/ fertilizer kind, R8 installed Shed, R9D units.
; Pending supply and finances use the stock ledger and normal prices.
PUBLIC BuyFertilizer
BuyFertilizer PROC
    sub rsp, 68h
    mov qword ptr [rsp+20h], rcx
    mov dword ptr [rsp+28h], edx
    mov qword ptr [rsp+58h], r8
    mov dword ptr [rsp+60h], r9d
    cmp r9d, MaximumOrderQuantity
    ja unavailable
    test rcx, rcx
    jz unavailable
    mov rax, Game
    test rax, rax
    jz unavailable
    cmp rcx, qword ptr [rax+198h]
    jne unavailable
    mov ecx, edx
    call GetFarmOrderDefinition
    mov rdx, rax
    test rdx, rdx
    jz unavailable
    mov eax, [rdx+68h]
    neg eax
    jo unavailable
    imul eax, dword ptr [rsp+60h]
    jo unavailable
    test eax, eax
    jle unavailable
    mov dword ptr [rsp+2Ch], eax
    mov qword ptr [rsp+30h], rdx

    ; Keep the native pending and purchase counters within their signed range.
    mov r10, qword ptr [rsp+20h]
    mov ecx, dword ptr [rsp+28h]
    lea rdx, [rcx*4+4]
    mov r8, qword ptr [r10+600h]
    mov r9, qword ptr [r10+608h]
    test r8, r8
    jz unavailable
    sub r9, r8
    cmp r9, rdx
    jl unavailable
    cmp dword ptr [r8+rcx*4], MaximumPending
    jg unavailable
    mov r8, qword ptr [r10+660h]
    mov r9, qword ptr [r10+668h]
    test r8, r8
    jz unavailable
    sub r9, r8
    cmp r9, rdx
    jl unavailable
    cmp dword ptr [r8+rcx*4], MaximumPending
    jg unavailable
    mov r8, qword ptr [r10+678h]
    mov r9, qword ptr [r10+680h]
    test r8, r8
    jz unavailable
    sub r9, r8
    cmp r9, rdx
    jl unavailable
    cmp dword ptr [r8+rcx*4], MaximumPending
    jg unavailable
    cmp dword ptr [r10+0D2Ch], MaximumPending
    jg unavailable

    cmp byte ptr [r10+4616h], 0
    jne purchase
    cvtsi2ss xmm0, eax
    movss xmm1, dword ptr [r10+7F0h]
    ucomiss xmm1, xmm0
    jb insufficient_funds

purchase:
    mov rcx, qword ptr [rsp+20h]
    mov edx, dword ptr [rsp+28h]
    mov r8, qword ptr [rsp+58h]
    mov r9d, dword ptr [rsp+60h]
    call BindFertilizerOrder
    test eax, eax
    jz unavailable
    lea rcx, [rsp+38h]
    lea rdx, ObjectKeyPrefix
    mov r8, qword ptr [rsp+30h]
    call MakeTransactionKey
    mov rcx, qword ptr [rsp+20h]
    add rcx, 600h
    mov edx, dword ptr [rsp+28h]
    mov r8d, dword ptr [rsp+60h]
    call QueueFertilizerExactly
    mov rcx, qword ptr [rsp+20h]
    add rcx, 7C0h
    mov edx, dword ptr [rsp+2Ch]
    neg edx
    lea r8, [rsp+38h]
    call AddTransaction
    lea rcx, [rsp+38h]
    call FreeString
    mov eax, 1
    jmp end_purchase

insufficient_funds:
    mov eax, -1
    jmp end_purchase
unavailable:
    xor eax, eax
end_purchase:
    add rsp, 68h
    ret
BuyFertilizer ENDP

END
