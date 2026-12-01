"""Link the native Deployment toolbar entries and each gang's brush."""

import json
from pathlib import Path
import struct

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
CALLS = (
    (0x212AE9, "E8 42 9F EF FF", "AddGangDeploymentRows"),
    (0x212D8F, "E8 EC F1 EE FF", "BuildGangDeploymentListLabel"),
    (0x22267E, "E8 FD F8 ED FF", "BuildGangDeploymentHoverLabel"),
    (0x0F79E4, "E8 C7 61 02 00", "FindGangDeploymentTitle"),
    (0x222695, "E8 16 B5 EF FF", "FindGangDeploymentTitle"),
    (0x21C6CC, "E8 DF 16 1E 00", "FindGangDeploymentRowSprite"),
    (0x21C6F2, "E8 B9 16 1E 00", "FindGangDeploymentRowSprite"),
    (0x1F3B04, "E8 57 12 00 00", "ReplaceOpenGangBrush"),
    (0x1F3B0B, "E8 F0 10 00 00", "ActivateGangBrush"),
)
BRUSH_CLEAR = 0x1D94AC
GANG_MASK_CLEAR = 0x1D95AC
ICON_TINT = 0x21D36E
NATIVE = {
    "Game": 0xD57900,
    "Font": 0xD57898,
    "GameLanguage": 0xDBF968,
    "GangDefinitions": 0xDE4A90,
    "NativeHasDlc": 0x1C6B50,
    "FindNativeControl": 0x10CA30,
    "NativeInsertDeploymentEntry": 0x22F160,
    "JoinNativeName": 0x101F80,
    "InitializeNativeName": 0xED270,
    "FindNativeTranslation": 0x11DBB0,
    "FindNativeAtlasSprite": 0x3FDDB0,
    "SelectNativeDeploymentTool": 0x1F38C0,
    "OpenNativeGangSegregation": 0x1F4C00,
    "CloseNativeGangSegregation": 0x1F4D60,
}


def apply(image):
    payload = json.loads((HERE / "ui_thunks.json").read_text(encoding="utf-8"))
    bindings = NATIVE | {"GangTitleText": image.add_zeroed_state(32)}

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = base + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, target - base - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + begin, base + end, unwind=bytes.fromhex(unwind))
    for address, expected, target in CALLS:
        jump = near_jump(address, base + payload["procedures"][target])
        image.patch(address, bytes.fromhex(expected), b"\xe8" + jump[1:])
    clear = base + payload["procedures"]["TestGangBrushClear"]
    call = b"\xe8" + near_jump(BRUSH_CLEAR, clear)[1:]
    branch = b"\x0f\x84" + struct.pack("<i", GANG_MASK_CLEAR - BRUSH_CLEAR - len(call) - 6)
    expected = bytes.fromhex("83 78 64 00 0F 84 F6 00 00 00 4C 8D 47 5C 33 D2")
    image.patch(BRUSH_CLEAR, expected, call + branch + bytes.fromhex("4C 8D 47 5C 90"))
    tint = near_jump(ICON_TINT, base + payload["procedures"]["TintGangDeploymentIcon"])
    image.patch(ICON_TINT, bytes.fromhex("48 89 54 24 30"), b"\xe8" + tint[1:])
    return {name: base + offset for name, offset in payload["procedures"].items()}
