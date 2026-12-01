"""Queue an annual replant while a ruined crop still has its original location."""

import json
from pathlib import Path
import struct

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
SITE = 0x5913BB
STOCK = bytes.fromhex("e9 40 01 00 00")
STOCK_EPILOGUE = bytes.fromhex("48 8b cb c6 43 70 01 48 83 c4 20 5b")
ENTRY = "FinishAnnualCropDamage"
SYMBOLS = {
    "Game": 0xD57900,
    "EndCropDamage": 0x591500,
    "RequestContinuousPlanting": 0x5945E0,
    "FindRoomAtTile": 0x7BEAD0,
    "LockWorkQueue": 0xA453A0,
    "UnlockWorkQueue": 0xA453A8,
}


def apply(image):
    if image.read(SITE - len(STOCK_EPILOGUE), len(STOCK_EPILOGUE)) != STOCK_EPILOGUE:
        raise ValueError(f"{image.build}: unexpected native crop damage cleanup")
    payload = json.loads((HERE / "annual.json").read_text(encoding="utf-8"))

    def link(origin):
        block = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = origin + symbol if isinstance(symbol, int) else SYMBOLS[symbol] + addend
            struct.pack_into("<i", block, offset, target - origin - offset - adjustment - 4)
        return block

    base = image.add_code(link)
    entry = base + payload["procedures"][ENTRY]
    image.patch(SITE, STOCK, near_jump(SITE, entry))
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + start, base + end, unwind=bytes.fromhex(unwind))
    return entry


if __name__ == "__main__":
    import argparse
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("coff", type=Path)
    args = parser.parse_args()
    payload = export(args.coff.read_bytes(), (ENTRY,))
    (HERE / "annual.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
