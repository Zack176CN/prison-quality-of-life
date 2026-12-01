"""Build native farm supply ordering and its persistent delivery routing."""

import argparse
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from features.door_replacement.export_thunks import export as export_asm
from features.multicore_circuits.build_thunks import export as export_c


HERE = Path(__file__).resolve().parent
ORDER_ENTRIES = (
    "BindFertilizerOrder", "CapAndTagFertilizer", "HasBoundFertilizer", "RouteBoundFertilizer",
    "BoundFarmDeliveryMatches", "GetFarmOrderDefinition",
    "ReadAutoFertilizerThreshold", "SetAutoFertilizerThreshold", "CheckAutomaticFertilizer",
    "ReadAutoFertilizerInterval", "SetAutoFertilizerInterval",
    "FarmPurchasePolicyEnabled", "FarmAutomationPolicyEnabled",
    "FarmSeedPolicyEnabled", "ReadAutoSeedPurchaseAmount", "SetAutoSeedPurchaseAmount",
    "ReadAutoSeedPurchaseInterval", "SetAutoSeedPurchaseInterval",
    "ReadFarmAutomationInterval", "SetFarmAutomationInterval",
    "SaveFertilizerOrders", "LoadFertilizerOrders",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zig", required=True)
    parser.add_argument("--ml64", required=True)
    parser.add_argument("--work-dir", required=True, type=Path)
    args = parser.parse_args()
    with TemporaryDirectory(dir=args.work_dir) as temporary:
        build = Path(temporary).resolve()
        helpers = build / "orders.obj"
        subprocess.run([
            args.zig, "cc", "-target", "x86_64-windows-msvc", "-O2", "-ffreestanding",
            "-fno-builtin", "-fno-stack-protector", "-fno-function-sections", "-fno-data-sections",
            "-funwind-tables", "-g0", "-Wall", "-Wextra", "-Werror", "-c", str(HERE / "orders.c"),
            "-o", str(helpers),
        ], check=True)
        records = {"orders": export_c(helpers.read_bytes(), ORDER_ENTRIES)}
        for name in ("purchase", "order_hooks"):
            assembly = build / f"{name}.obj"
            subprocess.run([args.ml64, "/nologo", "/c", f"/Fo{assembly}", str(HERE / f"{name}.asm")], check=True)
            records[name] = export_asm(assembly.read_bytes())
        for name, payload in records.items():
            suffix = "_thunks" if name == "purchase" else ""
            (HERE / f"{name}{suffix}.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
