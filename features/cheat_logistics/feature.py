"""Declare and bind verified logistics actions for the in-game cheats panel."""

import json
from pathlib import Path
import struct

from ..sprinkler_auto_seed.feature import link_water_detector
from . import farm_hooks, territory
from .cleaning_hooks import install as install_cleaning


HERE = Path(__file__).resolve().parent
AVAILABLE = (8, 9, 10, 11, 12)
ENTRY = "CheatLogistics"
PICKER = "CheatLogisticsChoice"
BATCH = "CheatBatchLogistics"
WITHER_PROBE = "CheatCropWitherProtected"
FARM_PROCEDURES = ("CheatRegrowsAfterHarvest", "CheatResetPerennial", "CheatFarmDeviceRadius",
                   "CheatFarmDeviceCanRestart", "CheatUpdateFarmPower", "CheatStoreHarvest", "CheatGrowDryCrop",
                   "CheatVisitRailCropTile")
SPRINKLER_CLOCK = 0x628A1E
SPRINKLER_STOCK = bytes.fromhex("48 8b 05 db ee 72 00")
SPRINKLER_WATERING = 0x628A86
WITHER_SITE = 0x5912D3
WITHER_STOCK = bytes.fromhex("48 8b 03 45 33 c9 f3 0f 10 0d 63 a2 58 00 45 33 c0 48 8b cb ff 50 58")
WITHER_DOSE = 0xB1B544
PROTECTION_STATE_SIZE = 288
SYMBOLS = {
    "InsertSaveProperty": 0x1610E0, "FindSaveProperty": 0x161040,
    "Game": 0xD57900,
    "ObjectDefinitions": 0xDECCA0,
    "ObjectDefinitionCount": 0xE085CC,
    "WaitForPrisonUpdate": 0x185390,
    "FindRoomAtTile": 0x7BEAD0,
    "ResolveObject": 0x7BADC0,
    "SpawnSupplyCrate": 0x608780,
    "RemoveSupplyCrate": 0x7BAC70,
    "PutShedStack": 0x7DF590,
    "NativeCollectorFull": 0x59BA40,
    "NativeScanCollector": 0x59BBD0,
    "NearbyFarmObjects": 0x7C1B40, "FreeFarmObjects": 0x8252F0,
    "NativeSolidMaterial": 0x60A800, "NotifyCleanTile": 0x7B86E0,
    "NativeChangeTerrain": 0x605740,
    "NativeElectricalDeviceUpdate": 0x52DFB0, "NativeFarmDeviceStored": 0x7DF1C0,
    "RegisterHarvestProduce": 0x7BAAF0, "FindHarvestShelfSlot": 0x7DF960,
    "NativeRailInterface": 0xAF9298, "NativeRailCoverage": 0x58ECA0,
    "AllocateCleanRules": 0x8F261C, "FreeRegionBuffer": 0x8F2614,
    "StockClearCaptureTimer": 0x5B3887, "StockAccumulateCapture": 0x5B3738,
    "StockCompareTerritory": 0x5B367F, "StockNextTerritoryFaction": 0x5B368A,
    "NativeRoomAllowsMachine": 0x6F9BA0,
    "FindNativeRoom": 0x7BEA70,
    "IndexObjectJobs": 0x793970,
    "NativeCollectible": 0x7DE2C0,
    "NativeExportPrice": 0x6039E0,
    "NoteExportedProduce": 0x66FA20,
    "AssignNativeText": 0xED4F0,
    "FreeString": 0xED220,
    "AddTransaction": 0x5A0410,
    "ExportTransactionName": 0xB0E570,
    "LanguageLibrary": 0xD57880,
    "NativeTranslate": 0x11DBB0,
    "NativeShedCapacityHook": 0x7DFA06,
    "CheatNativeFootprint": 0x7DA610,
}


def relative(opcode, origin, target):
    return opcode + struct.pack("<i", target - origin - len(opcode) - 4)


def sprinkler_clock(origin, request, settings, can_restart):
    # Rejoin the existing seed/fertilizer startup branches after the ordinary
    # sprinkler's own water and condition eligibility has already passed.
    result = relative(b"\x48\x39\x1d", origin, request)
    result += relative(b"\x0f\x84", origin + len(result), SPRINKLER_WATERING)
    # The manual action, policy clock, and stock seed/fertilizer pulse all retain
    # their original entry. Only bypass the clock when this idle sprinkler has work.
    result += b"\xf6\x05" + struct.pack("<i", settings + 61 - (origin+len(result)+7)) + b"\x80"
    result += bytes.fromhex("74 10 48 89 d9")
    result += relative(b"\xe8",origin+len(result),can_restart) + bytes.fromhex("84 c0")
    result += relative(b"\x0f\x85",origin+len(result),SPRINKLER_WATERING)
    result += relative(b"\x48\x8b\x05", origin + len(result), SYMBOLS["Game"])
    return result + relative(b"\xe9", origin + len(result), SPRINKLER_CLOCK + len(SPRINKLER_STOCK))


def skip_wither(origin, probe):
    # This is the CropUpdate water-deprivation branch. Growth and all other
    # damage routes still use the original game code.
    resume = WITHER_SITE + len(WITHER_STOCK)
    out = b"\x48\x8b\xcb" + relative(b"\xe8", origin + 3, probe) + b"\x84\xc0"
    out += relative(b"\x0f\x85", origin + len(out), resume)
    out += WITHER_STOCK[:6]
    out += relative(b"\xf3\x0f\x10\x0d", origin + len(out), WITHER_DOSE)
    out += WITHER_STOCK[14:]
    return out + relative(b"\xe9", origin + len(out), resume)


SIGNATURES = {
    "WaitForPrisonUpdate": "40 53 48 83 ec 30",
    "FindRoomAtTile": "4c 8b c9 85 d2 78 2d",
    "ResolveObject": "4c 63 4a 04 44 3b 89 b4 44 00 00",
    "RemoveSupplyCrate": "48 89 74 24 18 57 48 83 ec 20",
    "IndexObjectJobs": "48 89 5c 24 10 57 48 83 ec 20",
    "NativeExportPrice": "40 57 48 83 ec 20 48 8b f9",
    "NativeRailCoverage": "48 8b c4 55 56 48 8d 68 e8",
    "NativeScanCollector": "48 8b c4 56 57 41 55 41 56 41 57",
    "NativeSolidMaterial": "83 f9 35 7c 13 83 f9 39", "NotifyCleanTile": "40 53 57 41 57 48 83 ec",
    "NativeChangeTerrain": "48 8b c4 44 89 48 20 44 89 40 18",
    "AddTransaction": "48 83 ec 68 48 c7 44 24 30 fe ff ff ff",
    "ExportTransactionName": b"finance_cost_exports\x00".hex(),
}


def prepare(image, optional_bindings=None, *, exports=None):
    for name, signature in SIGNATURES.items():
        stock = bytes.fromhex(signature)
        if image.read(SYMBOLS[name], len(stock)) != stock:
            raise ValueError(f"{image.build}: unexpected cheat logistics routine {name}")
    payload = json.loads((HERE / "logistics.json").read_text(encoding="utf-8"))
    bindings = SYMBOLS | (optional_bindings or {})
    bindings.update(CheatForcedSprinkler=image.add_zeroed_state(8), CanSprinklerWater=link_water_detector(
        image, entry="CanSprinklerWater", require_cached_readiness=False))
    bindings["CheatCropProtection"] = image.add_zeroed_state(PROTECTION_STATE_SIZE)
    bindings["CheatFarmSettings"] = image.add_zeroed_state(128)
    bindings["CheatCleanRules"] = bindings["CheatFarmSettings"] + 112
    bindings["CheatRegionFlags"] = bindings["CheatFarmSettings"] + 120
    bindings["CheatGangStrength"] = bindings["CheatFarmSettings"] + 124

    def link(origin):
        data = bytearray.fromhex(payload["code"])
        for offset, adjustment, symbol, addend in payload["relocations"]:
            target = origin + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into("<i", data, offset, target - origin - offset - 4 - adjustment)
        return data

    origin = image.add_code(link)
    for start, end, unwind in payload["runtime"]:
        image.add_runtime_function(origin + start, origin + end, unwind=bytes.fromhex(unwind))
    from ..cheat_persistence.feature import register
    register(image, origin + payload['procedures']['SaveLogisticsSettings'],
             origin + payload['procedures']['LoadLogisticsSettings'],
             origin + payload['procedures']['BindLogisticsSettings'])
    image.cheat_reset_slots = getattr(image, 'cheat_reset_slots', []) + [
        bindings['CheatCropProtection'], bindings['CheatForcedSprinkler'],
        bindings['CheatFarmSettings'], bindings['CheatFarmSettings'] + 16, bindings['CheatRegionFlags']]
    farm_hooks.install(image, {name: origin + payload["procedures"][name] for name in FARM_PROCEDURES},
                       bindings['CheatFarmSettings'])
    territory.install(image, origin, payload["procedures"], bindings["CheatGangStrength"])
    from ..sprinkler_auto_seed.water_override import bind_farm_water_override
    bind_farm_water_override(image, bindings['CheatFarmSettings'])
    install_cleaning(image, bindings["CheatRegionFlags"], origin + payload["procedures"]["CheatMaintainCleanFloor"],
                     origin + payload["procedures"]["CheatBlockWildTree"])
    hook = image.add_code(lambda base: sprinkler_clock(base, bindings["CheatForcedSprinkler"], bindings["CheatFarmSettings"],
                                                     origin+payload["procedures"]["CheatFarmDeviceCanRestart"]), unwind_from=SPRINKLER_CLOCK)
    image.patch(SPRINKLER_CLOCK, SPRINKLER_STOCK,
                b"\xf8" + relative(b"\x0f\x83", SPRINKLER_CLOCK + 1, hook))
    wither = image.add_code(lambda base: skip_wither(base, origin + payload["procedures"][WITHER_PROBE]),
                           unwind_from=WITHER_SITE)
    enter = b"\xf8" + relative(b"\x0f\x83", WITHER_SITE + 1, wither)
    image.patch(WITHER_SITE, WITHER_STOCK, enter.ljust(len(WITHER_STOCK), b"\x90"))
    if exports is not None:
        exports[PICKER] = origin + payload["procedures"][PICKER]
        exports[BATCH] = origin + payload["procedures"][BATCH]
        exports["CheatFarmDeviceRadius"] = origin + payload["procedures"]["CheatFarmDeviceRadius"]
        exports["CheatFarmDiagnostics"] = origin + payload["procedures"]["CheatFarmDiagnostics"]
    return origin + payload["procedures"][ENTRY], AVAILABLE


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export_object_cli

    export_object_cli(__doc__, HERE / "logistics.json", (
        ENTRY, WITHER_PROBE, PICKER, BATCH, "CheatFarmDiagnostics", *FARM_PROCEDURES, "CheatMaintainCleanFloor", "CheatBlockWildTree",
        "CheatTerritoryChallenger", "CheatTerritoryChallengerEnd", "CheatTerritoryStrength", "CheatTerritoryStrengthEnd", "CheatRecruitmentIncrement",
        "SaveLogisticsSettings", "LoadLogisticsSettings", "BindLogisticsSettings",
    ))
