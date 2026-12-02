"""Summarize each product in the expanded Shed's native hover."""

import json
from pathlib import Path
import struct

from patch_image import near_jump
from features.fertilizer_shed_capacity.feature import CAPACITY_SYMBOLS


HERE = Path(__file__).resolve().parent
STOCK_CALL = 0x1DDDB2
FILTER_SITE = 0x1DB772
CONTINUE_STOCK_ROW = 0x1DB77B
NEXT_STOCK_ROW = 0x1DBB24
STOCK_LIMIT_SITE = 0x1DB7B7
FORMAT_STOCK_ROW = 0x1DB7C5
STOCK_ROW_FORMAT_STRING = 0xAC0DC8
SEED_RANGES = ((0x175, 0x178, "cropSeeds"), (0x17A, 0x17D, "fruitSeeds"),
               (0x17E, 0x180, "cropSeeds"), (0x19E, 0x1A2, "cropSeeds"))
NO_RESERVE_SUMMARY = bytes.fromhex("31 C0 C3 90 90")
SYMBOLS = {
    "RenderNativeStock": 0x1DB630,
    "ResolveShedCargo": 0x7BADC0,
    "AppendStyledShedTooltipLine": 0xFD2B0,
    "FindShedTranslation": 0x11DBB0,
    "Game": 0xD57900,
    "LanguageLibrary": 0xD57880,
    "GameLanguage": 0xDBF968,
    "CompostNameKey": 0xAD14C0,
    "PremiumNameKey": 0xAD1560,
}


def _condition(origin, opcode, target):
    return bytes((0x0F, opcode)) + struct.pack("<i", target - origin - 6)


def _compare_seed_range(first, last):
    # lea eax,[rsi-first]; cmp eax,last-first. Unsigned comparison rejects both ends.
    return b"\x8d\x86" + struct.pack("<i", -first) + bytes((0x83, 0xF8, last - first))


def _filter(origin, seed_total=None):
    code = bytearray(bytes.fromhex("45 85 F6"))  # stock: test r14d, r14d
    code.extend(_condition(origin + len(code), 0x8E, NEXT_STOCK_ROW))
    # rax = container, esi = cargo's resolved product kind.
    code.extend(bytes.fromhex("48 8B 85 A0 00 00 00 81 78 40 79 01 00 00"))
    code.extend(_condition(origin + len(code), 0x85, CONTINUE_STOCK_ROW))
    for kind in (0x174, 0x1AA):
        code.extend(b"\x81\xfe" + struct.pack("<I", kind))
        code.extend(_condition(origin + len(code), 0x84, NEXT_STOCK_ROW))
    if seed_total is None:
        # Keep the inherited Windows frame active instead of an out-of-range E9.
        code.extend(_condition(origin + len(code), 0x85, CONTINUE_STOCK_ROW))
        return bytes(code)

    seed_branches = []
    for first, last, _ in SEED_RANGES:
        code.extend(_compare_seed_range(first, last))
        seed_branches.append(len(code))
        code.extend(bytes(6))
    code.extend(_condition(origin + len(code), 0x87, CONTINUE_STOCK_ROW))
    seed_body = origin + len(code)
    for branch in seed_branches:
        code[branch:branch + 6] = _condition(origin + branch, 0x86, seed_body)

    # The original frame still owns the allocation and the outgoing shadow space.
    code.extend(bytes.fromhex("48 8b 8d a0 00 00 00 48 8b 95 a8 00 00 00 44 8b c6 45 8b cd"))
    code.extend(b"\xe8" + struct.pack("<i", seed_total - origin - len(code) - 5))
    code.extend(bytes.fromhex("44 8b f0 45 85 f6"))  # mov r14d,eax; test r14d,r14d
    code.extend(_condition(origin + len(code), 0x8E, NEXT_STOCK_ROW))
    code.extend(_condition(origin + len(code), 0x8F, CONTINUE_STOCK_ROW))
    return bytes(code)


def _seed_limits(origin, capacities):
    code = bytearray(bytes.fromhex("44 8b 49 5c 45 8b c6"))  # stock format arguments
    code.extend(b"\x48\x8d\x15" + struct.pack("<i", STOCK_ROW_FORMAT_STRING - origin - len(code) - 7))
    code.extend(bytes.fromhex("48 8b 85 a0 00 00 00 81 78 40 79 01 00 00"))
    code.extend(_condition(origin + len(code), 0x85, FORMAT_STOCK_ROW))
    for first, last, key in SEED_RANGES:
        code.extend(_compare_seed_range(first, last))
        # Only load the configured capacity when the kind belongs to this range.
        code.extend(b"\x77\x0d")  # ja over the load and return to this loop
        code.extend(b"\x44\x8b\x0d" + struct.pack("<i", capacities[key] - origin - len(code) - 7))
        code.extend(_condition(origin + len(code), 0x86, FORMAT_STOCK_ROW))
    code.extend(_condition(origin + len(code), 0x87, FORMAT_STOCK_ROW))
    return bytes(code)


def apply(image, capacities=None):
    filename = "custom_thunks.json" if capacities else "thunks.json"
    payload = json.loads((HERE / filename).read_text(encoding="utf-8"))
    symbols = SYMBOLS.copy()
    summary_stub = None
    if capacities:
        symbols.update({CAPACITY_SYMBOLS[key]: value for key, value in capacities.items()})
        summary_stub = image.add_code(lambda _: NO_RESERVE_SUMMARY)
        symbols["ReadShedReserveSummary"] = summary_stub

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = origin + symbol if isinstance(symbol, int) else symbols[symbol] + addend
            struct.pack_into("<i", code, offset, target - origin - offset - adjustment - 4)
        return bytes(code)

    origin = image.add_code(link)
    for begin, end, unwind in payload["runtime"]:
        image.add_runtime_function(origin + begin, origin + end, unwind=bytes.fromhex(unwind))
    entry = origin + payload["procedures"]["RenderExpandedShedStock"]
    image.patch(STOCK_CALL, bytes.fromhex("E8 79 D8 FF FF"), b"\xe8" + near_jump(STOCK_CALL, entry)[1:])
    seed_total = origin + payload["procedures"]["SumShedSeedRow"] if capacities else None
    gate = image.add_code(lambda address: _filter(address, seed_total), unwind_from=FILTER_SITE)
    signature = bytes.fromhex("45 85 F6 0F 8E A9 03 00 00")
    image.patch(FILTER_SITE, signature, b"\x39\xc0" + _condition(FILTER_SITE + 2, 0x84, gate) + b"\x90")
    if capacities:
        limit_gate = image.add_code(lambda address: _seed_limits(address, capacities), unwind_from=STOCK_LIMIT_SITE)
        signature = bytes.fromhex("44 8b 49 5c 45 8b c6 48 8d 15")
        signature += struct.pack("<i", STOCK_ROW_FORMAT_STRING - FORMAT_STOCK_ROW)
        image.patch(STOCK_LIMIT_SITE, signature,
                    (b"\x39\xc0" + _condition(STOCK_LIMIT_SITE + 2, 0x84, limit_gate)).ljust(len(signature), b"\x90"))
    return {"RenderExpandedShedStock": entry, "ShedReserveSummaryStub": summary_stub}


def bind_reserve_summary(image, tooltip, summary):
    stub = tooltip["ShedReserveSummaryStub"]
    offset = stub - image.new_section_rva
    if image.payload[offset:offset + 5] != NO_RESERVE_SUMMARY:
        raise ValueError(f"{image.build}: unexpected shed tooltip reserve summary")
    image.payload[offset:offset + 5] = near_jump(stub, summary)


if __name__ == "__main__":
    import argparse
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), ("RenderExpandedShedStock", "SumShedSeedRow"))
    (HERE / "custom_thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
