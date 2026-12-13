"""Link the construction, facility, land, and research controls."""

import argparse
import json
from pathlib import Path
import shutil
import struct
import subprocess


HERE = Path(__file__).resolve().parent
AVAILABLE = frozenset(range(1, 8))
SYMBOLS = {
    'Game': 0xD57900,
    'GameEntitlements': 0xDA5C10,
    'ObjectDefinitions': 0xDECCA0,
    'ObjectDefinitionCount': 0xE085CC,
    'TileMaterialDefinitions': 0xDECC90,
    'TileMaterialCount': 0xDECCEC,
    'CancelWorkerRoute': 0x541BE0,
    'NativeNoWorkTarget': 0xE08C40,
    'IsConstructedWall': 0x60A800,
    'MaterialLedgerKey': 0x101F80,
    'ReleaseLedgerText': 0x0ED860,
    'BookConstructionAmount': 0x5A0410,
    'ResearchTable': 0xDF8F60,
    'ResearchCount': 0xDF8F6C,
    'WaitForPrisonUpdate': 0x185390,
    'IsObjectMenuItem': 0x22E530,
    'IsDoorMenuItem': 0x22E4A0,
    'IsUtilityBuildItem': 0x1F4E70,
    'UpdateWorkIndex': 0x7A8160,
    'NativeRequiredMaterial': 0x79ECD0,
    'CompleteWork': 0x799AD0,
    'CanRepair': 0x7DE580,
    'FindObjectJob': 0x795210,
    'AddRepairJob': 0x79D910,
    'AdvanceResearch': 0x6ED4A0,
    'ResearchHasContent': 0x1C6B50,
    'ResearchCompleteChain': 0x6EDE10,
    'InsertSaveProperty': 0x1610E0,
    'FindSaveProperty': 0x161040,
    'CopyConstructionPlan': 0x4EB560,
    'ResizeLand': 0x18DCA0,
    'CheatNativeFootprint': 0x7DA610,
}

EXPORTS = ('CheatConstruction', 'CopyCheatConstructionPlan', 'CheatBatchConstruction', 'CheatResearchName', 'SaveResearchSettings', 'LoadResearchSettings', 'CheatResearchPrerequisite',
           'CheatRequiredMaterial','CheatReportedMaterial','CheatRemoteConstruction','CheatRefundDemolishedWall')
PLAN_COPY_SITE = 0x4CA666
WORLD_INITIALIZE = 0x7B9875
WORLD_INITIALIZE_STOCK = bytes.fromhex('C7 87 F0 45 00 00 01 01 01 01')
ROOM_SIZE_CHECKS = (0x1EBCAC, 0x221C07, 0x6F2A5C)
ROOM_SIZE_STOCK = bytes.fromhex('80 B8 75 2F 00 00 00')
POWER_WARNING_SITE = 0x6A28A1
POWER_WARNING_STOCK = bytes.fromhex('84 C9 0F 85 C1 04 00 00')

# The cache/pipeline checks below all compare the world setting, not an individual
# device. Use exactly the stock "utility disabled" comparison while the setting
# is enabled, leaving the save schema, stored settings, and utility overlay intact.
UTILITY_CHECKS = {
    0x48E0BF: '80 BA F0 45 00 00 00', 0x677D80: '80 BB F0 45 00 00 00',
    0x67A0E4: '80 BB F0 45 00 00 00', 0x697BFF: '80 B8 F0 45 00 00 00',
    0x6A053F: '80 BA F0 45 00 00 00', 0x6A178D: '80 BA F0 45 00 00 00',
    0x6A3CE6: '80 B9 F0 45 00 00 00', 0x6A3ED6: '80 B9 F0 45 00 00 00',
    0x6A421E: '80 BE F0 45 00 00 00', 0x6A4397: '41 80 B9 F0 45 00 00 00',
    0x454F80: '80 B9 F1 45 00 00 00', 0x59A432: '41 80 B9 F1 45 00 00 00',
    0x5E95F6: '38 99 F1 45 00 00 75 04', 0x5E963F: '80 B9 F1 45 00 00 00',
    0x5E9C48: '41 80 BA F1 45 00 00 00', 0x5E9CA4: '80 B9 F1 45 00 00 00',
    0x5F0877: '44 38 B2 F1 45 00 00', 0x5F0B4B: '41 38 B9 F1 45 00 00',
    0x628D2D: '41 38 B9 F1 45 00 00', 0x712789: '41 80 B9 F1 45 00 00 00',
    0x7210C3: '41 80 B9 F1 45 00 00 00', 0x7216E1: '41 80 B9 F1 45 00 00 00',
    0x721743: '41 80 B9 F1 45 00 00 00', 0x721E0F: '80 B8 F1 45 00 00 00',
    0x721E6A: '80 B8 F1 45 00 00 00', 0x7250F9: '80 B8 F1 45 00 00 00',
    0x7686D4: '41 80 B9 F1 45 00 00 00', 0x76B62A: '41 80 B9 F1 45 00 00 00',
    0x76B69A: '41 80 B9 F1 45 00 00 00', 0x7746F8: '80 B9 F1 45 00 00 00',
    0x7BB192: '80 B9 F1 45 00 00 00', 0x7D9A84: '41 80 B9 F1 45 00 00 00',
}

# At these points all the ordinary placement checks have already run. A free
# quote proceeds through the original successful affordability continuation.
BUDGET_CHECKS = {
    0x4BFDA4: (0x4BFDD0, 14, '80 BA 16 46 00 00 00'),
    0x4C0986: (0x4C09B4, 13, '80 BA 16 46 00 00 00'),
    0x4C2022: (0x4C204C, 7, '80 BA 16 46 00 00 00'),
    0x4C6D53: (0x4C6D7E, 13, '80 BA 16 46 00 00 00'),
    0x4C8F95: (0x4C8FBF, 6, '80 BF 16 46 00 00 00'),
    0x4C965A: (0x4C9688, 15, '80 BA 16 46 00 00 00'),
}


def relative(opcode, origin, target):
    return opcode + struct.pack('<i', target - origin - len(opcode) - 4)


def scope_register(stock):
    has_prefix = 0x40 <= stock[0] <= 0x4f
    prefix = stock[0] if has_prefix else 0
    modrm = stock[2 if has_prefix else 1]
    return (8 if prefix & 1 else 0) | (modrm & 7)


def scoped_gate(origin, site, stock, state, toggle, altered, split_branch=False, world_offset=0, mask=None):
    native_world = scope_register(stock)
    compare = bytes((0x4c if native_world & 8 else 0x48, 0x39, 0x05 | ((native_world & 7) << 3)))
    code = bytearray(relative(compare, origin, state + world_offset))
    code.extend(b'\x75\0')
    wrong_world = len(code) - 1
    if mask is None:
        code.extend(relative(b'\x80\x3d', origin + len(code) + 1, state + toggle) + b'\0\x74\0')
    else:
        code.extend(relative(b'\xf6\x05', origin + len(code) + 1, state + toggle) + bytes((mask, 0x74, 0)))
    disabled = len(code) - 1
    code.extend(altered(origin + len(code)))
    for branch in (wrong_world, disabled):
        code[branch] = len(code) - branch - 1
    code.extend(stock[:-2] if split_branch else stock)
    code.extend(continue_utility(origin + len(code), site, stock, split_branch))
    return code


def continue_utility(origin, site, stock, split_branch):
    next_address = site + len(stock)
    code = relative(b'\x0f\x85', origin, next_address + 4) if split_branch else b''
    return code + relative(b'\xe9', origin + len(code), next_address)


def bypass_utility(origin, site, stock, state, split_branch):
    operand = stock[1:] if 0x40 <= stock[0] <= 0x4f else stock
    if operand[0] == 0x80:
        compare = relative(b'\x80\x3d', origin + 1, state + 15) + b'\0'
    else:
        register = operand[1] & 0x38
        # Preserve REX.R for an extended byte register and retain REX semantics
        # needed to select DIL instead of BH, dropping the original base extension.
        prefix = bytes((stock[0] & 0x44,)) if len(operand) < len(stock) else b''
        compare = relative(prefix + bytes((0x38, 5 | register)), origin, state + 15)
    return compare + continue_utility(origin + len(compare), site, stock, split_branch)


def affordable_construction(origin, stock, plan_register, success, resume):
    code = bytearray()

    def compare_plan(offset, value):
        if plan_register & 8:
            code.append(0x41)
        code.extend(bytes((0x81, 0xb8 | (plan_register & 7))))
        code.extend(struct.pack('<II', offset, value))

    for command in (3, 11, 18, 25):
        compare_plan(0, command)
        code.extend(relative(b'\x0f\x84', origin + len(code), success))
    compare_plan(0, 5)
    code.extend(b'\x75\0')
    not_construction = len(code) - 1
    reject = []
    for low, high in ((0x174, 0x180), (0x19e, 0x1a2), (0x1aa, 0x1aa)):
        compare_plan(4, low)
        code.extend(b'\x72\0')
        below = len(code) - 1
        compare_plan(4, high)
        code.extend(b'\x76\0')
        reject.append(len(code) - 1)
        code[below] = len(code) - below - 1
    code.extend(relative(b'\xe9', origin + len(code), success))
    for branch in (not_construction, *reject):
        code[branch] = len(code) - branch - 1
    code.extend(stock)
    code.extend(relative(b'\xe9', origin + len(code), resume))
    return code


def insert_gate(image, site, stock, make_code):
    redirect = image.add_code(make_code, unwind_from=site)
    # Signal that the branch preserves the existing stack to the Windows unwinder.
    jump = b'\xf8' + relative(b'\x0f\x83', site + 1, redirect)
    image.patch(site, stock, jump + b'\x90' * (len(stock) - len(jump)))


def power_warning_gate(origin, state, *, game=SYMBOLS['Game'],
                       powered=0x6A2D6A, unpowered=0x6A28A9, next_tile=0x6A3267):
    """Omit only ordinary connection warnings made obsolete by this world's bit.

    R14 is the native electrical grid (world+0xB38), RAX its current cell.
    The existing outgoing argument home at RSP+8 is unused at this point.
    Preserve every register and the native grid, including circuit-fault byte8.
    Electrical-overlay mode7 always takes the complete original render path.
    """
    code = bytearray.fromhex('48 89 44 24 08 49 8D 86 C8 F4 FF FF')
    code.extend(relative(b'\x48\x39\x05', origin + len(code), state))
    original = []
    def fallthrough(opcode):
        code.extend(opcode + b'\0')
        original.append(len(code)-1)
    fallthrough(b'\x75')
    code.extend(relative(b'\xf6\x05', origin + len(code) + 1, state + 9) + b'\x01')
    fallthrough(b'\x74')
    code.extend(relative(b'\x48\x8b\x05', origin + len(code), game))
    code.extend(bytes.fromhex('83 B8 D8 0C 00 00 07'))
    fallthrough(b'\x74')
    code.extend(bytes.fromhex('48 8B 44 24 08 80 78 08 00'))
    fallthrough(b'\x75')
    code.extend(relative(b'\xe9', origin + len(code), next_tile))
    for offset in original:
        code[offset] = len(code) - offset - 1
    code.extend(bytes.fromhex('48 8B 44 24 08 84 C9'))
    code.extend(relative(b'\x0f\x85', origin + len(code), powered))
    code.extend(relative(b'\xe9', origin + len(code), unpowered))
    return code


def initialize_world(origin, state):
    code = bytearray()
    for offset in (0, 8, 16):
        code.extend(relative(b'\x48\xc7\x05', origin + len(code) + 4, state + offset) + b'\0' * 4)
    code.extend(WORLD_INITIALIZE_STOCK)
    code.extend(relative(b'\xe9', origin + len(code), WORLD_INITIALIZE + len(WORLD_INITIALIZE_STOCK)))
    return code


def prepare(image, *, exports=None):
    payload = json.loads((HERE / 'construction.json').read_text(encoding='utf-8'))
    bindings = SYMBOLS | {'CheatConstructionSettings': image.add_zeroed_state(24), 'CheatResearchSettings': image.add_zeroed_state(24)}

    def link(origin):
        code = bytearray.fromhex(payload['code'])
        for offset, adjustment, symbol, addend in payload['relocations']:
            target = origin + symbol if isinstance(symbol, int) else bindings[symbol]
            struct.pack_into('<i', code, offset, target + addend - origin - offset - 4 - adjustment)
        return code

    origin = image.add_code(link)
    for start, end, unwind in payload['runtime']:
        image.add_runtime_function(origin + start, origin + end, unwind=bytes.fromhex(unwind))
    from ..cheat_persistence.feature import register
    register(image, origin + payload['procedures']['SaveResearchSettings'],
             origin + payload['procedures']['LoadResearchSettings'])
    # This point is after the assigned worker actually acquired the correct
    # reserved construction input. Only omit the trip to the placement tile.
    # The stock arrival code releases carried supplies, accumulates elapsed
    # work, updates the queue and performs the normal one-time completion.
    site = 0x545559
    stock = bytes.fromhex('4c 8d bf ec 02 00 00')
    def remote_last_leg(location):
        state = bindings['CheatConstructionSettings']
        body = bytearray(relative(b'\x80\x3d', location + 1, state + 12) + b'\0\x74\0')
        disabled = len(body) - 1
        body += bytes.fromhex('48 8b cf 48 8b d6')
        body += relative(b'\xe8', location + len(body), origin + payload['procedures']['CheatRemoteConstruction'])
        body += bytes.fromhex('84 c0 74 0c 4c 8d a6 c0 00 00 00')
        body += relative(b'\xe9', location + len(body), 0x545b7c)
        body[disabled] = len(body) - disabled - 1
        body += stock
        return body + relative(b'\xe9', location + len(body), 0x545560)
    insert_gate(image, site, stock, remote_last_leg)
    # The independent wall/door replacement feature can own the actual terrain
    # call at 7A9D9B. Bracket that call without claiming its bytes. R13 is dead
    # on the two demolition paths until the shared native epilogue restores it.
    before_change = 0x7a9d94
    tile_coordinates = bytes.fromhex('44 8b 47 28 8b 57 24')
    def remember_wall(location):
        body = bytes.fromhex('41 8d 41 fe 83 f8 01 77 04 45 8b 6e 18') + tile_coordinates
        return body + relative(b'\xe9', location + len(body), before_change + len(tile_coordinates))
    insert_gate(image, before_change, tile_coordinates, remember_wall)
    after_change = 0x7a9dd5
    next_check = bytes.fromhex('8b 4f 50 8d 41 8c 83 f8 01')
    def refund_wall(location):
        body = bytearray(relative(b'\x80\x3d', location + 1, bindings['CheatConstructionSettings'] + 13) + b'\x01\x76\0')
        disabled = len(body) - 1
        body += bytes.fromhex('8b 47 50 83 e8 02 83 f8 01 77 0e 48 8b cf 49 8b d6 45 8b c5')
        body += relative(b'\xe8', location + len(body), origin + payload['procedures']['CheatRefundDemolishedWall'])
        body[disabled] = len(body) - disabled - 1
        body += next_check
        return body + relative(b'\xe9', location + len(body), after_change + len(next_check))
    insert_gate(image, after_change, next_check, refund_wall)
    for site in (0x1EDBC6,0x315B87,0x72F9E3,0x79F06B,0x7A58D1):
        name='CheatReportedMaterial' if site in (0x1EDBC6,0x315B87) else 'CheatRequiredMaterial'
        image.patch(site,relative(b'\xe8',site,SYMBOLS['NativeRequiredMaterial']),
                    relative(b'\xe8',site,origin+payload['procedures'][name]))
    for site in (0x36D1BD, 0x4831E3, 0x483269, 0x6EE9EA):
        image.patch(site, relative(b'\xe8', site, SYMBOLS['ResearchCompleteChain']),
                    relative(b'\xe8', site, origin + payload['procedures']['CheatResearchPrerequisite']))
    plan_copy = origin + payload['procedures']['CopyCheatConstructionPlan']
    image.patch(PLAN_COPY_SITE, relative(b'\xe8', PLAN_COPY_SITE, SYMBOLS['CopyConstructionPlan']),
                relative(b'\xe8', PLAN_COPY_SITE, plan_copy))
    state = bindings['CheatConstructionSettings']
    from ..sprinkler_auto_seed.water_override import bind_water_override
    bind_water_override(image, state)
    insert_gate(image, POWER_WARNING_SITE, POWER_WARNING_STOCK,
                lambda location: power_warning_gate(location, state))
    if not hasattr(image, 'cheat_reset_slots'):
        image.cheat_reset_slots = []
    image.cheat_reset_slots.extend(state + offset for offset in (0, 8, 16))
    image.cheat_reset_slots.extend(bindings['CheatResearchSettings'] + offset for offset in (0, 8, 16))
    for site, (success, plan_register, expected) in BUDGET_CHECKS.items():
        stock = bytes.fromhex(expected)
        # The two fallback branches jump over the eligibility filter, which may be
        # longer than a short branch. Keep the prefix and its checks together here.
        def budget_gate(location):
            compare = relative(b'\x48\x39\x3d' if scope_register(stock) == 7 else b'\x48\x39\x15',
                               location, state)
            test_flag = relative(b'\x80\x3d', location + len(compare) + 6 + 1, state + 8) + b'\0'
            body_location = location + len(compare) + 6 + len(test_flag) + 6
            body = affordable_construction(body_location, stock, plan_register, success, site + len(stock))
            fallback = body_location + len(body) - len(stock) - 5
            wrong = relative(b'\x0f\x85', location + len(compare), fallback)
            off = relative(b'\x0f\x84', body_location - 6, fallback)
            return compare + wrong + test_flag + off + body
        insert_gate(image, site, stock, budget_gate)
    for site, expected in UTILITY_CHECKS.items():
        stock = bytes.fromhex(expected)

        def utility_gate(location, site=site, stock=stock):
            split_branch = site == 0x5E95F6
            return scoped_gate(location, site, stock, state, 9,
                               lambda altered: bypass_utility(altered, site, stock, state, split_branch),
                               split_branch, mask=1 if b'\xf0\x45\0\0' in stock else 2)

        insert_gate(image, site, stock, utility_gate)
    for site in ROOM_SIZE_CHECKS:
        # Use the same minimum-size bypass as the stock mutator. Its two UI
        # branches still list all other requirements, and the validator keeps
        # indoor, enclosure, and required objects in their own normal checks.
        def room_gate(location, site=site):
            def ignore_size(origin):
                compared = relative(b'\x80\x3d', origin + 1, state + 10) + b'\0'
                return compared + relative(b'\xe9', origin + len(compared), site + len(ROOM_SIZE_STOCK))
            return scoped_gate(location, site, ROOM_SIZE_STOCK, state, 10, ignore_size, world_offset=16)
        insert_gate(image, site, ROOM_SIZE_STOCK, room_gate)
    if exports is not None:
        exports['CheatBatchConstruction'] = origin + payload['procedures']['CheatBatchConstruction']
        exports['CheatResearchName'] = origin + payload['procedures']['CheatResearchName']
    return origin + payload['procedures']['CheatConstruction']


def build(zig, output):
    from features.multicore_circuits.build_thunks import export

    subprocess.run([
        shutil.which(zig) or zig, 'cc', '-target', 'x86_64-windows-msvc', '-O2', '-ffreestanding',
        '-fno-builtin', '-fno-stack-protector', '-fno-function-sections', '-fno-data-sections',
        '-funwind-tables', '-g0', '-Wall', '-Wextra', '-Werror', '-c', str(HERE / 'construction.c'),
        '-o', str(output.resolve()),
    ], check=True)
    payload = export(output.read_bytes(), EXPORTS)
    names = {symbol for _, _, symbol, _ in payload['relocations'] if isinstance(symbol, str)}
    allowed = SYMBOLS.keys() | {'CheatConstructionSettings', 'CheatResearchSettings'}
    if not names <= allowed:
        raise ValueError(f'Unexpected external symbols: {sorted(names - allowed)}')
    (HERE / 'construction.json').write_text(json.dumps(payload, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--zig', default='zig')
    parser.add_argument('--object', required=True, type=Path)
    args = parser.parse_args()
    build(args.zig, args.object)
