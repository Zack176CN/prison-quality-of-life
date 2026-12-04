"""Add map picking and remembered, revalidated areas for cheat operations."""

import argparse
import json
from pathlib import Path
import shutil
import struct
import subprocess


HERE = Path(__file__).resolve().parent
INPUT_SITE = 0x1CDDA8
INPUT_STOCK = bytes.fromhex('48 8B 0D 51 9B B8 00')
INPUT_CLEANUP = 0x1CED18
WORLD_INIT_SITE = 0x7B9886
WORLD_INIT_STOCK = bytes.fromhex('C6 87 F6 45 00 00 01')
STATE_SIZE = 936
MEMORY_SIZE = 592
SYMBOLS = {
    'Game': 0xD57900, 'GameInput': 0xD57648, 'KeysPressed': 0xD57750,
    'Viewport': 0xD57868, 'Font': 0xD57898, 'UpdateCropStage': 0x594310,
    'NativeBlocksMapInput': 0x1AE4D0, 'WaitForPrisonUpdate': 0x185390,
    'ReadStockHover': 0x1CB500,
    'ResolveObject': 0x7BADC0, 'CanRepair': 0x7DE580, 'IsDoorKind': 0x7DD6B0,
    'CheatNativeFootprint': 0x7DA610,
    'ObjectDefinitionCount': 0xE085CC,
}
EXPORTS = (
    'CheatPanelStartArea', 'CheatAreaState', 'CheatAreaCount', 'CheatAreaConfirm',
    'CheatAreaCancel', 'CheatAreaDraw', 'CheatAreaFrame', 'CheatAreaStartRequest',
    'CheatAreaStartScope', 'CheatAreaScopeAvailable', 'CheatAreaUnits', 'CheatAreaSkipped',
    'CheatAreaResultTargets', 'CheatAreaResultUnits', 'CheatAreaResultSkipped', 'CheatAreaChanged', 'CheatAreaTarget',
    'CheatAreaStartSelection', 'CheatAreaSavedScope', 'CheatAreaHasSelection', 'CheatAreaPreviewSaved',
    'CheatAreaApplySaved', 'CheatAreaSelectionOutcome', 'CheatAreaSelectionBounds', 'CheatAreaRememberScope',
    'CheatAreaSessionEpoch', 'CheatAreaExportSelection', 'CheatAreaImportSelection',
)
BATCH_EXPORTS = ('CheatBatchConstruction', 'CheatBatchLogistics', 'CheatBatchEnvironment', 'CheatBatchPeople', 'CheatPickPerson', 'CheatCommitPeopleSelection')


def relative(opcode, origin, target):
    return opcode + struct.pack('<i', target - origin - len(opcode) - 4)


def input_gate(origin, frame):
    # Stock RDI is the map tool; the under-cursor UI check has just filled [rsp+50h].
    code = bytearray.fromhex('48 8B CF 0F B6 54 24 50')
    code += relative(b'\xe8', origin + len(code), frame)
    code += bytes.fromhex('84 C0')
    code += relative(b'\x0f\x85', origin + len(code), INPUT_CLEANUP)
    code += relative(b'\x48\x8b\x0d', origin + len(code), SYMBOLS['Game'])
    code += relative(b'\x0f\x84', origin + len(code), INPUT_SITE + len(INPUT_STOCK))
    return code


def world_init_gate(origin, session_world):
    # On reload the world and tile allocations may be reused at identical addresses.
    clear = b'\x48\xc7\x05' + struct.pack('<i', session_world - origin - 11) + bytes(4)
    code = clear + WORLD_INIT_STOCK
    return code + relative(b'\xe9', origin + len(code), WORLD_INIT_SITE + len(WORLD_INIT_STOCK))


def apply(image, panel_input, suite_symbols=None):
    payload = json.loads((HERE / 'area.json').read_text(encoding='utf-8'))
    bindings = SYMBOLS | {'CheatArea': image.add_zeroed_state(STATE_SIZE), 'CheatPanelInput': panel_input}
    bindings['CheatAreaMemory'] = image.add_zeroed_state(MEMORY_SIZE)
    bindings['CheatAreaSessionWorld'] = image.add_zeroed_state(8)
    bindings['RunCheat'] = suite_symbols['RunCheat'] if suite_symbols else image.add_code(lambda _: b'\x83\xc8\xff\xc3')
    bindings['CheatPickInmate'] = (suite_symbols['CheatPickInmate'] if suite_symbols
                                  else image.add_code(lambda _: b'\x48\x83\xc8\xff\xc3'))
    missing = [symbol for symbol in BATCH_EXPORTS if symbol not in (suite_symbols or {})]
    rejected = image.add_code(lambda _: b'\x31\xc0\xc3') if missing else 0
    bindings.update({symbol: (suite_symbols or {}).get(symbol, rejected) for symbol in BATCH_EXPORTS})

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
    gate = image.add_code(lambda start: input_gate(start, entries['CheatAreaFrame']), unwind_from=INPUT_SITE)
    # CLC/JNC is a frame-preserving transfer for the Windows x64 unwinder.
    entry = b'\xf8' + relative(b'\x0f\x83', INPUT_SITE + 1, gate)
    image.patch(INPUT_SITE, INPUT_STOCK, entry)
    world_gate = image.add_code(lambda start: world_init_gate(start, bindings['CheatAreaSessionWorld']),
                                unwind_from=WORLD_INIT_SITE)
    world_entry = b'\xf8' + relative(b'\x0f\x83', WORLD_INIT_SITE + 1, world_gate)
    image.patch(WORLD_INIT_SITE, WORLD_INIT_STOCK, world_entry)
    return entries


if __name__ == '__main__':
    from features.multicore_circuits.build_thunks import export

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--zig', default='zig')
    parser.add_argument('--object', required=True, type=Path)
    args = parser.parse_args()
    subprocess.run([
        shutil.which(args.zig) or args.zig, 'cc', '-target', 'x86_64-windows-msvc', '-O2', '-ffreestanding',
        '-fno-builtin', '-fno-stack-protector', '-fno-function-sections', '-fno-data-sections',
        '-funwind-tables', '-g0', '-Wall', '-Wextra', '-Werror', '-c', str(HERE / 'area.c'),
        '-o', str(args.object.resolve()),
    ], check=True)
    payload = export(args.object.read_bytes(), EXPORTS)
    allowed = set(SYMBOLS) | set(BATCH_EXPORTS) | {
        'CheatArea', 'CheatAreaMemory', 'CheatAreaSessionWorld', 'CheatPanelInput', 'RunCheat', 'CheatPickInmate',
    }
    names = {symbol for _, _, symbol, _ in payload['relocations'] if isinstance(symbol, str)}
    if not names <= allowed:
        raise ValueError(f'Unexpected external symbols: {sorted(names - allowed)}')
    (HERE / 'area.json').write_text(json.dumps(payload, indent=2) + '\n', encoding='utf-8')
