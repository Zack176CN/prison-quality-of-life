"""Skip copying unused position entries when the native render batches grow."""

import json
from pathlib import Path
import struct


POSITION_COPY = 0x14206D
POSITION_COPY_SIGNATURE = bytes.fromhex("E8 3E 19 7A 00")
SYMBOLS = {
    "ReserveFirstGroupSecond": 0x4340B5,
    "ReserveFirstGroupFirst": 0x4340D0,
    "ReserveSecondGroupFirst": 0x434105,
    "ReserveSecondGroupSecond": 0x434120,
    "CpuBatchVtable": 0xAB6AD0,
    "NativeMemmove": 0x8E39B0,
}
COMPATIBILITY = (
    (0x141FB0, "40 56 48 83 EC 30 8B 41 58 48 8B F1 3B D0 0F 8E 38 02 00 00"),
    (0x142055, "48 8B 56 38 48 85 D2 74 1D 48 63 46 58 48 8B CD 4C 8D 04 40 49 C1 E0 02"),
    (0x4340A3, "48 8B 8E A8 03 00 00 8B 51 5C 03 53 5C E8 FB DE D0 FF"),
    (0x4340BE, "48 8B 8E A0 03 00 00 8B 51 5C 03 53 5C E8 E0 DE D0 FF"),
    (0x4340F3, "48 8B 8E A0 03 00 00 8B 51 5C 03 53 5C E8 AB DE D0 FF"),
    (0x43410E, "48 8B 8E A8 03 00 00 8B 51 5C 03 53 5C E8 90 DE D0 FF"),
    (0x4342D3, "44 8B 43 5C 33 D2 48 8B CB FF 50 38"),
    (0x43431F, "44 8B 43 5C 33 D2 48 8B CB FF 50 38"),
    (0x8E39B0, "4C 8B D9 4C 8B D2 49 83 F8"),
    (0xAB6B00, "D0 33 14 40 01 00 00 00 20 35 14 40 01 00 00 00"),
)


def apply(image):
    for rva, signature in COMPATIBILITY:
        expected = bytes.fromhex(signature)
        if image.read(rva, len(expected)) != expected:
            raise ValueError(f"{image.build}: unsupported render batch layout at RVA 0x{rva:X}")

    payload = json.loads(Path(__file__).with_name("thunks.json").read_text(encoding="utf-8"))
    raw = bytes.fromhex(payload["code"])

    def link(origin):
        code = bytearray(raw)
        for offset, adjustment, symbol in payload["relocations"]:
            distance = SYMBOLS[symbol] - origin - offset - 4 - adjustment
            struct.pack_into("<i", code, offset, distance)
        return code

    entry = image.add_code(link) + payload["procedures"]["CopyLiveBatchPositions"]
    image.patch(POSITION_COPY, POSITION_COPY_SIGNATURE, b"\xe8" + struct.pack("<i", entry - POSITION_COPY - 5))
