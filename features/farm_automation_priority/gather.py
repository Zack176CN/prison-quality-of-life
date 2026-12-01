"""Let an active collector finish before handing its produce to a farmer."""

import argparse
import json
from pathlib import Path
import struct

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
HAUL_GATE = 0x795CA7
HAUL_CONTINUE = HAUL_GATE + 8
HAUL_REFUSE = 0x796A98
HAUL_STOCK = bytes.fromhex("41 8D 4C 24 FD 4C 8B F0")  # job kind and resolved material
COLLECTIBLE_CALL = 0x59BCE2
NATIVE = {
    "Game": 0xD57900,
    "AllocateGatherHistory": 0x8DF294,
    "ResolveGatherObject": 0x7BADC0,
    "FindGatherRoom": 0x7BEAD0,
    "CollectNearbyGatherers": 0x7C1B40,
    "FreeGatherObjects": 0x8252F0,
    "IndexGatherJobs": 0x793970,
    "NativeCollectible": 0x7DE2C0,
    "NativeStoredGatherObject": 0x7DF1C0,
    "NativeGathererFull": 0x59BA40,
}


def _call(origin, target):
    return b"\xe8" + near_jump(origin, target)[1:]


def _branch(opcode, origin, target):
    return bytes((0x0F, opcode)) + struct.pack("<i", target - origin - 6)


def _haul_gate(origin, defer):
    # RBP is World, RSI the job, RAX its already resolved material, and RBX the actor.
    code = bytearray(bytes.fromhex("4C 8B F0 48 8B CD 48 8B D6 4C 8B C0 4C 8B CB"))
    code.extend(_call(origin + len(code), defer))
    code.extend(b"\x84\xC0")
    code.extend(_branch(0x85, origin + len(code), HAUL_REFUSE))
    code.extend(bytes.fromhex("49 8B C6") + HAUL_STOCK[:5])
    code.extend(_branch(0x84, origin + len(code), HAUL_CONTINUE))
    return code


def apply(image, interval_reader=None):
    payload = json.loads((HERE / "gather.json").read_text(encoding="utf-8"))
    if interval_reader is None:
        interval_reader = image.add_code(lambda _: b"\x31\xC0\xC3")
    history = image.add_zeroed_state(8)
    bindings = NATIVE | {"CollectorAttemptHistory": history, "ReadCollectorPriorityInterval": interval_reader}

    def link(origin):
        out = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            base = origin + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", out, offset, base - origin - offset - adjustment - 4)
        return out

    origin = image.add_code(link)
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(origin + start, origin + end, unwind=bytes.fromhex(unwind))
    entries = {name: origin + offset for name, offset in payload["procedures"].items()}
    gate = image.add_code(lambda base: _haul_gate(base, entries["DeferFarmerCropHaul"]), unwind_from=HAUL_GATE)
    enter = b"\xF8" + _branch(0x83, HAUL_GATE + 1, gate)
    image.patch(HAUL_GATE, HAUL_STOCK, enter.ljust(len(HAUL_STOCK), b"\x90"))
    image.patch(COLLECTIBLE_CALL, _call(COLLECTIBLE_CALL, NATIVE["NativeCollectible"]),
                _call(COLLECTIBLE_CALL, entries["CanGatherIdleCrop"]))
    return entries | {"CollectorAttemptHistory": history}


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), ("CanGatherIdleCrop", "DeferFarmerCropHaul"))
    (HERE / "gather.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
