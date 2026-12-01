OPTION CASEMAP:NONE

EXTERN CellSubmitReturn:BYTE
EXTERN RoutingVtable:BYTE
EXTERN CellCallbackVtable:BYTE
EXTERN ApplyCellSnapshot:BYTE
EXTERN PushNativeMessage:PROC

.code

PUBLIC PushOrKeepPendingCell
PushOrKeepPendingCell PROC
    ; The native submitter still owns its critical section. Its frame
    ; consumes 58h, so our return slot adds 8h to the outer call's offset.
    lea rax, [CellSubmitReturn]
    cmp QWORD PTR [rsp+60h], rax
    jne stockPush
    mov r10, QWORD PTR [rcx+20h]       ; Ring entry count.
    test r10, r10
    jz stockPush
    lea rax, [RoutingVtable]
    cmp QWORD PTR [rcx-68h], rax
    jne stockPush
    mov r11, QWORD PTR [rdx+38h]       ; New std::function's bound object.
    test r11, r11
    jz stockPush
    lea r9, [CellCallbackVtable]
    cmp QWORD PTR [r11], r9
    jne stockPush
    lea rax, [ApplyCellSnapshot]
    cmp QWORD PTR [r11+8], rax
    jne stockPush
    lea rax, [rcx-68h]
    cmp QWORD PTR [r11+78h], rax
    jne stockPush

    mov r8, QWORD PTR [rcx+10h]        ; Capacity is a power of two.
    cmp r10, r8
    jae stockPush
    lea rax, [r8-1]
    test r8, rax
    jnz stockPush
    dec r10
    add r10, QWORD PTR [rcx+18h]       ; Tail = head + count - 1.
    and r10, rax
    mov rax, QWORD PTR [rcx+8]
    test rax, rax
    jz stockPush
    mov r10, QWORD PTR [rax+r10*8]
    test r10, r10
    jz stockPush
    mov r10, QWORD PTR [r10+38h]
    test r10, r10
    jz stockPush
    cmp r10, r11
    je stockPush
    cmp QWORD PTR [r10], r9
    jne stockPush
    lea rax, [ApplyCellSnapshot]
    cmp QWORD PTR [r10+8], rax
    jne stockPush
    mov rax, QWORD PTR [r11+78h]
    cmp QWORD PTR [r10+78h], rax
    jne stockPush
    mov rax, QWORD PTR [r11+70h]       ; Both coordinates.
    cmp QWORD PTR [r10+70h], rax
    jne stockPush

    ; Compare every captured byte, including conditional bytes. A mismatch
    ; always preserves the message and exact ordering.
    movdqu xmm0, XMMWORD PTR [r10+10h]
    movdqu xmm1, XMMWORD PTR [r11+10h]
    pcmpeqb xmm0, xmm1
    FOR lane, <20h, 30h, 40h, 50h, 60h>
        movdqu xmm1, XMMWORD PTR [r10+lane]
        movdqu xmm2, XMMWORD PTR [r11+lane]
        pcmpeqb xmm1, xmm2
        pand xmm0, xmm1
    ENDM
    pmovmskb eax, xmm0
    cmp eax, 0FFFFh
    jne stockPush
    ; The original caller continues with notification, scheduling and
    ; destruction of the incoming std::function.
    ret

stockPush:
    jmp PushNativeMessage
PushOrKeepPendingCell ENDP
END
