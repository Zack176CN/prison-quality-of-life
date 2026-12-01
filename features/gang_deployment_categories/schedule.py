"""Link the gang choices and area predicate for the stock Schedule report."""

import argparse
import json
from pathlib import Path
import struct

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
OPTIONS = 0x330F4D
MATCH = 0x6E0487
NATIVE = {
    "Game": 0xD57900,
    "GameLanguage": 0xDBF968,
    "LanguageLibrary": 0xD57880,
    "NativeHasDlc": 0x1C6B50,
    "Translate": 0x11DBB0,
    "AddNativeDropdownOption": 0xF3FC0,
    "KeepScheduleRoom": 0x6E054F,
    "RejectScheduleRoom": 0x6E0496,
}


def apply(image):
    payload = json.loads((HERE / "schedule_thunks.json").read_text(encoding="utf-8"))

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = origin + symbol if isinstance(symbol, int) else NATIVE[symbol] + addend
            struct.pack_into("<i", code, offset, target - origin - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))
    options = base + payload["procedures"]["AddGangScheduleOptions"]
    match = base + payload["procedures"]["MatchGangScheduleSector"]
    match_end = base + payload["procedures"]["MatchGangScheduleSectorEnd"]
    image.add_runtime_function(match, match_end, unwind_from=MATCH)
    stock_options = bytes.fromhex("49 8D 8F 14 01 00 00 48 89 8F B8 00 00 00 C6 47 28 01"
                                  " 48 8B 07 8B 11 48 8B CF FF 50 20")
    image.patch(OPTIONS, stock_options, (b"\xe8" + near_jump(OPTIONS, options)[1:]).ljust(len(stock_options), b"\x90"))
    stock_match = bytes.fromhex("48 85 C0 74 0A 44 39 70 64 0F 84 B9 00 00 00")
    displacement = struct.pack("<i", match - MATCH - 8)
    image.patch(MATCH, stock_match, (b"\x39\xc0\x0f\x84" + displacement).ljust(len(stock_match), b"\x90"))


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), (
        "BindGangScheduleFilter", "AddGangScheduleOptions", "MatchGangScheduleSector", "MatchGangScheduleSectorEnd",
    ))
    (HERE / "schedule_thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
