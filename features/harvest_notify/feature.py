"""Mark native machine harvests and notify the service when stock work finishes."""

import argparse
import json
from pathlib import Path
import struct

from patch_image import near_jump
from ..farm_automation_interval.elapsed import branch, call


HERE = Path(__file__).resolve().parent
START_SITE = 0x591436
COMPLETE_SITE = 0x59130A
MACHINE_CALLERS = (0x58E346, 0x5902EB)
NATIVE = {"Game": 0xD57900, "NativeStartCropHarvest": 0x592BF0, "NativeCompleteCropHarvest": 0x5933C0}
ENTRIES = ("StartMachineHarvest", "CompleteAndNotifyHarvest")


def _source_gate(origin, target):
    code = bytearray()
    checks = []
    for caller in MACHINE_CALLERS:
        code.extend(b"\x4C\x8D\x05" + struct.pack("<i", caller - origin - len(code) - 7))
        # Stock pushed RDI and reserved 0x30 bytes in Crop::StartHarvest.
        code.extend(bytes.fromhex("4C 39 44 24 38"))
        checks.append(len(code))
        code.extend(b"\x00" * 6)
    code.extend(call(origin + len(code), NATIVE["NativeStartCropHarvest"]))
    code.extend(near_jump(origin + len(code), START_SITE + 5))
    machine = origin + len(code)
    for offset in checks:
        code[offset:offset + 6] = branch(0x84, origin + offset, machine)
    code.extend(call(origin + len(code), target))
    code.extend(near_jump(origin + len(code), START_SITE + 5))
    return code


def apply(image, *, begin, active, finish):
    """Link the service callbacks without changing the native caller or cadence sites."""
    payload = json.loads((HERE / "thunks.json").read_text(encoding="utf-8"))
    bindings = NATIVE | {"BeginHarvestedPlot": begin, "IsMachineHarvestActive": active, "FinishHarvestedPlot": finish}

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            destination = origin + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, destination - origin - offset - 4 - adjustment)
        return code

    base = image.add_code(link)
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + start, base + end, unwind=bytes.fromhex(unwind))
    entries = {name: base + offset for name, offset in payload["procedures"].items()}
    gate = image.add_code(lambda origin: _source_gate(origin, entries[ENTRIES[0]]), unwind_from=START_SITE)
    image.patch(START_SITE, call(START_SITE, NATIVE["NativeStartCropHarvest"]), near_jump(START_SITE, gate))
    image.patch(COMPLETE_SITE, call(COMPLETE_SITE, NATIVE["NativeCompleteCropHarvest"]), call(COMPLETE_SITE, entries[ENTRIES[1]]))
    return entries


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object", type=Path)
    args = parser.parse_args()
    result = export(args.object.read_bytes(), ENTRIES)
    (HERE / "thunks.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
