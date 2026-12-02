"""Add the supported purchase and automation controls to Agricultural Policy."""

import json
from pathlib import Path
import struct

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
CALLS = (
    (0x31D12F, "E8 7C FE DE FF", "AddAutoPurchaseLayout"),
    (0x31EC1C, "E8 0F DE DE FF", "InitializeAutoPurchaseReport"),
    (0x323476, "E8 85 9C DC FF", "MatchAutoPurchaseCaption"),
)
NATIVE = {
    "AllocateNative": 0x8DF294,
    "InitializeControl": 0x101820,
    "ApplyReportLayout": 0x10CFB0,
    "FindReportControl": 0x10CA30,
    "CompareNativeName": 0xED100,
    "AssignWideCaption": 0xF5140,
    "DrawNativePolicyRuler": 0x352DD0,
    "DrawNativeRulerLabel": 0x13DB00,
    "HandleNativeSliderInput": 0xFB620,
    "DestroyNativeSlider": 0xFB5E0,
    "AddNativeDropdownOption": 0xF3FC0,
    "SelectNativeDropdownOption": 0xF4260,
    "DestroyNativeDropdown": 0xF3EA0,
    "AllocateSliderState": 0x8F261C,
    "FreeSliderState": 0x8F2614,
    "NativeSliderVtableWithLocator": 0xAAFB18,
    "NativeDropdownVtableWithLocator": 0xAAF8A0,
    "Game": 0xD57900,
    "GameLanguage": 0xDBF968,
    "NativeRulerInk": 0xD2CB68,
}


def apply(image, purchase):
    payload = json.loads((HERE / "thunks.json").read_text(encoding="utf-8"))
    bindings = NATIVE | purchase
    seed_symbols = {"FarmSeedPolicyEnabled", "ReadAutoSeedPurchaseAmount", "SetAutoSeedPurchaseAmount",
                    "ReadAutoSeedPurchaseInterval", "SetAutoSeedPurchaseInterval",
                    "ReadManualSeedReserve", "SetManualSeedReserve"}
    if seed_symbols.isdisjoint(purchase):
        disabled = image.add_code(lambda _: b"\x31\xc0\xc3\xc3")
        bindings.update(FarmSeedPolicyEnabled=disabled, ReadAutoSeedPurchaseAmount=disabled,
                        SetAutoSeedPurchaseAmount=disabled + 3, ReadAutoSeedPurchaseInterval=disabled,
                        SetAutoSeedPurchaseInterval=disabled + 3, ReadManualSeedReserve=disabled,
                        SetManualSeedReserve=disabled + 3)

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            destination = base + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, destination - base - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))
    for address, expected, target in CALLS:
        jump = near_jump(address, base + payload["procedures"][target])
        image.patch(address, bytes.fromhex(expected), b"\xe8" + jump[1:])
    return {name: base + offset for name, offset in payload["procedures"].items()}
