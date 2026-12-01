"""Skip the collateral-damage random draw for selected plant types."""

import struct

from patch_image import near_jump


ROLL_SITE = 0x7A985D
STOCK_ROLL_SETUP = bytes.fromhex("48 8d 0d f4 31 58 00 48 8b 05 ed 31 58 00")
ROLL_CALL = ROLL_SITE + len(STOCK_ROLL_SETUP)
RANDOM_GENERATOR = 0xD2CA58
NEXT_PLANT = 0x7A98A5
HOOK_SIZE = 7  # The first original instruction.
FLAGS = ROLL_SITE + HOOK_SIZE
CATEGORY_RANGES = {
    "cropSearchProtectField": (0x17E, 0x180),
    "cropSearchProtectAllotment": (0x175, 0x178),
    "cropSearchProtectFlowers": (0x19E, 0x1A2),
    "cropSearchProtectFruit": (0x17A, 0x17D),
}
FIRST_KIND = 0x175
LAST_KIND = 0x1A2


def build_helper(origin):
    categories = bytearray(LAST_KIND - FIRST_KIND + 1)
    for index, (first, last) in enumerate(CATEGORY_RANGES.values(), 1):
        categories[first - FIRST_KIND:last - FIRST_KIND + 1] = bytes([index]) * (last - first + 1)

    code = bytearray(bytes.fromhex("8b c1"))                              # mov eax, ecx (stock candidate type)
    code.extend(b"\x2d" + struct.pack("<I", FIRST_KIND))                 # sub eax, first kind
    code.extend(bytes((0x83, 0xF8, LAST_KIND - FIRST_KIND)))                # cmp eax, table size - 1
    out_of_range = len(code)
    code.extend(b"\x77\x00")                                             # ja stock_roll
    table_reference = len(code)
    code.extend(bytes.fromhex("4c 8d 15 00 00 00 00"))                   # lea r10, [category_table]
    code.extend(bytes.fromhex("41 0f b6 04 02 85 c0"))                   # movzx eax, [r10+rax]; test eax,eax
    uncategorized = len(code)
    code.extend(b"\x74\x00")                                             # jz stock_roll
    flags_distance = FLAGS - (origin + len(code) + 7)
    code.extend(bytes.fromhex("4c 8d 15") + struct.pack("<i", flags_distance))  # lea r10, [flags]
    code.extend(bytes.fromhex("41 80 7c 02 ff 01"))                     # cmp byte [r10+rax-1], 1
    protected = len(code)
    code.extend(b"\x74\x00")                                             # je skip_roll

    roll = len(code)
    for prefix in ("48 8d 0d", "48 8b 05"):
        # Restore the original RNG context pointer and its virtual dispatch table.
        distance = RANDOM_GENERATOR - (origin + len(code) + 7)
        code.extend(bytes.fromhex(prefix) + struct.pack("<i", distance))
    code.extend(near_jump(origin + len(code), ROLL_CALL))
    skip = len(code)
    code.extend(near_jump(origin + skip, NEXT_PLANT))

    code[out_of_range + 1] = roll - (out_of_range + 2)
    code[uncategorized + 1] = roll - (uncategorized + 2)
    code[protected + 1] = skip - (protected + 2)
    struct.pack_into("<i", code, table_reference + 3, len(code) - (table_reference + 7))
    code.extend(categories)
    return code


def apply(image):
    candidate_filter = bytes.fromhex(
        "8b 4b 40 81 f9 75 01 00 00 7c 13 81 f9 78 01 00 00 7e 16 "
        "8d 81 86 fe ff ff 83 f8 06 76 0b 8d 81 62 fe ff ff 83 f8 04 77 48"
    )
    if image.read(ROLL_SITE - len(candidate_filter), len(candidate_filter)) != candidate_filter:
        raise ValueError(f"{image.build}: unexpected search candidate filter")
    if image.read(ROLL_SITE, len(STOCK_ROLL_SETUP) + 3) != STOCK_ROLL_SETUP + bytes.fromhex("ff 50 10"):
        raise ValueError(f"{image.build}: unexpected search probability setup")
    helper = image.add_code(build_helper, unwind_from=ROLL_SITE)
    image.patch(ROLL_SITE, STOCK_ROLL_SETUP[:HOOK_SIZE], near_jump(ROLL_SITE, helper) + b"\x90\x90")


def apply_category(image, feature):
    category = tuple(CATEGORY_RANGES).index(feature)
    if image.read(ROLL_SITE, 1) != b"\xe9":
        raise ValueError("Apply the shared search protection hook before selecting plant categories")
    # The hook skips the two original preparation instructions, so these four bytes are now
    # data. Each can be selected independently and has a unique stock signature.
    original = STOCK_ROLL_SETUP[HOOK_SIZE + category:HOOK_SIZE + category + 1]
    image.patch(FLAGS + category, original, b"\x01")
