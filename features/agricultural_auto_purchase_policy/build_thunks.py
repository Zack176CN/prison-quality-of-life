"""Compile and export the native Agricultural Policy control."""

from pathlib import Path

from features.multicore_circuits.build_thunks import compile_object_cli, export


HERE = Path(__file__).resolve().parent


def main():
    compile_object_cli(__doc__, HERE / "policy.c", HERE / "thunks.json", (
        "AddAutoPurchaseLayout", "InitializeAutoPurchaseReport", "TrackAutoPurchaseSlider", "DestroyAutoPurchaseSlider",
        "RenderAutoPurchaseSlider", "DestroyAutoPurchaseFrequency", "SelectAutoPurchaseFrequency",
        "MatchAutoPurchaseCaption",
    ))


if __name__ == "__main__":
    main()
