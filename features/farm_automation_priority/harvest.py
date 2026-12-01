"""Give the stock harvest devices one eligible cycle before automatic farmer work."""

import argparse
import json
from pathlib import Path
import struct
import subprocess

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
MACHINE_SITE = 0x591B20
MACHINE_STOCK = bytes.fromhex("4C 8D 0D C9 22 7B 00 89 74 24 20 4C 8D 05 36 57 7A 00 33 D2")
CALLS = (
    (0x5943A6, "E8 15 D5 FF FF", "ReserveCropHarvest"),
    (0x591312, "E8 F9 2F 00 00", "UpdateCropHarvest"),
    (0x58E341, "E8 8A 30 00 00", "HarvestWithoutManualJob"),
    (0x5902E6, "E8 E5 10 00 00", "HarvestWithoutManualJob"),
)
NATIVE = {
    "Game": 0xD57900,
    "WorkingDamageLimit": 0xB1B4EC,
    "ObjectDefinitions": 0xDECCA0,
    "ObjectDefinitionCount": 0xE085CC,
    "WorldObjectType": 0xD37268,
    "HarvesterInterfaceType": 0xD43DF0,
    "FarmAutomationHookOpcode": 0x628A59,
    "AllocateHarvestState": 0x8F261C,
    "FreeHarvestState": 0x8F2614,
    "NativeUpdateCropStage": 0x594310,
    "NativeFindCoveringHarvester": 0x5918C0,
    "NativeFindRoom": 0x7BEA70,
    "NativeFindRoomAt": 0x7BEAD0,
    "NativeRoomAllowsMachine": 0x6F9BA0,
    "NativeFindWorldObject": 0x7BADC0,
    "NativeGetObjectShape": 0x3FDE20,
    "NativeDynamicCast": 0x8E677C,
    "NativeFindCropJobs": 0x793970,
    "NativeEnqueueHarvest": 0x79C130,
    "NativeHarvestCrop": 0x5913D0,
}


def relative(code, base, opcode, destination):
    code.extend(opcode + struct.pack("<i", destination - base - len(code) - len(opcode) - 4))


def machine_gate(base, check):
    code = bytearray.fromhex("48 89 4C 24 28")           # Keep the existing stock machine argument.
    relative(code, base, b"\xe8", check)
    code.extend(bytes.fromhex("84 C0"))
    relative(code, base, b"\x0f\x84", 0x591B5A)          # Continue the stock room scan.
    code.extend(bytes.fromhex("48 8B 4C 24 28"))
    relative(code, base, b"\x4c\x8d\x0d", 0xD43DF0)      # Stock dynamic cast, then exact geometry.
    code.extend(bytes.fromhex("89 74 24 20"))
    relative(code, base, b"\x4c\x8d\x05", 0xD37268)
    code.extend(bytes.fromhex("33 D2"))
    relative(code, base, b"\x0f\x84", MACHINE_SITE + len(MACHINE_STOCK))
    return code


def apply(image, interval_reader=None):
    payload = json.loads((HERE / "harvest_thunks.json").read_text(encoding="utf-8"))
    if interval_reader is None:
        interval_reader = image.add_code(lambda _: b"\x31\xc0\xc3")
    bindings = NATIVE | {"HarvestWaits": image.add_zeroed_state(56), "ReadFarmAutomationInterval": interval_reader}

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            destination = base + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, destination - base - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    entries = {name: base + offset for name, offset in payload["procedures"].items()}
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))
    for site, signature, name in CALLS:
        image.patch(site, bytes.fromhex(signature), b"\xe8" + near_jump(site, entries[name])[1:])
    gate = image.add_code(lambda start: machine_gate(start, entries["CheckHarvestMachine"]), unwind_from=MACHINE_SITE)
    entry = bytearray(b"\xf8")
    relative(entry, MACHINE_SITE, b"\x0f\x83", gate)
    image.patch(MACHINE_SITE, MACHINE_STOCK, entry.ljust(len(MACHINE_STOCK), b"\x90"))
    return entries | {"HarvestWaits": bindings["HarvestWaits"]}


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zig", required=True)
    parser.add_argument("--object", required=True, type=Path)
    args = parser.parse_args()
    subprocess.run([
        args.zig, "cc", "-target", "x86_64-windows-msvc", "-O2", "-ffreestanding",
        "-fno-builtin", "-fno-stack-protector", "-fno-function-sections", "-fno-data-sections",
        "-funwind-tables", "-g0", "-Wall", "-Wextra", "-Werror", "-c", str(HERE / "harvest.c"),
        "-o", str(args.object.resolve()),
    ], check=True)
    payload = export(args.object.read_bytes(), (
        "ReserveCropHarvest", "UpdateCropHarvest", "CheckHarvestMachine", "HarvestWithoutManualJob",
    ))
    (HERE / "harvest_thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
