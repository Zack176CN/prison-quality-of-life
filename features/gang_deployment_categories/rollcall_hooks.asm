OPTION CASEMAP:NONE

EXTERN GangRollCallActor:PROC
EXTERN GangRollCallRoom:PROC

; The signed game sites are inside native frames. Return the additional match
; in ZF without changing registers used by either continuation.
ROLL_CALL_GATE MACRO name:req, argument:req, match:req
    PUBLIC name
    name PROC FRAME
        sub rsp, 0C8h
        .allocstack 0C8h
        .endprolog
        mov [rsp+020h], rax
        mov [rsp+028h], rcx
        mov [rsp+030h], rdx
        mov [rsp+038h], r8
        mov [rsp+040h], r9
        mov [rsp+048h], r10
        mov [rsp+050h], r11
        movaps [rsp+060h], xmm0
        movaps [rsp+070h], xmm1
        movaps [rsp+080h], xmm2
        movaps [rsp+090h], xmm3
        movaps [rsp+0A0h], xmm4
        movaps [rsp+0B0h], xmm5
        mov rcx, argument
        call match
        test eax, eax
        mov rax, [rsp+020h]
        mov rcx, [rsp+028h]
        mov rdx, [rsp+030h]
        mov r8, [rsp+038h]
        mov r9, [rsp+040h]
        mov r10, [rsp+048h]
        mov r11, [rsp+050h]
        movaps xmm0, [rsp+060h]
        movaps xmm1, [rsp+070h]
        movaps xmm2, [rsp+080h]
        movaps xmm3, [rsp+090h]
        movaps xmm4, [rsp+0A0h]
        movaps xmm5, [rsp+0B0h]
        lea rsp, [rsp+0C8h]
        ret
    name ENDP
ENDM

.code
ROLL_CALL_GATE CheckRollCallRbxActor, [rbx+88h], GangRollCallActor
ROLL_CALL_GATE CheckRollCallRsiActor, [rsi+88h], GangRollCallActor
ROLL_CALL_GATE CheckRollCallR14Actor, r14, GangRollCallActor
ROLL_CALL_GATE CheckRollCallRbxRoom, rbx, GangRollCallRoom
END
