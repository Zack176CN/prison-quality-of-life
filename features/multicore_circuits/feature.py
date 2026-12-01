"""Prepare immutable logic-bridge traversals on a bounded native worker pool."""

import json
from pathlib import Path
import struct

from patch_image import near_jump


WORLD_STEP_CALL = 0x184CAE
WORLD_STEP_ORIGINAL = bytes.fromhex("E8 AD 66 63 00")
BROADCAST = 0x78FB10
BROADCAST_PROLOGUE = bytes.fromhex("40 55 53 56 57")
SYMBOLS = {
    "GamePointer": 0xD57900,
    "StockWorldStep": 0x7BB360,
    "GetCurrentTid": 0xA453C8,
    "GetHeap": 0xA45550,
    "AllocHeap": 0xA455F0,
    "CreateEventAImport": 0xA45370,
    "CreateThreadImport": 0xA453B8,
    "CloseHandleImport": 0xA45320,
    "WaitImport": 0xA45378,
    "SetEventImport": 0xA45380,
    "AffinityImport": 0xA454D0,
}


def rel_call(origin, destination):
    return b"\xe8" + struct.pack("<i", destination - origin - 5)


def apply(image):
    payload = json.loads(Path(__file__).with_name("thunks.json").read_text(encoding="utf-8"))
    code = bytes.fromhex(payload["code"])
    arena_pointer = image.add_zeroed_state(8)
    symbols = {**SYMBOLS, "ArenaPointer": arena_pointer}

    def link(origin):
        raw = bytearray(code)
        for offset, adjustment, symbol, addend in payload["relocations"]:
            destination = origin + symbol if isinstance(symbol, int) else symbols[symbol]
            struct.pack_into("<i", raw, offset, destination + addend - origin - offset - 4 - adjustment)
        return raw

    start = image.add_code(link)
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(start + begin, start + end, unwind=bytes.fromhex(unwind))
    entrances = {key: start+offset for key, offset in payload["procedures"].items()}

    def reconstruct_stock_prologue(origin):
        return BROADCAST_PROLOGUE + near_jump(origin+len(BROADCAST_PROLOGUE), BROADCAST+len(BROADCAST_PROLOGUE))

    trampoline = image.add_code(reconstruct_stock_prologue, unwind=bytes.fromhex("01 05 04 00 05 70 04 60 03 30 02 50"))

    def dispatch(origin):
        raw = bytearray(bytes.fromhex("48 83 EC 38 48 89 4C 24 20"))  # Save RCX across TryCommit.
        raw += rel_call(origin + len(raw), entrances["TryCommit"])
        raw += bytes.fromhex("85 C0 74 05 48 83 C4 38 C3 48 8B 4C 24 20 48 83 C4 38")
        raw += near_jump(origin+len(raw), trampoline)
        return raw

    gate = image.add_code(dispatch, unwind=bytes.fromhex("01 04 01 00 04 62 00 00"))
    image.patch(WORLD_STEP_CALL, WORLD_STEP_ORIGINAL, rel_call(WORLD_STEP_CALL, entrances["WorldStep"]))
    image.patch(BROADCAST, BROADCAST_PROLOGUE, near_jump(BROADCAST, gate))
    return {"arena_pointer_rva": arena_pointer, "entries": entrances, "dispatch": gate}
