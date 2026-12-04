"""Let a viable scheduled sprinkler serve young plants ahead of automatic field work."""

import json
import struct
from pathlib import Path

from patch_image import near_jump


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
STACK_SIZES = {"ScheduleFertilizer": 0x68, "FindNearbySprinkler": 0x68,
               "FindNearbySprinklerForPulse": 0x68, "CanSprinklerWater": 0x48}
DISPATCH_SITES = (0x797193, 0x798C77, 0x799081)
NATIVE_DISPATCH = 0x7958C0
CANCELLATION_SITES = (0x799572, 0x799631)
NATIVE_RELEASE_JOB = 0x7A4E90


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

        symbols.update(ReadFarmAutomationInterval=interval_reader, FarmAutomationHookOpcode=SPRINKLER_SITE,
                       FarmPriorityWaterOpcode=0x5917D8)

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, name in payload["relocations"]:
            destination = origin + procedures[name] if name in procedures else symbols[name]
            struct.pack_into("<i", code, offset, destination - (origin + offset + 4 + adjustment))
        return code

    base = image.add_code(link)
    from ..sprinkler_auto_seed.water_override import register_water_gate
    water = procedures['CanSprinklerWater']
    water_end = min((value for value in procedures.values() if value > water), default=len(payload['code']) // 2)
    register_water_gate(image, base + water, water_end - water)
    entry = base + procedures["ScheduleFertilizer"]
    image.patch(SITE, STOCK_CALL, b"\xe8" + struct.pack("<i", entry - (SITE + 5)))
    ordered = sorted(procedures.items(), key=lambda item: item[1])
    for index, (name, offset) in enumerate(ordered):
        if name not in STACK_SIZES:
            continue
        if name == "FindNearbySprinkler" and "FindNearbySprinklerForPulse" in procedures:
            continue  # This entry is a leaf jump in the policy-aware layout.
        end = ordered[index + 1][1] if index + 1 < len(ordered) else len(payload["code"]) // 2
        allocation = (STACK_SIZES[name] - 8) * 2 | 2
        unwind = bytes((1, 4, 1, 0, 4, allocation, 0, 0))
        image.add_runtime_function(base + offset, base + end, unwind=unwind)
    return symbols | {name: base + offset for name, offset in procedures.items()}


def apply_dispatch_gate(image, sprinkler, seed):
    """Run one priority check on the native typed and fallback candidate paths."""
    payload = json.loads(Path(__file__).with_name("preclaim_thunks.json").read_text(encoding="utf-8"))
    bindings = seed | sprinkler | {
        "FarmPriorityWaterOpcode": 0x5917D8,
        "NativeCanDispatchFertilizer": NATIVE_DISPATCH,
        "NativeSprinklerFertilizerOpcode": 0x628A8F,
        "NativeSprinklerSeedingOpcode": 0x628A86,
        "GrowthStageAllowsFertilizing": 0x593950,
        "SprinklerReservations": image.add_zeroed_state(8),
        "AllocateSprinklerReservations": 0x8F261C,
        "FreeSprinklerReservations": 0x8F2614,
    }

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, name, addend in payload["relocations"]:
            destination = base + name if isinstance(name, int) else bindings[name] + addend
            struct.pack_into("<i", code, offset, destination - base - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + start, base + end, unwind=bytes.fromhex(unwind))
    entries = {name: base + offset for name, offset in payload["procedures"].items()}
    for site in DISPATCH_SITES:
        expected = b"\xe8" + near_jump(site, NATIVE_DISPATCH)[1:]
        replacement = b"\xe8" + near_jump(site, entries["CheckSprinklerDispatch"])[1:]
        image.patch(site, expected, replacement)

    def release_before_native_removal(origin):
        # Both stock callsites pass the work queue and the still-live job.
        code = bytearray(bytes.fromhex("48 83 EC 38 48 89 4C 24 20 48 89 54 24 28"))
        code.extend(b"\xe8" + near_jump(origin + len(code), entries["ReleaseSprinklerJob"])[1:])
        code.extend(bytes.fromhex("48 8B 4C 24 20 48 8B 54 24 28"))
        code.extend(b"\xe8" + near_jump(origin + len(code), NATIVE_RELEASE_JOB)[1:])
        code.extend(bytes.fromhex("48 83 C4 38 C3"))
        return code

    cancel = image.add_code(release_before_native_removal, unwind=bytes.fromhex("01 04 01 00 04 62 00 00"))
    for site in CANCELLATION_SITES:
        expected = b"\xe8" + near_jump(site, NATIVE_RELEASE_JOB)[1:]
        image.patch(site, expected, b"\xe8" + near_jump(site, cancel)[1:])
    return entries
