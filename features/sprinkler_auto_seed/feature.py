"""Plant preserved crop varieties from their local shed during a real sprinkler start."""

import argparse
import json
from pathlib import Path
import struct

from patch_image import near_jump
from ..farm_automation_interval.elapsed import branch, call
from ..farm_automation_interval.sprinkler import SPRINKLER_SITE
from ..fertilizer_sprinkler_priority.feature import STACK_SIZES, SYMBOLS as SPRINKLER_DETECTOR_SYMBOLS
from ..plant_replant.persistent import RETURN_FALSE, SEED_DEFER, SEED_INTERVAL


HERE = Path(__file__).resolve().parent
SPRAY_SEED_SITE = 0x628A86
STOCK = bytes.fromhex("80 BB 50 02 00 00 00 75 11")
NEW_SPRAY = SPRAY_SEED_SITE + len(STOCK)
ONGOING_SPRAY = 0x628AA0
ENTRY = "SeedSprinklerArea"
DEFER = "ShouldDeferSeedPlot"
HARVESTED = "SeedHarvestedPlot"
STOCK_AVAILABLE = "SprinklerStockAvailable"
RESERVED_STOCK = "ReservedSprinklerStock"
FINISH_RESERVATION = "FinishSprinklerReservation"
SEED_DISPATCH_STOCK = "GetSeedDispatchStock"
FERTILIZER_DISPATCH_STOCK = "GetFertilizerDispatchStock"
PRIORITY_FERTILIZER_STOCK = "FindPriorityFertilizerStock"
IDLE_SHED_BINDING = "CanUseIdleShedBinding"
AUTOMATION_UNITS = "ShedAutomationUnits"
SHED_MANUAL_POLICY = "ShedManualPolicyActive"
UNLIMITED_AUTOMATION_UNITS = bytes.fromhex("B8 FF FF FF FF C3")
RESERVATION_STUBS = {
    STOCK_AVAILABLE: b"\x31\xc0\xff\xc0\xc3",
    RESERVED_STOCK: RETURN_FALSE,
    FINISH_RESERVATION: RETURN_FALSE,
}
NATIVE = {
    "Game": 0xD57900,
    "ObjectDefinitions": 0xDECCA0,
    "ObjectDefinitionCount": 0xE085CC,
    "NativeWateringArea": 0x628DB0,
    "NativeCollectObjects": 0x7C3F70,
    "NativeFindRoom": 0x7BEAD0,
    "NativeResolveSeedObject": 0x7BADC0,
    "NativeFindSeedMaterialJob": 0x7A02D0,
    "NativeSeedMaterialJobs": 0x793970,
    "NativePlaceSeedPlant": 0x606A80,
    "NativeFinishSeedPlant": 0x7D7D40,
    "NativeChangeSeedStack": 0x729B10,
    "NativeRemoveSeedObject": 0x7BAC70,
    "NativeCancelSeedJob": 0x799520,
    "NativeFreeSeedVector": 0x8252F0,
    "NativeSprinklerSeedingOpcode": SPRAY_SEED_SITE,
    "NativeSprinklerCadenceOpcode": SPRINKLER_SITE,
    "NativeSprinklerPriorityOpcode": 0x5917D8,
}


def _entry(origin, plant):
    code = STOCK[:7]
    code += branch(0x85, origin + len(code), ONGOING_SPRAY)
    code += bytes.fromhex("48 8B CB")  # Native device is already in the nonvolatile RBX.
    code += call(origin + len(code), plant)
    code += STOCK[:7]
    code += branch(0x84, origin + len(code), NEW_SPRAY)
    return code + branch(0x85, origin + len(code), ONGOING_SPRAY)


def _bind(image, stub, target):
    offset = stub - image.new_section_rva
    end = offset + len(RETURN_FALSE)
    if image.payload[offset:end] != RETURN_FALSE:
        raise ValueError(f"Unexpected sprinkler seed helper at RVA 0x{stub:X}")
    image.payload[offset:end] = near_jump(stub, target)


def bind_interval_reader(image, replant_symbols, reader):
    """Use the shared cadence policy when that independent feature is installed."""
    _bind(image, replant_symbols[SEED_INTERVAL], reader)


def bind_reservation_helpers(image, seed_symbols, reservation_symbols):
    """Connect both seed consumers to the optional shared priority reservations."""
    for name, expected in RESERVATION_STUBS.items():
        stub = seed_symbols[name]
        begin = stub - image.new_section_rva
        end = begin + len(expected)
        if image.payload[begin:end] != expected:
            raise ValueError(f"Unexpected sprinkler reservation helper at RVA 0x{stub:X}")
        image.payload[begin:end] = near_jump(stub, reservation_symbols[name])


def bind_automation_units(image, seed_symbols, helper):
    """Limit shed material to the units available for the machine."""
    stub = seed_symbols[AUTOMATION_UNITS]
    begin = stub - image.new_section_rva
    end = begin + len(UNLIMITED_AUTOMATION_UNITS)
    if image.payload[begin:end] != UNLIMITED_AUTOMATION_UNITS:
        raise ValueError(f"Unexpected sprinkler supply guard at RVA 0x{stub:X}")
    image.payload[begin:end] = near_jump(stub, helper) + b"\x90"


def bind_manual_shed_policy(image, seed_symbols, helper):
    """Use shared racks only where workers withdraw individual units."""
    _bind(image, seed_symbols[SHED_MANUAL_POLICY], helper)


def link_water_detector(image, *, entry="FindNearbySprinkler", require_cached_readiness=True):
    """Link the native watering footprint and readiness checks."""
    payload_path = HERE.parent / "fertilizer_sprinkler_priority" / "thunks.json"
    payload = json.loads(payload_path.read_text(encoding="utf-8"))
    find = payload["procedures"]["FindNearbySprinkler"]
    check = payload["procedures"]["CanSprinklerWater"] - find
    instructions = bytes.fromhex(payload["code"])[find:]
    if not require_cached_readiness:
        # Save loading can reach the pending ledger before a sprinkler's first update.
        cached_readiness = bytes.fromhex("80 BA 51 02 00 00 00 74 40")
        if instructions.count(cached_readiness, check) != 1:
            raise ValueError("Unexpected native sprinkler readiness gate")
        instructions = instructions.replace(cached_readiness, b"\x90" * len(cached_readiness))
    entry_offset = {"FindNearbySprinkler": 0, "CanSprinklerWater": check}[entry]

    def link(origin):
        code = bytearray(instructions)
        for offset, adjustment, name in payload["relocations"]:
            if offset < find:
                continue
            position = offset - find
            destination = SPRINKLER_DETECTOR_SYMBOLS[name]
            struct.pack_into("<i", code, position, destination - origin - position - 4 - adjustment)
        return code

    base = image.add_code(link)
    from .water_override import register_water_gate
    register_water_gate(image, base + check, len(instructions) - check)
    for name, start, end in (("FindNearbySprinkler", 0, check), ("CanSprinklerWater", check, len(instructions))):
        stack_allocation = (STACK_SIZES[name] - 8) * 2 | 2
        unwind = bytes((1, 4, 1, 0, 4, stack_allocation, 0, 0))
        image.add_runtime_function(base + start, base + end, unwind=unwind)
    return base + entry_offset


def apply(image, replant_symbols):
    payload = json.loads((HERE / "seed.json").read_text(encoding="utf-8"))
    reservations = {name: image.add_code(lambda _, code=code: code)
                    for name, code in RESERVATION_STUBS.items()}
    automation_units = image.add_code(lambda _: UNLIMITED_AUTOMATION_UNITS)
    manual_shed_policy = image.add_code(lambda _: RETURN_FALSE)
    symbols = NATIVE | replant_symbols | {
        "FindNearbySprinkler": link_water_detector(image, require_cached_readiness=False),
        AUTOMATION_UNITS: automation_units,
        SHED_MANUAL_POLICY: manual_shed_policy,
    } | reservations

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = origin + symbol if isinstance(symbol, int) else symbols[symbol] + addend
            struct.pack_into("<i", code, offset, target - origin - offset - 4 - adjustment)
        return code

    base = image.add_code(link)
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + start, base + end, unwind=bytes.fromhex(unwind))
    _bind(image, replant_symbols[SEED_DEFER], base + payload["procedures"][DEFER])
    entry = base + payload["procedures"][ENTRY]
    gate = image.add_code(lambda origin: _entry(origin, entry), unwind_from=SPRAY_SEED_SITE)
    redirect = b"\xF8" + branch(0x83, SPRAY_SEED_SITE + 1, gate)
    image.patch(SPRAY_SEED_SITE, STOCK, redirect.ljust(len(STOCK), b"\x90"))
    spend, = [offset for offset, _, symbol, _ in payload["relocations"] if symbol == "NativeChangeSeedStack"]
    return {"SeedSpendSite": base + spend - 1} | {name: base + payload["procedures"][name] for name in (
        ENTRY, HARVESTED, SEED_DISPATCH_STOCK, FERTILIZER_DISPATCH_STOCK, PRIORITY_FERTILIZER_STOCK, IDLE_SHED_BINDING,
    )} | reservations | {AUTOMATION_UNITS: automation_units, SHED_MANUAL_POLICY: manual_shed_policy}


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), (
        ENTRY, DEFER, HARVESTED, SEED_DISPATCH_STOCK, FERTILIZER_DISPATCH_STOCK, PRIORITY_FERTILIZER_STOCK,
        IDLE_SHED_BINDING,
    ))
    (HERE / "seed.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
