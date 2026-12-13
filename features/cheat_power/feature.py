"""Link cheats to the native electricity simulation and export transaction."""

import json
from pathlib import Path
import struct

from features.cheat_panel.services import link_payload


HERE = Path(__file__).resolve().parent
AVAILABLE = tuple(range(31, 44)) + tuple(range(138, 144))
EXPORTS = (
    'SavePowerSettings', 'LoadPowerSettings', 'BindPowerSettings',
    'CheatUpkeepModels', 'CheatSupplySource', 'CheatTransformerSnapshot', 'CheatPowerActive', 'CheatPowerRule', 'PowerRegular', 'PowerBackupUpdate', 'PowerRenewable', 'PowerDemandUpdate', 'PowerDemandCheck',
    'PowerBatteryUpdate', 'PowerTransformerOutput', 'PowerGridRebuild', 'PowerFinishGrid',
    'PowerCollisionFirst', 'PowerCollisionSecond', 'PowerStationOverload', 'PowerCanDraw', 'PowerDeviceUpkeep',
)
STOCK = {
    'InsertSaveProperty': 0x1610E0, 'FindSaveProperty': 0x161040,
    'Game': 0xD57900,
    'BatteryVtable': 0xAF0218,
    'TransformerVtable': 0xB0F450,
    'PowerAllocate': 0x8252E0, 'PowerFree': 0x8252F0,
    'PowerWaitForUpdate': 0x185390,
    'PowerResolveObject': 0x7BADC0,
    'NativeRequiresElectricity': 0x7DD670,
    'StockPowerFootprint': 0x7DA610,
    'StockPowerSourceUpdate': 0x697450,
    'StockRenewablePower': 0x697860,
    'StockPowerWeatherBonus': 0x765BC0,
    'StockBatteryUpdate': 0x52DFB0,
    'StockDemandUpdate': 0x6A3CC0,
    'StockDemandCheck': 0x6A3EB0,
    'StockPowerGridRebuild': 0x6A3390,
    'StockDeviceUpkeep': 0x59EB80,
    'PowerObjectDefinitions': 0xDECCA0,
    'PowerObjectDefinitionCount': 0xE085CC,
}


def relative(opcode, origin, target):
    return opcode + struct.pack('<i', target - origin - len(opcode) - 4)


def detour(image, site, stock, build):
    stock = bytes.fromhex(stock)

    def code(origin):
        return build(origin, site + len(stock))

    gate = image.add_code(code, unwind_from=site)
    transfer = b'\xf8' + relative(b'\x0f\x83', site + 1, gate)
    image.patch(site, stock, transfer.ljust(len(stock), b'\x90'))


def replace_call(image, site, stock, target):
    image.patch(site, relative(b'\xe8', site, stock), relative(b'\xe8', site, target))


def jump(origin, body, resume):
    return body + relative(b'\xe9', origin + len(body), resume)


def load_case(origin, state, enabled, disabled, resume, *, offset=8):
    # The 8-byte owner field is reset by the normal world constructor.
    compare = relative(b'\x48\x83\x3d', origin + 1, state + offset) + b'\x00'
    yes = origin + len(compare) + 6
    active = jump(yes, enabled(yes), resume)
    no = yes + len(active)
    return compare + relative(b'\x0f\x84', origin + len(compare), no) + active + jump(no, disabled(no), resume)


def capacitor_gate(image, site, state, value, offset):
    stock = f'83 87 64 02 00 00 {value:02x}'

    def enabled(address):
        return relative(b'\x8b\x05', address, state + offset) + bytes.fromhex('01 87 64 02 00 00')

    detour(image, site, stock, lambda origin, resume: load_case(
        origin, state, enabled, lambda _: bytes.fromhex(stock), resume))


def float_multiply(image, site, stock, prefix, state, offset, stock_float):
    detour(image, site, stock, lambda origin, resume: load_case(
        origin, state, lambda address: relative(prefix, address, state + offset),
        lambda address: relative(prefix, address, stock_float), resume))


def scale_value(image, site, stock, multiply, state, field, *, before=False):
    original = bytes.fromhex(stock)
    prefix = bytes.fromhex(multiply)

    def enabled(address):
        if before:
            return relative(prefix, address, state + field) + original
        return original + relative(prefix, address + len(original), state + field)

    detour(image, site, stock, lambda origin, resume: load_case(
        origin, state, enabled, lambda _: original, resume))


def battery_export_capacity(image, state):
    for site, prefix, stock in (
        (0x62B759, b'\xf3\x0f\x10\x25', 'f3 0f 10 25 2f 06 4f 00'),
        (0x62B97D, b'\xf3\x0f\x10\x1d', 'f3 0f 10 1d 0b 04 4f 00'),
    ):
        detour(image, site, stock, lambda origin, resume: load_case(
            origin, state, lambda address: relative(prefix, address, state + 40),
            lambda address: relative(prefix, address, 0xB1BD90), resume))

    def remainder(origin, resume):
        # Keep the original rounding with stock capacity. With a modified capacity,
        # restore the exact unsold portion using the same conversion as the debit.
        condition = bytes.fromhex('66 0f 7e d8 3d 00 00 c8 42')
        adjusted = bytes.fromhex('f3 0f 5c f1 f3 0f 5e f3 f3 41 0f 11 b1 68 02 00 00 0f 28 f1')
        # A changed sale budget also uses the exact remaining charge at stock capacity.
        owner_at = origin + len(condition) + 6
        owner = relative(b'\x48\x83\x3d', owner_at + 1, state + 8) + b'\x00'
        factor_at = owner_at + len(owner) + 6
        factor = relative(b'\x81\x3d', factor_at + 4, state + 52) + struct.pack('<f', 1.0)
        exact_at = factor_at + len(factor) + 6
        stock_at = exact_at + len(adjusted) + 5
        return (condition + relative(b'\x0f\x85', origin + len(condition), exact_at) +
                owner + relative(b'\x0f\x84', owner_at + len(owner), stock_at) +
                factor + relative(b'\x0f\x84', factor_at + len(factor), stock_at) +
                jump(exact_at, adjusted, resume) + jump(stock_at, bytes.fromhex(stock), resume))

    stock = ('f3 0f 5c f1 b8 1f 85 eb 51 f3 0f 2c ce f7 e9 c1 fa 05 8b c2 c1 e8 1f 03 d0 '
             '66 0f 6e c2 0f 5b c0 0f 28 f1 f3 41 0f 11 81 68 02 00 00')
    detour(image, 0x62BAD8, stock, remainder)


def skip_overload(image, site, stock, state):
    def gate(origin, resume):
        owner = relative(b'\x48\x83\x3d', origin + 1, state + 8) + b'\x00'
        check = origin + len(owner) + 6
        enabled = relative(b'\x83\x3d', check + 1, state + 32) + b'\x00'
        stock_path = check + len(enabled) + 6
        return (owner + relative(b'\x0f\x84', origin + len(owner), stock_path) + enabled +
                relative(b'\x0f\x85', check + len(enabled), resume) + jump(stock_path, bytes.fromhex(stock), resume))

    detour(image, site, stock, gate)


def export_price_gate(image, site, stock, calculation, multiply, convert, state):
    calculation, multiply, convert = (bytes.fromhex(item) for item in (calculation, multiply, convert))

    def gate(origin, resume):
        compare_start = origin + len(calculation)
        compare = relative(b'\x48\x83\x3d', compare_start + 1, state + 8) + b'\x00'
        factor_address = compare_start + len(compare) + 6
        factor = relative(multiply, factor_address, state + 28)
        convert_address = factor_address + len(factor)
        opcode = relative(b'\x0f\x84', compare_start + len(compare), convert_address)
        return calculation + compare + opcode + factor + jump(convert_address, convert, resume)

    detour(image, site, stock, gate)


def demands_on_running_supply(image, target):
    site = 0x6A4027
    stock = '80 be 3a 02 00 00 00 74 18 66 0f 6e 80 64 02 00 00 0f 5b c0 0f 2f 80 60 02 00 00 72 04'

    def gate(origin, _):
        # The stock detached-generator branch still jumps to 0x6A4044.
        before = bytes.fromhex('48 8b c8 48 8b d6 0f 28 d6')
        return jump(origin, before + relative(b'\xe8', origin + len(before), target), 0x6A406D)

    detour(image, site, stock, gate)


def call_at_site(image, site, stock, before, entry, after=''):
    before, after = bytes.fromhex(before), bytes.fromhex(after)

    def gate(origin, resume):
        body = before + relative(b'\xe8', origin + len(before), entry) + after
        return jump(origin, body, resume)

    detour(image, site, stock, gate)


def preserve_wire_threshold(image, site, stock, object_base):
    original = bytes.fromhex('f3 0f 10 86') + struct.pack('<I', object_base)

    def build(origin, resume):
        compare = relative(b'\x0f\x2f\x05', origin + len(original), 0xB1B544)
        return jump(origin, original + compare, resume)

    detour(image, site, stock, build)


def prepare(image, exports=None):
    state = image.add_zeroed_state(56)
    payload = json.loads((HERE / 'power.json').read_text(encoding='utf-8'))
    linked = link_payload(image, payload, STOCK | {'PowerRules': state})
    from ..cheat_persistence.feature import register
    register(image, linked['SavePowerSettings'], linked['LoadPowerSettings'], bind=linked['BindPowerSettings'])
    image.cheat_reset_slots = getattr(image, 'cheat_reset_slots', []) + [state + 8]
    for site, native, hook in (
        (0x6975A3, 'StockRenewablePower', 'PowerRenewable'),
        (0x7E23E0, 'StockPowerSourceUpdate', 'PowerBackupUpdate'),
        (0x52E4EE, 'StockDemandUpdate', 'PowerDemandUpdate'),
        (0x52E53C, 'StockDemandCheck', 'PowerDemandCheck'),
        (0x48E009, 'StockBatteryUpdate', 'PowerBatteryUpdate'),
        (0x6A060B, 'StockPowerGridRebuild', 'PowerGridRebuild'),
        (0x59F5A4, 'StockDeviceUpkeep', 'PowerDeviceUpkeep'),
    ):
        replace_call(image, site, STOCK[native], linked[hook])

    def regular(origin, resume):
        before = bytes.fromhex('48 8b cf ba 32 00 00 00')
        call = relative(b'\xe8', origin + len(before), linked['PowerRegular'])
        return jump(origin, before + call + bytes.fromhex('89 87 64 02 00 00'), resume)

    detour(image, 0x69749B, 'c7 87 64 02 00 00 32 00 00 00', regular)
    capacitor_gate(image, 0x697559, state, 50, 16)
    capacitor_gate(image, 0x697572, state, 100, 20)
    float_multiply(image, 0x743389, 'f3 0f 59 0d 8f 7d 3d 00', b'\xf3\x0f\x59\x0d', state, 24, 0xB1B120)
    float_multiply(image, 0x743597, 'f3 44 0f 59 0d 80 7b 3d 00', b'\xf3\x44\x0f\x59\x0d', state, 44, 0xB1B120)
    # Both demand paths have already rejected zero input. Scale here to keep the
    # original object, cable and generator checks even for a 100% discount.
    scale_value(image, 0x6A3D38, '41 80 ba 40 02 00 00 00', 'f3 0f 59 35', state, 48, before=True)
    scale_value(image, 0x6A3F31, '80 be 40 02 00 00 00', 'f3 0f 59 35', state, 48, before=True)
    # Raise the budget before both the quote and the real inventory draw.
    scale_value(image, 0x62B76C, '0f 5b c0 ba 02 00 00 00', 'f3 0f 59 05', state, 52)
    scale_value(image, 0x62B969, '66 0f 6e c8 0f 5b c9', 'f3 0f 59 0d', state, 52)
    battery_export_capacity(image, state)
    call_at_site(image, 0x6977F9, '48 8b 07 ba 01 00 00 00 48 8b cf ff 90 38 01 00 00',
                 '48 8b cf ba 01 00 00 00', linked['PowerStationOverload'])
    skip_overload(image, 0x7434CA, '49 8b 07 ba 01 00 00 00 49 8b cf ff 90 38 01 00 00', state)
    demands_on_running_supply(image, linked['PowerCanDraw'])
    call_at_site(image, 0x69A1EC, '48 8b 01 ff 90 38 01 00 00', '4c 8b c3 4d 8b cc', linked['PowerCollisionFirst'])
    call_at_site(image, 0x69A2DC, '48 8b 01 ba 02 00 00 00 ff 90 38 01 00 00',
                 'ba 02 00 00 00 4c 8b c3 4d 8b cf', linked['PowerCollisionSecond'])
    call_at_site(image, 0x6A067D, '33 ed 8b cd 0f 57 f6', '48 8b cf', linked['PowerFinishGrid'], '33 ed 8b cd 0f 57 f6')
    preserve_wire_threshold(image, 0x6A3E61, '0f 2f 35 dc 76 47 00', 0x204)
    preserve_wire_threshold(image, 0x6A4017, '0f 2f 35 26 75 47 00', 0x23C)
    export_price_gate(image, 0x62B8B6, 'f3 0f 59 ca f3 0f 2c c1', 'f3 0f 59 ca', 'f3 0f 59 0d', 'f3 0f 2c c1', state)
    export_price_gate(image, 0x62BBA2, '0f 28 c6 f3 0f 59 c1 f3 0f 2c d0',
                      '0f 28 c6 f3 0f 59 c1', 'f3 0f 59 05', 'f3 0f 2c d0', state)

    def transformer(origin, resume):
        before = bytes.fromhex('49 8b cf')
        return jump(origin, before + relative(b'\xe8', origin + len(before), linked['PowerTransformerOutput']), resume)

    detour(image, 0x7433B7, '41 8b 8f 64 02 00 00 85 c9 0f 9f c0 41 88 87 3a 02 00 00 41 88 87 39 02 00 00 '
                           '66 0f 6e c1 0f 5b c0 f3 41 0f 11 87 0c 03 00 00 ba 88 13 00 00 3b ca 0f 4f ca '
                           '41 89 8f 64 02 00 00', transformer)

    def world_init(origin, resume):
        clear = relative(b'\x48\xc7\x05', origin + 4, state + 8) + b'\0' * 4
        return jump(origin, clear + bytes.fromhex('c6 87 11 46 00 00 01'), resume)

    detour(image, 0x7B9894, 'c6 87 11 46 00 00 01', world_init)
    if exports is not None:
        exports.update(linked)
    return linked['CheatPowerRule']


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export_object_cli

    export_object_cli(__doc__, HERE / "power.json", EXPORTS)
