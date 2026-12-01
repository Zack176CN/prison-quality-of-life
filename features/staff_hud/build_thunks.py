"""Compile and export the staff HUD's native C helpers and hook branches."""

import argparse
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from features.door_replacement.export_thunks import export as export_asm
from features.multicore_circuits.build_thunks import export as export_c


HERE = Path(__file__).resolve().parent
ENTRY_POINTS = ("AddStaffLayout", "CountStaff", "DrawStaffTile", "ShowStaffTooltip")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zig", required=True)
    assembler = parser.add_mutually_exclusive_group(required=True)
    assembler.add_argument("--ml64", type=Path)
    assembler.add_argument("--llvm-ml", type=Path)
    parser.add_argument("--work-dir", required=True, type=Path)
    args = parser.parse_args()
    with TemporaryDirectory(dir=args.work_dir) as folder:
        work = Path(folder).resolve()
        helpers = work / "staff_hud.obj"
        hooks = work / "hooks.obj"
        subprocess.run([
            args.zig, "cc", "-target", "x86_64-windows-msvc", "-O2", "-ffreestanding",
            "-fno-builtin", "-fno-stack-protector", "-fno-function-sections", "-fno-data-sections",
            "-funwind-tables", "-g0", "-Wall", "-Wextra", "-Werror", "-c", str(HERE / "staff_hud.c"),
            "-o", str(helpers),
        ], check=True)
        source = HERE / "hooks.asm"
        if args.llvm_ml:
            llvm_source = work / source.name
            llvm_source.write_text(source.read_text(encoding="utf-8").replace("OPTION CASEMAP:NONE\n", ""),
                                   encoding="utf-8")
            command = [str(args.llvm_ml.resolve()), "--m64", "/c", f"/Fo{hooks}", str(llvm_source)]
        else:
            command = [str(args.ml64.resolve()), "/nologo", "/c", f"/Fo{hooks}", str(source)]
        subprocess.run(command, check=True)
        payload = {"helpers": export_c(helpers.read_bytes(), ENTRY_POINTS), "hooks": export_asm(hooks.read_bytes())}
    (HERE / "thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
