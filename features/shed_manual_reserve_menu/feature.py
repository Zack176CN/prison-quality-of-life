"""Attach Shed reserve controls to the native object menu."""

import argparse
import json
from pathlib import Path
import struct

from patch_image import near_jump
from ..farm_automation_interval.elapsed import branch, call


HERE = Path(__file__).resolve().parent
BUILD_SITE = 0x29785A
BUILD_STOCK = bytes.fromhex("83 FA FF 74 53 44 3B C2 75 4E 3B C1 75 4A")
BUILD_CONTINUE = 0x297868
BUILD_END = 0x2978B2
CLICK_SITE = 0x7D7480
CLICK_STOCK = bytes.fromhex("48 8B C4 55 41 56")
APPEND = "AppendShedReserveButtons"
CLICK = "HandleShedReserveClick"
ENTRIES = (APPEND, CLICK)
NATIVE = {
    "AppendContextItem": 0x2978D0,
    "CopyNativeCaption": 0xF5140,
    "Game": 0xD57900,
    "GameLanguage": 0xDBF968,
}


def _builder(origin, append):
    # Validate the object handle exactly as stock did at the overwritten site.
    code = BUILD_STOCK[:3]
    code += branch(0x84, origin + len(code), BUILD_END)
    code += BUILD_STOCK[5:8]
    code += branch(0x85, origin + len(code), BUILD_END)
    code += BUILD_STOCK[10:12]
    code += branch(0x85, origin + len(code), BUILD_END)
    code += bytes.fromhex("48 8B CF 48 8B D6")  # RCX menu (RDI), RDX selected object (RSI).
    code += call(origin + len(code), append)
    # Keep the separate dispatch-console menu hook in the stock call chain.
    return code + near_jump(origin + len(code), BUILD_CONTINUE)


def _click_trampoline(origin):
    return CLICK_STOCK + near_jump(origin + len(CLICK_STOCK), CLICK_SITE + len(CLICK_STOCK))


def _click_router(origin, handle, stock):
    code = bytes.fromhex("48 83 EC 48 48 89 4C 24 20 48 89 54 24 28 4C 89 44 24 30 4C 89 4C 24 38")
    code += call(origin + len(code), handle)
    restore = bytes.fromhex("48 8B 4C 24 20 48 8B 54 24 28 4C 8B 44 24 30 4C 8B 4C 24 38")
    code += bytes.fromhex("84 C0") + bytes((0x75, len(restore) + 5))  # If handled, go straight to the epilogue.
    code += restore
    code += call(origin + len(code), stock)
    return code + bytes.fromhex("48 83 C4 48 C3")


def apply(image, purchase_symbols):
    """Link the menu for the existing fertilizer and seed purchase policies."""
    payload = json.loads((HERE / "thunks.json").read_text(encoding="utf-8"))
    bindings = NATIVE | purchase_symbols

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = base + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, target - base - offset - 4 - adjustment)
        return code

    base = image.add_code(link)
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + start, base + end, unwind=bytes.fromhex(unwind))
    entries = {name: base + offset for name, offset in payload["procedures"].items()}

    build = image.add_code(lambda origin: _builder(origin, entries[APPEND]), unwind_from=BUILD_SITE)
    image.patch(BUILD_SITE, BUILD_STOCK, near_jump(BUILD_SITE, build).ljust(len(BUILD_STOCK), b"\x90"))

    stock = image.add_code(_click_trampoline)
    # The trampoline repeats the displaced PUSH RBP and PUSH R14 before entering stock.
    image.add_runtime_function(stock, stock + len(CLICK_STOCK) + 5, unwind=bytes.fromhex("01 06 02 00 06 E0 04 50"))
    click = image.add_code(lambda origin: _click_router(origin, entries[CLICK], stock))
    image.add_runtime_function(click, click + len(_click_router(click, entries[CLICK], stock)),
                               unwind=bytes.fromhex("01 04 01 00 04 82 00 00"))
    image.patch(CLICK_SITE, CLICK_STOCK, near_jump(CLICK_SITE, click).ljust(len(CLICK_STOCK), b"\x90"))
    return entries


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), ENTRIES)
    (HERE / "thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
