"""Summarize each fertilizer type in the expanded Shed's native hover."""

import json
from pathlib import Path
import struct

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
STOCK_CALL = 0x1DDDB2
FILTER_SITE = 0x1DB772
CONTINUE_STOCK_ROW = 0x1DB77B
NEXT_STOCK_ROW = 0x1DBB24
SYMBOLS = {
    "RenderNativeStock": 0x1DB630,
    "ResolveShedCargo": 0x7BADC0,
    "AppendStyledShedTooltipLine": 0xFD2B0,
    "FindShedTranslation": 0x11DBB0,
    "Game": 0xD57900,
    "LanguageLibrary": 0xD57880,
    "GameLanguage": 0xDBF968,
    "CompostNameKey": 0xAD14C0,
    "PremiumNameKey": 0xAD1560,
}


def _condition(origin, opcode, target):
    return bytes((0x0F, opcode)) + struct.pack("<i", target - origin - 6)


def _filter(origin):
    code = bytearray(bytes.fromhex("45 85 F6"))  # stock: test r14d, r14d
    code.extend(_condition(origin + len(code), 0x8E, NEXT_STOCK_ROW))
    # rax = container, esi = cargo's resolved product kind.
    code.extend(bytes.fromhex("48 8B 85 A0 00 00 00 81 78 40 79 01 00 00"))
    code.extend(_condition(origin + len(code), 0x85, CONTINUE_STOCK_ROW))
    for kind in (0x174, 0x1AA):
        code.extend(b"\x81\xfe" + struct.pack("<I", kind))
        code.extend(_condition(origin + len(code), 0x84, NEXT_STOCK_ROW))
    # Keep the inherited Windows frame active instead of an out-of-range E9.
    code.extend(_condition(origin + len(code), 0x85, CONTINUE_STOCK_ROW))
    return bytes(code)


def apply(image):
    payload = json.loads((HERE / "thunks.json").read_text(encoding="utf-8"))

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = origin + symbol if isinstance(symbol, int) else SYMBOLS[symbol] + addend
            struct.pack_into("<i", code, offset, target - origin - offset - adjustment - 4)
        return bytes(code)

    origin = image.add_code(link)
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(origin + begin, origin + end, unwind=bytes.fromhex(unwind))
    entry = origin + payload["procedures"]["RenderExpandedShedStock"]
    image.patch(STOCK_CALL, bytes.fromhex("E8 79 D8 FF FF"), b"\xe8" + near_jump(STOCK_CALL, entry)[1:])
    gate = image.add_code(_filter, unwind_from=FILTER_SITE)
    signature = bytes.fromhex("45 85 F6 0F 8E A9 03 00 00")
    image.patch(FILTER_SITE, signature, b"\x39\xc0" + _condition(FILTER_SITE + 2, 0x84, gate) + b"\x90")
    return {"RenderExpandedShedStock": entry}


if __name__ == "__main__":
    import argparse
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), ("RenderExpandedShedStock",))
    (HERE / "thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
