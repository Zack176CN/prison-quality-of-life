"""Keep the native automatic meal assignment within the cell block's access."""

from .crisis import branch, redirect
from .rollcall import resume


CANTEEN_SCORE = 0x5AC4D1
CANTEEN_NEXT = 0x5AC676
CANTEEN_SCORE_STOCK = bytes.fromhex("8B 83 CC 01 00 00 F3 0F 59 C0")


def compatible_canteen(start):
    # RBX is the candidate canteen sector and RDI is the residential sector.
    # A restricted canteen must admit every gang allowed in the cell block.
    # Neutral canteens, former-gang-only maps, and native ranking stay on the stock path.
    code = bytearray(CANTEEN_SCORE_STOCK[:6])
    code.extend(bytes.fromhex("8B C8 81 E1 E0 00 00 40"))  # Destination restrictions.
    unrestricted = len(code) + 1
    code.extend(b"\x74\x00")
    code.extend(bytes.fromhex("8B 97 CC 01 00 00 81 E2 E0 00 00 40"))
    code.extend(bytes.fromhex("41 89 C8 41 09 D0 41 F6 C0 E0"))  # Either side uses an active gang.
    former_only = len(code) + 1
    code.extend(b"\x74\x00")
    code.extend(bytes.fromhex("85 D2"))
    code.extend(branch(start + len(code), b"\x0f\x84", CANTEEN_NEXT))
    code.extend(bytes.fromhex("F7 D1 85 CA"))
    code.extend(branch(start + len(code), b"\x0f\x85", CANTEEN_NEXT))
    for offset in (unrestricted, former_only):
        code[offset] = len(code) - offset - 1
    code.extend(CANTEEN_SCORE_STOCK[6:])
    resume(code, start, CANTEEN_SCORE + len(CANTEEN_SCORE_STOCK))
    return code


def apply(image):
    redirect(image, CANTEEN_SCORE, CANTEEN_SCORE_STOCK, compatible_canteen)
