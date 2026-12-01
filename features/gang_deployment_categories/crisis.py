"""Link the gang filters into the native emergency prisoner-category grid."""

import json
from pathlib import Path
import struct

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
NATIVE = {
    "Game": 0xD57900, "Font": 0xD57898,
    "NativeHasDlc": 0x1C6B50, "BuildNativeCrisisGrid": 0x29B3B0,
    "AppendNativeCrisisSector": 0x29B960, "FindNativeControl": 0x10CA30,
    "RegisterNativeCrisisIcon": 0xF7960, "RunNativeCrisisAction": 0x29CFC0,
    "SetNativePlaceMode": 0x1F3430, "NativePointOverControl": 0x1FFF80,
    "NativeClickCrisisRow": 0x29CC90, "NativeClearCrisisRows": 0x29CEF0,
    "NativeWeaponsFreeNotification": 0x7C7B90, "NativeCrisisEscalation": 0x7D1EA0,
    "NativeWriteCrisisSectors": 0x7C86A0, "NativeReadCrisisSectors": 0x7C8960,
    "NativeCancelCrisisSearch": 0x504090, "NativeBuildCrisisSearch": 0x5029C0,
    "NativeSecurityTier": 0x29D070, "NativeCategorySector": 0x29D0E0,
    "NativeSectorAt": 0x70CE50, "NativeResetDoor": 0x526A90, "NativePrisonerHome": 0x6C59E0,
    "NativeRoomSector": 0x6F8740, "NativeCrisisObject": 0x7BADC0,
    "InsertSaveProperty": 0x1610E0, "FindSaveProperty": 0x161040,
}
CALLS = (
    (0x29B38D, 0x29B3B0, "BuildGangCrisisGrid"),
    (0x29B42A, 0x29B960, "AppendCrisisCategoryForMode"),
    (0x29CC7B, 0x29CC90, "ClickGangCrisisRow"),
    (0x29CE0D, 0x29CEF0, "ClearGangCrisisRows"),
    (0x7CBE86, 0x7C86A0, "SaveGangCrisisFromWorld"),
    (0x7CED3B, 0x7C8960, "LoadGangCrisisFromWorld"),
    (0x7C8268, 0x504090, "RebuildCrisisSearchWithGangs"),
    (0x7C8478, 0x504090, "RebuildCrisisSearchWithGangs"),
    (0x7C8528, 0x504090, "RebuildCrisisSearchWithGangs"),
)
ENTRY_DRAW = 0x29BFF0
DRAW_PROLOGUE = bytes.fromhex("48 8B C4 55 56 57 41 54")
CLICK_AVAILABILITY = 0x29CC51
SEARCH_MAP = 0x5029F6
SEARCH_PRISONER = 0x502AED
SEARCH_ACTOR_STOCK = bytes.fromhex("48 85 F6 0F 84 EA 02 00 00")
SEARCH_ITEM = 0x502E5E
SEARCH_ROOM = 0x5031DD


def branch(ip, operation, destination):
    return operation + struct.pack("<i", destination - ip - len(operation) - 4)


def redirect(image, site, signature, payload, *, native_frame=True):
    start = image.add_code(payload, **({"unwind_from": site} if native_frame else {}))
    # Keep native-frame destinations in .pdata branches rather than unwind epilogues.
    prefix = b"\x39\xc0" + branch(site + 2, b"\x0f\x84", start) if native_frame else near_jump(site, start)
    if len(prefix) > len(signature):
        raise ValueError(f"Gang action at {site:#x} has an incomplete hook signature")
    image.patch(site, signature, prefix.ljust(len(signature), b"\x90"))


def availability(base):
    code = bytearray(bytes.fromhex("41 8D 40 F2 83 F8 03"))
    code.extend(branch(base + len(code), b"\x0f\x86", 0x29CC75))
    code.extend(bytes.fromhex("41 83 F8 01"))
    code.extend(branch(base + len(code), b"\x0f\x86", 0x29CC75))
    code.extend(branch(base + len(code), b"\x0f\x87", 0x29CC57))
    return code


def category_map(base):
    return (bytes.fromhex("8D 41 F2 83 F8 03") + branch(base + 6, b"\x0f\x87", 0x29D0E0) +
            bytes.fromhex("8B C1 C3"))


def search_actor(base, matcher):
    code = bytearray(bytes.fromhex("8B 45 A7 83 E8 0E 83 F8 03"))
    code.extend(b"\x77\x00")
    stock = len(code) - 1
    code.extend(bytes.fromhex("48 85 F6"))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x502F51))
    code.extend(bytes.fromhex("83 7E 40 6D"))
    code.extend(branch(base + len(code), b"\x0f\x85", 0x502DE0))
    code.extend(bytes.fromhex("48 8B CE 8B 55 A7"))
    code.extend(branch(base + len(code), b"\xe8", matcher))
    code.extend(bytes.fromhex("85 C0"))
    code.extend(branch(base + len(code), b"\x0f\x85", 0x502BCC))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x502DD7))
    code[stock] = len(code) - stock - 1
    code.extend(bytes.fromhex("48 85 F6"))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x502DE0))
    code.extend(branch(base + len(code), b"\x0f\x85", 0x502AF6))
    return code


def search_item(base):
    code = bytearray(bytes.fromhex("8D 4B F2 83 F9 03 77 00"))
    stock = len(code) - 1
    code.extend(bytes.fromhex("BA 20 00 00 00 D3 E2 83 F9 03 75 05 BA E0 00 00 00 85 90 CC 01 00 00"))
    code.extend(branch(base + len(code), b"\x0f\x85", 0x502E87))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x502F51))
    code[stock] = len(code) - stock - 1
    code.extend(bytes.fromhex("8B 48 64 83 F9 0A"))
    code.extend(branch(base + len(code), b"\x0f\x85", 0x502E72))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x502E66))
    return code


def search_room(base, matcher):
    code = bytearray(bytes.fromhex("8B 55 A7 8D 42 F2 83 F8 03 77 00"))
    stock = len(code) - 1
    code.extend(bytes.fromhex("48 8B CB"))
    code.extend(branch(base + len(code), b"\xe8", matcher))
    code.extend(bytes.fromhex("85 C0"))
    code.extend(branch(base + len(code), b"\x0f\x85", 0x503228))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x5032F3))
    code[stock] = len(code) - stock - 1
    code.extend(bytes.fromhex("48 8B CB"))
    code.extend(branch(base + len(code), b"\xe8", 0x6F8740))
    code.extend(bytes.fromhex("39 C0"))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x5031E5))
    return code


BANGUP = (
    (0x7C7DB4, "E8 B7 52 AD FF 39 86 34 0A 00 00 0F 84 9C 00 00 00", False, False, 0x7C7E61, 0x7C7E85),
    (0x7C7F05, "E8 66 51 AD FF 39 83 34 0A 00 00 74 7B", True, False, 0x7C7F8D, 0x7C7F97),
    (0x7C8020, "E8 4B 50 AD FF 39 83 34 0A 00 00 0F 84 96 00 00 00", True, True, 0x7C80C7, 0x7C80D6),
    (0x7C8153, "E8 18 4F AD FF 39 83 34 0A 00 00 74 74", True, True, 0x7C81D4, 0x7C81E8),
)


def bangup_actor(base, matcher, keep_gang, site, signature, rbx, enabling, apply_site, skip_site):
    code = bytearray(bytes.fromhex("8D 45 F2 83 F8 03 77 00"))
    stock = len(code) - 1
    actor_param = bytes.fromhex("48 8B CB" if rbx else "48 8B CE")
    code.extend(actor_param)
    code.extend(bytes.fromhex("8B D5 41 B8") + struct.pack("<I", enabling))
    code.extend(branch(base + len(code), b"\xe8", matcher))
    code.extend(bytes.fromhex("85 C0"))
    code.extend(branch(base + len(code), b"\x0f\x85", apply_site))
    code.extend(branch(base + len(code), b"\x0f\x84", skip_site))
    code[stock] = len(code) - stock - 1
    if not enabling:
        code.extend(actor_param)
        code.extend(branch(base + len(code), b"\xe8", keep_gang))
        code.extend(bytes.fromhex("85 C0"))
        code.extend(branch(base + len(code), b"\x0f\x85", skip_site))
        code.extend(bytes.fromhex("8B CD"))
    code.extend(branch(base + len(code), b"\xe8", 0x29D070))
    code.extend(signature[5:11])
    code.extend(branch(base + len(code), b"\x0f\x84", apply_site))
    code.extend(branch(base + len(code), b"\x0f\x85", site + len(signature)))
    return code


LOCKDOWN_CHECK = 0x7C79BA
DOOR_UNLOCKS = (0x528E50, 0x528EC5, 0x5299CE)
DOOR_SCOPE = 0x52860A
DOOR_GLOBAL = 0x529724
DOOR_GATES = (
    (0x5296F4, "80 B8 12 46 00 00 00 75 11", 0x52970E, 0x5296FD, ""),
    (0x529915, "80 B8 12 46 00 00 00 75 07", 0x529925, 0x52991E, ""),
    (0x52994E, "80 B9 12 46 00 00 00 75 52", 0x5299A9, 0x529957, ""),
    (0x5299FB, "41 80 BA 12 46 00 00 00 0F 85 82 02 00 00", 0x529C8B, 0x529A09,
     "4D 8B 93 98 01 00 00 48 8D 97 6C 02 00 00"),
)
DOOR_OPEN_GATES = (
    (0x526E30, "80 BF 15 47 00 00 00 74 71", 0x526EAA, 0x526E39, True),
    (0x526EB1, "80 B8 12 46 00 00 00 0F 84 A6 00 00 00", 0x526EBE, 0x526F64, False),
)


def gang_door_gate(base, matcher, original_compare, active, inactive, reload=b"", *, opening=False,
                   zero_enables=False):
    code = bytearray(original_compare)
    code.extend(branch(base + len(code), b"\x0f\x84" if zero_enables else b"\x0f\x85", active))
    code.extend(bytes.fromhex("49 8B CE" if opening else "48 8B CF"))
    code.extend(branch(base + len(code), b"\xe8", matcher))
    code.extend(branch(base + len(code), b"\x4c\x8b\x1d", NATIVE["Game"]))
    code.extend(bytes.fromhex("85 C0"))
    code.extend(reload)
    code.extend(branch(base + len(code), b"\x0f\x85", active))
    code.extend(branch(base + len(code), b"\x0f\x84", inactive))
    return code


def gang_door_animation(base, matcher, scoped):
    if scoped:
        code = bytearray(bytes.fromhex("80 BB 15 47 00 00 00"))
        code.extend(branch(base + len(code), b"\x0f\x84", 0x5296B6))
    else:
        code = bytearray(bytes.fromhex("80 B8 12 46 00 00 00"))
        code.extend(branch(base + len(code), b"\x0f\x85", 0x529731))
    code.extend(bytes.fromhex("48 8B CF"))
    code.extend(branch(base + len(code), b"\xe8", matcher))
    code.extend(branch(base + len(code), b"\x4c\x8b\x1d", NATIVE["Game"]))
    code.extend(bytes.fromhex("85 C0"))
    code.extend(branch(base + len(code), b"\x0f\x85", 0x5296B6 if scoped else 0x529731))
    if scoped:
        code.extend(branch(base + len(code), b"\x0f\x84", 0x528617))
    else:
        code.extend(bytes.fromhex("49 8B 83 98 01 00 00"))
        code.extend(branch(base + len(code), b"\x0f\x84", 0x52990E))
    return code


def lockdown_sector(base):
    code = bytearray(bytes.fromhex("8D 4D F2 83 F9 03 77 00"))
    stock = len(code) - 1
    code.extend(bytes.fromhex("48 85 C0"))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x7C7A44))
    code.extend(bytes.fromhex("BA 20 00 00 00 D3 E2 83 F9 03 75 05 BA E0 00 00 00 85 90 CC 01 00 00"))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x7C7A44))
    code.extend(bytes.fromhex("41 8B 4B 40"))
    code.extend(branch(base + len(code), b"\xe8", 0x7DD5B0))
    code.extend(bytes.fromhex("84 C0"))
    code.extend(branch(base + len(code), b"\x0f\x85", 0x7C7A38))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x7C7A44))
    code[stock] = len(code) - stock - 1
    code.extend(bytes.fromhex("48 85 C0"))
    code.extend(branch(base + len(code), b"\x0f\x84", 0x7C7A15))
    code.extend(bytes.fromhex("44 8B 48 64"))
    code.extend(branch(base + len(code), b"\x0f\x85", 0x7C79C3))
    return code


def apply(image, toolbar_symbols):
    payload = json.loads((HERE / "crisis_thunks.json").read_text(encoding="utf-8"))
    bindings = dict(NATIVE)
    bindings["DrawGangCategoryIcon"] = toolbar_symbols["DrawGangCategoryIcon"]
    bindings["GangCrisisState"] = image.add_zeroed_state(24)
    bindings["NativeDrawCrisisRow"] = image.add_code(
        lambda base: DRAW_PROLOGUE + near_jump(base + len(DRAW_PROLOGUE), ENTRY_DRAW + len(DRAW_PROLOGUE)))

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = base + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, target - base - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    symbols = {name: base + offset for name, offset in payload["procedures"].items()}
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))
    for site, stock, target in CALLS:
        image.patch(site, branch(site, b"\xe8", stock), branch(site, b"\xe8", symbols[target]))
    image.patch(0x29CE79, near_jump(0x29CE79, 0x29CEF0), near_jump(0x29CE79, symbols["ClearStockCrisisRows"]))
    image.patch(ENTRY_DRAW, DRAW_PROLOGUE, near_jump(ENTRY_DRAW, symbols["DrawGangCrisisRow"]).ljust(8, b"\x90"))
    # The six-byte gate precedes any access to the original availability array.
    gate = image.add_code(availability, unwind_from=CLICK_AVAILABILITY)
    image.patch(CLICK_AVAILABILITY, bytes.fromhex("41 83 F8 01 76 1E"), near_jump(CLICK_AVAILABILITY, gate) + b"\x90")
    mapper = image.add_code(category_map)
    image.patch(SEARCH_MAP, branch(SEARCH_MAP, b"\xe8", 0x29D0E0), branch(SEARCH_MAP, b"\xe8", mapper))
    redirect(image, SEARCH_PRISONER, SEARCH_ACTOR_STOCK,
             lambda start: search_actor(start, symbols["MatchCrisisGangCategory"]))
    redirect(image, SEARCH_ITEM, bytes.fromhex("8B 48 64 83 F9 0A 75 0C"), search_item)
    redirect(image, SEARCH_ROOM, bytes.fromhex("48 8B CB E8 5B 55 1F 00"),
             lambda start: search_room(start, symbols["MatchCrisisGangRoom"]))
    for site, data, rbx, enabling, apply_site, skip_site in BANGUP:
        signature = bytes.fromhex(data)
        redirect(image, site, signature,
                 lambda start, site=site, signature=signature, rbx=rbx, enable=enabling,
                 on=apply_site, off=skip_site: bangup_actor(start, symbols["MatchCrisisGangBangup"],
                     symbols["KeepGangBangupAfterStockClear"], site, signature, rbx, enable, on, off))
    redirect(image, LOCKDOWN_CHECK, bytes.fromhex("48 85 C0 74 56 44 8B 48 64"), lockdown_sector)
    redirect(image, DOOR_SCOPE, bytes.fromhex("80 BB 15 47 00 00 00 0F 84 9F 10 00 00"),
             lambda start: gang_door_animation(start, symbols["GangCrisisLocksDoor"], True))
    redirect(image, DOOR_GLOBAL, bytes.fromhex("80 B8 12 46 00 00 00 0F 84 DD 01 00 00"),
             lambda start: gang_door_animation(start, symbols["GangCrisisLocksDoor"], False))
    for site, original, active, inactive, reload in DOOR_GATES:
        signature = bytes.fromhex(original)
        compare = signature[:8 if signature[0] == 0x41 else 7]
        redirect(image, site, signature,
                 lambda start, cmp=compare, on=active, off=inactive, restore=bytes.fromhex(reload):
                     gang_door_gate(start, symbols["GangCrisisLocksDoor"], cmp, on, off, restore))
    for site, original, active, inactive, zero_enables in DOOR_OPEN_GATES:
        signature = bytes.fromhex(original)
        redirect(image, site, signature,
                 lambda start, cmp=signature[:7], on=active, off=inactive, zero=zero_enables:
                     gang_door_gate(start, symbols["GangCrisisLocksDoor"], cmp, on, off,
                                    opening=True, zero_enables=zero))
    for site in DOOR_UNLOCKS:
        image.patch(site, branch(site, b"\xe8", 0x526A90), branch(site, b"\xe8", symbols["KeepGangDoorLocked"]))
    return symbols


if __name__ == "__main__":
    import argparse
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    obj = parser.parse_args().object_file
    exports = (*dict.fromkeys(name for _, _, name in CALLS), "DrawGangCrisisRow", "ClearStockCrisisRows",
               "GangCrisisMask", "GangCrisisMember",
               "MatchCrisisGangCategory", "MatchCrisisGangBangup", "KeepGangBangupAfterStockClear",
               "ActivateScheduledGangCrisis", "GangCrisisLocksDoor", "KeepGangDoorLocked", "MatchCrisisGangRoom")
    record = export(obj.read_bytes(), exports)
    (HERE / "crisis_thunks.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
