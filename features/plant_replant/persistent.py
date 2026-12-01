"""Install the native lifecycle, pending ledger, and save hooks as one feature."""

import json
from pathlib import Path
import struct

from patch_image import align

from . import lifecycle, persistence


HERE = Path(__file__).resolve().parent
RETURN_FALSE = b"\x31\xC0\xC3\x90\x90"
SEED_DEFER = "DeferAutomaticSprinklerSeed"
SEED_INTERVAL = "ReadSeedSprinklerInterval"
HARVEST_ACTIVE = "IsMachineHarvestActive"
HARVEST_PENDING = "IsMachineHarvestPending"
HARVEST_RESET = "ResetHarvestedPlots"
HARVEST_RUN = "RunPostHarvestSprinklers"


def apply(image, *, sprinkler_seed=False):
    filename = "seed_pending.json" if sprinkler_seed else "pending.json"
    pending = json.loads((HERE / filename).read_text(encoding="utf-8"))
    bindings = {
        **lifecycle.SYMBOLS,
        "ReplantPending": image.add_zeroed_state(88),
        "ReplantAllocate": 0x8F261C,
        "ReplantFree": 0x8F2614,
    }
    seed_gates = {
        name: image.add_code(lambda _: RETURN_FALSE)
        for name in (SEED_DEFER, SEED_INTERVAL, HARVEST_ACTIVE, HARVEST_PENDING, HARVEST_RESET, HARVEST_RUN)
    } if sprinkler_seed else {}
    bindings.update(seed_gates)
    chunks = []
    offsets = {}
    size = 0
    for payload in (lifecycle.payload(sprinkler_seed), pending):
        offset = align(size, 16)
        instructions = bytes.fromhex(payload["code"])
        chunks.append((offset, instructions, payload))
        for name, entry in payload["procedures"].items():
            if name in offsets or name in bindings:
                raise ValueError(f"Duplicate persistent replant symbol: {name}")
            offsets[name] = offset + entry
        size = offset + len(instructions)

    def link(origin):
        blob = bytearray(b"\xcc" * size)
        symbols = bindings | {name: origin + entry for name, entry in offsets.items()}
        for offset, instructions, payload in chunks:
            blob[offset:offset + len(instructions)] = instructions
            for address, adjustment, symbol, addend in payload["relocations"]:
                destination = origin + offset + symbol if isinstance(symbol, int) else symbols[symbol] + addend
                position = offset + address
                struct.pack_into("<i", blob, position, destination - origin - position - 4 - adjustment)
        return blob

    origin = image.add_code(link)
    entries = {name: origin + offset for name, offset in offsets.items()}
    for offset, _, payload in chunks:
        for start, end, unwind in payload["runtime"]:
            image.add_runtime_function(origin + offset + start, origin + offset + end, unwind=bytes.fromhex(unwind))
    lifecycle.patch_hooks(image, entries)
    return entries | persistence.apply(image, entries) | seed_gates
