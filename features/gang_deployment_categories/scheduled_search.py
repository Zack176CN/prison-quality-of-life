"""Add gang area choices and keep their search schedules compatible with the stock loader."""

import argparse
import json
from pathlib import Path
import struct
import subprocess

from patch_image import near_jump

from .crisis import branch, redirect


HERE = Path(__file__).resolve().parent
STOCK_CLAMP = bytes.fromhex(
    "8B 87 C4 00 00 00 83 F8 09 7E 0C C7 87 C4 00 00 00 09 00 00 00 EB 0E "
    "85 C0 79 0A 33 F6 89 B7 C4 00 00 00 EB 02"
)
STOCK_MAP = bytes.fromhex("4D 63 A4 85 50 F7 A8 00")
STOCK_ACTIVE = bytes.fromhex("42 C6 84 21 C8 44 00 00 01")
NATIVE = {
    "Game": 0xD57900, "NativeHasDlc": 0x1C6B50,
    "NativeAllocate": 0x8DF294, "NativeFree": 0x8DF2D0,
    "NativeSaveSearchRules": 0x5097F0, "NativeLoadSearchRules": 0x509650,
    "FindNativeSearchSection": 0x160630,
}
CALLS = (
    (0x50830D, 0x5097F0, "SaveGangSearchRules"),
    (0x507F9C, 0x509650, "LoadGangSearchRules"),
)


def clamp(start, clamp_area):
    # RDI is the native schedule dialog and the existing caller owns the call frame.
    return (bytes.fromhex("48 8B CF") + branch(start + 3, b"\xe8", clamp_area) +
            branch(start + 8, b"\xe9", 0x37111B))


def title(start, build_label):
    # The native call already computed an address for the stock suffix. The
    # gang labels bypass that lookup and never dereference the computed address.
    code = bytes.fromhex("45 33 C9 8B 87 C4 00 00 00 83 E8 0A 83 F8 03 77 07 44 8D 88 00 01 00 00")
    return code + near_jump(start + len(code), build_label)


def category(start):
    # EAX holds the raw schedule area. Preserve the original stock mapping and
    # reject an out-of-range or non-search record before reading the native tables.
    code = bytearray(bytes.fromhex("83 F8 09 77 0D") + STOCK_MAP)
    code.extend(near_jump(start + len(code), 0x5083EC))
    code.extend(bytes.fromhex("83 F8 0D"))
    code.extend(branch(start + len(code), b"\x0f\x87", 0x50854E))
    code.extend(bytes.fromhex("44 8B 14 37 41 83 FA 02 74 10 41 83 FA 03 74 0A 41 83 FA 08"))
    code.extend(branch(start + len(code), b"\x0f\x85", 0x50854E))
    code.extend(bytes.fromhex("44 8D 60 04"))
    code.extend(near_jump(start + len(code), 0x5083EC))
    return code


def active(start, activate):
    # Stock flags are exactly 14 bytes per activity. Keep gang state in its
    # own storage rather than writing to the adjacent native activity.
    code = bytearray(bytes.fromhex("41 83 FC 0E 73 0E") + STOCK_ACTIVE)
    code.extend(near_jump(start + len(code), 0x508547))
    code.extend(bytes.fromhex("8B 0C 37 41 8B D4"))
    code.extend(branch(start + len(code), b"\xe8", activate))
    code.extend(near_jump(start + len(code), 0x508547))
    return code


def apply(image, toolbar, crisis):
    payload = json.loads((HERE / "scheduled_search_thunks.json").read_text(encoding="utf-8"))

    def link(start):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = start + symbol if isinstance(symbol, int) else NATIVE[symbol] + addend
            struct.pack_into("<i", code, offset, target - start - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    symbols = {name: base + offset for name, offset in payload["procedures"].items()}
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))
    for site, stock, replacement in CALLS:
        image.patch(site, branch(site, b"\xe8", stock), branch(site, b"\xe8", symbols[replacement]))
    redirect(image, 0x3710F6, STOCK_CLAMP, lambda start: clamp(start, symbols["ClampScheduledSearchArea"]))
    label = image.add_code(lambda start: title(start, toolbar["BuildGangDeploymentLabel"]))
    for site, stock, replacement in ((0x371147, 0x101F80, label),
                                     (0x371159, 0x11DBB0, toolbar["FindGangDeploymentTitle"])):
        image.patch(site, branch(site, b"\xe8", stock), branch(site, b"\xe8", replacement))
    redirect(image, 0x5083E4, STOCK_MAP, category)
    redirect(image, 0x508528, STOCK_ACTIVE, lambda start: active(start, crisis["ActivateScheduledGangCrisis"]))


def main():
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zig", required=True)
    parser.add_argument("--object", required=True, type=Path)
    args = parser.parse_args()
    subprocess.run([
        args.zig, "cc", "-target", "x86_64-windows-msvc", "-O2", "-ffreestanding",
        "-fno-builtin", "-fno-stack-protector", "-fno-function-sections", "-fno-data-sections",
        "-funwind-tables", "-g0", "-Wall", "-Wextra", "-Werror", "-c", str(HERE / "scheduled_search.c"),
        "-o", str(args.object.resolve()),
    ], check=True)
    names = (*[name for _, _, name in CALLS], "ClampScheduledSearchArea")
    payload = export(args.object.read_bytes(), names)
    (HERE / "scheduled_search_thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
