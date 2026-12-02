"""Find usable native fertilizer stock in the crop's room without altering jobs."""

import json
import struct
from pathlib import Path

from patch_image import near_jump


PAYLOAD = Path(__file__).with_name("thunks.json")
ENTRY = "FindShedFertilizer"
AUTOMATION_UNITS = "ShedAutomationUnits"
UNLIMITED_AUTOMATION_UNITS = bytes.fromhex("B8 FF FF FF FF C3")

SYMBOLS = {
    "FindRoomAtTile": 0x7BEAD0,
    "CollectRoomObjects": 0x7C3F70,
    "ResolveObject": 0x7BADC0,
    "FindMaterialJob": 0x7A02D0,
    "FreeObjectList": 0x8252F0,
    "ObjectDefinitions": 0xDECCA0,
    "ObjectDefinitionCount": 0xE085CC,
}
SIGNATURES = {
    "FindRoomAtTile": "4c 8b c9 85 d2 78 2d",
    "CollectRoomObjects": "44 89 4c 24 20 4c 89 44 24 18",
    "ResolveObject": "4c 63 4a 04 44 3b 89 b4 44 00 00",
    "FindMaterialJob": "40 53 48 83 ec 20 48 8b da 48 81 c1 f0 00 00 00",
    "FreeObjectList": "e9 db 9f 0b 00",
}


def prepare(image):
    """Reserve an ordinary Win64 callable used by the sprinkler patch."""
    for name, signature in SIGNATURES.items():
        expected = bytes.fromhex(signature)
        if image.read(SYMBOLS[name], len(expected)) != expected:
            raise ValueError(f"{image.build}: unexpected fertilizer-stock routine {name}")

    payload = json.loads(PAYLOAD.read_text(encoding="utf-8"))

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            end = origin + offset + 4 + adjustment
            target = origin + len(code) if symbol == AUTOMATION_UNITS else SYMBOLS[symbol]
            struct.pack_into("<i", code, offset, target + addend - end)
        return code + UNLIMITED_AUTOMATION_UNITS

    origin = image.add_code(link)
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(origin + begin, origin + end, unwind=bytes.fromhex(unwind))
    return origin + payload["procedures"][ENTRY]


def bind_automation_units(image, stock_lookup, helper):
    """Limit the baseline fertilizer lookup to stock available to sprinklers."""
    payload = json.loads(PAYLOAD.read_text(encoding="utf-8"))
    stub = stock_lookup - payload["procedures"][ENTRY] + len(bytes.fromhex(payload["code"]))
    begin = stub - image.new_section_rva
    end = begin + len(UNLIMITED_AUTOMATION_UNITS)
    if image.payload[begin:end] != UNLIMITED_AUTOMATION_UNITS:
        raise ValueError(f"Unexpected sprinkler supply guard at RVA 0x{stub:X}")
    image.payload[begin:end] = near_jump(stub, helper) + b"\x90"
