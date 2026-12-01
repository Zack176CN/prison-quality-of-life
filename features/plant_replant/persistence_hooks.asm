OPTION CASEMAP:NONE

EXTERN AttachNativeGrid:PROC
EXTERN AssignNativeText:PROC
EXTERN UpdateNativeFinance:PROC
EXTERN InitializeNativeSupply:PROC
EXTERN SavePendingReplants:PROC
EXTERN LoadPendingReplants:PROC
EXTERN replant_pending_step:PROC
EXTERN replant_pending_forget:PROC

.code

PUBLIC AttachGridAndSaveReplants
AttachGridAndSaveReplants PROC
    sub rsp, 28h
    call AttachNativeGrid
    mov rcx, rbx
    mov rdx, r14
    call SavePendingReplants
    add rsp, 28h
    ret
AttachGridAndSaveReplants ENDP

PUBLIC AssignTextAndLoadReplants
AssignTextAndLoadReplants PROC
    sub rsp, 28h
    call AssignNativeText
    mov rcx, rsi
    mov rdx, r13
    call LoadPendingReplants
    add rsp, 28h
    ret
AssignTextAndLoadReplants ENDP

PUBLIC UpdateFinanceAndRetryReplants
UpdateFinanceAndRetryReplants PROC
    sub rsp, 28h
    call UpdateNativeFinance
    mov rcx, rdi
    call replant_pending_step
    add rsp, 28h
    ret
UpdateFinanceAndRetryReplants ENDP

PUBLIC InitializeSupplyAndForgetReplants
InitializeSupplyAndForgetReplants PROC
    sub rsp, 28h
    call InitializeNativeSupply
    mov rcx, rsi
    call replant_pending_forget
    add rsp, 28h
    ret
InitializeSupplyAndForgetReplants ENDP

END
