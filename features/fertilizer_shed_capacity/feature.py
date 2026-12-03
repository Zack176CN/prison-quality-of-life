"""Apply per-product limits to the native Shed slots."""

import json
import struct
from pathlib import Path

from patch_image import near_jump


HOOKS = (
    (0x7DFA06, "4c 8b 5c 24 60 4c 8b 15 ee 7e 57 00", "AdmissionLimit"),
    (0x7DFB20, "8b 44 24 78 41 03 c0 41 3b 46 5c 7d 37", "ShedSlotLimit"),
    (0x7DF67B, "33 db 41 81 ff e8 03 00 00 75 30", "IntakeLimit"),
    (0x7C5ABB, "44 8b 48 5c 41 83 f8 02", "MergeLimit"),
)
SYMBOLS = {
    "Game": 0xD57900,
    "ObjectDefinitions": 0xDECCA0,
    "ObjectDefinitionCount": 0xE085CC,
    "ResolveObject": 0x7BADC0,
    "ScanSlots": 0x7DFA12,
    "NoAcceptableSlot": 0x7DFB76,
    "SlotWithinLimit": 0x7DFB2D,
    "NextSlot": 0x7DFB64,
    "IntakeAnySlot": 0x7DF686,
    "IntakeRequestedSlot": 0x7DF6B6,
    "RejectIntake": 0x7DF93F,
    "ShedMergeReturn": 0x7DF740,
    "ContinueMerge": 0x7C5AC3,
}
ALLOCATION_UNWIND = bytes.fromhex("01 04 01 00 04 c2 00 00")
CAPACITIES = {"fertilizer": 2000, "fruitSeeds": 200, "cropSeeds": 500}
CAPACITY_SYMBOLS = dict(zip(CAPACITIES, ("ShedFertilizerCapacity", "ShedFruitSeedCapacity", "ShedCropSeedCapacity")))
SHED_TYPE = 0x179
DEFINITION_INDEX = 0x60160F
DEFINITION_INDEX_INSTRUCTION = bytes.fromhex("49 69 c8 98 01 00 00")
PARSED_SLOT_COUNT = struct.pack("<I", 0x270 + 0x7C)
STOCK_SHED_SLOTS = 5
EXPANDED_SHED_SLOTS = 6


def _expand_shed_slots(image):
    def branch(condition, origin, destination):
        return bytes((0x0F, condition)) + struct.pack("<i", destination - origin - 6)

    def expand_parsed_shed(origin):
        # The resolved type is in EDI and the parsed definition starts at RBP+270h.
        # A sixth slot keeps both fertilizer types accessible with four seed types.
        set_slots = b"\xc7\x85" + PARSED_SLOT_COUNT + struct.pack("<I", EXPANDED_SHED_SLOTS)
        check_stock_slots = b"\x83\xbd" + PARSED_SLOT_COUNT + bytes((STOCK_SHED_SLOTS, 0x75, len(set_slots)))
        check_shed = bytes.fromhex("81 ff") + struct.pack("<I", SHED_TYPE)
        code = check_shed + bytes((0x75, len(check_stock_slots + set_slots))) + check_stock_slots + set_slots
        code += DEFINITION_INDEX_INSTRUCTION
        continuation = DEFINITION_INDEX + len(DEFINITION_INDEX_INSTRUCTION)
        # Both branches resume the parent frame without simulating an epilogue.
        code += branch(0x84, origin + len(code), continuation)
        return code + branch(0x85, origin + len(code), continuation)

    thunk = image.add_code(expand_parsed_shed, unwind_from=DEFINITION_INDEX)
    replacement = b"\xf8" + branch(0x83, DEFINITION_INDEX + 1, thunk)
    image.patch(DEFINITION_INDEX, DEFINITION_INDEX_INSTRUCTION, replacement)


def apply(image, *, independent=True, custom=False):
    if image.read(0x7DF73B, 5) != bytes.fromhex("e8 d0 61 fe ff"):
        raise ValueError(f"{image.build}: unexpected Shed merge call")

    capacities = {}
    symbols = SYMBOLS.copy()
    if custom:
        _expand_shed_slots(image)
        settings = image.add_code(lambda _: struct.pack("<III", *CAPACITIES.values()))
        capacities = {key: settings + index * 4 for index, key in enumerate(CAPACITIES)}
        symbols.update({CAPACITY_SYMBOLS[key]: capacity for key, capacity in capacities.items()})
        filename = "custom_thunks.json"
    else:
        filename = "thunks.json" if independent else "legacy_shared_thunks.json"
    payload = json.loads(Path(__file__).with_name(filename).read_text(encoding="utf-8"))
    code = bytes.fromhex(payload["code"])
    procedures = payload["procedures"]

    def link(origin):
        linked = bytearray(code)
        for offset, adjustment, name in payload["relocations"]:
            displacement_end = origin + offset + 4 + adjustment
            struct.pack_into("<i", linked, offset, symbols[name] - displacement_end)
        return linked

    base = image.add_code(link)
    offsets = sorted(procedures.values()) + [len(code)]
    ends = dict(zip(offsets, offsets[1:]))
    for rva, signature, name in HOOKS:
        before = bytes.fromhex(signature)
        start = procedures[name]
        image.patch(rva, before, near_jump(rva, base + start).ljust(len(before), b"\x90"))
        image.add_runtime_function(base + start, base + ends[start], unwind_from=rva)

    start = procedures["HasShedStockRoom" if custom else "HasShedFertilizerRoom"]
    image.add_runtime_function(base + start, base + ends[start], unwind=ALLOCATION_UNWIND)
    return capacities


if __name__ == "__main__":
    import argparse
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    args = parser.parse_args()
    names = (*[name for _, _, name in HOOKS], "HasShedStockRoom", "StockUnits", "CapacityForKind")
    payload = export(args.object_file.read_bytes(), names)
    code = bytearray.fromhex(payload["code"])
    external = []
    for offset, adjustment, symbol, addend in payload["relocations"]:
        if isinstance(symbol, int):
            struct.pack_into("<i", code, offset, symbol - offset - adjustment - 4)
        elif symbol not in SYMBOLS and symbol not in CAPACITY_SYMBOLS.values():
            raise ValueError(f"Unexpected native relocation for {symbol}")
        else:
            external.append([offset, adjustment - addend, symbol])
    payload = {"code": code.hex(), "procedures": payload["procedures"], "relocations": external}
    Path(__file__).with_name("custom_thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
