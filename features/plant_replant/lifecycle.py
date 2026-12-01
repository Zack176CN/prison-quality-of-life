"""Bind the native crop loss, harvest and player area cancellation tails."""

import json
from pathlib import Path

from patch_image import near_jump


HERE = Path(__file__).resolve().parent
SYMBOLS = {
    "Game": 0xD57900,
    "PlantObjectDefinitions": 0xDECCA0,
    "PlantObjectDefinitionCount": 0xE085CC,
    "NativeCropDamageCleanup": 0x591500,
    "NativeContinuousPlanting": 0x5945E0,
    "NativeQueuePlanting": 0x593490,
    "NativeResolveRoom": 0x7B1D20,
    "NativeResolveObject": 0x7BADC0,
    "NativeResolveSeedRoom": 0x7BEA70,
    "NativePlantableGround": 0x60AE80,
    "NativeLockPlantJobs": 0xA453A0,
    "NativeUnlockPlantJobs": 0xA453A8,
    "NativeCancelConstruction": 0x4D2970,
}

HOOKS = (
    (0x5913BB, "NativeCropDamageCleanup", "RecordCropDamage"),
    (0x59347A, "NativeContinuousPlanting", "RecordCropHarvest"),
    (0x4DBF8C, "NativeCancelConstruction", "CancelReplantConstruction"),
    (0x594686, "NativeQueuePlanting", "QueuePlantingUnlessCancelled"),
)
ENTRIES = (
    "RecordCropDamage", "RecordCropHarvest", "CancelReplantConstruction", "QueuePlantingUnlessCancelled",
    "replant_pending_retry", "replant_pending_footprint",
)


def payload(sprinkler_seed=False):
    filename = "seed_lifecycle.json" if sprinkler_seed else "lifecycle.json"
    return json.loads((HERE / filename).read_text(encoding="utf-8"))


def patch_hooks(image, entries):
    for site, original, entry in HOOKS:
        image.patch(site, near_jump(site, SYMBOLS[original]), near_jump(site, entries[entry]))


if __name__ == "__main__":
    import argparse
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object_file", type=Path)
    parser.add_argument("--sprinkler-seed", action="store_true")
    args = parser.parse_args()
    entries = ENTRIES + (("replant_pending_seed_site", "replant_native_seed_plan", "replant_queued_room_mask")
                         if args.sprinkler_seed else ())
    record = export(args.object_file.read_bytes(), entries)
    filename = "seed_lifecycle.json" if args.sprinkler_seed else "lifecycle.json"
    (HERE / filename).write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
