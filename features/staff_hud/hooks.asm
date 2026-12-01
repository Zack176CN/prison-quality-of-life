OPTION CASEMAP:NONE

EXTERN DrawStaffTile:PROC
EXTERN ShowStaffTooltip:PROC
EXTERN PrisonersName:BYTE
EXTERN GuardsName:BYTE
EXTERN StockDrawContinue:PROC
EXTERN StockDrawHandled:PROC
EXTERN StockTooltipContinue:PROC
EXTERN StockTooltipHandled:PROC

MATCH_STAFF MACRO string_register, fallback
    cmp qword ptr [string_register+10h], 13
    jne fallback
    cmp qword ptr [string_register+18h], 16
    jae fallback
    mov r10, 65764F6666617453h ; StaffOve
    cmp qword ptr [string_register], r10
    jne fallback
    cmp dword ptr [string_register+8], 65697672h ; rvie
    jne fallback
    cmp word ptr [string_register+0Ch], 77h ; w followed by NUL
    jne fallback
ENDM

; Both branches remain ordinary body instructions for Windows x64 unwinding.
RESUME_FRAME MACRO target
    jz target
    jnz target
ENDM

.code

; Mid-function branches use the original top bar's stack, shadow space and cleanup.
PUBLIC StaffDrawHook
StaffDrawHook PROC
    MATCH_STAFF rdi, draw_stock
    mov rcx, r12
    cvttss2si edx, xmm8
    cvttss2si r8d, xmm10
    cvttss2si r9d, xmm6
    cvttss2si eax, xmm7
    mov dword ptr [rsp+20h], eax
    call DrawStaffTile
    RESUME_FRAME StockDrawHandled
draw_stock:
    lea rdx, PrisonersName
    RESUME_FRAME StockDrawContinue
StaffDrawHook ENDP

PUBLIC StaffTooltipHook
StaffTooltipHook PROC
    lea rax, [rbp-10h]
    MATCH_STAFF rax, tooltip_stock
    mov rcx, qword ptr [rsp+68h]
    call ShowStaffTooltip
    RESUME_FRAME StockTooltipHandled
tooltip_stock:
    lea rdx, GuardsName
    RESUME_FRAME StockTooltipContinue
StaffTooltipHook ENDP

END
