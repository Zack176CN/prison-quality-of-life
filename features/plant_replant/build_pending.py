"""Compile and export the standalone Win64 replant intent scheduler."""

import argparse
import json
from pathlib import Path
import subprocess

from features.multicore_circuits.build_thunks import export


ENTRIES = tuple(f"replant_pending_{name}" for name in (
    "record", "cancel", "mark_cancelled", "cancel_area", "is_cancelled", "owns_old", "step", "reset", "forget", "limit",
    "export", "import",
))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zig", required=True)
    parser.add_argument("--work-dir", required=True, type=Path)
    parser.add_argument("--sprinkler-seed", action="store_true")
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    source = Path(__file__).with_name("pending.c")
    obj = args.work_dir / ("seed-pending.obj" if args.sprinkler_seed else "replant-pending.obj")
    defines = ["-DENABLE_SPRINKLER_SEED"] if args.sprinkler_seed else []
    subprocess.run([
        args.zig, "cc", "-target", "x86_64-windows-msvc", "-O2", "-ffreestanding",
        "-fno-builtin", "-fno-stack-protector", "-fno-function-sections", "-fno-data-sections",
        "-funwind-tables", "-g0", "-Wall", "-Wextra", "-Werror", *defines, "-c", str(source), "-o", str(obj),
    ], check=True)
    entries = ENTRIES + (("replant_pending_peek", "replant_pending_room_mask", "replant_pending_wait_for_seed",
                          "replant_pending_seed_cancelled_at")
                         if args.sprinkler_seed else ())
    payload = export(obj.read_bytes(), entries)
    filename = "seed_pending.json" if args.sprinkler_seed else "pending.json"
    source.with_name(filename).write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
