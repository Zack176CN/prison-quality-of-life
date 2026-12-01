"""Keep one exact adjacent cell publication in the native routing FIFO."""

import json
from pathlib import Path
import struct


PUSH_CALL = 0x15EC96
PUSH_SIGNATURE = bytes.fromhex("E8 75 FA FF FF")
SYMBOLS = {
    "CellSubmitReturn": 0x61884C,
    "RoutingVtable": 0xB0C5E8,
    "CellCallbackVtable": 0xB029F8,
    "ApplyCellSnapshot": 0x6FABA0,
    "PushNativeMessage": 0x15E710,
}
COMPATIBILITY = (
    (0x15EC60, "48 89 54 24 10 53 55 56 57 48 83 EC 38"),
    (0x618847, "E8 14 64 B4 FF"),
    (0xB0C5E8, "20 A6 6F 40 01 00 00 00"),
    (0xB029F8, "30 C2 61 40 01 00 00 00 D0 C1 61 40 01 00 00 00 70 C1 61 40 01 00 00 00"),
    (0x6FABA0, "8B 81 50 01 00 00 41 0F 10 01 41 0F AF C0 03 C2"),
)


def apply(image):
    for rva, signature in COMPATIBILITY:
        expected = bytes.fromhex(signature)
        if image.read(rva, len(expected)) != expected:
            raise ValueError(f"{image.build}: unsupported routing queue layout at RVA 0x{rva:X}")

    payload = json.loads(Path(__file__).with_name("thunks.json").read_text(encoding="utf-8"))
    raw = bytes.fromhex(payload["code"])

    def link(origin):
        code = bytearray(raw)
        for offset, adjustment, symbol in payload["relocations"]:
            struct.pack_into("<i", code, offset, SYMBOLS[symbol] - origin - offset - 4 - adjustment)
        return code

    entry = image.add_code(link) + payload["procedures"]["PushOrKeepPendingCell"]
    image.patch(PUSH_CALL, PUSH_SIGNATURE, b"\xe8" + struct.pack("<i", entry - PUSH_CALL - 5))
