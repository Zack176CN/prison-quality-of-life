"""Use the stock Gang Segregation overlay and the current mode's gang colors."""

import struct

GAME = 0xD57900
GANG_DEFINITIONS = 0xDE4A90
HAS_NATIVE_CONTENT = 0x1C6B50
DEPLOYMENT_OVERLAY_GATE = 0x709A22
GANG_COLOR_LOOKUP = 0x71140D


def relative(code, origin, instruction, target):
    code.extend(bytes.fromhex(instruction))
    code.extend(struct.pack("<i", target - origin - len(code) - 4))


def continue_in_native_frame(code, origin, target):
    # An out-of-function E9 is treated as an epilogue by the Windows unwinder.
    relative(code, origin, "0f 84", target)
    relative(code, origin, "0f 85", target)


def legacy_mode(code, origin):
    relative(code, origin, "48 8b 05", GAME)               # mov rax,[Game]
    code.extend(bytes.fromhex("48 8b 80 98 01 00 00"))    # mov rax,[rax+World]
    code.extend(bytes.fromhex("83 b8 44 46 00 00 01"))    # cmp [rax+GangsMode],Legacy


def draw_legacy_overlay(origin):
    code = bytearray.fromhex("83 fb 23 75 00")            # if tool is not Gang Segregation, use stock
    legacy_mode(code, origin)
    relative(code, origin, "0f 84", 0x709A47)             # legacy gang access uses the same renderer
    code[4] = len(code) - 5
    code.extend(bytes.fromhex("b2 01 b9 03 00 00 00"))    # original content checks
    relative(code, origin, "e8", HAS_NATIVE_CONTENT)
    continue_in_native_frame(code, origin, 0x709A2E)
    return code


def select_gang_color(origin):
    code = bytearray.fromhex("48 63 14 83")              # stock mask bit index (5, 6, 7, or 30)
    # Compare the indices before touching the world pointer. The original code selects the
    # color from the native gang definition by this index, including the old red/green/blue entries.
    code.extend(bytes.fromhex("83 fa 05 72 00 83 fa 07 77 00"))
    legacy_mode(code, origin)
    code.extend(bytes.fromhex("75 03 83 ea 03"))          # legacy maps the three slots to IDs 2, 3, 4
    code[8] = len(code) - 9
    code[13] = len(code) - 14
    relative(code, origin, "48 8d 05", GANG_DEFINITIONS)
    continue_in_native_frame(code, origin, 0x711418)
    return code


def apply(image):
    for rva, signature, assemble in (
        (DEPLOYMENT_OVERLAY_GATE, "b2 01 b9 03 00 00 00 e8 22 d1 ab ff", draw_legacy_overlay),
        (GANG_COLOR_LOOKUP, "48 63 14 83 48 8d 05 78 36 6d 00", select_gang_color),
    ):
        expected = bytes.fromhex(signature)
        helper = image.add_code(assemble, unwind_from=rva)
        detour = bytearray.fromhex("39 c0")
        relative(detour, rva, "0f 84", helper)
        image.patch(rva, expected, detour.ljust(len(expected), b"\x90"))
