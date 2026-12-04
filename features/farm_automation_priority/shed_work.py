"""Apply one-unit shed checkout in the native work, carry, and installation paths."""

import argparse
import json
from pathlib import Path
import struct

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
NATIVE = {
    "Game": 0xD57900,
    "ObjectDefinitions": 0xDECCA0,
    "ObjectDefinitionCount": 0xE085CC,
    "ResolveShedWorkObject": 0x7BADC0,
    "SplitShedWorkUnit": 0x729C50,
    "CarryShedWorkUnit": 0x543990,
    "DropShedWorkUnit": 0x543C90,
    "StoreShedWorkUnit": 0x7DF590,
    "RemoveShedWorkObject": 0x7BAC70,
    "NativeShedJobHasMaterial": 0x7AC2D0,
}
ENTRIES = ("AllowShedWorkSource", "TryShedWorkPickup", "HasShedWorkLoan", "ConfirmShedWorkInstall",
           "AllowShedWorkMaterial", "ShedWorkMaterialReady", "PreserveShedWorkCancellation")


def _call(code, origin, target):
    code.extend(b"\xe8" + near_jump(origin + len(code), target)[1:])


def _jump(code, origin, target):
    code.extend(near_jump(origin + len(code), target))


def _when(code, origin, opcode, target):
    displacement = target - origin - len(code) - 6
    code.extend(bytes((0x0F, opcode)) + struct.pack("<i", displacement))


def _source_gate(origin, native):
    # Resolve material exactly once. The following collector hook also needs RAX.
    code = bytearray.fromhex("48 8b cd")
    _call(code, origin, NATIVE["ResolveShedWorkObject"])
    code.extend(bytes.fromhex("48 85 c0"))
    _when(code, origin, 0x84, 0x795CA7)
    code.extend(bytes.fromhex("4c 8b f0 48 8b cd 48 8b d6 4c 8b c3 4c 8b c8"))  # World, job, worker, source.
    _call(code, origin, native)
    code.extend(bytes.fromhex("84 c0"))
    _when(code, origin, 0x84, 0x796A98)
    code.extend(bytes.fromhex("49 8b c6"))
    _jump(code, origin, 0x795CA7)
    return code


def _material_gate(origin, native):
    code = bytearray.fromhex("41 80 7c 24 70 00")  # Stock candidate lock test first.
    _when(code, origin, 0x85, 0x79FA0B)
    code.extend(bytes.fromhex("41 8b 44 24 40 83 f8 02 77 08 41 8b 84 24 38 02 00 00"))
    code.extend(bytes.fromhex("8d 90 8c fe ff ff 83 fa 0c"))  # Compost and nearby crop definitions.
    lower = len(code)
    code.extend(b"\x76\x00")
    code.extend(bytes.fromhex("8d 90 62 fe ff ff 83 fa 04"))  # Flower family.
    flowers = len(code)
    code.extend(b"\x76\x00")
    code.extend(bytes.fromhex("3d aa 01 00 00"))  # Premium fertilizer.
    _when(code, origin, 0x85, 0x79F185)

    for branch in (lower, flowers):
        code[branch + 1] = len(code) - branch - 2
    code.extend(bytes.fromhex("48 8b 95 c8 00 00 00 4d 8b c4"))  # Saved current job and candidate object.
    _call(code, origin, native)
    code.extend(bytes.fromhex("84 c0 48 8b 0d"))
    code.extend(struct.pack("<i", NATIVE["Game"] - origin - len(code) - 4))
    code.extend(bytes.fromhex("48 8b 89 98 01 00 00 4c 8b 4c 24 40 44 8b 95 d8 00 00 00 41 bb 10 00 00 00"))
    _when(code, origin, 0x84, 0x79FA04)  # Restore the native job register before advancing its scan.
    _jump(code, origin, 0x79F185)
    return code


def _pickup_gate(origin, native):
    code = bytearray.fromhex("48 8b cf 48 8b d6 4d 8b c6")  # Worker, job, source object.
    _call(code, origin, native)
    code.extend(bytes.fromhex("83 f8 01"))
    success_branch = len(code)
    code.extend(b"\x74\x00")
    code.extend(bytes.fromhex("83 f8 02"))
    retry_branch = len(code)
    code.extend(b"\x74\x00")

    code.extend(bytes.fromhex("41 83 7e 40 02"))  # Stock source type test.
    _when(code, origin, 0x85, 0x5453A8)
    _jump(code, origin, 0x545318)

    code[success_branch + 1] = len(code) - success_branch - 2
    code.extend(bytes.fromhex("4c 8d a7 18 03 00 00"))  # The stock material-refresh continuation uses R12.
    _jump(code, origin, 0x545428)

    code[retry_branch + 1] = len(code) - retry_branch - 2
    code.extend(bytes.fromhex("48 8b cf"))
    _call(code, origin, 0x544A90)  # Release this worker and send the uncompleted job back to the standard queue.
    _jump(code, origin, 0x545D13)
    return code


def _failed_install_gate(origin, native):
    code = bytearray.fromhex("83 7f 20 02")  # Only InstallObject can hold a shed checkout.
    skip_test = len(code)
    code.extend(b"\x75\x00")
    code.extend(bytes.fromhex("48 8b cf"))  # The job that reached the generic cleanup.
    _call(code, origin, native)
    code.extend(bytes.fromhex("84 c0"))
    _when(code, origin, 0x85, 0x7AC1CF)  # A successful install has already completed the checkout.
    code[skip_test + 1] = len(code) - skip_test - 2
    code.extend(bytes.fromhex("8b 47 20 83 f8 10"))
    _jump(code, origin, 0x7AC145)
    return code


def _complete_install_gate(origin, native):
    code = bytearray()
    _call(code, origin, 0x7D7D40)  # Finish the now-created stock object first.
    code.extend(bytes.fromhex("48 8b cf 48 8b d3"))  # Job and its installed object.
    _call(code, origin, native)
    code.extend(bytes.fromhex("84 c0"))
    _when(code, origin, 0x84, 0x7AC1CF)
    _jump(code, origin, 0x7AA1D4)
    return code


def _cancel_gate(origin, native):
    # The native cancel helper owns the material pointer in RBX. Preserve the
    # job pointer and leave its material field unchanged for index removal.
    code = bytearray.fromhex("4c 89 54 24 28 49 8b ca 48 8b d3")
    _call(code, origin, native)
    code.extend(bytes.fromhex("84 c0"))
    _when(code, origin, 0x85, 0x7A4FF4)
    code.extend(bytes.fromhex("4c 8b 54 24 28 48 8b c3 0f 57 c0 41 0f 2f 42 5c"))
    _jump(code, origin, 0x7A4F25)
    return code


def _upkeep_material_ready(origin, native):
    # The stock predicate keeps R11 live across the call at 0x7A579C. The
    # native scan reuses its cached queue length for the next remainder.
    code = bytearray.fromhex("48 83 ec 28 4c 89 5c 24 20")  # Shadow space and saved R11.
    _call(code, origin, native)
    code.extend(bytes.fromhex("4c 8b 5c 24 20 48 83 c4 28 c3"))
    return code


def _upkeep_queue(origin):
    # Priority work was considered first. Refresh the ordinary queue's
    # length and array before advancing the circular cursor.
    code = bytearray.fromhex("44 8b 5b 54 45 85 db")  # mov r11d, [rbx+54h]; test r11d, r11d
    _when(code, origin, 0x8E, 0x7A57E1)  # jle native epilogue
    code.extend(bytes.fromhex("4c 8b 73 48"))  # mov r14, [rbx+48h]
    _jump(code, origin, 0x7A577E)
    return code


def apply(image, accounting):
    payload = json.loads((HERE / "shed_work.json").read_text(encoding="utf-8"))
    symbols = NATIVE | accounting

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = base + symbol if isinstance(symbol, int) else symbols[symbol] + addend
            struct.pack_into("<i", code, offset, target - base - offset - 4 - adjustment)
        return code

    base = image.add_code(link)
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + start, base + end, unwind=bytes.fromhex(unwind))
    entries = {name: base + entry for name, entry in payload["procedures"].items()}
    completion, = (offset - 1 for offset, _, symbol, _ in payload["relocations"]
                   if symbol == "CompleteShedCheckout")
    entries["ShedCheckoutCompletionSite"] = base + completion
    for site, original, factory, name in (
        (0x795C9F, "48 8b cd e8 19 51 02 00", _source_gate, "AllowShedWorkSource"),
        (0x79F179, "41 80 7c 24 70 00 0f 85 86 08 00 00", _material_gate, "AllowShedWorkMaterial"),
        (0x54530D, "41 83 7e 40 02 0f 85 90 00 00 00", _pickup_gate, "TryShedWorkPickup"),
        (0x7AC13F, "8b 47 20 83 f8 10", _failed_install_gate, "HasShedWorkLoan"),
        (0x7AA1CF, "e8 6c db 02 00", _complete_install_gate, "ConfirmShedWorkInstall"),
        (0x7A4F1D, "0f 57 c0 41 0f 2f 42 5c", _cancel_gate, "PreserveShedWorkCancellation"),
    ):
        before = bytes.fromhex(original)
        gate = image.add_code(lambda origin: factory(origin, entries[name]), unwind_from=site)
        image.patch(site, before, near_jump(site, gate).ljust(len(before), b"\x90"))

    queue_site = 0x7A5776
    queue_gate = image.add_code(_upkeep_queue, unwind_from=queue_site)
    queue_setup = bytes.fromhex("44 8b 5b 54 4c 8b 73 48")
    image.patch(queue_site, queue_setup, near_jump(queue_site, queue_gate).ljust(len(queue_setup), b"\x90"))
    back_edge = 0x7A57A9
    image.patch(back_edge, b"\x7c\xd5", b"\x7c" + struct.pack("<b", queue_site - back_edge - 2))

    # The priority-list caller consumes AL and the regular caller also needs R11.
    # Use the same ABI wrapper at both stock predicate replacement sites.
    ready = image.add_code(lambda origin: _upkeep_material_ready(origin, entries["ShedWorkMaterialReady"]),
                           unwind=bytes.fromhex("01 04 01 00 04 42 00 00"))  # UWOP_ALLOC_SMALL, 0x28 bytes.
    for site in (0x7A5734, 0x7A579C):
        original, replacement = bytearray(), bytearray()
        _call(original, site, NATIVE["NativeShedJobHasMaterial"])
        _call(replacement, site, ready)
        image.patch(site, original, replacement)
    return entries


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object", type=Path)
    args = parser.parse_args()
    payload = export(args.object.read_bytes(), ENTRIES)
    (HERE / "shed_work.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
