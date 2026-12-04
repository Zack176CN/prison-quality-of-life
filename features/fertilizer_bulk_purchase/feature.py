"""Stock paid farm supplies directly in the requesting Shed."""

from __future__ import annotations

import json
import struct
from pathlib import Path

from patch_image import align, near_jump

# Exact alignment immediately after the native supply routine returns.
AUTO_PURCHASE_MARKER = 0x7351E6
MARKER_PADDING = b"\xCC" * 10
AUTO_PURCHASE_ENABLED = b"\x90" + MARKER_PADDING[1:]
HERE = Path(__file__).resolve().parent

ORDER_NATIVE = {
    "Game": 0xD57900,
    "ObjectDefinitions": 0xDECCA0,
    "ObjectDefinitionCount": 0xE085CC,
    "ShedAdmissionInstruction": 0x7DFA06,
    "FarmPurchaseHookOpcode": AUTO_PURCHASE_MARKER,
    "FarmAutomationHookOpcode": 0x628A59,
    "FarmSeedHookOpcode": 0x628A86,
    "SprinklerFertilizeOpcode": 0x628A8F,
    "SpawnSupplyCrate": 0x608780,
    "RemoveSupplyCrate": 0x7BAC70,
    "MakeTransactionKey": 0x101F80,
    "ObjectKeyPrefix": 0xAC0EF8,
    "AddTransaction": 0x5A0410,
    "FreeString": 0xED220,
    "AllocateNative": 0x8DF294,
    "FindRoomAtTile": 0x7BEAD0,
    "ResolveObject": 0x7BADC0,
    "IndexFarmMaterialJobs": 0x793970,
    "RefreshFarmJob": 0x7A8160,
    "LookupFarmJobNode": 0x148CF0,
    "DropReturnedSupply": 0x543C90,
    "FindShedSlotJob": 0x7952D0,
    "PutShedStack": 0x7DF590,
    "CollectRoomObjects": 0x7C3F70,
    "FreeObjectList": 0x8252F0,
    "StoreInShedJob": 0x79A8F0,
    "InsertSaveProperty": 0x1610E0,
    "FindSaveProperty": 0x161040,
    "AssignNativeText": 0xED4F0,
    "WriteNativeGrid": 0x7C9490,
    "UpdateNativeSupply": 0x733F40,
}
ORDER_HOOKS = (
    (0x732A79, "44 89 BB 3C 02 00 00", "SetTruckCrateQuantity"),
    (0x734C33, "89 B7 3C 02 00 00", "SetInstantCrateQuantity"),
    (0x7BB44A, "E8 F1 8A F7 FF", "UpdateOrdersAndSupply"),
)
POLICY_SAVE_HOOKS = (
    (0x7CAA08, "E8 83 EA FF FF", "SaveOrderProperties"),
    (0x7CC3A8, "E8 43 11 92 FF", "LoadOrderProperties"),
)


def attach_policy_persistence(image, entries, *, after_load=None, research=None):
    for site, signature, name in POLICY_SAVE_HOOKS:
        entry = entries[name]
        if after_load is not None and name == "LoadOrderProperties":
            def load_and_reset(origin):
                code = bytearray(bytes.fromhex("48 83 EC 38"))
                code.extend(b"\xE8" + near_jump(origin + len(code), entry)[1:])
                code.extend(bytes.fromhex("48 89 44 24 20"))
                code.extend(b"\xE8" + near_jump(origin + len(code), after_load)[1:])
                code.extend(bytes.fromhex("48 8B 44 24 20 48 83 C4 38 C3"))
                return code

            entry = image.add_code(load_and_reset, unwind=bytes.fromhex("01 04 01 00 04 62 00 00"))
        if research:
            callback = research['SaveResearchSettings' if name == 'SaveOrderProperties' else 'LoadResearchSettings']
            save = name == 'SaveOrderProperties'
            def world_callback(origin, entry=entry, callback=callback, save=save):
                code = bytearray(bytes.fromhex("48 83 EC 38"))
                code.extend(b"\xE8" + near_jump(origin + len(code), entry)[1:])
                code.extend(bytes.fromhex("48 89 44 24 20"))
                # The original native save/load routines preserve these nonvolatile
                # world/root registers. Preserve their return value for the caller.
                code.extend(bytes.fromhex("48 89 D9 4C 89 F2" if save else "48 89 F1 4C 89 EA"))
                code.extend(b"\xE8" + near_jump(origin + len(code), callback)[1:])
                code.extend(bytes.fromhex("48 8B 44 24 20 48 83 C4 38 C3"))
                return code
            entry = image.add_code(world_callback, unwind=bytes.fromhex("01 04 01 00 04 62 00 00"))
        replacement = b"\xE8" + near_jump(site, entry)[1:]
        image.patch(site, bytes.fromhex(signature), replacement)


def attach_order_runtime(image, entries):
    for site, signature, name in ORDER_HOOKS:
        original = bytes.fromhex(signature)
        replacement = b"\xE8" + near_jump(site, entries[name])[1:]
        image.patch(site, original, replacement.ljust(len(original), b"\x90"))


def prepare(image, *, install_runtime=True, install_persistence=True, pending_seed_mask=None, queued_seed_mask=None):
    """Link direct restocking, persisted settings, and saved shipment recovery."""
    payloads = []
    entries = {}
    size = 0
    for filename in ("orders.json", "order_hooks.json"):
        payload = json.loads((HERE / filename).read_text(encoding="utf-8"))
        start = align(size, 16)
        raw = bytes.fromhex(payload["code"])
        entries.update({name: start + offset for name, offset in payload["procedures"].items()})
        payloads.append((start, raw, payload))
        size = start + len(raw)

    state = image.add_zeroed_state(112)
    if pending_seed_mask is None or queued_seed_mask is None:
        no_seed_mask = image.add_code(lambda _: bytes.fromhex("31 C0 C3"))
        if pending_seed_mask is None:
            pending_seed_mask = no_seed_mask
        if queued_seed_mask is None:
            queued_seed_mask = no_seed_mask

    def relocate(base):
        labels = ORDER_NATIVE | {name: base + offset for name, offset in entries.items()}
        labels.update(FertilizerOrders=state, ReadPendingSeedKinds=pending_seed_mask,
                      ReadQueuedSeedKinds=queued_seed_mask)
        result = bytearray(b"\xCC" * size)
        for start, raw, payload in payloads:
            result[start:start + len(raw)] = raw
            for offset, adjustment, symbol, *extra in payload["relocations"]:
                displacement = start + offset
                addend = extra[0] if extra else 0
                destination = base + start + symbol if isinstance(symbol, int) else labels[symbol] + addend
                struct.pack_into("<i", result, displacement, destination - base - displacement - 4 - adjustment)
        return result

    origin = image.add_code(relocate)
    for start, raw, payload in payloads:
        for begin, end, unwind in payload.get("runtime", ()):
            image.add_runtime_function(origin + start + begin, origin + start + end, unwind=bytes.fromhex(unwind))
        if "runtime" in payload:
            continue
        procedures = sorted(payload["procedures"].items(), key=lambda procedure: procedure[1])
        for (_, begin), end in zip(procedures, [offset for _, offset in procedures[1:]] + [len(raw)]):
            unwind = bytes.fromhex("01 04 01 00 04 42 00 00")
            image.add_runtime_function(origin + start + begin, origin + start + end, unwind=unwind)

    entries = {name: origin + offset for name, offset in entries.items()}
    if install_runtime:
        attach_order_runtime(image, entries)
    if install_persistence:
        attach_policy_persistence(image, entries)
    return entries | {"FertilizerOrderState": state}


def apply(image, *, install_runtime=True, install_persistence=True, pending_seed_mask=None, queued_seed_mask=None):
    helpers = prepare(image, install_runtime=install_runtime, install_persistence=install_persistence,
                      pending_seed_mask=pending_seed_mask, queued_seed_mask=queued_seed_mask)
    image.patch(AUTO_PURCHASE_MARKER, MARKER_PADDING, AUTO_PURCHASE_ENABLED)
    return helpers
