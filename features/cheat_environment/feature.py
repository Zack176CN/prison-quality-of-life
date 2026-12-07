"""Native environment actions and the reversible map visibility override."""

import argparse
import json
from pathlib import Path
import struct

from features.cheat_panel.services import link_payload


HERE = Path(__file__).resolve().parent
AVAILABLE = (20, 21, 22, 23, 24, 25)
ENTRY = 'CheatEnvironment'
STATE_SIZE = 40
FOG_GATE = 0x7D15E4
FOG_STOCK = bytes.fromhex('80 b9 a0 47 00 00 00')
EVENT_GATE = 0x57B1B1
EVENT_STOCK = bytes.fromhex('f3 0f 10 4f 30 f3 0f 5c ce')
WEATHER_GATE = 0x77A171
WEATHER_STOCK = bytes.fromhex('48 8b 11 41 0f 28 c8 ff 52 08')
WORLD_INITIALIZE = 0x7B987F
WORLD_INITIALIZE_STOCK = bytes.fromhex('c6 87 f8 45 00 00 00')
SAVE_SITES = (0x184E2C, 0x18B01E, 0x18F0EA, 0x248606, 0x248D25, 0x265FBD, 0x3B7D06)
SYMBOLS = {
    'InsertSaveProperty': 0x1610E0, 'FindSaveProperty': 0x161040,
    'Game': 0xD57900,
    'Viewport': 0xD57868,
    'Font': 0xD57898,
    'RefreshVisibility': 0x7D15E0,
    'IsDoorKind': 0x7DD6B0,
    'ResolveObject': 0x7BADC0,
    'DoorAction': 0x1FB2A0,
    'AllocateNative': 0x8252E0,
    'ReserveEventSlots': 0x141DA0,
    'CreateNativeEvent': 0x57B840,
    'StartNativeEvent': 0x56CA20,
    'OnWeatherChanged': 0x77D380,
    'ScheduledActivity': 0x722560,
    'WaitForPrisonUpdate': 0x185390,
    'SavePrison': 0x188A90,
    'CheatNativeFootprint': 0x7DA610,
}


def relative(opcode, origin, target):
    return opcode + struct.pack('<i', target - origin - len(opcode) - 4)


def world_gate(origin, state, field, skip, stock_bytes, resume, *, load_world=False):
    code = bytearray()
    fallbacks = []

    def branch(opcode, target):
        code.extend(relative(opcode, origin + len(code), target))

    branch(b'\x48\x8d\x05', state)
    if load_world:
        branch(b'\x4c\x8b\x1d', SYMBOLS['Game'])
        code.extend(bytes.fromhex('4d 8b 9b 98 01 00 00'))
    else:
        code.extend(bytes.fromhex('4c 8b d9'))
    for guard in (f'80 78 {field:02x} 00', '4c 3b 18', '4d 8b 93 e8 48 00 00 4c 3b 50 08',
                  '4d 8b 93 80 00 00 00 4c 3b 50 10'):
        code.extend(bytes.fromhex(guard))
        fallbacks.append(len(code))
        code.extend(b'\x00' * 6)
    branch(b'\xe9', skip)
    stock = origin + len(code)
    for index, fallback in enumerate(fallbacks):
        opcode = (b'\x0f\x84' if index == 0 else b'\x0f\x82' if index == 3 else b'\x0f\x85')
        code[fallback:fallback + 6] = relative(opcode, origin + fallback, stock)
    code.extend(stock_bytes)
    branch(b'\xe9', resume)
    return code


def prepare(image, exports=None):
    state = image.add_zeroed_state(STATE_SIZE)
    payload = json.loads((HERE / 'environment.json').read_text(encoding='utf-8'))
    symbols = link_payload(image, payload, SYMBOLS | {'CheatEnvironmentState': state})
    from features.cheat_persistence.feature import register
    register(image, symbols['SaveEnvironmentSettings'], symbols['LoadEnvironmentSettings'], bind=symbols['BindEnvironmentSettings'])
    # Only the corresponding automatic selection is suppressed. Active events
    # and the subsequent weather effects still run through their game code.
    for site, stock, field, skip, read_game in (
        (FOG_GATE, FOG_STOCK, 0x1c, 0x7D15FF, False),
        (EVENT_GATE, EVENT_STOCK, 0x1d, 0x57B4F7, False),
        (WEATHER_GATE, WEATHER_STOCK, 0x1e, 0x77A17B, True),
    ):
        gate = image.add_code(lambda origin: world_gate(origin, state, field, skip, stock, site + len(stock),
                                                          load_world=read_game), unwind_from=site)
        transfer = b'\xf8' + relative(b'\x0f\x83', site + 1, gate)
        image.patch(site, stock, transfer.ljust(len(stock), b'\x90'))
    for site in SAVE_SITES:
        image.patch(site, relative(b'\xe8', site, SYMBOLS['SavePrison']),
                    relative(b'\xe8', site, symbols['CheatSavePrison']))
    def clear_environment(origin):
        # Reset door count and runtime toggles even if a new map reuses memory.
        clear = relative(b'\x48\xc7\x05', origin + 4, state + 0x18) + b'\0' * 4
        resume = WORLD_INITIALIZE + len(WORLD_INITIALIZE_STOCK)
        return clear + WORLD_INITIALIZE_STOCK + relative(b'\xe9', origin + len(clear) + len(WORLD_INITIALIZE_STOCK), resume)

    gate = image.add_code(clear_environment, unwind_from=WORLD_INITIALIZE)
    jump = b'\xf8' + relative(b'\x0f\x83', WORLD_INITIALIZE + 1, gate)
    image.patch(WORLD_INITIALIZE, WORLD_INITIALIZE_STOCK, jump)
    if exports is not None:
        exports['CheatEventName'] = symbols['CheatEventName']
        exports['CheatDrawContraband'] = symbols['CheatDrawContraband']
        exports['CheatBatchEnvironment'] = symbols['CheatBatchEnvironment']
    return symbols[ENTRY]


if __name__ == '__main__':
    from features.multicore_circuits.build_thunks import export

    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('object_file', type=Path)
    args = cli.parse_args()
    payload = export(args.object_file.read_bytes(), ('SaveEnvironmentSettings', 'LoadEnvironmentSettings', 'BindEnvironmentSettings', ENTRY, 'CheatEventName', 'CheatDrawContraband', 'CheatSavePrison',
                                                  'CheatBatchEnvironment'))
    (HERE / 'environment.json').write_text(json.dumps(payload, indent=2) + '\n', encoding='utf-8')
