"""Apply in-stock fertilizer at the start of a native outdoor sprinkler cycle."""

import json
import struct
from pathlib import Path

from patch_image import near_jump


SITE = 0x628A8F
STOCK = bytes.fromhex("c7 83 44 02 00 00 00 00 00 00 c6 83 50 02 00 00 01")
ALREADY_WATERING = bytes.fromhex("80 bb 50 02 00 00 00 75 11")
WATERING_CALL = bytes.fromhex("48 8b cb e8 88 04 00 00")
SYMBOLS = {
    "Animate": SITE + len(STOCK) + len(WATERING_CALL),
    "Water": 0x628F30,
    "WateringArea": 0x628DB0,
    "Game": 0xD57900,
    "ResolveObject": 0x7BADC0,
    "ResolveRoom": 0x7B1D20,
    "GrowthStageAllowsFertilizing": 0x593950,
    "InstallObject": 0x606A80,
    "FertilizerInstalled": 0x59B0B0,
    "FinishInstallation": 0x7D7D40,
    "RemoveObject": 0x7BAC70,
    "ChangeCrateCount": 0x729B10,
    "CancelJob": 0x799520,
    "FreeVector": 0x8252F0,
    "FarmPriorityWaterOpcode": 0x5917D8,
}


def _allocation_unwind(stack_size):
    if stack_size <= 0x80:
        return bytes((1, 4, 1, 0, 4, ((stack_size - 8) << 1) | 2, 0, 0))
    return bytes((1, 7, 2, 0, 7, 1, stack_size // 8, 0))


def apply(image, *, stock_lookup=None, prefer_premium=False, policy_kind=False):
    for rva, expected in ((SITE - len(ALREADY_WATERING), ALREADY_WATERING), (SITE + len(STOCK), WATERING_CALL)):
        if image.read(rva, len(expected)) != expected:
            raise ValueError(f"{image.build}: unexpected outdoor sprinkler instruction at RVA 0x{rva:X}")
    if stock_lookup is None:
        from features.fertilizer_shed_stock.feature import prepare

        stock_lookup = prepare(image)

    if policy_kind:
        filename = "policy_thunks.json"
    else:
        filename = "quality_first_thunks.json" if prefer_premium else "thunks.json"
    payload = json.loads(Path(__file__).with_name(filename).read_text(encoding="utf-8"))
    stock_gate = stock_lookup
    symbols = SYMBOLS.copy()
    if policy_kind:
        stock_gate = image.add_code(lambda origin: near_jump(origin, stock_lookup))
        symbols["FinishSprinklerReservation"] = image.add_code(lambda _: b"\xC3" + b"\x90" * 4)
        symbols["CanUseIdleShedBinding"] = image.add_code(lambda _: b"\x31\xC0\xC3\x90\x90")
    symbols["FindShedStock"] = stock_gate
    procedures = payload["procedures"]
    routine_stacks = {"FertilizeSpray": 0x68, "FertilizeTile": 0xB8, "FindWateredCrop": 0x68,
                     "FindEquivalentFertilizerPlan": 0x48}

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, name in payload["relocations"]:
            destination = origin + procedures[name] if name in procedures else symbols[name]
            displacement_end = origin + offset + 4 + adjustment
            struct.pack_into("<i", code, offset, destination - displacement_end)
        return code

    base = image.add_code(link)
    ordered = sorted(procedures.items(), key=lambda item: item[1])
    for index, (name, start) in enumerate(ordered):
        end = ordered[index + 1][1] if index + 1 < len(ordered) else len(payload["code"]) // 2
        if name == "StartWatering":
            image.add_runtime_function(base + start, base + end, unwind_from=SITE)
        elif name in routine_stacks:
            image.add_runtime_function(base + start, base + end, unwind=_allocation_unwind(routine_stacks[name]))
    image.patch(SITE, STOCK, near_jump(SITE, base + procedures["StartWatering"]).ljust(len(STOCK), b"\x90"))
    linked = {
        "FindShedStock": stock_lookup,
        "FertilizeTile": base + procedures["FertilizeTile"],
        "FindLocalFertilizerPlan": base + procedures["FindLocalFertilizerPlan"],
    }
    # Only the inventory withdrawal on the successful path is a consumption.
    # Later RemoveObject calls revert a failed installation and must still run.
    stack, = [offset for offset, _, name in payload["relocations"] if name == "ChangeCrateCount"]
    loose = min(offset for offset, _, name in payload["relocations"] if name == "RemoveObject" and offset > stack)
    linked.update(FertilizerStackSpendSite=base+stack-1, LooseFertilizerSpendSite=base+loose-1)
    if policy_kind:
        linked.update(FindEquivalentFertilizerPlan=base + procedures["FindEquivalentFertilizerPlan"],
                      FindWateredCrop=base + procedures["FindWateredCrop"], StockGate=stock_gate,
                      FinishReservationGate=symbols["FinishSprinklerReservation"],
                      IdleShedBindingGate=symbols["CanUseIdleShedBinding"])
    return linked


def bind_reservation_helpers(image, sprinkler, *, find_stock, finish_reservation, can_use_idle_binding):
    """Use the same stock allocation at dispatch and after a successful dose."""
    original_lookup = sprinkler["FindShedStock"]

    def select_stock(origin):
        priority = SYMBOLS["FarmPriorityWaterOpcode"]
        # cmp byte ptr [rip+priority], E9 / jne original lookup / jmp reserved lookup
        return (b"\x80\x3D" + struct.pack("<i", priority - origin - 7) + b"\xE9\x0F\x85" +
                struct.pack("<i", original_lookup - origin - 13) + near_jump(origin + 13, find_stock))

    target = image.add_code(select_stock)
    for slot, expected, entry in (
        (sprinkler["StockGate"], near_jump(sprinkler["StockGate"], original_lookup), target),
        (sprinkler["FinishReservationGate"], b"\xC3" + b"\x90" * 4, finish_reservation),
        (sprinkler["IdleShedBindingGate"], b"\x31\xC0\xC3\x90\x90", can_use_idle_binding),
    ):
        offset = slot - image.new_section_rva
        if image.payload[offset:offset + 5] != expected:
            raise ValueError(f"Unexpected fertilizer reservation binding at RVA 0x{slot:X}")
        image.payload[offset:offset + 5] = near_jump(slot, entry)
