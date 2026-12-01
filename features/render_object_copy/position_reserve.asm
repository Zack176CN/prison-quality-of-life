; Keep only the live position prefix while growing the two CPU render batches.
option casemap:none

EXTERN ReserveFirstGroupSecond:BYTE
EXTERN ReserveFirstGroupFirst:BYTE
EXTERN ReserveSecondGroupFirst:BYTE
EXTERN ReserveSecondGroupSecond:BYTE
EXTERN CpuBatchVtable:BYTE
EXTERN NativeMemmove:PROC
PUBLIC CopyLiveBatchPositions

.code

; RCX/RDX/R8 are the original memmove arguments. The reserve function keeps
; its descriptor in RSI. Its outer return address is under the original
; reserve frame and this call's return address. No new frame is needed.
CopyLiveBatchPositions PROC
    mov r11, QWORD PTR [rsp+40h]
    lea r10, ReserveFirstGroupSecond
    cmp r11, r10
    je checkBatch
    lea r10, ReserveFirstGroupFirst
    cmp r11, r10
    je checkBatch
    lea r10, ReserveSecondGroupFirst
    cmp r11, r10
    je checkBatch
    lea r10, ReserveSecondGroupSecond
    cmp r11, r10
    jne copyPositions

checkBatch:
    lea r10, CpuBatchVtable
    cmp QWORD PTR [rsi], r10
    jne copyPositions
    cmp QWORD PTR [rsi+70h], 0
    jne copyPositions
    test rcx, rcx
    jz copyPositions
    test rdx, rdx
    jz copyPositions
    cmp QWORD PTR [rsi+38h], rdx
    jne copyPositions

    movsxd rax, DWORD PTR [rsi+58h]
    test rax, rax
    jle copyPositions
    lea r10, [rax+rax*2]
    shl r10, 2
    cmp r8, r10
    jne copyPositions

    movsxd r9, DWORD PTR [rsi+5Ch]
    test r9, r9
    js copyPositions
    cmp r9, rax
    jae copyPositions
    lea r8, [r9+r9*2]
    shl r8, 2

copyPositions:
    jmp NativeMemmove
CopyLiveBatchPositions ENDP

END
