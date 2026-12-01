"""Extend the stock Continuous Planting queue to ruined orchard and garden plants."""

import json
import struct
from pathlib import Path

from patch_image import near_jump


SITE = 0x594602
STOCK = bytes.fromhex("45 8b 5a 40 41 8d 83 86 fe ff ff 83 f8 03 76 79")
POLICY = bytes.fromhex("80 b9 a8 46 00 00 00 0f 84 89 00 00 00")
PICKUP_CALL = 0x590E45
PICKUP = bytes.fromhex("e8 96 37 00 00")
QUEUE_TAIL = bytes.fromhex("41 8b d3 41 c6 82 76 02 00 00 01 49 8b ca 48 83 c4 28 e9 05 ee ff ff")

SYMBOLS = {
    "PickupReturn": PICKUP_CALL + len(PICKUP),
    "ContinueStock": SITE + len(STOCK),
    "QueueReplacement": 0x594674,
    "DeclineReplant": 0x59468B,
    "ResolveRoom": 0x7B1D20,
}


def apply(image):
    for rva, expected in (
        (SITE - len(POLICY), POLICY),
        (PICKUP_CALL, PICKUP),
        (SYMBOLS["QueueReplacement"], QUEUE_TAIL),
    ):
        if image.read(rva, len(expected)) != expected:
            raise ValueError(f"{image.build}: unexpected Continuous Planting instructions at RVA 0x{rva:X}")

    payload = json.loads(Path(__file__).with_name("thunks.json").read_text(encoding="utf-8"))

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, name in payload["relocations"]:
            displacement_end = origin + offset + 4 + adjustment
            struct.pack_into("<i", code, offset, SYMBOLS[name] - displacement_end)
        return code

    helper = image.add_code(link, unwind_from=SITE)
    image.patch(SITE, STOCK, near_jump(SITE, helper).ljust(len(STOCK), b"\x90"))
