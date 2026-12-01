"""Link gang housing eligibility into the stock native allocation and scoring pass."""

import argparse
import json
from pathlib import Path
import struct
import subprocess

from .crisis import branch, redirect
from .rollcall import resume


HERE = Path(__file__).resolve().parent
NATIVE = {
    "Game": 0xD57900,
    "NativeCanEnterGangArea": 0x5C6840,
    "NativeChooseHousing": 0x7A52C0,
    "NativeEquivalentHousing": 0x7A1130,
    "NativeRoomSector": 0x6F8740,
    "NativeAssignedHousing": 0x6C59E0,
    "NativeRoomFromTile": 0x7B1D20,
    "NativePrisonerHomeTier": 0x70F370,
    "NativeRoomTierMatches": 0x713F20,
}
PROCEDURES = (
    "GangHousingFactionMask",
    "SelectGangHousingCandidate",
    "ManualGangHousingAdmission",
    "CanEnterGangHousing",
    "KeepEquivalentGangHousing",
    "ShouldEscortGangHousing",
    "NormalizeClassicHousingGangEdx",
    "NormalizeClassicHousingGangEax",
)
SCORER_GATE = 0x7A5362
SCORER_ADMISSION = 0x7A5472
SCORER_SCORE = 0x7A54AA
SCORER_CONSUME = 0x7A5546
EQUIVALENT_CALL = 0x7A4701
ALLOCATOR_CLASSIFY = 0x7A4044
MANUAL = 0x6C90BE
ESCORT = 0x7A47EC


def jump_on(code, start, opcode, destination):
    code.extend(branch(start + len(code), opcode, destination))


def eligibility(start):
    code = bytearray.fromhex("48 85 C0")
    jump_on(code, start, b"\x0f\x84", 0x7A54F7)
    code.extend(bytes.fromhex("41 F6 C5 02"))  # Only a gang-room probe filters before native routing.
    jump_on(code, start, b"\x0f\x84", 0x7A536B)
    code.extend(bytes.fromhex("41 0F B6 CD 81 E1 E0 00 00 00 85 88 CC 01 00 00"))
    jump_on(code, start, b"\x0f\x84", 0x7A54F7)
    resume(code, start, 0x7A536B)
    return code


def scorer_admission(start, helper):
    code = bytearray.fromhex("44 8B 95 CC 01 00 00 48 8B D3 41 8B CA 41 F6 C2 E0")
    stock = start + len(code) + 6 + 5 + 7 + 12
    jump_on(code, start, b"\x0f\x84", stock)
    jump_on(code, start, b"\xe8", helper)
    code.extend(bytes.fromhex("44 8B 95 CC 01 00 00"))
    resume(code, start, 0x7A5484)
    jump_on(code, start, b"\xe8", NATIVE["NativeCanEnterGangArea"])
    resume(code, start, 0x7A5484)
    return code


def scoring(start, normalize):
    code = bytearray.fromhex("8B 93 F8 0E 00 00")
    jump_on(code, start, b"\xe8", normalize)
    code.extend(bytes.fromhex("8B CA"))
    jump_on(code, start, b"\xe8", 0x5C66A0)
    resume(code, start, 0x7A54B7)
    return code


def consume_room(start):
    code = bytearray.fromhex("41 F6 C5 01")            # Only stock flag 1 removes a vector element.
    jump_on(code, start, b"\x0f\x84", 0x7A558F)
    code.extend(bytes.fromhex("41 FF C8 45 3B E0"))
    jump_on(code, start, b"\x0f\x84", 0x7A555E)
    jump_on(code, start, b"\x0f\x85", 0x7A5553)
    return code


def classify_actor(start, normalize):
    code = bytearray.fromhex("8B 83 F8 0E 00 00")
    jump_on(code, start, b"\xe8", normalize)
    code.extend(bytes.fromhex("83 F8 01"))
    jump_on(code, start, b"\x0f\x85", 0x7A4068)
    jump_on(code, start, b"\x0f\x84", 0x7A404F)
    return code


def manual_admission(start, helper):
    code = bytearray.fromhex("8B 88 CC 01 00 00 85 C9")
    jump_on(code, start, b"\x0f\x84", 0x6C9145)
    code.extend(bytes.fromhex("F6 C1 E0"))
    jump_on(code, start, b"\x0f\x84", 0x6C90C7)
    code.extend(bytes.fromhex("48 8B D7"))
    jump_on(code, start, b"\xe8", helper)
    code.extend(bytes.fromhex("83 F8 02"))
    jump_on(code, start, b"\x0f\x84", 0x6C90C7)
    code.extend(bytes.fromhex("85 C0"))
    jump_on(code, start, b"\x0f\x84", 0x6C9157)
    jump_on(code, start, b"\x0f\x85", 0x6C9145)
    return code


def escort(start, helper):
    code = bytearray()
    jump_on(code, start, b"\xe8", 0x70EFE0)  # The original walk and room access test.
    code.extend(bytes.fromhex("84 C0"))
    jump_on(code, start, b"\x0f\x84", 0x7A47F9)
    code.extend(bytes.fromhex("48 8B CB 48 8B D6"))  # Prisoner, previous room.
    jump_on(code, start, b"\xe8", helper)
    code.extend(bytes.fromhex("84 C0"))
    jump_on(code, start, b"\x0f\x85", 0x7A47F9)  # Exact stock coordinates and EscortPrisoner scheduling.
    jump_on(code, start, b"\x0f\x84", 0x7A498C)
    return code


def apply(image):
    payload = json.loads((HERE / "housing_thunks.json").read_text(encoding="utf-8"))

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = base + symbol if isinstance(symbol, int) else NATIVE[symbol] + addend
            struct.pack_into("<i", code, offset, target - base - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    entries = {name: base + offset for name, offset in payload["procedures"].items()}
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))

    sites = (
        (SCORER_GATE, "48 85 C0 0F 84 8C 01 00 00", eligibility),
        (SCORER_ADMISSION, "44 8B 95 CC 01 00 00 48 8B D3 41 8B CA E8 BC 13 E2 FF",
         lambda start: scorer_admission(start, entries["CanEnterGangHousing"])),
        (SCORER_SCORE, "8B 93 F8 0E 00 00 8B CA E8 E9 11 E2 FF",
         lambda start: scoring(start, entries["NormalizeClassicHousingGangEdx"])),
        (SCORER_CONSUME, "45 84 ED 74 44 41 FF C8 45 3B E0 74 0B", consume_room),
        (ALLOCATOR_CLASSIFY, "8B 83 F8 0E 00 00 83 F8 01 75 19",
         lambda start: classify_actor(start, entries["NormalizeClassicHousingGangEax"])),
        (MANUAL, "83 B8 CC 01 00 00 00 74 7E",
         lambda start: manual_admission(start, entries["ManualGangHousingAdmission"])),
        (ESCORT, "E8 EF A7 F6 FF 84 C0 0F 85 93 01 00 00",
         lambda start: escort(start, entries["ShouldEscortGangHousing"])),
    )
    for site, signature, build in sites:
        redirect(image, site, bytes.fromhex(signature), build)
    image.patch(EQUIVALENT_CALL, bytes.fromhex("E8 2A CA FF FF"),
                branch(EQUIVALENT_CALL, b"\xe8", entries["KeepEquivalentGangHousing"]))
    return entries


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zig", required=True)
    parser.add_argument("--object", required=True, type=Path)
    args = parser.parse_args()
    subprocess.run([
        args.zig, "cc", "-target", "x86_64-windows-msvc", "-O2", "-ffreestanding",
        "-fno-builtin", "-fno-stack-protector", "-fno-function-sections", "-fno-data-sections",
        "-funwind-tables", "-g0", "-Wall", "-Wextra", "-Werror", "-c", str(HERE / "housing.c"),
        "-o", str(args.object.resolve()),
    ], check=True)
    payload = export(args.object.read_bytes(), PROCEDURES)
    (HERE / "housing_thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
