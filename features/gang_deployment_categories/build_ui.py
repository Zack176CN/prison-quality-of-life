"""Compile and export the native gang deployment toolbar additions."""

import argparse
import json
from pathlib import Path
import subprocess

from features.multicore_circuits.build_thunks import export

HERE = Path(__file__).resolve().parent
PROCEDURES = (
    "AddGangDeploymentRows", "BuildGangDeploymentListLabel", "BuildGangDeploymentHoverLabel",
    "FindGangDeploymentRowSprite", "ReplaceOpenGangBrush", "ActivateGangBrush", "TestGangBrushClear",
    "BuildGangDeploymentLabel", "FindGangDeploymentSprite", "TintGangDeploymentIcon", "FindGangDeploymentTitle",
    "DrawGangCategoryIcon",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zig", required=True)
    parser.add_argument("--object", required=True, type=Path)
    args = parser.parse_args()
    subprocess.run([
        args.zig, "cc", "-target", "x86_64-windows-msvc", "-O2", "-ffreestanding",
        "-fno-builtin", "-fno-stack-protector", "-fno-function-sections", "-fno-data-sections",
        "-funwind-tables", "-g0", "-Wall", "-Wextra", "-Werror", "-c", str(HERE / "ui.c"),
        "-o", str(args.object.resolve()),
    ], check=True)
    payload = export(args.object.read_bytes(), PROCEDURES)
    (HERE / "ui_thunks.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
