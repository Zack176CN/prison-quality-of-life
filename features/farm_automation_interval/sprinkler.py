"""Schedule native crop sprinkler activations using absolute game minutes."""

import struct


SPRINKLER_SITE = 0x628A59
GAME_POINTER = 0xD57900
GATES = (
    (SPRINKLER_SITE, bytes.fromhex("83 F9 06 74 28 83 F9 12 74 23"), 0x628A86),
    (0x628B21, bytes.fromhex("83 F9 06 74 20 83 F9 12 74 1B"), 0x628B46),
)


def _branch(code, origin, opcode, destination):
    displacement = destination - origin - len(code) - len(opcode) - 4
    code.extend(opcode + struct.pack("<i", displacement))


def _gate(origin, read_interval, active, inactive):
    # Keep the original hour in argument home space for the stock fallthrough.
    code = bytearray.fromhex("89 4C 24 40")
    _branch(code, origin, b"\xE8", read_interval)
    code.extend(bytes.fromhex("44 8D 40 E2 41 81 F8") + struct.pack("<I", 24 * 60 - 30))
    use_stock = len(code) + 1
    code.extend(bytes.fromhex("77 00"))

    _branch(code, origin, bytes.fromhex("48 8B 15"), GAME_POINTER)
    code.extend(bytes.fromhex("48 8B 92 98 01 00 00 F2 0F 2C 8A 80 00 00 00 85 C9"))
    invalid_clock = len(code) + 1
    code.extend(bytes.fromhex("78 00"))

    # Phase is measured from 06:00. Normalize the remainder for times before it.
    code.extend(bytes.fromhex("44 8B C0 8D 81 98 FE FF FF 99 41 F7 F8 85 D2 79 03 41 03 D0"))
    # Preserve the one-hour native active window for existing periods.
    # The 30- and 60-minute periods need an inactive window to clear their latch.
    code.extend(bytes.fromhex("B9 3C 00 00 00 41 83 F8 78 7D 05 41 8B C8 D1 E9 3B D1"))
    _branch(code, origin, b"\x0F\x82", active)
    _branch(code, origin, b"\x0F\x83", inactive)

    for offset in (use_stock, invalid_clock):
        code[offset] = len(code) - offset - 1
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
