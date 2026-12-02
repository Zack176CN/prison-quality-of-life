"""Build native farm supply restocking and legacy delivery compatibility."""

import argparse
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from features.door_replacement.export_thunks import export as export_asm
from features.multicore_circuits.build_thunks import export as export_c


HERE = Path(__file__).resolve().parent
ORDER_ENTRIES = (
    "BuyDirectForShed", "CapAndTagFertilizer", "HasBoundFertilizer", "RouteBoundFertilizer",
    "BoundFarmDeliveryMatches", "AllowFarmCargoStorage",
    "ReadAutoFertilizerThreshold", "SetAutoFertilizerThreshold", "CheckAutomaticFertilizer",
    "ReadAutoFertilizerInterval", "SetAutoFertilizerInterval",
    "FarmPurchasePolicyEnabled", "FarmAutomationPolicyEnabled",
    "FarmSeedPolicyEnabled", "ReadAutoSeedPurchaseAmount", "SetAutoSeedPurchaseAmount",
    "ReadAutoSeedPurchaseInterval", "SetAutoSeedPurchaseInterval",
    "ReadFarmAutomationInterval", "SetFarmAutomationInterval",
    "ReadManualFertilizerReserve", "SetManualFertilizerReserve",
    "ReadManualSeedReserve", "SetManualSeedReserve", "ShedManualPolicyActive",
    "MayUseShedLoan", "ShedCheckoutAllowed", "RegisterShedCheckout", "CompleteShedCheckout",
    "BeginShedLoanCancellation",
    "ShedAutomationUnits",
    "ReadShedManualFertilizerSetting", "CycleShedManualFertilizerSetting",
    "ReadShedManualSeedSetting", "CycleShedManualSeedSetting",
    "ReadShedReserveSummary",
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
        assembly = build / "order_hooks.obj"
        subprocess.run([args.ml64, "/nologo", "/c", f"/Fo{assembly}", str(HERE / "order_hooks.asm")], check=True)
        records["order_hooks"] = export_asm(assembly.read_bytes())
        for name, payload in records.items():
            (HERE / f"{name}.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
