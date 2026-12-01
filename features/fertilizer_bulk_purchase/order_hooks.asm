OPTION CASEMAP:NONE

EXTERN CapAndTagFertilizer:PROC
EXTERN SaveFertilizerOrders:PROC
EXTERN LoadFertilizerOrders:PROC
EXTERN CheckAutomaticFertilizer:PROC
EXTERN WriteNativeGrid:PROC
EXTERN AssignNativeText:PROC
EXTERN UpdateNativeSupply:PROC
EXTERN QueuePurchase:PROC

.code

PUBLIC SetTruckCrateQuantity
SetTruckCrateQuantity PROC
    sub rsp, 28h
    mov ecx, r13d
    mov rdx, rbx
    mov r8d, r15d
    mov r9, r12
    call CapAndTagFertilizer
    mov r15d, eax
    mov [rbx+23Ch], r15d
    add rsp, 28h
    ret
SetTruckCrateQuantity ENDP

PUBLIC SaveOrderProperties
SaveOrderProperties PROC
    sub rsp, 28h
    call WriteNativeGrid
    mov rcx, rbx
    mov rdx, r14
    call SaveFertilizerOrders
    add rsp, 28h
    ret
SaveOrderProperties ENDP

PUBLIC LoadOrderProperties
LoadOrderProperties PROC
    sub rsp, 28h
    call AssignNativeText
    mov rcx, rsi
    mov rdx, r13
    call LoadFertilizerOrders
    add rsp, 28h
    ret
LoadOrderProperties ENDP

PUBLIC UpdateOrdersAndSupply
UpdateOrdersAndSupply PROC
    sub rsp, 28h
    mov [rsp+20h], rcx
    call CheckAutomaticFertilizer
    mov rcx, [rsp+20h]
    add rsp, 28h
    jmp UpdateNativeSupply
UpdateOrdersAndSupply ENDP

PUBLIC SetInstantCrateQuantity
SetInstantCrateQuantity PROC
    sub rsp, 28h
    mov ecx, r13d
    mov rdx, rdi
    mov r8d, esi
    mov r9, [rbp+67h]            ; Same native supply state used by the stock deduction.
    call CapAndTagFertilizer
    mov esi, eax                 ; Keep the resulting crate and native deduction in sync.
    mov [rdi+23Ch], esi
    add rsp, 28h
    ret
SetInstantCrateQuantity ENDP

PUBLIC QueueFertilizerExactly
QueueFertilizerExactly PROC
    sub rsp, 28h
    call QueuePurchase
    add rsp, 28h
    ret
QueueFertilizerExactly ENDP

END
