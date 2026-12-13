"""Shared Windows x64 / Zig invocation for the standalone panel tests."""
import argparse
import os
from pathlib import Path
import shutil

SOURCE = Path(__file__).resolve().parent
PROJECT = SOURCE.parents[2]


def configure(suite, description):
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument("--out", required=True, type=Path, help="Directory for reports, object files and Zig caches.")
    parser.add_argument("--zig", default="zig", help="Zig executable or a command available on PATH.")
    args = parser.parse_args()
    if os.name != "nt":
        parser.error("The native test DLLs require Windows x64.")
    zig = shutil.which(args.zig)
    if not zig:
        parser.error(f"Zig executable not found: {args.zig}")
    out = args.out.resolve()
    work = out / ("build-" + suite)
    work.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, ZIG_LOCAL_CACHE_DIR=str(work / "zig-local"), ZIG_GLOBAL_CACHE_DIR=str(out / "zig-global"))
    return out, work, Path(zig).resolve(), env
