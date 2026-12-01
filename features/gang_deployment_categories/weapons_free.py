"""Apply gang selection to native Free Fire target and weapon decisions."""

import json
from pathlib import Path
import struct

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
GAME = 0xD57900
NATIVE_PICK_WEAPON = 0x536CB0
WEAPON_PROLOGUE = bytes.fromhex("48 89 5C 24 10 48 89 74 24 18")
ATTACK = 0x723923
FIRE_WEAPON = 0x537357
NATIVE = {
    "Game": GAME, "NativeWeaponsResolveActor": 0x7BADC0, "NativeFreeFireTarget": 0x723D80,
    "NativeWeaponSelection": NATIVE_PICK_WEAPON, "NativeWeaponsSector": 0x70CE50,
}
EXPORTS = ("GangFreeFireAttack", "GangFreeFireForCurrentTarget", "GangFreeFireCombatWeapon")


def rel(origin, opcode, destination):
    return opcode + struct.pack("<i", destination - origin - len(opcode) - 4)


def branch_frame(image, site, expected, emit):
    start = image.add_code(emit, unwind_from=site)
    redirect = b"\x39\xc0" + rel(site + 2, b"\x0f\x84", start)
    image.patch(site, expected, redirect.ljust(len(expected), b"\x90"))


def open_category_grid(origin):
    # Preserve the original DLC/config test for every other stock emergency item.
    code = bytearray(bytes.fromhex("83 FE 01 75 00 4C 8B 99 98 01 00 00 4D 85 DB 74 00"))
    code.extend(bytes.fromhex("41 83 BB 44 46 00 00 01 72 00 41 83 BB 44 46 00 00 04"))
    code.extend(rel(origin + len(code), b"\x0f\x86", 0x1F750C))
    for jump in (4, 16, 26):
        code[jump] = len(code) - jump - 1
    code.extend(bytes.fromhex("84 C0"))
    code.extend(rel(origin + len(code), b"\x0f\x84", 0x1F7B44))
    code.extend(rel(origin + len(code), b"\x0f\x85", 0x1F74F8))
    return code


def pick_weapon_entry(base, scoped):
    code = bytes.fromhex("C7 44 24 20") + struct.pack("<I", scoped) + WEAPON_PROLOGUE
    return code + near_jump(base + len(code), NATIVE_PICK_WEAPON + len(WEAPON_PROLOGUE))


def weapon_allowed(base):
    # The added marker exists only in this call's unused fourth Win64 home slot.
    code = bytearray(bytes.fromhex("83 7C 24 48 01 75 00 8B 77 40 81 FE 83 00 00 00"))
    code.extend(rel(base + len(code), b"\x0f\x84", 0x536EEC))
    code[6] = len(code) - 7
    code.extend(bytes.fromhex("B2 01 B9 03 00 00 00"))
    code.extend(rel(base + len(code), b"\xe8", 0x1C6B50))
    code.extend(bytes.fromhex("39 C0"))
    code.extend(rel(base + len(code), b"\x0f\x84", 0x536E4B))
    return code


def stock_stance(base, predicate, *, offset, shadow_stance, continuation, valid_handle, unavailable):
    code = bytearray(bytes.fromhex("48 8B CB"))
    code.extend(bytes.fromhex("41 8B D2" if shadow_stance else "33 D2"))
    code.extend(b"\x41\xb8" + struct.pack("<I", offset))
    code.extend(rel(base + len(code), b"\xe8", predicate))
    if shadow_stance:
        code.extend(bytes.fromhex("44 0F B6 D0"))
    code.extend(bytes.fromhex("A9 00 01 00 00 74 00"))
    not_scoped = len(code) - 1
    code.extend(bytes.fromhex("41 BA 01 00 00 00" if shadow_stance else "41 8B FE"))
    code.extend(rel(base + len(code), b"\x0f\x85", continuation))
    code[not_scoped] = len(code) - not_scoped - 1
    code.extend(bytes.fromhex("83 BB") + struct.pack("<I", offset) + b"\xff")
    code.extend(rel(base + len(code), b"\x0f\x84", unavailable))
    code.extend(rel(base + len(code), b"\x0f\x85", valid_handle))
    return code


def apply(image, crisis):
    payload = json.loads((HERE / "weapons_free_thunks.json").read_text(encoding="utf-8"))
    bindings = {**NATIVE, **crisis}
    native_entry = image.add_code(lambda base: pick_weapon_entry(base, False))
    bindings["NativeScopedWeaponSelection"] = image.add_code(lambda base: pick_weapon_entry(base, True))

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = base + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, target - base - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    symbols = {name: base + payload["procedures"][name] for name in EXPORTS}
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))
    image.patch(NATIVE_PICK_WEAPON, WEAPON_PROLOGUE,
                near_jump(NATIVE_PICK_WEAPON, native_entry).ljust(len(WEAPON_PROLOGUE), b"\x90"))
    branch_frame(image, 0x1F74F0, bytes.fromhex("84 C0 0F 84 4C 06 00 00"), open_category_grid)
    branch_frame(image, 0x536E3F, bytes.fromhex("B2 01 B9 03 00 00 00 E8 05 FD C8 FF"), weapon_allowed)
    image.patch(ATTACK, rel(ATTACK, b"\xe8", 0x723D80), rel(ATTACK, b"\xe8", symbols["GangFreeFireAttack"]))
    combat_weapon = image.add_code(lambda cave: b"\x4c\x8b\xc3" + near_jump(cave + 3, symbols["GangFreeFireCombatWeapon"]))
    image.patch(FIRE_WEAPON, rel(FIRE_WEAPON, b"\xe8", NATIVE_PICK_WEAPON), rel(FIRE_WEAPON, b"\xe8", combat_weapon))
    branch_frame(image, 0x4883EA, bytes.fromhex("83 BB 80 0B 00 00 FF 74 09"),
                 lambda cave: stock_stance(cave, symbols["GangFreeFireForCurrentTarget"], offset=0xB80,
                                           shadow_stance=True, continuation=0x4883FF,
                                           valid_handle=0x4883F3, unavailable=0x4883FC))
    branch_frame(image, 0x4AE3E8, bytes.fromhex("83 BB 4C 0B 00 00 FF 74 09"),
                 lambda cave: stock_stance(cave, symbols["GangFreeFireForCurrentTarget"], offset=0xB4C,
                                           shadow_stance=False, continuation=0x4AE3FD,
                                           valid_handle=0x4AE3F1, unavailable=0x4AE3FA))
    return symbols


if __name__ == "__main__":
    import argparse
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    obj = parser.parse_args().object_file
    result = export(obj.read_bytes(), EXPORTS)
    (HERE / "weapons_free_thunks.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
