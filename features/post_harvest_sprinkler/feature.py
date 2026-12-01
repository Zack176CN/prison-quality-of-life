"""Link the extra sprinkler pass to the two stock machine completion paths."""

import argparse
import json
from pathlib import Path
import struct

from ..harvest_notify.feature import apply as notify_harvest
from ..plant_replant.persistent import HARVEST_ACTIVE, HARVEST_PENDING, HARVEST_RESET, HARVEST_RUN
from ..sprinkler_auto_fertilize.feature import SITE as FERTILIZER_SITE
from ..sprinkler_auto_seed.feature import _bind, link_water_detector


HERE = Path(__file__).resolve().parent
HOOKS = (HARVEST_ACTIVE, HARVEST_PENDING, HARVEST_RESET, HARVEST_RUN)
ENTRIES = ("BeginHarvestedPlot", "FinishHarvestedPlot", *HOOKS)


def apply(image, replant, seed_plot, fertilizer_tile):
    payload = json.loads((HERE / "service.json").read_text(encoding="utf-8"))
    symbols = replant | {
        "HarvestSprinklers": image.add_zeroed_state(32),
        "AllocateHarvestSprinklers": 0x8F261C,
        "FreeHarvestSprinklers": 0x8F2614,
        "ResolveHarvestObject": 0x7BADC0,
        "FindReadySprinkler": link_water_detector(image),
        "SeedHarvestedPlot": seed_plot,
        "NativeWaterCrop": 0x591460,
        "NativeSprinklerFertilizerOpcode": FERTILIZER_SITE,
        "FertilizeTile": fertilizer_tile,
    }

    def link(base):
        code = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = base + symbol if isinstance(symbol, int) else symbols[symbol] + addend
            struct.pack_into("<i", code, offset, target - base - offset - adjustment - 4)
        return code

    base = image.add_code(link)
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(base + start, base + end, unwind=bytes.fromhex(unwind))
    entries = {name: base + offset for name, offset in payload["procedures"].items()}
    for name in HOOKS:
        _bind(image, replant[name], entries[name])
    notify_harvest(image, begin=entries["BeginHarvestedPlot"], active=entries[HARVEST_ACTIVE],
                   finish=entries["FinishHarvestedPlot"])


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object", type=Path)
    args = parser.parse_args()
    payload = export(args.object.read_bytes(), ENTRIES)
    (HERE / "service.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
