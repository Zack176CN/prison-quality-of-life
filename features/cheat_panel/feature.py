"""Draw and route a native viewport cheats panel for the supported Steam build."""

import json
from pathlib import Path
import struct

from patch_image import near_jump
from features.cheat_area.feature import SYMBOLS as AREA_NATIVE
from features.cheat_power.feature import STOCK as POWER_NATIVE
from .dock import dock_bindings
from .search import install_search_input, search_bindings


HERE = Path(__file__).resolve().parent
DRAW = 0x187B34
STOCK = bytes.fromhex("48 8B 0D 5D FD BC 00 48 8B 01 FF 50 50")
MEASURE_LABEL = 0x13DF60
MEASURE_LABEL_ENTRY = bytes.fromhex("40 53 48 83 EC 40 48 83 7A 18 04")
RESOLVE_TYPEFACE = 0x14B850
TYPEFACE_ENTRY = bytes.fromhex("48 89 4C 24 08 57 48 83 EC 40")
NATIVE = {
    "Game": 0xD57900,
    "PanelTickCount": 0xA45428,
    "Input": 0xD57648,
    "KeysPressed": 0xD57750,
    "Viewport": 0xD57868,
    "Font": 0xD57898,
    "WindowManager": 0xD57638,
    "GameLanguage": 0xDBF968,
    "FindNativeWindowId": 0x1095E0,
    "NativeBlockingOverlayId": 0x2031F0,
    "DrawNativeLabel": 0x13DB00,
    "MeasureNativeLabel": MEASURE_LABEL,
    "ResolveNativeTypeface": RESOLVE_TYPEFACE,
    "NativeCourseCaption": 0x6E4840,
    "FreeCourseCaption": 0xF3BB0,
    "ReadExtendedStockHover": 0x1CB500,
    "CheatTransformerVtable": POWER_NATIVE["TransformerVtable"],
    "CheatNativeFootprint": AREA_NATIVE["CheatNativeFootprint"],
    "WaitForExtendedUpdate": 0x185390,
}
PROCEDURES = ("DrawCheatPanel", "CheatPanelInput", "CheatSearchCapture")


def apply(image, area_symbols, add_funds, suite_symbols=None):
    """Return the input entry that the shared map handler calls first."""
    if image.read(MEASURE_LABEL, len(MEASURE_LABEL_ENTRY)) != MEASURE_LABEL_ENTRY:
        raise ValueError(f"{image.build}: unexpected native label measurement routine")
    if image.read(RESOLVE_TYPEFACE, len(TYPEFACE_ENTRY)) != TYPEFACE_ENTRY:
        raise ValueError(f"{image.build}: unexpected native typeface lookup routine")
    payload = json.loads((HERE / "thunks.json").read_text(encoding="utf-8"))
    if suite_symbols is None:
        suite_symbols = {
            "RunCheat": image.add_code(lambda _: b"\x83\xc8\xff\xc3"),
            "CheatAvailable": image.add_code(lambda _: b"\x00" * 4),
            "CheatEventName": image.add_code(lambda _: b"\x31\xc0\xc3"),
            "CheatDrawContraband": image.add_code(lambda _: b"\x31\xc0\xc3"),
            "CheatLogisticsChoice": image.add_code(lambda _: b"\x83\xc8\xff\xc3"),
            "CheatInmateCaption": image.add_code(lambda _: b"\x31\xc0\xc3"),
        }
    from ..cheat_persistence.feature import prepare_binding
    bindings = {
        "BindCheatSettings": prepare_binding(image),
        **NATIVE,
        **area_symbols,
        **suite_symbols,
        **search_bindings(image),
        **dock_bindings(image),
        "CheatPanelAddFunds": add_funds,
        "CheatPanelState": image.add_zeroed_state(128),
        "CheatPanelSession": image.add_zeroed_state(368),
        "CheatCategoryLayout": image.add_zeroed_state(72),
        "CheatTextTooltip": image.add_zeroed_state(420),
        "CheatExtendedState": image.add_zeroed_state(8),
        "CheatCatalogState": image.add_zeroed_state(8),
        "CheatPersonnelUI": image.add_zeroed_state(8),
        "CheatResearchUI": image.add_zeroed_state(8),
    }
    if "RunExtendedCheat" not in bindings:
        bindings["RunExtendedCheat"] = image.add_code(lambda _: b"\x83\xc8\xff\xc3")

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            destination = base + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, destination - base - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))
    entries = {name: base + offset for name, offset in payload["procedures"].items()}
    call = b"\xe8" + near_jump(DRAW, entries["DrawCheatPanel"])[1:]
    image.patch(DRAW, STOCK, call.ljust(len(STOCK), b"\x90"))
    install_search_input(image, entries["CheatSearchCapture"])
    return entries


if __name__ == "__main__":
    import argparse
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    parsed = parser.parse_args()
    payload = export(parsed.object_file.read_bytes(), PROCEDURES)
    (HERE / "thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
