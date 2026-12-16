"""Build the patch catalog from supported, separately supplied game files."""

from __future__ import annotations

import argparse
import base64
import hashlib
import json
from pathlib import Path

from features.auto_gatherer_capacity.feature import MULTIPLIERS as GATHERER_MULTIPLIERS
from patch_image import PatchImage, align


HERE = Path(__file__).resolve().parent
CATALOG_DIR = HERE / "catalog"
LEGACY_DIR = CATALOG_DIR / "legacy"
STAFF_MORALE = "staffDeathMoraleDecay"
TRUCK_CAPACITIES = ("truckCapacity8", "truckCapacity12", "truckCapacity16")
LONG_TRUCK_FLEET = "longTruckFleet"
MAP_OBJECT_PICKER = "mapObjectPicker"
CONSTRUCTION_MARKER_BUFFER_CLEANUP = "constructionMarkerBufferCleanup"
PLANT_AUTO_REPLANT = "plantAutoReplant"
PLANT_SEARCH_PROTECTION = "plantSearchProtection"
SPRINKLER_AUTO_FERTILIZE = "sprinklerAutoFertilize"
FERTILIZER_SHED_CAPACITY = "fertilizerShedCapacity2000"
FERTILIZER_BULK_PURCHASE = "fertilizerBulkPurchase"
FARM_AUTOMATION_INTERVAL = "farmAutomationInterval"
SPRINKLER_SEED_SOWING = "sprinklerSeedSowing"
FARM_AUTOMATION_PRIORITY = "farmAutomationPriority"
GATHERER_MODES = tuple(f"autoGathererCapacity{multiplier}" for multiplier in GATHERER_MULTIPLIERS)
BUILDS = {
    "steam": (
        "cc460fc435f2af4b1165f32cadde62b7943890ec8c9b2994e9f120830b2de1d9",
        "Windows Steam 10630057",
    ),
    "tyr": (
        "0558faef8a6fee27c0116ab11466e6c0733eeb6dad9fb10f96c7389c38e61c94",
        "Windows Steam 10630057 + Tyr 1.5.0 (staff morale enabled)",
    ),
    "tyr_core": (
        "18d53efe09301f0d9f37c2cdb77008d138365f2157a2dd43c0ddc9856510823f",
        "Windows Steam 10630057 + Tyr 1.5.0 Core",
    ),
}


def sha256(source: bytes) -> str:
    return hashlib.sha256(source).hexdigest()


def encode(value: bytes) -> str:
    return base64.b64encode(value).decode("ascii")


def edit(offset: int, before: bytes, after: bytes) -> dict[str, int | str]:
    return {"offset": offset, "before": encode(before), "after": encode(after)}


def header_edits(source: bytes, target: bytes, header_size: int) -> list[dict]:
    edits = []
    offset = 0
    while offset < header_size:
        if source[offset] == target[offset]:
            offset += 1
            continue
        start = offset
        while offset < header_size and source[offset] != target[offset]:
            offset += 1
        edits.append(edit(start, source[start:offset], target[start:offset]))
    return edits


def registered_features():
    from features.trees.feature import apply as remove_stumps
    from features.door_replacement.feature import apply as replace_with_door
    from features.wall_replacement.feature import apply as replace_with_wall
    from features.wall_replacement.feature import apply_dedup as deduplicate_wall_plans
    from features.construction_clearance.feature import apply as add_construction_clearance
    from features.balanced_pickups.feature import apply as balance_pickups
    from features.staff_morale_decay.feature import apply as decay_staff_morale
    from features.native_road_dispatch.console import apply as add_native_dispatch
    from features.reform_program_progress.feature import apply as retain_reform_progress
    from features.logic_bridge.feature import apply as optimize_logic_bridge
    from features.map_object_picker.feature import apply as pick_map_object
    from features.pinyin_search.feature import apply as search_by_pinyin
    from features.right_click_deselect.feature import apply as deselect_on_right_click

    def replace_doors(image):
        recover_old_door = replace_with_door(image)
        replace_with_wall(image, recovery=recover_old_door)

    def clear_construction_sites(image):
        callbacks = deduplicate_wall_plans(image)
        add_construction_clearance(image, wall_disposition=callbacks.disposition, wall_cost=callbacks.revise_cost)

    return {
        "removeTreeStumps": (remove_stumps,),
        "doubleClickDoorReplacement": (replace_doors,),
        "clearTreesForConstruction": (clear_construction_sites,),
        "balancedPickups": (balance_pickups,),
        "nativeRoadDispatch": (add_native_dispatch,),
        STAFF_MORALE: (decay_staff_morale,),
        "reformProgramProgress": (retain_reform_progress,),
        "logicBridgeSignalOptimization": (optimize_logic_bridge,),
        MAP_OBJECT_PICKER: (pick_map_object,),
        "pinyinSearch": (search_by_pinyin,),
        "rightClickDeselect": (deselect_on_right_click,),
    }


def native_enhancements():
    from features.autosave_text_padding.feature import apply as batch_save_padding
    from features.cheats import apply as add_cheats
    from features.gang_deployment_categories.feature import apply as add_gang_deployment
    from features.reform_teacher_scan.feature import apply as filter_reform_teachers
    from features.staff_hud.feature import apply as add_staff_overview

    return {
        "autosaveTextPaddingOptimization": batch_save_padding,
        "reformTeacherScanOptimization": filter_reform_teachers,
        "staffOverviewHud": add_staff_overview,
        "gangDeploymentCategories": add_gang_deployment,
        "cheatsPanel": add_cheats,
    }


def tyr_variants(source: bytes, signature: list[dict]) -> dict[str, bytes]:
    digest = sha256(source)
    if digest not in (BUILDS["tyr"][0], BUILDS["tyr_core"][0]):
        raise ValueError("Supply the supported Tyr 1.5.0 default build with or without its staff morale tweak")
    original = digest == BUILDS["tyr_core"][0]
    alternative = bytearray(source)
    for row in signature:
        before = bytes.fromhex(row["expect"] if original else row["replace"])
        after = bytes.fromhex(row["replace"] if original else row["expect"])
        offset = row["offset"]
        if len(before) != len(after) or source[offset:offset + len(before)] != before:
            raise ValueError(f"Tyr staff morale instruction mismatch at 0x{offset:X}")
        alternative[offset:offset + len(after)] = after
    if original:
        return {"tyr_core": source, "tyr": bytes(alternative)}
    return {"tyr_core": bytes(alternative), "tyr": source}


def add_feature_edits(image, by_feature, feature, apply):
    start = len(image.edits)
    apply(image)
    writes = image.edits[start:]
    if not writes:
        raise ValueError(f"No changes were registered for {feature} on {image.build}")
    by_feature[feature] = [edit(*write) for write in sorted(writes)]


def generate_build(build: str, source: bytes, features: dict, cleanup_construction_buffers: bool = False,
                   plant_features: bool = False, sprinkler_feature: bool = False,
                   fertilizer_capacity: bool = False, crop_logistics: bool = False,
                   enhancements: dict | None = None) -> dict:
    from features.truck_capacity.feature import prepare as prepare_truck_capacities
    from features.truck_body.feature import prepare as prepare_cargo_rendering
    from features.long_truck_fleet.fleet import apply as add_long_truck_fleet

    digest, name = BUILDS[build]
    if sha256(source) != digest:
        raise ValueError(f"The supplied {build} executable does not match {digest}")

    image = PatchImage(source, build)
    tyr_staff_morale_installed = build == "tyr"
    by_feature = {}
    dispatch = None
    picker_key_rva = None
    shed_capacity_rvas = None
    for feature, apply_steps in features.items():
        if tyr_staff_morale_installed and feature == STAFF_MORALE:
            continue
        start = len(image.edits)
        for apply in apply_steps:
            bindings = apply(image)
            if feature == "nativeRoadDispatch":
                dispatch = bindings
            elif feature == MAP_OBJECT_PICKER:
                picker_key_rva = bindings
        writes = image.edits[start:]
        if not writes:
            raise ValueError(f"No changes were registered for {feature} on {build}")
        by_feature[feature] = [edit(*write) for write in sorted(writes)]

    common_feature_end = len(image.edits)
    add_long_truck_fleet(image, dispatch)
    long_truck_edits = image.edits[common_feature_end:]
    if not long_truck_edits:
        raise ValueError(f"No long truck changes were registered on {build}")
    by_feature[LONG_TRUCK_FLEET] = [edit(*write) for write in sorted(long_truck_edits)]

    capacity_edits = prepare_truck_capacities(image)
    shared_rendering = prepare_cargo_rendering(image)
    for variant in TRUCK_CAPACITIES:
        capacity_edits[variant].extend(shared_rendering)
    standard, extended = (sorted(capacity_edits[variant]) for variant in ("truckCapacity12", "truckCapacity16"))
    if not standard or standard == extended or [row[:2] for row in standard] != [row[:2] for row in extended]:
        raise ValueError(f"Truck capacity alternatives do not share a distinct set of hook sites on {build}")
    fixed_edits = {}
    for variant, writes in capacity_edits.items():
        raw_edits = []
        for rva, before, after in sorted(writes):
            if len(before) != len(after):
                raise ValueError(f"Invalid truck capacity signature length at RVA 0x{rva:X}")
            raw_edits.append((image.raw_offset(rva, len(before)), before, after))
        fixed_edits[variant] = raw_edits
        by_feature[variant] = [edit(*write) for write in raw_edits]

    if cleanup_construction_buffers or plant_features:
        from features.construction_marker_buffers.feature import apply as cleanup_marker_buffers

        # Reserve the optional helper after existing thunks so their hook targets do not move.
        add_feature_edits(image, by_feature, CONSTRUCTION_MARKER_BUFFER_CLEANUP, cleanup_marker_buffers)

    replant_symbols = None
    if plant_features:
        from functools import partial
        from features.plant_replant.feature import apply as replant
        from features.plant_search_protection.feature import CATEGORY_RANGES, apply as protect_plants, apply_category

        def install_replant(image):
            nonlocal replant_symbols
            replant(image)
            if enhancements:
                from features.plant_replant.persistent import apply as retain_pending_replants

                replant_symbols = retain_pending_replants(image, sprinkler_seed=True)

        add_feature_edits(image, by_feature, PLANT_AUTO_REPLANT, install_replant)
        add_feature_edits(image, by_feature, PLANT_SEARCH_PROTECTION, protect_plants)
        for category in CATEGORY_RANGES:
            add_feature_edits(image, by_feature, category, partial(apply_category, feature=category))

    sprinkler_symbols = None
    if sprinkler_feature:
        from features.sprinkler_auto_fertilize.feature import apply as add_sprinkler_fertilizer

        def install_sprinkler(image):
            nonlocal sprinkler_symbols
            sprinkler_symbols = add_sprinkler_fertilizer(image, policy_kind=bool(enhancements))
            if crop_logistics and not enhancements:
                from features.fertilizer_sprinkler_priority.feature import apply as prioritize_sprinklers

                prioritize_sprinklers(image, sprinkler_symbols)

        add_feature_edits(image, by_feature, SPRINKLER_AUTO_FERTILIZE, install_sprinkler)

    seed_symbols = None
    if enhancements:
        from features.sprinkler_auto_seed.feature import apply as install_sprinkler_seeding
        from features.post_harvest_sprinkler.feature import apply as link_harvest_sprinkler

        def install_sprinkler_seed_and_followup(image):
            nonlocal seed_symbols
            seed_symbols = install_sprinkler_seeding(image, replant_symbols)
            link_harvest_sprinkler(image, replant_symbols, seed_symbols["SeedHarvestedPlot"],
                                    sprinkler_symbols["FertilizeTile"])
        add_feature_edits(image, by_feature, SPRINKLER_SEED_SOWING,
                          install_sprinkler_seed_and_followup)

    shed_tooltip = None
    if fertilizer_capacity:
        from features.fertilizer_shed_capacity.feature import apply as increase_fertilizer_capacity

        def install_fertilizer_capacity(image):
            nonlocal shed_capacity_rvas, shed_tooltip
            shed_capacity_rvas = increase_fertilizer_capacity(
                image, independent=bool(enhancements), custom=bool(enhancements))
            if enhancements:
                from features.fertilizer_shed_tooltip.feature import apply as summarize_fertilizer_stock

                shed_tooltip = summarize_fertilizer_stock(image, shed_capacity_rvas)

        add_feature_edits(image, by_feature, FERTILIZER_SHED_CAPACITY, install_fertilizer_capacity)

    shared_crop_edits = []
    common_policy_edits = []
    shed_checkout = {}
    purchase_persistence = None
    reset_sprinkler_reservations = None
    if crop_logistics:
        from features.agricultural_auto_purchase_policy.feature import apply as add_purchase_policy
        from features.farm_automation_priority.shed_work import apply as protect_shed_checkout
        from features.fertilizer_bulk_purchase.feature import (
            apply as add_fertilizer_purchase, attach_order_runtime, attach_policy_persistence)
        from features.fertilizer_shed_haul.feature import apply as stock_fertilizer_sheds
        from features.fertilizer_shed_stock.feature import bind_automation_units as bind_fertilizer_quota
        from features.shed_manual_reserve_menu.feature import apply as add_shed_reserve_menu

        start = len(image.edits)
        purchase = add_fertilizer_purchase(
            image, install_persistence=False, install_runtime=not enhancements,
            pending_seed_mask=replant_symbols["replant_pending_room_mask"] if replant_symbols else None,
            queued_seed_mask=replant_symbols["replant_queued_room_mask"] if replant_symbols else None)
        by_feature[FERTILIZER_BULK_PURCHASE] = [edit(*write) for write in sorted(image.edits[start:])]
        bind_fertilizer_quota(image, sprinkler_symbols["FindShedStock"], purchase["ShedAutomationUnits"])
        if seed_symbols:
            from features.sprinkler_auto_seed.feature import (
                bind_automation_units as bind_seed_quota,
                bind_manual_shed_policy,
            )

            bind_seed_quota(image, seed_symbols, purchase["ShedAutomationUnits"])
            bind_manual_shed_policy(image, seed_symbols, purchase["ShedManualPolicyActive"])
        start = len(image.edits)
        add_purchase_policy(image, purchase)
        add_shed_reserve_menu(image, purchase)
        if shed_tooltip:
            from features.fertilizer_shed_tooltip.feature import bind_reserve_summary

            bind_reserve_summary(image, shed_tooltip, purchase["ReadShedReserveSummary"])
        common_policy_edits = [edit(*write) for write in sorted(image.edits[start:])]
        reset_sprinkler_reservations = None
        if enhancements:
            from features.farm_automation_interval.feature import apply as set_automation_cadence
            from features.farm_automation_priority.gather import apply as prioritize_auto_gather
            from features.farm_automation_priority.harvest import apply as prioritize_auto_harvest
            from features.farm_automation_priority.watering import apply as prioritize_sprinkler_water
            from features.fertilizer_sprinkler_priority.feature import apply as prioritize_sprinklers
            from features.fertilizer_sprinkler_priority.feature import apply_dispatch_gate
            from features.sprinkler_auto_fertilize.feature import bind_reservation_helpers as bind_fertilizer_reservations
            from features.sprinkler_auto_seed.feature import bind_interval_reader, bind_reservation_helpers

            bind_interval_reader(image, replant_symbols, purchase["ReadFarmAutomationInterval"])
            add_feature_edits(image, by_feature, FARM_AUTOMATION_INTERVAL,
                              lambda image: set_automation_cadence(image, purchase["ReadFarmAutomationInterval"]))

            start = len(image.edits)
            sprinkler_schedule = prioritize_sprinklers(
                image, sprinkler_symbols, interval_reader=purchase["ReadFarmAutomationInterval"])
            by_feature[SPRINKLER_AUTO_FERTILIZE].extend(edit(*write) for write in sorted(image.edits[start:]))

            def install_automation_priority(image):
                nonlocal reset_sprinkler_reservations
                reader = purchase["ReadFarmAutomationInterval"]
                prioritize_sprinkler_water(image, reader)
                prioritize_auto_harvest(image, interval_reader=reader)
                prioritize_auto_gather(image, interval_reader=reader)
                reservation = apply_dispatch_gate(image, sprinkler_schedule, seed_symbols)
                bind_reservation_helpers(image, seed_symbols, reservation)
                bind_fertilizer_reservations(image, sprinkler_symbols,
                                             find_stock=seed_symbols["FindPriorityFertilizerStock"],
                                             finish_reservation=reservation["FinishSprinklerReservation"],
                                             can_use_idle_binding=seed_symbols["CanUseIdleShedBinding"])
                reset_sprinkler_reservations = reservation["ResetSprinklerReservations"]

            add_feature_edits(image, by_feature, FARM_AUTOMATION_PRIORITY, install_automation_priority)
        start = len(image.edits)
        purchase_persistence = purchase
        # Unified save hooks are installed after optional research exports exist.
        common_policy_edits.extend(edit(*write) for write in sorted(image.edits[start:]))
        start = len(image.edits)
        if enhancements:
            attach_order_runtime(image, purchase)
        stock_fertilizer_sheds(image, purchase)
        shed_checkout = protect_shed_checkout(image, purchase)
        shared_crop_edits = [edit(*write) for write in sorted(image.edits[start:])]
        if not shared_crop_edits:
            raise ValueError(f"No fertilizer hauling edits were registered on {build}")

    for feature, apply in (enhancements or {}).items():
        if feature == "cheatsPanel":
            optional = dict(sprinkler_symbols or {})
            if shed_capacity_rvas:
                from features.fertilizer_shed_capacity.feature import CAPACITY_SYMBOLS
                optional.update({CAPACITY_SYMBOLS[key]: rva for key, rva in shed_capacity_rvas.items()})
            if seed_symbols:
                optional['SeedSpendSite'] = seed_symbols['SeedSpendSite']
            if shed_checkout:
                optional['ShedCheckoutCompletionSite'] = shed_checkout['ShedCheckoutCompletionSite']
                optional['NativeShedCheckoutCompletion'] = purchase['CompleteShedCheckout']
            add_feature_edits(image, by_feature, feature, lambda target: apply(target, optional))
        else:
            add_feature_edits(image, by_feature, feature, apply)

    from features.cheat_persistence.feature import callbacks as cheat_world_callbacks
    research_persistence = cheat_world_callbacks(image)
    if purchase_persistence is not None or research_persistence:
        from features.fertilizer_bulk_purchase.feature import attach_policy_persistence
        # Cheats-only installations still use the same pair of world save hooks;
        # no agricultural runtime is required to persist cheat rules.
        entries = purchase_persistence or {'SaveOrderProperties': 0x7C9490, 'LoadOrderProperties': 0xED4F0}
        start = len(image.edits)
        attach_policy_persistence(image, entries, after_load=reset_sprinkler_reservations,
                                  research=research_persistence)
        writes = [edit(*write) for write in sorted(image.edits[start:])]
        if purchase_persistence is not None:
            common_policy_edits.extend(writes)
        else:
            by_feature['cheatsPanel'].extend(writes)

    if enhancements:
        from features.auto_gatherer_capacity.feature import prepare as prepare_gatherer_modes

        gatherer_modes = prepare_gatherer_modes(image)
        if set(gatherer_modes) != set(GATHERER_MODES):
            raise ValueError(f"Invalid auto-gatherer capacity choices on {build}")
        for name, writes in gatherer_modes.items():
            by_feature[name] = [edit(image.raw_offset(rva, len(before)), before, after)
                                for rva, before, after in sorted(writes)]
        for rva, before, after in gatherer_modes[GATHERER_MODES[0]]:
            image.patch(rva, before, after)

    output = image.finish()
    if picker_key_rva is None:
        raise ValueError(f"Missing map object picker key slot on {build}")
    picker_key_offset = align(len(source), image.file_alignment) + picker_key_rva - image.new_section_rva
    if output[picker_key_offset:picker_key_offset + 4] != b"\x04\x00\x00\x00":
        raise ValueError(f"Invalid default map object picker key on {build}")
    shed_capacity_offsets = {}
    if enhancements:
        defaults = {"fertilizer": 2000, "fruitSeeds": 200, "cropSeeds": 500}
        if set(shed_capacity_rvas or {}) != set(defaults):
            raise ValueError(f"Missing shed capacity settings on {build}")
        for name, default in defaults.items():
            offset = picker_key_offset + shed_capacity_rvas[name] - picker_key_rva
            if output[offset:offset + 4] != default.to_bytes(4, "little"):
                raise ValueError(f"Invalid default shed capacity for {name} on {build}")
            shed_capacity_offsets[name] = offset
    fixed_base = bytearray(output)
    for offset, before, _ in long_truck_edits:
        fixed_base[offset:offset + len(before)] = before
    fixed_hashes = {}
    for variant, edits in fixed_edits.items():
        fixed_output = bytearray(fixed_base)
        for offset, before, after in edits:
            if fixed_output[offset:offset + len(before)] != before:
                raise ValueError(f"{build}: fixed capacity signature or overlap at offset 0x{offset:X}")
            fixed_output[offset:offset + len(after)] = after
        fixed_hashes[variant] = sha256(fixed_output)

    # The shared section is inert until an enabled feature redirects native code to it.
    # Reserve one layout so the app can compose subsets without relocating thunks.
    common = header_edits(source, output, image.header_size)
    common.extend(common_policy_edits)
    if not enhancements:
        common.extend(shared_crop_edits)
    tail = output[len(source):]
    source_span = None
    if image.reused_source_span is not None:
        source_offset, output_offset, length = image.reused_source_span
        tail_offset = output_offset - len(source)
        tail = tail[:tail_offset] + tail[tail_offset + length:]
        source_span = {"sourceOffset": source_offset, "tailOffset": tail_offset, "length": length}
    return {
        "name": name,
        "sourceSha256": digest,
        "sourceLength": len(source),
        "allFeaturesSha256": fixed_hashes["truckCapacity12"],
        "truckCapacity8AllFeaturesSha256": fixed_hashes["truckCapacity8"],
        "truckCapacity16AllFeaturesSha256": fixed_hashes["truckCapacity16"],
        "longTruckFleetAllFeaturesSha256": sha256(output),
        "commonEdits": common,
        **({"conditionalCropEdits": shared_crop_edits} if enhancements else {}),
        "append": encode(tail),
        "appendFromSource": source_span,
        "features": by_feature,
        "mapObjectPickerKeyOffset": picker_key_offset,
        **({"shedCapacityOffsets": shed_capacity_offsets} if shed_capacity_offsets else {}),
        "tyrStaffMoraleInstalled": tyr_staff_morale_installed,
    }


def load_legacy_catalog(filename: str) -> dict:
    return json.loads((LEGACY_DIR / filename).read_text(encoding="utf-8"))


def main() -> None:
    from features.plant_search_protection.feature import CATEGORY_RANGES

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--steam", type=Path, required=True, help="Windows Steam 10630057 stock executable")
    parser.add_argument("--tyr", type=Path, required=True, help="Observed Tyr 1.5.0 default build, with or without its staff morale tweak")
    parser.add_argument("--legacy-output-hashes", type=Path, default=LEGACY_DIR / "legacy_output_hashes.json",
                        help="Existing output hashes and the prior feature selections they represent")
    parser.add_argument("--output", type=Path, default=CATALOG_DIR / "patches.json")
    args = parser.parse_args()
    features = registered_features()
    enhancements = native_enhancements()
    plant_features = [PLANT_AUTO_REPLANT, PLANT_SEARCH_PROTECTION, *CATEGORY_RANGES]
    feature_order = [*features, *TRUCK_CAPACITIES, LONG_TRUCK_FLEET, CONSTRUCTION_MARKER_BUFFER_CLEANUP,
                     *plant_features, SPRINKLER_AUTO_FERTILIZE, FERTILIZER_SHED_CAPACITY,
                     FERTILIZER_BULK_PURCHASE, FARM_AUTOMATION_INTERVAL, SPRINKLER_SEED_SOWING, FARM_AUTOMATION_PRIORITY,
                     *GATHERER_MODES, *enhancements]
    available = set(feature_order)
    legacy_outputs = json.loads(args.legacy_output_hashes.read_text(encoding="utf-8"))
    previous_catalogs = [
        load_legacy_catalog(name)
        for name in (
            "legacy_before_sprinkler_dispatch.json", "legacy_before_wall_billing.json",
            "legacy_before_wall_clearance.json", "legacy_pinyin_search_layout.json",
            "legacy_map_picker_focus_layout.json", "legacy_map_picker_material_layout.json",
            "legacy_map_picker_toolbar_layout.json", "legacy_map_picker_layout.json",
            "legacy_dispatch_save_layout.json", "legacy_dispatch_layout.json",
        )
    ]
    previous_layout = load_legacy_catalog("legacy_performance_layout.json")
    previous_farm_deliveries = load_legacy_catalog("legacy_before_direct_farm_purchase.json")
    previous_shed_checkout = load_legacy_catalog("legacy_before_manual_shed_checkout.json")
    previous_shed_slot_limits = load_legacy_catalog("legacy_before_shed_slot_fix.json")
    previous_cheats = load_legacy_catalog("legacy_before_cheats.json")
    previous_cheat_suite = load_legacy_catalog("legacy_before_cheat_suite.json")
    previous_cheat_categories = load_legacy_catalog("legacy_before_cheat_categories.json")
    previous_cheat_panel = load_legacy_catalog("legacy_before_cheat_panel_redesign.json")
    previous_cheat_forms = load_legacy_catalog("legacy_before_cheat_action_memory.json")
    previous_cheat_rules = load_legacy_catalog("legacy_before_cheat_rules.json")
    previous_cheat_controls = load_legacy_catalog("legacy_before_cheat_controls.json")
    previous_cheat_numeric_units = load_legacy_catalog("legacy_before_cheat_numeric_units.json")
    previous_cheat_font_layout = load_legacy_catalog("legacy_before_cheat_font_layout.json")
    previous_compact_cheat_catalog = load_legacy_catalog("legacy_before_compact_cheat_catalog.json")
    previous_cheat_improvements = load_legacy_catalog("legacy_before_cheat_improvements.json")
    previous_collector_reentry = load_legacy_catalog("legacy_before_collector_reentry.json")
    previous_shared_needs = load_legacy_catalog("legacy_before_shared_needs.json")
    previous_needs_columns_utilities = load_legacy_catalog("legacy_before_needs_columns_utilities.json")
    previous_qol_1622 = load_legacy_catalog("legacy_before_qol_1623.json")
    previous_qol_1620 = load_legacy_catalog("legacy_before_qol_1621.json")
    previous_qol_1619 = load_legacy_catalog("legacy_before_qol_1620.json")
    previous_systems = load_legacy_catalog("legacy_before_systems.json")
    previous_cheat_persistence = load_legacy_catalog("legacy_before_cheat_persistence.json")
    previous_needs_blank_guard = load_legacy_catalog("legacy_before_needs_blank_guard.json")
    previous_fertilizer_packing = load_legacy_catalog("legacy_before_dynamic_fertilizer_packing.json")
    previous_stock_consolidation = load_legacy_catalog("legacy_before_shed_stock_consolidation.json")
    previous_farm_capacity = load_legacy_catalog("legacy_before_configurable_shed_capacity.json")
    previous_harvest_sprinkler = load_legacy_catalog("legacy_before_post_harvest_sprinkler.json")
    previous_crop_queue = load_legacy_catalog("legacy_before_crop_queue_fix.json")
    previous_crop_stall = load_legacy_catalog("legacy_before_crop_stall_fix.json")
    previous_seed_frequency = load_legacy_catalog("legacy_before_seed_purchase_frequency.json")
    previous_automation_priority = load_legacy_catalog("legacy_before_mobile_harvester_layout.json")
    previous_seed_layouts = load_legacy_catalog("legacy_pre_sprinkler_seeds_layouts.json")
    previous_quality_first_sprinkler = load_legacy_catalog("legacy_quality_first_sprinkler_layout.json")
    previous_automation_policy = load_legacy_catalog("legacy_pre_automation_policy_layouts.json")
    previous_gang_sector_actions = load_legacy_catalog("legacy_gang_sector_actions_layout.json")
    previous_gang_brushes = load_legacy_catalog("legacy_gang_brush_layout.json")
    previous_threshold = load_legacy_catalog("legacy_fertilizer_threshold_layout.json")
    previous_fixed_frequency = load_legacy_catalog("legacy_fertilizer_fixed_frequency_layout.json")
    previous_fertilizer_policy = load_legacy_catalog("legacy_fertilizer_policy_slider_layout.json")
    previous_capacity = load_legacy_catalog("legacy_shared_fertilizer_capacity_layout.json")
    previous_purchase = load_legacy_catalog("legacy_truck_only_fertilizer_layout.json")
    previous_staff_layouts = [
        load_legacy_catalog(name)
        for name in ("legacy_gang_deployment_layout.json", "legacy_persistent_replant_layout.json",
                     "legacy_crop_followup_layout.json", "legacy_staff_status_layout.json",
                     "legacy_staff_worker_icon_layout.json", "legacy_staff_availability_layout.json",
                     "legacy_staff_activity_layout.json", "legacy_staff_overview_layout.json")
    ]
    previous_crop_logistics = [
        load_legacy_catalog(filename)
        for filename in ("legacy_fertilizer_order_reconcile_layout.json", "legacy_fertilizer_policy_dropdown_layout.json",
                         "legacy_fertilizer_unbound_layout.json", "legacy_fertilizer_haul_roles_layout.json",
                         "legacy_crop_logistics_layout.json")
    ]
    signature_path = HERE / "features/staff_morale_decay/tyr_signatures.json"
    signature = json.loads(signature_path.read_text(encoding="utf-8"))
    sources = {"steam": args.steam.read_bytes(), **tyr_variants(args.tyr.read_bytes(), signature)}
    builds = []
    for build in BUILDS:
        source = sources[build]
        record = generate_build(build, source, features)
        # A digest names an ordered selection of IDs in this catalog. Store indices
        # once per selected feature. Keep all fingerprints and the 144 MiB bound.
        record["legacyOutputIndices"] = {
            digest: [feature_order.index(id) for id in selection if id in available]
            for digest, selection in legacy_outputs.get(record["sourceSha256"], {}).items()
        }
        record["optionalLayout"] = generate_build(build, source, features, cleanup_construction_buffers=True)
        record["expandedLayout"] = generate_build(build, source, features, plant_features=True)
        # Keep exact earlier crop patch images when automatic fertilization is disabled.
        record["sprinklerLayout"] = generate_build(build, source, features, plant_features=True, sprinkler_feature=True)
        record["fertilizerShedLayout"] = generate_build(
            build, source, features, plant_features=True, sprinkler_feature=True, fertilizer_capacity=True)
        record["cropLogisticsLayout"] = generate_build(build, source, features, plant_features=True,
            sprinkler_feature=True, fertilizer_capacity=True, crop_logistics=True)
        record["nativeEnhancementLayout"] = generate_build(build, source, features, plant_features=True,
            sprinkler_feature=True, fertilizer_capacity=True, crop_logistics=True, enhancements=enhancements)
        source_hash = record["sourceSha256"]
        record["previousNativeEnhancementLayouts"] = [
            previous_qol_1622[source_hash],
            previous_qol_1620[source_hash],
            previous_qol_1619[source_hash],
            previous_systems[source_hash],
            previous_cheat_persistence[source_hash],
            previous_needs_blank_guard[source_hash],
            previous_needs_columns_utilities[source_hash],
            previous_shared_needs[source_hash],
            previous_collector_reentry[source_hash],
            previous_cheat_improvements[source_hash],
            previous_compact_cheat_catalog[source_hash],
            previous_cheat_font_layout[source_hash],
            previous_cheat_numeric_units[source_hash],
            previous_cheat_controls[source_hash],
            previous_cheat_rules[source_hash],
            previous_cheat_forms[source_hash],
            previous_cheat_panel[source_hash],
            previous_cheat_categories[source_hash],
            previous_cheat_suite[source_hash],
            previous_cheats[source_hash],
            previous_shed_slot_limits[source_hash]["nativeEnhancementLayout"],
            previous_shed_checkout[source_hash]["nativeEnhancementLayout"],
            previous_farm_deliveries[source_hash]["nativeEnhancementLayout"],
            previous_fertilizer_packing[source_hash]["nativeEnhancementLayout"],
            previous_stock_consolidation[source_hash]["nativeEnhancementLayout"],
            previous_farm_capacity[source_hash]["nativeEnhancementLayout"],
            previous_harvest_sprinkler[source_hash]["nativeEnhancementLayout"],
            previous_crop_queue[source_hash]["nativeEnhancementLayout"],
            previous_crop_stall[source_hash]["nativeEnhancementLayout"],
            previous_seed_frequency[source_hash]["nativeEnhancementLayout"],
            previous_automation_priority[source_hash],
            previous_seed_layouts[source_hash]["nativeEnhancementLayout"],
            previous_quality_first_sprinkler[source_hash],
            previous_automation_policy[source_hash]["nativeEnhancementLayout"],
            previous_gang_sector_actions[source_hash],
            previous_gang_brushes[source_hash],
            previous_threshold[source_hash]["nativeEnhancementLayout"],
            previous_fixed_frequency[source_hash]["nativeEnhancementLayout"],
            previous_capacity[source_hash],
            previous_fertilizer_policy[source_hash]["nativeEnhancementLayout"],
            *(layout[source_hash] for layout in previous_staff_layouts),
        ]
        record["previousCropLogisticsLayouts"] = [
            previous_shed_slot_limits[source_hash]["cropLogisticsLayout"],
            previous_shed_checkout[source_hash]["cropLogisticsLayout"],
            previous_farm_deliveries[source_hash]["cropLogisticsLayout"],
            previous_fertilizer_packing[source_hash]["cropLogisticsLayout"],
            previous_stock_consolidation[source_hash]["cropLogisticsLayout"],
            previous_farm_capacity[source_hash]["cropLogisticsLayout"],
            previous_crop_queue[source_hash]["cropLogisticsLayout"],
            previous_crop_stall[source_hash]["cropLogisticsLayout"],
            previous_seed_frequency[source_hash]["cropLogisticsLayout"],
            previous_seed_layouts[source_hash]["cropLogisticsLayout"],
            previous_automation_policy[source_hash]["cropLogisticsLayout"],
            previous_threshold[source_hash]["cropLogisticsLayout"],
            previous_fixed_frequency[source_hash]["cropLogisticsLayout"],
            previous_purchase[source_hash],
            previous_fertilizer_policy[source_hash]["cropLogisticsLayout"],
            *(layout[source_hash] for layout in previous_crop_logistics),
        ]
        builds.append(record)

    catalog = {
        "schema": 1,
        "featureOrder": feature_order,
        "optionalFeature": CONSTRUCTION_MARKER_BUFFER_CLEANUP,
        "expandedLayoutFeatures": plant_features,
        "nativeEnhancementFeatures": [*enhancements, FARM_AUTOMATION_INTERVAL, SPRINKLER_SEED_SOWING,
                                      FARM_AUTOMATION_PRIORITY, *GATHERER_MODES],
        "nativeEnhancementTriggers": [PLANT_AUTO_REPLANT, SPRINKLER_AUTO_FERTILIZE, FERTILIZER_SHED_CAPACITY],
        "tyrStaffMoraleSignatures": [
            {"offset": row["offset"], "variants": [encode(bytes.fromhex(value)) for value in (row["replace"], *row["superseded"])]}
            for row in signature
        ],
        "builds": builds,
        "previousCatalogs": previous_catalogs,
        "previousCatalog": previous_layout,
    }
    # Several releases can share one byte-identical layout. The installer
    # probes layouts in order, so keep the first instance and every distinct one.
    for build in builds:
        for key in ("previousNativeEnhancementLayouts", "previousCropLogisticsLayouts"):
            distinct = []
            for layout in build[key]:
                if layout not in distinct:
                    distinct.append(layout)
            build[key] = distinct
    payload = json.dumps(catalog, separators=(",", ":")) + "\n"
    if len(payload) > 144 * 1024 * 1024:
        raise ValueError("Catalog exceeds the bounded application decoder")
    args.output.write_bytes(payload.encode("ascii"))


if __name__ == "__main__":
    main()
