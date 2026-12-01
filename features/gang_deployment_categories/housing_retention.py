"""Extend the stock housing recheck and retained-room guards for gang areas."""

import argparse
import json
from pathlib import Path
import struct
import subprocess

from .crisis import branch, redirect


HERE = Path(__file__).resolve().parent
NATIVE = {
    "NativeHousingRoomSector": 0x6F8740,
    "NativeHousingSectorAllowed": 0x713F20,
    "NativeHousingTypeAllowed": 0x7A0940,
    "NativeHousingCanMove": 0x7A1260,
}
EXPORTS = ("QueueGangHousingRecheck", "PickPreferredGangHousing")
ENQUEUE = 0x7A3072
PREFERRED = 0x7A414C
KEEP_GATES = (
    (0x7A41BD, "45 84 ED 0F 84 57 06 00 00", "45 84 ED", b"\x0f\x85", 0x7A481D),
    (0x7A4264, "8B 40 64 41 3B C7 0F 84 AD 05 00 00", "44 39 78 64", b"\x0f\x85", 0x7A481D),
    (0x7A42C8, "8B 40 64 41 3B C6 0F 84 D6 03 00 00", "44 39 70 64", b"\x0f\x85", 0x7A46AA),
    (0x7A4387, "80 B8 C4 01 00 00 00 0F 85 89 04 00 00", "80 B8 C4 01 00 00 00", b"\x0f\x84", 0x7A481D),
    (0x7A4432, "8B 40 64 41 3B C7 0F 84 DF 03 00 00", "44 39 78 64", b"\x0f\x85", 0x7A481D),
    (0x7A4496, "8B 40 64 41 3B C6 0F 84 08 02 00 00", "44 39 70 64", b"\x0f\x85", 0x7A46AA),
)


def enqueue(start, helper):
    code = bytearray(bytes.fromhex("48 8B CF 49 8B D6 4C 8D 85 20 03 00 00 44 8B CB"))
    code.extend(branch(start + len(code), b"\xe8", helper))
    code.extend(bytes.fromhex("84 C0"))
    code.extend(branch(start + len(code), b"\x0f\x84", 0x7A30E1))
    # The immediately preceding security branch may have enqueued this same actor.
    code.extend(bytes.fromhex("48 63 4C 24 6C 85 C9"))
    code.extend(branch(start + len(code), b"\x0f\x8e", 0x7A3085))
    code.extend(bytes.fromhex("48 8B 54 24 60 48 39 7C CA F8"))
    code.extend(branch(start + len(code), b"\x0f\x84", 0x7A30E1))
    code.extend(branch(start + len(code), b"\x0f\x85", 0x7A3085))
    return code


def prefer(start, helper, stock):
    code = bytearray(bytes.fromhex("48 8B CB 48 8B D6 4C 8D 85 20 03 00 00 45 8B CF"))
    code.extend(branch(start + len(code), b"\xe8", helper))
    code.extend(bytes.fromhex("48 83 F8 01"))
    code.extend(branch(start + len(code), b"\x0f\x84", 0x7A481D))
    code.extend(bytes.fromhex("48 85 C0 74 08 48 8B F8"))
    code.extend(branch(start + len(code), b"\xe9", 0x7A46B5))
    code.extend(stock)
    code.extend(branch(start + len(code), b"\xe9", PREFERRED + len(stock)))
    return code


def retain(start, check, if_stock_fails, fallthrough, keep, gang_admission):
    code = bytearray(check)
    code.extend(branch(start + len(code), if_stock_fails, fallthrough))
    # Once the stock checks pass, retain an owned room only if its added gang
    # category admits this prisoner. Original special gang flags stay native.
    code.extend(bytes.fromhex("8B 88 CC 01 00 00 F7 C1 E0 00 00 00"))
    code.extend(branch(start + len(code), b"\x0f\x84", keep))
    code.extend(bytes.fromhex("48 8B D3"))
    code.extend(branch(start + len(code), b"\xe8", gang_admission))
    code.extend(bytes.fromhex("84 C0"))
    code.extend(branch(start + len(code), b"\x0f\x85", keep))
    code.extend(branch(start + len(code), b"\x0f\x84", fallthrough))
    return code


def apply(image, housing_symbols):
    payload = json.loads((HERE / "housing_retention_thunks.json").read_text(encoding="utf-8"))
    bindings = NATIVE | {name: housing_symbols[name]
                         for name in ("SelectGangHousingCandidate", "GangHousingFactionMask")}
    bindings["NativeHousingGangAllowed"] = housing_symbols["CanEnterGangHousing"]

    def link(start):
        code = bytearray.fromhex(payload["code"])
        for offset, extra, symbol, addend in payload["relocations"]:
            target = start + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, target - start - offset - extra - 4)
        return code

    base = image.add_code(link)
    symbols = {name: base + offset for name, offset in payload["procedures"].items()}
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))
    redirect(image, ENQUEUE, bytes.fromhex("48 8B D7 41 8B 8E CC 01 00 00 E8 BF 37 E2 FF 84 C0 75 5C"),
             lambda start: enqueue(start, symbols["QueueGangHousingRecheck"]))
    stock = bytes.fromhex("4D 8B F7 49 C1 E6 04 42 83 BC 35 2C 03 00 00 00")
    redirect(image, PREFERRED, stock, lambda start: prefer(start, symbols["PickPreferredGangHousing"], stock))
    for address, expected, check, condition, keep in KEEP_GATES:
        signature = bytes.fromhex(expected)
        redirect(image, address, signature,
                 lambda start, check=bytes.fromhex(check), condition=condition, keep=keep,
                 fallthrough=address + len(signature): retain(start, check, condition, fallthrough, keep,
                                                              bindings["NativeHousingGangAllowed"]))
    return symbols


def main():
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zig", required=True)
    parser.add_argument("--object", required=True, type=Path)
    args = parser.parse_args()
    subprocess.run([
        args.zig, "cc", "-target", "x86_64-windows-msvc", "-O2", "-ffreestanding",
        "-fno-builtin", "-fno-stack-protector", "-fno-function-sections", "-fno-data-sections",
        "-funwind-tables", "-g0", "-Wall", "-Wextra", "-Werror", "-c", str(HERE / "housing_retention.c"),
        "-o", str(args.object.resolve()),
    ], check=True)
    payload = export(args.object.read_bytes(), EXPORTS)
    (HERE / "housing_retention_thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
