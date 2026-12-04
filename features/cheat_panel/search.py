"""Route the native window's text messages to the open cheats selector."""

import struct

from patch_image import near_jump
from ..pinyin_search.feature import prepare_matcher


TEXT_WINDOW_PROC = 0x11BC90
TEXT_WINDOW_STOCK = bytes.fromhex("48 89 5c 24 08")
SELECTOR_STATE_BYTES = 8


def search_bindings(image):
    return {
        "CheatSelectorSearch": image.add_zeroed_state(SELECTOR_STATE_BYTES),
        "CheatSearchPreferences": image.add_zeroed_state(8),
        "CheatSelectorMatches": prepare_matcher(image),
        "CheatSearchDefinitions": 0xDECCA0,
        "CheatSearchDefinitionCount": 0xE085CC,
        "CheatSearchAllocate": 0x8F261C,
        "CheatSearchFree": 0x8F2614,
    }


def install_search_input(image, capture):
    def thunk(origin):
        # Save stock WindowProc arguments outside its required call shadow space.
        code = bytes.fromhex(
            "48 83 ec 48 48 89 4c 24 20 48 89 54 24 28 4c 89 44 24 30 4c 89 4c 24 38 8b ca 49 8b d0"
        )
        code += b"\xe8" + struct.pack("<i", capture - origin - len(code) - 5)
        resume = bytes.fromhex("48 8b 4c 24 20 48 8b 54 24 28 4c 8b 44 24 30 4c 8b 4c 24 38 48 83 c4 48")
        resume += TEXT_WINDOW_STOCK
        code += b"\x84\xc0\x75" + bytes((len(resume) + 5,)) + resume
        code += near_jump(origin + len(code), TEXT_WINDOW_PROC + len(TEXT_WINDOW_STOCK))
        return code + bytes.fromhex("48 83 c4 48 31 c0 c3")

    gate = image.add_code(thunk, unwind=bytes.fromhex("01 04 01 00 04 82 00 00"))
    image.patch(TEXT_WINDOW_PROC, TEXT_WINDOW_STOCK, near_jump(TEXT_WINDOW_PROC, gate))
