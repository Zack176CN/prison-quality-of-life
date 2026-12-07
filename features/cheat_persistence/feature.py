"""World property callbacks shared by the independently installed cheat domains."""

def register(image, save, load, bind=None):
    if not hasattr(image, 'cheat_persistence'):
        image.cheat_persistence = []
    image.cheat_persistence.append((save, load))
    if not hasattr(image, 'cheat_binding_pending'):
        image.cheat_binding_pending = image.add_zeroed_state(8)
        image.cheat_reset_slots = getattr(image, 'cheat_reset_slots', []) + [image.cheat_binding_pending]
    if bind is not None:
        if not hasattr(image, 'cheat_bindings'):
            image.cheat_bindings = []
        image.cheat_bindings.append(bind)


def callback_chain(image, callbacks):
    """Preserve the world/root arguments across all Windows x64 callbacks."""
    from patch_image import near_jump

    def assemble(origin):
        code = bytearray.fromhex('48 83 EC 38 48 89 4C 24 20 48 89 54 24 28')
        for callback in callbacks:
            code.extend(bytes.fromhex('48 8B 4C 24 20 48 8B 54 24 28'))
            code.extend(b'\xE8' + near_jump(origin + len(code), callback)[1:])
        code.extend(bytes.fromhex('48 83 C4 38 C3'))
        return code

    return image.add_code(assemble, unwind=bytes.fromhex('01 04 01 00 04 62 00 00'))


def callbacks(image):
    entries = getattr(image, 'cheat_persistence', ())
    if not entries:
        return None
    loads = [load for _, load in entries]
    if hasattr(image, 'cheat_arm_binding'):
        loads.append(image.cheat_arm_binding)
    return {
        'SaveResearchSettings': callback_chain(image, [save for save, _ in entries]),
        'LoadResearchSettings': callback_chain(image, loads),
    }


def prepare_binding(image):
    """Bind loaded identities once the native loading barrier has finished."""
    import json
    from pathlib import Path
    from ..cheat_panel.services import link_payload
    no_op = image.add_code(lambda _: b'\xc3')
    if not hasattr(image, 'cheat_binding_pending'):
        return no_op
    bindings = getattr(image, 'cheat_bindings', ())
    call = callback_chain(image, bindings) if bindings else no_op
    symbols = {'Game': 0xD57900, 'WaitForPrisonUpdate': 0x185390,
               'BindCheatDomains': call, 'CheatBindingPending': image.cheat_binding_pending}
    payload = json.loads(Path(__file__).with_name('runtime.json').read_text(encoding='utf-8'))
    linked = link_payload(image, payload, symbols)
    image.cheat_arm_binding = linked['ArmCheatBinding']
    return linked['BindCheatSettings']


def install_world_reset(image):
    # Reuse the existing construction reset boundary. Plain MOV instructions
    # preserve every register and EFLAGS across the inherited native frame.
    from ..cheat_construction.feature import (insert_gate, relative,
                                              WORLD_INITIALIZE, WORLD_INITIALIZE_STOCK)
    slots = sorted(set(getattr(image, 'cheat_reset_slots', ())))
    if not slots:
        return
    def reset(origin):
        code = bytearray()
        for slot in slots:
            code.extend(relative(b'\x48\xc7\x05', origin + len(code) + 4, slot) + b'\0' * 4)
        code.extend(WORLD_INITIALIZE_STOCK)
        code.extend(relative(b'\xe9', origin + len(code), WORLD_INITIALIZE + len(WORLD_INITIALIZE_STOCK)))
        return code
    insert_gate(image, WORLD_INITIALIZE, WORLD_INITIALIZE_STOCK, reset)


if __name__ == '__main__':
    import argparse
    import json
    from pathlib import Path
    from features.multicore_circuits.build_thunks import export
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('object_file', type=Path)
    args = parser.parse_args()
    payload = export(args.object_file.read_bytes(), ('BindCheatSettings', 'ArmCheatBinding'))
    expected = {'Game', 'WaitForPrisonUpdate', 'BindCheatDomains', 'CheatBindingPending'}
    actual = {symbol for _, _, symbol, _ in payload['relocations'] if isinstance(symbol, str)}
    if not actual <= expected:
        raise ValueError(f'Unexpected persistence external symbols: {sorted(actual - expected)}')
    Path(__file__).with_name('runtime.json').write_text(json.dumps(payload, indent=2) + '\n', encoding='utf-8')
