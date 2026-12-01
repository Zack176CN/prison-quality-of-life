"""Schedule native crop sprinkler activations using absolute in-game hours."""

import struct


SPRINKLER_SITE = 0x628A59
GATES = (
    (SPRINKLER_SITE, bytes.fromhex("83 F9 06 74 28 83 F9 12 74 23"), 0x628A86),
    (0x628B21, bytes.fromhex("83 F9 06 74 20 83 F9 12 74 1B"), 0x628B46),
)


def _branch(code, origin, opcode, destination):
    displacement = destination - origin - len(code) - len(opcode) - 4
    code.extend(opcode + struct.pack("<i", displacement))


def _gate(origin, read_interval, active, inactive):
    # ECX holds the hour within the day. XMM0 still holds the absolute hour.
    # Preserve them in this function's incoming Win64 argument home space.
    code = bytearray.fromhex("F2 0F 2C D0 89 4C 24 40 89 54 24 44")
    _branch(code, origin, b"\xE8", read_interval)
    code.extend(bytes.fromhex("44 8D 40 FE 41 83 F8 16"))  # Valid custom hours: 2–24.
    stock_offset = len(code) + 1
    code.extend(bytes.fromhex("77 00"))

    # Keep the original 06:00 anchor. Dividing the absolute hour keeps an
    # interval such as seven hours consecutive across midnight.
    code.extend(bytes.fromhex("8B C8 8B 44 24 44 83 E8 06 99 F7 F9 85 D2"))
    _branch(code, origin, b"\x0F\x84", active)
    _branch(code, origin, b"\x0F\x85", inactive)

    code[stock_offset] = len(code) - stock_offset - 1
    code.extend(bytes.fromhex("8B 4C 24 40 83 F9 06"))
    _branch(code, origin, b"\x0F\x84", active)
    code.extend(bytes.fromhex("83 F9 12"))
    _branch(code, origin, b"\x0F\x84", active)
    _branch(code, origin, b"\x0F\x85", inactive)
    return code


def apply(image, read_interval):
    for site, stock, active in GATES:
        inactive = site + len(stock)
        thunk = image.add_code(lambda origin: _gate(origin, read_interval, active, inactive), unwind_from=site)
        # Keep Windows unwind on the existing nonvolatile frame.
        entry = bytearray(b"\xF8")  # CLC
        _branch(entry, site, b"\x0F\x83", thunk)  # JNC
        image.patch(site, stock, entry.ljust(len(stock), b"\x90"))
