"""Give viable crop sprinklers the first chance before manual watering work."""

import argparse
import json
from pathlib import Path
import struct

from patch_image import near_jump
from ..farm_automation_interval.elapsed import branch, call
from ..farm_automation_interval.sprinkler import SPRINKLER_SITE
from ..sprinkler_auto_seed.feature import link_water_detector


HERE = Path(__file__).resolve().parent
SITE = 0x5917D8
STOCK = bytes.fromhex("80 b9 51 02 00 00 00 75 02 eb 6f")
CARE_RETURN = 0x59404A
NEXT_DEVICE = 0x591852
STOCK_FOOTPRINT = 0x5917E3
WATERING_DEFERRED = 0x591862
ENTRY = "ReserveSprinklerWatering"


def _gate(origin, entry):
    code = bytearray(b"\x48\x8d\x05" + struct.pack("<i", CARE_RETURN - origin - 7))
    code.extend(bytes.fromhex("48 39 84 24 b8 00 00 00"))  # Only the automatic care caller.
    code.extend(b"\x75\x18")
    code.extend(bytes.fromhex("48 8b d5"))  # RCX is the device, RBP is the crop.
    code.extend(call(origin + len(code), entry))
    code.extend(bytes.fromhex("45 33 c9 84 c0"))  # No native area vector to release.
    code.extend(branch(0x85, origin + len(code), WATERING_DEFERRED))
    code.extend(near_jump(origin + len(code), NEXT_DEVICE))
    code.extend(STOCK[:7])
    code.extend(branch(0x85, origin + len(code), STOCK_FOOTPRINT))
    code.extend(near_jump(origin + len(code), NEXT_DEVICE))
    return code


def apply(image, interval_reader):
    payload = json.loads((HERE / "watering.json").read_text(encoding="utf-8"))
    native = {
        "Game": 0xD57900,
        "NativeSprinklerCadenceOpcode": SPRINKLER_SITE,
        "ReadFarmAutomationInterval": interval_reader,
        "CanSprinklerWater": link_water_detector(image, entry="CanSprinklerWater"),
        "SprinklerRange": 0xB1B920,
    }

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = base + symbol if isinstance(symbol, int) else native[symbol] + addend
            struct.pack_into("<i", code, offset, target - base - offset - 4 - adjustment)
        return code

    base = image.add_code(link)
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + start, base + end, unwind=bytes.fromhex(unwind))
    gate = image.add_code(lambda origin: _gate(origin, base + payload["procedures"][ENTRY]), unwind_from=SITE)
    image.patch(SITE, STOCK, near_jump(SITE, gate).ljust(len(STOCK), b"\x90"))


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), (ENTRY,))
    (HERE / "watering.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
