"""Link the signed shortcut to the shared balance rules."""

import argparse
import json
from pathlib import Path
import struct


PAYLOAD = Path(__file__).with_name("funds.json")
ENTRY = "CheatPanelAddFunds"
SYMBOLS = {"Game": 0xD57900, "AddTransaction": 0x5A0410, "WaitForPrisonUpdate": 0x185390}
TRANSACTION_ENTRY = bytes.fromhex("48 83 ec 68 48 c7 44 24 30 fe ff ff ff")
UPDATE_ENTRY = bytes.fromhex("40 53 48 83 ec 30")


def prepare(image, run_extended):
    if image.read(SYMBOLS["AddTransaction"], len(TRANSACTION_ENTRY)) != TRANSACTION_ENTRY:
        raise ValueError(f"{image.build}: unexpected transaction routine for the cheats panel")
    if image.read(SYMBOLS["WaitForPrisonUpdate"], len(UPDATE_ENTRY)) != UPDATE_ENTRY:
        raise ValueError(f"{image.build}: unexpected update synchronization routine for the cheats panel")

    payload = json.loads(PAYLOAD.read_text(encoding="utf-8"))
    bindings = {"RunExtendedCheat": run_extended}

    def link(origin):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = origin + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", code, offset, target - origin - offset - 4 - adjustment)
        return code

    base = image.add_code(link)
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + start, base + end, unwind=bytes.fromhex(unwind))
    return base + payload["procedures"][ENTRY]


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), (ENTRY,))
    PAYLOAD.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
