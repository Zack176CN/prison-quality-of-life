"""Extend native Roll Call actor, cell and door checks with the selected gangs."""

import json
from pathlib import Path
import struct

from patch_image import align


HERE = Path(__file__).resolve().parent
GAME = 0xD57900
NATIVE = {"Game": GAME, "ResolveRollCallObject": 0x7BADC0, "GetRollCallRoomSector": 0x6F8740}


def branch(code, base, opcode, dest):
    code.extend(opcode)
    code.extend(struct.pack("<i", dest - base - len(code) - 4))


def resume(code, base, dest):
    # Conditional branches keep the inherited native stack frame active during unwind.
    branch(code, base, b"\x0f\x84", dest)
    branch(code, base, b"\x0f\x85", dest)


def link(image, symbols):
    payloads = json.loads((HERE / "rollcall_thunks.json").read_text(encoding="utf-8"))
    regions, entries = [], {}
    size = 0
    for payload in payloads:
        start = align(size, 16)
        body = bytes.fromhex(payload["code"])
        regions.append((start, body, payload))
        entries.update({name: start + point for name, point in payload["procedures"].items()})
        size = start + len(body)

    def relocate(base):
        bindings = NATIVE | symbols | {name: base + point for name, point in entries.items()}
        result = bytearray(b"\xCC" * size)
        for start, body, payload in regions:
            result[start:start + len(body)] = body
            for offset, extra, symbol, addend in payload["relocations"]:
                target = base + start + symbol if isinstance(symbol, int) else bindings[symbol] + addend
                site = start + offset
                struct.pack_into("<i", result, site, target - base - site - 4 - extra)
        return result

    base = image.add_code(relocate)
    for start, _, payload in regions:
        for begin, end, unwind in payload["runtime"]:
            image.add_runtime_function(base + start + begin, base + start + end, unwind=bytes.fromhex(unwind))
    return {name: base + point for name, point in entries.items()}


def while_active(origin, positive, no_match, game_register, check):
    code = bytearray()
    branch(code, origin, b"\xe8", check)
    branch(code, origin, game_register, GAME)
    branch(code, origin, b"\x0f\x85", positive)
    resume(code, origin, no_match)
    return code


def actor_flag(origin, check):
    code = bytearray.fromhex("49 8b 8a 98 01 00 00")  # RCX still receives the original World pointer.
    branch(code, origin, b"\xe8", check)
    code.extend(bytes.fromhex("74 03 41 b4 01"))    # On a match set the stock Roll Call flag in R12B.
    resume(code, origin, 0x6322A5)
    return code


def door_actor_flag(origin, check):
    code = bytearray.fromhex("80 b9 e1 46 00 00 00")
    branch(code, origin, b"\x0f\x85", 0x529AFB)
    branch(code, origin, b"\xe8", check)
    resume(code, origin, 0x529AFB)
    return code


def door_room_flag(origin, check):
    code = bytearray.fromhex("44 0f b6 b1 e1 46 00 00 45 84 f6")
    branch(code, origin, b"\x0f\x85", 0x529B53)
    branch(code, origin, b"\xe8", check)
    code.extend(bytes.fromhex("74 03 41 b6 01"))    # The original reader uses R14B.
    resume(code, origin, 0x529B53)
    return code


def room_gang_flag(origin, check):
    code = bytearray()
    branch(code, origin, b"\xe8", check)
    branch(code, origin, b"\x48\x8b\x0d", GAME)
    branch(code, origin, b"\x0f\x84", 0x6F4706)
    code.extend(bytes.fromhex("49 89 c9"))           # The stock categorized branch also requires R9 = Game.
    resume(code, origin, 0x6F47DD)
    return code


def apply(image, action_symbols):
    check = link(image, action_symbols)
    sites = (
        (0x630298, "48 8B 0D 61 76 72 00", lambda at: while_active(
            at, 0x630385, 0x63029F, b"\x48\x8b\x0d", check["CheckRollCallRbxActor"])),
        (0x63B215, "4C 8B 15 E4 C6 71 00", lambda at: while_active(
            at, 0x63C042, 0x63B21C, b"\x4c\x8b\x15", check["CheckRollCallRbxActor"])),
        (0x63229E, "49 8B 8A 98 01 00 00", lambda at: actor_flag(at, check["CheckRollCallRsiActor"])),
        (0x529AF4, "80 B9 E1 46 00 00 00", lambda at: door_actor_flag(at, check["CheckRollCallR14Actor"])),
        (0x529B4B, "44 0F B6 B1 E1 46 00 00", lambda at: door_room_flag(at, check["CheckRollCallRbxRoom"])),
        (0x6F46FF, "48 8B 0D FA 31 66 00", lambda at: room_gang_flag(at, check["CheckRollCallRbxRoom"])),
    )
    for site, signature, build in sites:
        stock = bytes.fromhex(signature)
        detour = image.add_code(build, unwind_from=site)
        # There are seven-byte site signatures, so use a near jump into the inherited frame.
        patch = b"\xE9" + struct.pack("<i", detour - site - 5)
        image.patch(site, stock, patch.ljust(len(stock), b"\x90"))
    return check


if __name__ == "__main__":
    import argparse
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_object", type=Path)
    parser.add_argument("hooks_object", type=Path)
    args = parser.parse_args()
    records = [
        export(args.source_object.read_bytes(), ("GangRollCallActor", "GangRollCallRoom")),
        export(args.hooks_object.read_bytes(), (
            "CheckRollCallRbxActor", "CheckRollCallRsiActor", "CheckRollCallR14Actor", "CheckRollCallRbxRoom")),
    ]
    (HERE / "rollcall_thunks.json").write_text(json.dumps(records, indent=2) + "\n", encoding="utf-8")
