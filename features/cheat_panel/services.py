"""Link the verified action backends to the shared native cheat request."""

import importlib
import json
from pathlib import Path
import struct
import re


HERE = Path(__file__).resolve().parent
EXPORT = 'RunCheat'
BACKENDS = (
    ('construction', 'CheatConstruction', range(1, 8)),
    ('logistics', 'CheatLogistics', range(8, 13)),
    ('personnel', 'CheatPersonnel', range(13, 20)),
    ('environment', 'CheatEnvironment', range(20, 26)),
)


def link_payload(image, payload, bindings):
    def link(origin):
        code = bytearray.fromhex(payload['code'])
        for offset, adjustment, symbol, addend in payload['relocations']:
            target = origin + symbol if isinstance(symbol, int) else bindings[symbol] + addend
            struct.pack_into('<i', code, offset, target - origin - offset - 4 - adjustment)
        return code

    origin = image.add_code(link)
    for start, end, unwind in payload['runtime']:
        image.add_runtime_function(origin + start, origin + end, unwind=bytes.fromhex(unwind))
    return {name: origin + offset for name, offset in payload['procedures'].items()}


def prepare(image, optional_bindings):
    bindings = {'Game': 0xD57900, 'WaitForPrisonUpdate': 0x185390}
    selectors = {}
    rejected = image.add_code(lambda _: b'\x83\xc8\xff\xc3')  # Return -1 to an unavailable backend.
    available = set()
    extended = {int(code): target for code, target in re.findall(
        r'^SYSTEM\((\d+),\s*(\w+),', (HERE / "systems.inc").read_text(encoding="utf-8"), re.M)}
    for group, name in (('economy_rules', 'CheatEconomyRule'), ('power', 'CheatPowerRule'),
                        ('people_rules', 'CheatPeopleRule')):
        module = importlib.import_module(f'features.cheat_{group}.feature')
        bindings[name] = module.prepare(image, exports=selectors)
    from ..cheat_economy_rules.feature import connect_supplies
    connect_supplies(image, selectors, optional_bindings or {})
    for group, name, owned in BACKENDS:
        module_name = f'features.cheat_{group}.feature'
        try:
            module = importlib.import_module(module_name)
        except ModuleNotFoundError as error:
            if error.name not in (module_name, f'features.cheat_{group}'):
                raise
            bindings[name] = rejected
            continue
        if group == 'logistics':
            entry, ids = module.prepare(image, optional_bindings, exports=selectors)
        else:
            entry, ids = module.prepare(image, exports=selectors), module.AVAILABLE
        kinds = set(ids)
        for code in kinds - set(owned):
            if extended.get(code) != name:
                raise ValueError(f"Unregistered action {code} in {group}")
        kinds.intersection_update(owned)
        if not kinds or not kinds <= set(owned):
            raise ValueError(f'Invalid available IDs for the {group} cheats')
        bindings[name] = entry
        available.update(kinds)

    from ..cheat_persistence.feature import install_world_reset
    install_world_reset(image)
    mask = sum(1 << item for item in available)
    bindings['CheatAvailable'] = image.add_code(lambda _: struct.pack('<I', mask))
    if 'CheatEventName' not in selectors:
        selectors['CheatEventName'] = image.add_code(lambda _: b'\x31\xc0\xc3')
    if 'CheatDrawContraband' not in selectors:
        selectors['CheatDrawContraband'] = image.add_code(lambda _: b'\x31\xc0\xc3')
    if 'CheatLogisticsChoice' not in selectors:
        selectors['CheatLogisticsChoice'] = rejected
    if 'CheatPickInmate' not in selectors:
        selectors['CheatPickInmate'] = image.add_code(lambda _: b'\x48\x83\xc8\xff\xc3')
    payload = json.loads((HERE / 'services.json').read_text(encoding='utf-8'))
    return link_payload(image, payload, bindings) | selectors | {'CheatAvailable': bindings['CheatAvailable']}


if __name__ == "__main__":
    from features.multicore_circuits.build_thunks import export_object_cli

    export_object_cli(__doc__, HERE / "services.json", (EXPORT, "RunExtendedCheat"))
