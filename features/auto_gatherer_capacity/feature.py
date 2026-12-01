"""Increase only the physical slots of the two native automatic collectors."""

from struct import pack


BASIC_GATHERER = 0x1A3
ADVANCED_GATHERER = 0x1A4
STOCK_SLOTS = 5
NATIVE_SLOT_LIMIT = 20
MULTIPLIERS = range(2, NATIVE_SLOT_LIMIT // STOCK_SLOTS + 1)
DEFINITION_ARGUMENT = 0x60161D
DEFINITION_COMMIT = 0x601624
EXPECTED = bytes.fromhex("48 8D 95 70 02 00 00")  # lea rdx, [rbp+270h]


def branch(condition: int, origin: int, destination: int) -> bytes:
    return bytes((0x0F, condition)) + pack("<i", destination - origin - 6)


def definition_slots(origin: int, slots: int) -> bytes:
    code = EXPECTED
    # EDI is the kind and RDX is the parsed definition before the original assign.
    set_slots = b"\xC7\x42\x7C" + pack("<I", slots)
    advanced = b"\x81\xFF" + pack("<I", ADVANCED_GATHERER) + bytes((0x75, len(set_slots)))
    kinds = b"\x81\xFF" + pack("<I", BASIC_GATHERER) + bytes((0x74, len(advanced))) + advanced + set_slots
    stock_slots = b"\x83\x7A\x7C" + bytes((STOCK_SLOTS,))
    code += stock_slots + bytes((0x75, len(kinds))) + kinds
    # Conditional branches preserve the parent frame in Windows unwind.
    code += branch(0x84, origin + len(code), DEFINITION_COMMIT)
    return code + branch(0x85, origin + len(code), DEFINITION_COMMIT)


def prepare(image):
    """Reserve native helpers and return mutually exclusive, uncommitted hook edits."""
    if image.read(DEFINITION_ARGUMENT, len(EXPECTED)) != EXPECTED:
        raise ValueError(f"{image.build}: unexpected object definition argument")
    commit_offset = image.raw_offset(DEFINITION_COMMIT, 5)
    if image.source[commit_offset:commit_offset + 5] != bytes.fromhex("E8 97 1B 00 00"):
        raise ValueError(f"{image.build}: unexpected stock object definition assignment")

    variants = {}
    for multiplier in MULTIPLIERS:
        slots = STOCK_SLOTS * multiplier
        helper = image.add_code(lambda origin: definition_slots(origin, slots), unwind_from=DEFINITION_ARGUMENT)
        # CLC; JNC avoids treating a mid-frame jump as an epilogue.
        enter = b"\xF8" + branch(0x83, DEFINITION_ARGUMENT + 1, helper)
        variants[f"autoGathererCapacity{multiplier}"] = [(DEFINITION_ARGUMENT, EXPECTED, enter)]
    return variants
