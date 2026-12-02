"""Route native deliveries to farm sheds and let workmen claim those moves first."""

from __future__ import annotations

import json
import struct
from pathlib import Path

from patch_image import near_jump


ROUTING_SITE = 0x7A2CB6
STORE_ADMISSION_SITE = 0x79A917
STORE_ALLOCATION = bytes.fromhex("B9 D0 00 00 00 E8 73 49 14 00")
ALLOCATE_JOB = 0x8DF294
STORE_SITE = 0x79A966
ELIGIBILITY_SITE = 0x7958ED
FARM_ROLE_SITE = 0x79634A
FLOWER_ROLE_SITE = 0x796344
NATIVE = {
    "Game": 0xD57900,
    "ContinueRoleCheck": 0x7958F5,
    "ContinueStoreCreation": 0x79A96F,
    "ContinueFarmRole": 0x796351,
    "AllowFarmWork": 0x796A34,
    "FindMaterialJob": 0x7A02D0,
    "IndexMaterialJobs": 0x793970,
    "FindRoomAtTile": 0x7BEAD0,
    "ResolveObject": 0x7BADC0,
    "FindFarmShedSlot": 0x7926B0,
    "RouteAllocatedFarmMaterial": 0x792920,
    "TestNativeWorkEligibility": 0x53BB40,
}


def install_store_guard(image, allow_storage):
    """Check the resolved shipment before the native storage job is allocated."""
    resume = STORE_ADMISSION_SITE + len(STORE_ALLOCATION)

    def call(origin, target):
        return b"\xE8" + near_jump(origin, target)[1:]

    def emit(origin):
        # The original frame already has Win64 shadow space. RSI is the destination
        # handle pointer and the sixth argument is the cargo handle pointer.
        code = bytearray.fromhex("48 8B CE 48 8B 54 24 78")
        code.extend(call(origin + len(code), allow_storage))
        code.extend(bytes.fromhex("84 C0"))  # TEST AL, AL
        deny = b"\x31\xC0" + image.read(0x79A98E, 18) + b"\xC3"
        code.extend(bytes((0x75, len(deny))))  # JNZ over the original epilogue.
        code.extend(deny)
        code.extend(STORE_ALLOCATION[:5])
        code.extend(call(origin + len(code), ALLOCATE_JOB))
        code.extend(near_jump(origin + len(code), resume))
        return code

    gate = image.add_code(emit, unwind_from=STORE_ADMISSION_SITE)
    image.patch(STORE_ADMISSION_SITE, STORE_ALLOCATION, near_jump(STORE_ADMISSION_SITE, gate).ljust(
        len(STORE_ALLOCATION), b"\x90"))


def apply(image, orders=None):
    """Patch material routing and farm-supply hauling eligibility."""
    record = json.loads(Path(__file__).with_name("thunks.json").read_text(encoding="utf-8"))
    region = bytes.fromhex(record["code"])
    procedures = record["procedures"]
    if orders is None:
        no_order = image.add_code(lambda _: bytes.fromhex("31 C0 C3"))
        orders = {"HasBoundFertilizer": no_order, "RouteBoundFertilizer": no_order,
                  "BoundFarmDeliveryMatches": no_order}
    bindings = NATIVE | orders

    def link(origin):
        code = bytearray(region)
        for offset, adjustment, symbol in record["relocations"]:
            instruction_end = origin + offset + 4 + adjustment
            struct.pack_into("<i", code, offset, bindings[symbol] - instruction_end)
        return code

    origin = image.add_code(link)
    ordered = sorted(procedures, key=procedures.get)
    ends = dict(zip(ordered, [procedures[name] for name in ordered[1:]] + [len(region)]))
    image.patch(
        ROUTING_SITE,
        b"\xe8" + struct.pack("<i", NATIVE["RouteAllocatedFarmMaterial"] - ROUTING_SITE - 5),
        b"\xe8" + struct.pack("<i", origin + procedures["RouteFertilizerToFarm"] - ROUTING_SITE - 5),
    )
    for site, name, hex_marker in (
        (STORE_SITE, "MarkFertilizerJobTime", "48 89 44 24 78 41 8b 46 58"),
        (ELIGIBILITY_SITE, "FertilizerHaulerRole", "48 8b d6 e8 4b 62 da ff"),
        (FARM_ROLE_SITE, "AllowWorkmanAtFarmShed", "41 81 fa 73 01 00 00"),
        (FLOWER_ROLE_SITE, "AllowBoundFlowerShedWork", "41 83 fa 72 eb 07"),
    ):
        expected = bytes.fromhex(hex_marker)
        start = origin + procedures[name]
        image.patch(site, expected, near_jump(site, start).ljust(len(expected), b"\x90"))
        image.add_runtime_function(start, origin + ends[name], unwind_from=site)

    for name, stack in (
        ("RouteFertilizerToFarm", 0x58),
        ("CanCoexistWithSearch", 0x38),
        ("FertilizerShedJob", 0x38),
    ):
        allocation = ((stack // 8 - 1) << 4) | 2
        unwind = bytes((1, 4, 1, 0, 4, allocation, 0, 0))
        image.add_runtime_function(origin + procedures[name], origin + ends[name], unwind=unwind)

    if "AllowFarmCargoStorage" in orders:
        install_store_guard(image, orders["AllowFarmCargoStorage"])
