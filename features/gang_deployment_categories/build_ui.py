"""Compile and export the native gang deployment toolbar additions."""

from pathlib import Path

from features.multicore_circuits.build_thunks import compile_object_cli, export

HERE = Path(__file__).resolve().parent
PROCEDURES = (
    "AddGangDeploymentRows", "BuildGangDeploymentListLabel", "BuildGangDeploymentHoverLabel",
    "FindGangDeploymentRowSprite", "ReplaceOpenGangBrush", "ActivateGangBrush", "TestGangBrushClear",
    "BuildGangDeploymentLabel", "FindGangDeploymentSprite", "TintGangDeploymentIcon", "FindGangDeploymentTitle",
    "DrawGangCategoryIcon",
)


def main():
    compile_object_cli(__doc__, HERE / "ui.c", HERE / "ui_thunks.json", PROCEDURES)


if __name__ == "__main__":
    main()
