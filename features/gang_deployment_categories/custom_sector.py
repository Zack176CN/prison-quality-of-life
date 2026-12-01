"""Link the native Custom Sector panel and its composed access painting."""

import argparse
import json
from pathlib import Path
import struct
import subprocess

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
CALLS = (
    (0x29D2CF, "E8 DC FC E6 FF", "LayoutCustomGangSector"),
    (0x29E210, "E8 4B F6 E6 FF", "ClickCustomGangSector"),
    (0x1D96F9, "E8 72 A6 53 00", "ApplyCustomGangSector"),
)
NATIVE = {
    "Game": 0xD57900, "GameLanguage": 0xDBF968, "LanguageLibrary": 0xD57880,
    "NativeHasDlc": 0x1C6B50, "NativeAllocate": 0x8DF294,
    "NativeInitializeControl": 0x101820, "NativeApplyLayout": 0x10CFB0,
    "NativeFindControl": 0x10CA30, "NativeWindowInput": 0x10D860, "NativeTranslate": 0x11DBB0,
    "AssignWideCaption": 0xF5140, "NativeSetSectorClass": 0x713D70,
    "NativeSetSectorGangMask": 0x713E70, "NativeGangSectorAllowed": 0x7160B0,
}


def apply(image):
    payload = json.loads((HERE / "custom_sector_thunks.json").read_text(encoding="utf-8"))
    bindings = NATIVE | {"CustomGangEditor": image.add_zeroed_state(24)}

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = origin + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, target - origin - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    symbols = {name: base + point for name, point in payload["procedures"].items()}
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))
    for site, expected, target in CALLS:
        image.patch(site, bytes.fromhex(expected), b"\xE8" + near_jump(site, symbols[target])[1:])
    return symbols


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zig", required=True)
    parser.add_argument("--object", required=True, type=Path)
    args = parser.parse_args()
    subprocess.run([
        args.zig, "cc", "-target", "x86_64-windows-msvc", "-O2", "-ffreestanding",
        "-fno-builtin", "-fno-stack-protector", "-fno-function-sections", "-fno-data-sections",
        "-funwind-tables", "-g0", "-Wall", "-Wextra", "-Werror", "-c", str(HERE / "custom_sector.c"),
        "-o", str(args.object.resolve()),
    ], check=True)
    payload = export(args.object.read_bytes(), tuple(name for _, _, name in CALLS))
    (HERE / "custom_sector_thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
