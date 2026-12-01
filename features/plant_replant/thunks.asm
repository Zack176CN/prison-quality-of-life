option casemap:none

EXTERN ContinueStock:PROC
EXTERN DeclineReplant:PROC
EXTERN PickupReturn:PROC
EXTERN QueueReplacement:PROC
EXTERN ResolveRoom:PROC

_TEXT SEGMENT

PUBLIC CheckRuinedPlant
CheckRuinedPlant PROC
    ; Runs inside the stock 28h-byte frame after the Continuous Planting check.
    ; RCX is World, R10 is the plant, and R11D carries the original species.
    mov r11d, [r10 + 40h]
    lea eax, [r11 - 17Ah]
    cmp eax, 3
    jbe check_plant
    lea eax, [r11 - 19Eh]
    cmp eax, 4
    jbe check_plant
    jmp ContinueStock

check_plant:
    cmp byte ptr [r10 + 276h], 0  ; Already requested Continuous Planting.
    jne decline
    cmp byte ptr [r10 + 70h], 0   ; Marked for disposal by the game.
    je decline
    mov eax, 3F800000h
    movd xmm0, eax
    ucomiss xmm0, dword ptr [r10 + 68h]
    ja decline
    jp decline

    ; Pickup clears the planted bit before invoking replants at the original
    ; position. Later disposal must not plant at a rubbish zone or carrier's tile.
    cmp byte ptr [r10 + 1E8h], 0
    jne check_cell
    lea rax, PickupReturn
    cmp [rsp + 28h], rax
    jne decline

check_cell:
    cvttss2si r8d, dword ptr [r10 + 48h]
    cvttss2si edx, dword ptr [r10 + 4Ch]
    cmp r8d, [rcx + 60h]
    jae decline
    cmp edx, [rcx + 64h]
    jae decline
    mov eax, [rcx + 60h]
    imul eax, edx
    add eax, r8d
    cdqe
    imul rdx, rax, 0E0h
    add rdx, [rcx + 48E8h]
    cmp byte ptr [rdx + 30h], 0  ; Outdoor cell.
    jne decline

    mov eax, [rdx + 18h]
    cmp eax, 8                   ; Dirt.
    je resolve_room
    cmp eax, 0Bh                 ; Grass and Grass Corner.
    je resolve_room
    cmp eax, 0Ch
    je resolve_room
    cmp eax, 1Ch                 ; Mud.
    je resolve_room
    cmp eax, 59h                 ; Flowery Field.
    jne decline

resolve_room:
    mov rcx, rdx
    ; The stock cell-to-room resolver preserves R10 and R11.
    call ResolveRoom
    test rax, rax
    je decline
    cmp byte ptr [rax + 0C2h], 0
    jne decline
    mov ecx, 2Eh                 ; Fruit Orchard.
    cmp r11d, 19Eh
    jb check_room
    mov ecx, 31h                 ; Flower Garden.
check_room:
    cmp [rax + 38h], ecx
    jne decline
    jmp QueueReplacement

decline:
    jmp DeclineReplant
CheckRuinedPlant ENDP

_TEXT ENDS
END
