"""Let a viable scheduled sprinkler serve young plants ahead of automatic field work."""

import json
import struct
from pathlib import Path


SITE = 0x591254
STOCK_CALL = bytes.fromhex("e8 37 22 00 00")
SYMBOLS = {
    "Game": 0xD57900,
    "OriginalPlantJob": 0x593490,
    "ResolveObject": 0x7BADC0,
    "FindRoomAtTile": 0x7BEAD0,
    "WaterTile": 0x3C17D0,
    "SprinklerRange": 0xB1B920,
    "WorkingDamageLimit": 0xB1B4EC,
    "WaterPressureThreshold": 0xB1B1B8,
}
STACK_SIZES = {"ScheduleFertilizer": 0x68, "FindNearbySprinkler": 0x68, "CanSprinklerWater": 0x48}


def apply(image, sprinkler_symbols, interval_reader=None):
    factory_index = image.read(0x7DD094 + 0x18B - 1, 1)[0]
    if struct.unpack("<I", image.read(0x7DCD48 + factory_index * 4, 4))[0] != 0x7DC14D:
        raise ValueError(f"{image.build}: unexpected native outdoor sprinkler factory case")
    filename = "policy_timing_thunks.json" if interval_reader is not None else "thunks.json"
    payload = json.loads(Path(__file__).with_name(filename).read_text(encoding="utf-8"))
    procedures = payload["procedures"]
    symbols = SYMBOLS | sprinkler_symbols
    if interval_reader is not None:
        from features.farm_automation_interval.sprinkler import SPRINKLER_SITE

        symbols.update(ReadFarmAutomationInterval=interval_reader, FarmAutomationHookOpcode=SPRINKLER_SITE)

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, name in payload["relocations"]:
            destination = origin + procedures[name] if name in procedures else symbols[name]
            struct.pack_into("<i", code, offset, destination - (origin + offset + 4 + adjustment))
        return code

    base = image.add_code(link)
    entry = base + procedures["ScheduleFertilizer"]
    image.patch(SITE, STOCK_CALL, b"\xe8" + struct.pack("<i", entry - (SITE + 5)))
    ordered = sorted(procedures.items(), key=lambda item: item[1])
    for index, (name, offset) in enumerate(ordered):
        if name not in STACK_SIZES:
            continue
        end = ordered[index + 1][1] if index + 1 < len(ordered) else len(payload["code"]) // 2
        allocation = (STACK_SIZES[name] - 8) * 2 | 2
        unwind = bytes((1, 4, 1, 0, 4, allocation, 0, 0))
        image.add_runtime_function(base + offset, base + end, unwind=unwind)
