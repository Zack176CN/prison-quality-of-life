"""Add a native overview of other employees between Guards and Prisoners."""

import json
from pathlib import Path
import struct

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
CACHE_BYTES = 352
LAYOUT_CALLS = (
    (0x399EDE, "E8 CD 30 D7 FF"),  # Initial weather layout
    (0x399F41, "E8 6A 30 D7 FF"),  # Initial standard layout
    (0x39A058, "E8 53 2F D7 FF"),  # Reload weather layout
    (0x39A0A3, "E8 08 2F D7 FF"),  # Reload standard layout
)
BRANCHES = (
    (0x39B046, "48 8D 15 83 84 73 00", "StaffDrawHook"),
    (0x39BD21, "48 8D 15 F0 64 72 00", "StaffTooltipHook"),
)
SYMBOLS = {
    "AllocateNative": 0x8DF294,
    "InitializeControl": 0x101820,
    "ApplyTopBarLayout": 0x10CFB0,
    "DrawHudBackground": 0x39A1D0,
    "DrawHudCount": 0x3A6E00,
    "AppendTooltipLine": 0xFD1B0,
    "IsActorIncapacitated": 0x5434D0,
    "CanTakeStaffBreak": 0x7DD8E0,
    "GetTickCount64Native": 0xA45428,
    "Game": 0xD57900,
    "ObjectDefinitions": 0xDECCA0,
    "ObjectDefinitionCount": 0xE085CC,
    "Font": 0xD57898,
    "MeasureNativeLabel": 0x13DF60,
    "GameLanguage": 0xDBF968,
    "PrisonersName": 0xAD34D0,
    "GuardsName": 0xAC2218,
    "StockDrawContinue": 0x39B04D,
    "StockDrawHandled": 0x39B8CA,
    "StockTooltipContinue": 0x39BD28,
    "StockTooltipHandled": 0x3A5E1F,
}


def apply(image):
    signature = bytes.fromhex("40 53 48 83 EC 40 48 83 7A 18 04")
    if image.read(SYMBOLS["MeasureNativeLabel"], len(signature)) != signature:
        raise ValueError(f"{image.build}: unexpected staff label measurement routine")
    payload = json.loads((HERE / "thunks.json").read_text(encoding="utf-8"))
    helpers, hooks = payload["helpers"], payload["hooks"]
    cache = image.add_zeroed_state(CACHE_BYTES)
    bindings = {**SYMBOLS, "StaffHudCache": cache}

    def link_helpers(base):
        linked = bytearray.fromhex(helpers["code"])
        for offset, adjustment, symbol, addend in helpers["relocations"]:
            destination = base + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", linked, offset, destination - base - offset - adjustment - 4)
        return linked

    helper_base = image.add_code(link_helpers)
    entries = {name: helper_base + offset for name, offset in helpers["procedures"].items()}
    bindings.update(entries)
    for begin, end, unwind in helpers["runtime"]:
        image.add_runtime_function(helper_base + begin, helper_base + end, unwind=bytes.fromhex(unwind))

    def link_hooks(base):
        linked = bytearray.fromhex(hooks["code"])
        for offset, adjustment, symbol in hooks["relocations"]:
            struct.pack_into("<i", linked, offset, bindings[symbol] - base - offset - adjustment - 4)
        return linked

    hook_base = image.add_code(link_hooks)
    hook_entries = {name: hook_base + offset for name, offset in hooks["procedures"].items()}
    starts = sorted(hook_entries.values())
    ends = dict(zip(starts, starts[1:] + [hook_base + len(bytes.fromhex(hooks["code"]))]))
    for site, signature in LAYOUT_CALLS:
        entry = b"\xe8" + near_jump(site, entries["AddStaffLayout"])[1:]
        image.patch(site, bytes.fromhex(signature), entry)
    for site, signature, name in BRANCHES:
        expected = bytes.fromhex(signature)
        entry = hook_entries[name]
        # CLC; JNC leaves these mid-frame branches outside Windows' epilogue rules.
        branch = b"\xf8\x0f\x83" + struct.pack("<i", entry - site - 7)
        image.patch(site, expected, branch)
        image.add_runtime_function(entry, ends[entry], unwind_from=site)
    return entries | hook_entries | {"StaffHudCache": cache}
