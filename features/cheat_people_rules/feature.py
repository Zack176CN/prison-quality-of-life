"""Connect verified personnel rules to native simulation callbacks."""

import argparse
import json
from pathlib import Path
import struct

from patch_image import near_jump


PAYLOAD = Path(__file__).with_name('rules.json')
AVAILABLE = tuple(range(48, 58))
STATE_SIZE = 72
WORLD_INIT, WORLD_STOCK = 0x7B988D, bytes.fromhex('C6 87 FA 45 00 00 01')
MOVE, MOVE_STOCK = 0x533024, bytes.fromhex('F3 44 0F 59 A1 84 02 00 00')
DIG = 0x5617E0
DIG_CALLS = (0x631C37, 0x632561, 0x6485D9, 0x6A99C6)
TUNNEL_EVENT, TUNNEL_EVENT_CALL = 0x648640, 0x648628
TUNNEL_TESTS = (0x62FBA7, 0x630154)
TUNNEL_STOCK = bytes.fromhex('80 B9 FA 45 00 00 00')
DAMAGE = (
    (0x542160, 'OriginalActorDamage', 'CheatActorDamage', '48 8B C4 F3 0F 11 48 10', ''),
    (0x6C5AD0, 'OriginalInmateDamage', 'CheatInmateDamage', '48 8B C4 55 41 56 41 57', '01 08 03 00 08 F0 06 E0 04 50 00 00'),
)
DEATH, DEATH_STOCK = 0x542954, bytes.fromhex('44 0F 2F 43 68 0F 87 85 00 00 00')
DANGER, DANGER_STOCK = 0x73E4B7, bytes.fromhex('0F B6 83 BC 00 00 00')
SEARCH, SEARCH_STOCK = 0x7AB046, bytes.fromhex('BA 00 80 00 00 48 8B C8')
CONTRABAND_CALLS = (
    (0x4F9C17, 'NativeRoomContraband', 'CheatRoomContraband'),
    (0x4F991D, 'NativeGangThrownContraband', 'CheatGangThrownContraband'),
    (0x4F995D, 'NativeThrownContraband', 'CheatThrownContraband'),
)
SYMBOLS = {
    'InsertSaveProperty': 0x1610E0, 'FindSaveProperty': 0x161040,
    'Game': 0xD57900, 'RulesAllocate': 0x8F261C, 'RulesFree': 0x8F2614, 'CourseDefinitionCount': 0xDF850C, 'ResolvePeopleObject': 0x7BADC0,
    'WaitForPrisonUpdate': 0x185390, 'ActorUnavailable': 0x5434D0,
    'NativeJoinGang': 0x5B7980, 'NativeLeaveGang': 0x5B78E0, 'NativeSetGangRank': 0x5B7400,
    'ObjectDefinitions': 0xDECCA0, 'ObjectDefinitionCount': 0xE085CC,
    'ResolveContrabandRoom': 0x7BEA70, 'NativeRoomContraband': 0x4FB460,
    'NativeGangThrownContraband': 0x4FA810, 'NativeThrownContraband': 0x4F9E00,
}
EXPORTS = ('SavePeopleSettings', 'LoadPeopleSettings', 'BindPeopleSettings', 'CheatPeopleRule', 'CheatPeopleCoursePass', 'CheatActorDamage', 'CheatInmateDamage',
           'CheatRoomContraband', 'CheatGangThrownContraband', 'CheatThrownContraband', 'CheatPersonalHealth', 'CheatProtectionMode', 'CheatCourseTypeMask', 'CheatCourseTypes', 'CheatProtectionActive')


def relative(opcode, origin, target):
    return opcode + struct.pack('<i', target - origin - len(opcode) - 4)


def world_gate(origin, state, epoch):
    clear = b'\x48\xc7\x05' + struct.pack('<i', state - origin - 11) + bytes(4)
    bump = b"\x9c\x48\xff\x05" + struct.pack("<i", epoch - origin - len(clear) - 8) + b"\x9d"
    body = clear + bump + WORLD_STOCK
    return body + near_jump(origin + len(body), WORLD_INIT + len(WORLD_STOCK))


def move_gate(origin, state):
    # R10/R11 have no live value at this site. XMM12 holds only the movement
    # distance, while XMM1 remains the unchanged simulation step.
    code = bytearray(MOVE_STOCK)
    branches = []

    def add(opcode, target):
        code.extend(relative(opcode, origin + len(code), target))

    def branch(opcode, label):
        branches.append((len(code), opcode, label))
        code.extend(opcode + bytes(4))

    add(b'\x4c\x8b\x15', state)  # mov r10, [world used by rules]
    code.extend(bytes.fromhex('4D 85 D2'))
    branch(b'\x0f\x84', 'leave')
    add(b'\x4c\x8b\x1d', SYMBOLS['Game'])
    code.extend(bytes.fromhex('4D 85 DB'))
    branch(b'\x0f\x84', 'leave')
    code.extend(bytes.fromhex('4D 39 93 98 01 00 00'))
    branch(b'\x0f\x85', 'leave')
    code.extend(bytes.fromhex('41 80 BB 4F 0E 00 00 00 44 8B 51 40'))
    branch(b'\x0f\x85', 'leave')
    for slot, kind in enumerate((0x68, 0x173, 0x69, 0x6d)):
        code.extend(b'\x41\x81\xfa' + struct.pack('<I', kind))
        branch(b'\x0f\x84', slot)
    branch(b'\xe9', 'leave')
    labels = {}
    for slot in range(4):
        labels[slot] = origin + len(code)
        code.extend(b'\x66\x83\x3d' + struct.pack('<i', state + 32 + 2 * slot - origin - len(code) - 8) + b'\x64')
        branch(b'\x0f\x84', 'leave')
        add(b'\xf3\x44\x0f\x59\x25', state + 16 + 4 * slot)
        branch(b'\xe9', 'leave')
    labels['leave'] = origin + len(code)
    code.extend(bytes.fromhex('0F 2F C7'))  # restore stock COMISS flags for the pending conditional branch
    code.extend(near_jump(origin + len(code), MOVE + len(MOVE_STOCK)))
    for offset, opcode, label in branches:
        code[offset:offset + len(opcode) + 4] = relative(opcode, origin + offset, labels[label])
    return code


def compare_state(origin, state, opcode, tail):
    return opcode + struct.pack('<i', state - origin - len(opcode) - 4 - len(tail)) + tail


def tunnel_gate(origin, state, source=None, target=DIG):
    # Preserve the native setting and saved tunnels. Only dig requests and native
    # initiation/routine gates are overridden while the session option is active.
    expected = TUNNEL_STOCK if source is not None else b''
    code = compare_state(origin, state, b'\x48\x83\x3d', b'\x00')
    code += b'\x74\x0c' if source is None else b'\x74\x09'
    code += compare_state(origin + len(code), state + 40, b'\x80\x3d', b'\x01')
    if source is None:
        return code + b'\x75\x03\x31\xc0\xc3' + near_jump(origin + len(code) + 5, target)
    return (code + b'\x74\x07' + expected +
            near_jump(origin + len(code) + 2 + len(expected), source + len(expected)))


def death_gate(origin, state, protection_mode):
    # The same C resolver governs damage and death. Preserve the interrupted native
    # frame's volatile integer/SIMD registers before invoking it.
    code = bytearray.fromhex('50 51 52 41 50 41 51 41 52 41 53 9C 48 81 EC 80 00 00 00')
    for register in range(6):
        code.extend(bytes((0xF3, 0x0F, 0x7F, 0x44 + register * 8, 0x24, 0x20 + register * 16)))
    code.extend(bytes.fromhex('48 89 D9'))
    code.extend(relative(b'\xe8', origin + len(code), protection_mode))
    code.extend(bytes.fromhex('85 C0'))
    branch = len(code)
    code.extend(b'\x0f\x84' + bytes(4))
    def restore():
        result = bytearray()
        for register in range(6):
            result.extend(bytes((0xF3, 0x0F, 0x6F, 0x44 + register * 8, 0x24, 0x20 + register * 16)))
        result.extend(bytes.fromhex('48 81 C4 80 00 00 00 9D 41 5B 41 5A 41 59 41 58 5A 59 58'))
        return result
    code.extend(restore())
    code.extend(bytes.fromhex('44 0F 2F 43 68'))
    clamp_skip = len(code)
    code.extend(b'\x0f\x87' + bytes(4))
    code.extend(bytes.fromhex('C7 43 68 FF FF 7F 3F'))
    jump_stock = len(code)
    code.extend(b'\xe9' + bytes(4))
    disabled = origin + len(code)
    code.extend(restore())
    stock = origin + len(code)
    code.extend(bytes.fromhex('44 0F 2F 43 68'))
    code.extend(relative(b'\x0f\x87', origin + len(code), 0x5429E4))
    code.extend(near_jump(origin + len(code), DEATH + len(DEATH_STOCK)))
    code[branch:branch + 6] = relative(b'\x0f\x84', origin + branch, disabled)
    code[clamp_skip:clamp_skip + 6] = relative(b'\x0f\x87', origin + clamp_skip, stock)
    code[jump_stock:jump_stock + 5] = relative(b'\xe9', origin + jump_stock, stock)
    return code


def danger_gate(origin, state):
    code = compare_state(origin, state + 64, b'\x80\x3d', bytes(1))
    code += b'\x74\x1b'  # skip after the stock value when the rule is off
    code += bytes.fromhex('4C 8D 93 D8 DF FF FF')  # lea r10, [manager - 0x2028]
    code += relative(b'\x4c\x3b\x15', origin + len(code), state)
    code += b'\x75\x0b'
    code += relative(b'\x44\x8b\x15', origin + len(code), state + 56)
    code += bytes.fromhex('44 89 53 30')
    code += DANGER_STOCK
    return code + near_jump(origin + len(code), DANGER + len(DANGER_STOCK))


def search_gate(origin, state):
    # Invoked after the original search job has resolved a real guard and existing
    # items. Continue into its normal confiscation loop before concealment/bribery.
    code = compare_state(origin, state, b'\x48\x83\x3d', bytes(1))
    code += b'\x74\x0d'
    code += compare_state(origin + len(code), state + 65, b'\x80\x3d', b'\x01')
    code += relative(b'\x0f\x84', origin + len(code), 0x7AB1AE)
    code += SEARCH_STOCK
    return code + near_jump(origin + len(code), SEARCH + len(SEARCH_STOCK))


def prepare(image, exports=None):
    state = image.add_zeroed_state(STATE_SIZE)
    epoch = image.add_zeroed_state(8)
    bindings = SYMBOLS | {'CheatRules': state, 'CheatPersonalRules': image.add_zeroed_state(8), 'CheatPeopleEpoch': epoch}
    for site, original, _, raw, unwind in DAMAGE:
        stock = bytes.fromhex(raw)
        bindings[original] = image.add_code(
            lambda start, site=site, stock=stock: stock + b'\xf8' + relative(b'\x0f\x83', start + len(stock) + 1, site + len(stock)),
            unwind=bytes.fromhex(unwind) if unwind else None,
        )
    payload = json.loads(PAYLOAD.read_text(encoding='utf-8'))

    def link(origin):
        code = bytearray.fromhex(payload['code'])
        for offset, adjustment, symbol, addend in payload['relocations']:
            target = origin + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into('<i', code, offset, target - origin - offset - 4 - adjustment)
        return code

    origin = image.add_code(link)
    entries = {name: origin + offset for name, offset in payload['procedures'].items()}
    for start, end, unwind in payload['runtime']:
        image.add_runtime_function(origin + start, origin + end, unwind=bytes.fromhex(unwind))
    from features.cheat_persistence.feature import register
    register(image, entries['SavePeopleSettings'], entries['LoadPeopleSettings'], bind=entries['BindPeopleSettings'])
    reset = image.add_code(lambda start: world_gate(start, state, epoch), unwind_from=WORLD_INIT)
    image.patch(WORLD_INIT, WORLD_STOCK, b'\xf8' + relative(b'\x0f\x83', WORLD_INIT + 1, reset))
    movement = image.add_code(lambda start: move_gate(start, state), unwind_from=MOVE)
    # CLC/JNC preserves the frame for the unwinder. The gate restores the original comparison flags.
    image.patch(MOVE, MOVE_STOCK, (b'\xf8' + relative(b'\x0f\x83', MOVE + 1, movement)).ljust(len(MOVE_STOCK), b'\x90'))
    dig = image.add_code(lambda start: tunnel_gate(start, state))
    for site in DIG_CALLS:
        image.patch(site, relative(b'\xe8', site, DIG), relative(b'\xe8', site, dig))
    # The Rats event lays a new entrance before its first DigTunnel tick.
    # Gang members joining an already-built entrance use the original route.
    event = image.add_code(lambda start: tunnel_gate(start, state, target=TUNNEL_EVENT))
    image.patch(TUNNEL_EVENT_CALL, relative(b'\xe8', TUNNEL_EVENT_CALL, TUNNEL_EVENT),
                relative(b'\xe8', TUNNEL_EVENT_CALL, event))
    for site in TUNNEL_TESTS:
        check = image.add_code(lambda start: tunnel_gate(start, state, site), unwind_from=site)
        image.patch(site, TUNNEL_STOCK, b'\xf8' + relative(b'\x0f\x83', site + 1, check))
    for site, _, wrapper, raw, _ in DAMAGE:
        stock = bytes.fromhex(raw)
        image.patch(site, stock, (b'\xf8' + relative(b'\x0f\x83', site + 1, entries[wrapper])).ljust(len(stock), b'\x90'))
    check = image.add_code(lambda start: death_gate(start, state, entries['CheatProtectionMode']), unwind_from=DEATH)
    image.patch(DEATH, DEATH_STOCK, (b'\xf8' + relative(b'\x0f\x83', DEATH + 1, check)).ljust(len(DEATH_STOCK), b'\x90'))
    danger = image.add_code(lambda start: danger_gate(start, state), unwind_from=DANGER)
    image.patch(DANGER, DANGER_STOCK, b'\xf8' + relative(b'\x0f\x83', DANGER + 1, danger))
    search = image.add_code(lambda start: search_gate(start, state), unwind_from=SEARCH)
    image.patch(SEARCH, SEARCH_STOCK, (b'\xf8' + relative(b'\x0f\x83', SEARCH + 1, search)).ljust(len(SEARCH_STOCK), b'\x90'))
    for site, original, wrapper in CONTRABAND_CALLS:
        image.patch(site, relative(b'\xe8', site, SYMBOLS[original]), relative(b'\xe8', site, entries[wrapper]))
    if exports is not None:
        exports['CheatPeopleApplyRule'] = entries['CheatPeopleRule']
        exports['CheatPeopleEpoch'] = epoch
        for name in ('CheatPeopleCoursePass', 'CheatRoomContraband', 'CheatGangThrownContraband', 'CheatThrownContraband', 'CheatPersonalHealth', 'CheatProtectionMode', 'CheatCourseTypeMask', 'CheatCourseTypes', 'CheatProtectionActive'):
            exports[name] = entries[name]
    return entries['CheatPeopleRule']


if __name__ == '__main__':
    from features.multicore_circuits.build_thunks import export

    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('object_file', type=Path)
    args = cli.parse_args()
    payload = export(args.object_file.read_bytes(), EXPORTS)
    referenced = {symbol for _, _, symbol, _ in payload['relocations'] if isinstance(symbol, str)}
    allowed = set(SYMBOLS) | {'CheatRules', 'CheatPersonalRules', 'CheatPeopleEpoch', 'OriginalActorDamage', 'OriginalInmateDamage'}
    if not referenced <= allowed:
        raise ValueError(f'Unexpected people-rule externals: {sorted(referenced - allowed)}')
    PAYLOAD.write_text(json.dumps(payload, indent=2) + '\n', encoding='utf-8')

