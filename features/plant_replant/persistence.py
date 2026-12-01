"""Keep outstanding plant work in user saves independently of fertilizer purchasing."""

import argparse
import json
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
CALLS = (
    (0x7CA9FD, "E8 6E 56 98 FF", "AttachGridAndSaveReplants"),
    (0x7CC58B, "E8 60 0F 92 FF", "AssignTextAndLoadReplants"),
    (0x7BB45A, "E8 C1 54 DE FF", "UpdateFinanceAndRetryReplants"),
    (0x7B37F9, "E8 62 C5 F7 FF", "InitializeSupplyAndForgetReplants"),
)
NATIVE = {
    "AttachNativeGrid": 0x150070,
    "AssignNativeText": 0xED4F0,
    "UpdateNativeFinance": 0x5A0920,
    "InitializeNativeSupply": 0x72FD60,
    "AllocateNative": 0x8F261C,
    "FreeNative": 0x8F2614,
    "InsertSaveProperty": 0x1610E0,
    "FindSaveProperty": 0x161040,
}
SMALL_ALLOCATION_UNWIND = bytes.fromhex("01 04 01 00 04 42 00 00")


def apply(image, ledger):
    payload = json.loads((HERE / "persistence.json").read_text(encoding="utf-8"))
    code, hooks = payload["code"], payload["hooks"]
    bindings = NATIVE | ledger

    def link(base):
        block = bytearray.fromhex(code["code"])
        for offset, adjustment, symbol, addend in code["relocations"]:
            target = base + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", block, offset, target - base - offset - 4 - adjustment)
        return block

    origin = image.add_code(link)
    entries = {name: origin + offset for name, offset in code["procedures"].items()}
    for begin, end, unwind in code["runtime"]:
        image.add_runtime_function(origin + begin, origin + end, unwind=bytes.fromhex(unwind))
    bindings.update(entries)

    def link_hooks(base):
        block = bytearray.fromhex(hooks["code"])
        for offset, adjustment, symbol in hooks["relocations"]:
            struct.pack_into("<i", block, offset, bindings[symbol] - base - offset - 4 - adjustment)
        return block

    hook_base = image.add_code(link_hooks)
    hook_starts = sorted(hooks["procedures"].values())
    hook_ends = dict(zip(hook_starts, hook_starts[1:] + [len(bytes.fromhex(hooks["code"]))]))
    for address, signature, name in CALLS:
        begin = hooks["procedures"][name]
        replacement = b"\xe8" + near_jump(address, hook_base + begin)[1:]
        image.patch(address, bytes.fromhex(signature), replacement)
        image.add_runtime_function(hook_base + begin, hook_base + hook_ends[begin], unwind=SMALL_ALLOCATION_UNWIND)
    return entries


def main():
    from features.door_replacement.export_thunks import export as export_asm
    from features.multicore_circuits.build_thunks import export as export_c

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zig", required=True)
    parser.add_argument("--ml64", required=True)
    parser.add_argument("--work-dir", type=Path, required=True)
    args = parser.parse_args()
    with TemporaryDirectory(dir=args.work_dir) as directory:
        temporary = Path(directory).resolve()
        code, hooks = temporary / "persistence.obj", temporary / "hooks.obj"
        subprocess.run([
            args.zig, "cc", "-target", "x86_64-windows-msvc", "-O2", "-ffreestanding",
            "-fno-builtin", "-fno-stack-protector", "-fno-function-sections", "-fno-data-sections",
            "-funwind-tables", "-g0", "-Wall", "-Wextra", "-Werror", "-c",
            str(HERE / "replant_persistence.c"), "-o", str(code),
        ], check=True)
        subprocess.run([
            args.ml64, "/nologo", "/c", f"/Fo{hooks}", str(HERE / "persistence_hooks.asm"),
        ], check=True)
        payload = {
            "code": export_c(code.read_bytes(), ("SavePendingReplants", "LoadPendingReplants")),
            "hooks": export_asm(hooks.read_bytes()),
        }
    (HERE / "persistence.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
