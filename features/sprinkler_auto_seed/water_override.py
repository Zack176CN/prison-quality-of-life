"""Share the existing world-scoped water bit with linked sprinkler predicates."""

import struct


def _relative(opcode, origin, target):
    return opcode + struct.pack('<i', target - origin - len(opcode) - 4)


def _bind(image, site):
    offset = site - image.new_section_rva
    before = bytes(image.payload[offset:offset + 9])
    if before[:8] != bytes.fromhex('80 B9 F1 45 00 00 00 74'):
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
    image.sprinkler_water_override = image.add_code(link)
    for site in getattr(image, 'sprinkler_water_gates', []):
        _bind(image, site)
    image.sprinkler_water_gates = []
