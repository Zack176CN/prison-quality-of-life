"""Share the existing world-scoped water bit with linked sprinkler predicates."""

import struct


def _relative(opcode, origin, target):
    return opcode + struct.pack('<i', target - origin - len(opcode) - 4)


def _bind(image, site):
    offset = site - image.new_section_rva
    before = bytes(image.payload[offset:offset + 9])
    stock = before[:8] == bytes.fromhex('80 B9 F1 45 00 00 00 74')
    linked = before[0] == 0xe8 and before[5:8] == bytes.fromhex('84 C0 75')
    if not (stock or linked):
        raise ValueError('Unexpected sprinkler water-setting gate')
    image.payload[offset:offset + 9] = (
        _relative(b'\xe8', site, image.sprinkler_water_override)
        + b'\x84\xc0\x75' + before[8:9])


def register_water_gate(image, procedure, size):
    """Register before or after construction preparation; retain all other gates."""
    begin = procedure - image.new_section_rva
    code = bytes(image.payload[begin:begin + size])
    signature = bytes.fromhex('80 B9 F1 45 00 00 00 74')
    if code.count(signature) != 1:
        raise ValueError('Expected one native sprinkler water-setting gate')
    site = procedure + code.index(signature)
    image.sprinkler_water_sites = getattr(image, 'sprinkler_water_sites', []) + [site]
    if hasattr(image, 'sprinkler_water_override'):
        _bind(image, site)
    else:
        image.sprinkler_water_gates = getattr(image, 'sprinkler_water_gates', []) + [site]


def bind_water_override(image, state):
    """Leaf predicate: RCX world, AL bypass; preserve RCX/RDX and all XMMs."""
    def link(origin):
        # State.world must match this prison. Native no-water-requirement remains
        # valid even when the cheat is disabled or belongs to another world.
        code = bytearray(_relative(b'\x48\x8b\x05', origin, state))
        code += b'\x48\x39\xc8\x75\x0f'
        code += _relative(b'\xf6\x05', origin + len(code) + 1, state + 9) + b'\x02'
        code += b'\x74\x06\xb8\x01\x00\x00\x00\xc3'
        code += bytes.fromhex('31 C0 80 B9 F1 45 00 00 00 0F 94 C0 C3')
        return code
    image.global_sprinkler_water = image.add_code(link)
    _compose_water_rules(image)


def _compose_water_rules(image):
    farm = getattr(image, 'farm_sprinkler_water_state', None)
    global_water = getattr(image, 'global_sprinkler_water', None)
    if farm is None:
        image.sprinkler_water_override = global_water
    else:
        def composed(origin):
            # A linked detector keeps RCX(world), RDX(sprinkler) and its XMMs alive.
            # Check owner and bound grid before reading the farm-only water flag.
            code = bytearray(_relative(b'\x48\x39\x0d', origin, farm))
            branches = []
            def fallback(op):
                code.extend((op, 0))
                branches.append(len(code)-1)
            fallback(0x75)
            code.extend(_relative(b'\x48\x8b\x05', origin+len(code), farm+8))
            code.extend(bytes.fromhex('48 85 C0'))
            fallback(0x74)
            code.extend(bytes.fromhex('48 3B 81 E8 48 00 00'))
            fallback(0x75)
            code.extend(_relative(b'\xf6\x05', origin+len(code)+1, farm+60) + b'\x04')
            fallback(0x74)
            code.extend(bytes.fromhex('B8 01 00 00 00 C3'))
            for offset in branches:
                code[offset] = len(code)-offset-1
            if global_water is not None:
                code.extend(_relative(b'\xe9', origin+len(code), global_water))
            else:
                code.extend(bytes.fromhex('31 C0 80 B9 F1 45 00 00 00 0F 94 C0 C3'))
            return code
        image.sprinkler_water_override = image.add_code(composed)
    for site in getattr(image, 'sprinkler_water_sites', []):
        _bind(image, site)
    image.sprinkler_water_gates = []


def bind_farm_water_override(image, state):
    """Add just sprinkler pressure to farm automation; retain all stock non-water checks."""
    image.farm_sprinkler_water_state = state
    _compose_water_rules(image)
    predicate = image.sprinkler_water_override
    site = 0x628D0D
    game = 0xD57900
    original = _relative(bytes.fromhex('48 8B 05'), site, game)
    def native(origin):
        code = _relative(bytes.fromhex('48 8B 05'), origin, game) + bytes.fromhex('48 8B 88 98 01 00 00')
        code += _relative(b'\xe8', origin+len(code), predicate) + bytes.fromhex('84 C0')
        code += _relative(bytes.fromhex('0F 85'), origin+len(code), 0x628D61)
        code += _relative(bytes.fromhex('48 8B 05'), origin+len(code), game)
        return code + _relative(b'\xe9', origin+len(code), site+len(original))
    gate = image.add_code(native, unwind_from=site)
    image.patch(site, original, _relative(b'\xe9', site, gate).ljust(len(original), b'\x90'))
