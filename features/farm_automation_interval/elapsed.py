"""Use the policy interval at a native six-hour machine's elapsed-time gate."""

from struct import pack


STOCK_THRESHOLD = 0xB1BB48
STOCK_MINUTES = 360.0
MIN_HOURS = 2
MAX_HOURS = 24


def call(origin, destination):
    return b"\xE8" + pack("<i", destination - origin - 5)


def branch(condition, origin, destination):
    return bytes((0x0F, condition)) + pack("<i", destination - origin - 6)


def threshold_reader(origin, interval_reader):
    # RCX can hold Game. XMM1 and XMM2 hold elapsed time and the world timestamp.
    code = bytes.fromhex("48 83 EC 38 F2 0F 11 4C 24 20 F2 0F 11 54 24 28 48 89 4C 24 30")
    code += call(origin + len(code), interval_reader)
    use_stock = b"\x8D\x48" + pack("<b", -MIN_HOURS) + b"\x83\xF9" + bytes((MAX_HOURS - MIN_HOURS,))
    custom = bytes.fromhex("6B C0 3C F2 0F 2A C0 EB 08")  # Convert hours to game minutes.
    code += use_stock + bytes((0x77, len(custom))) + custom
    load_stock = bytes.fromhex("F2 0F 10 05")
    code += load_stock + pack("<i", STOCK_THRESHOLD - (origin + len(code) + 8))
    return code + bytes.fromhex("F2 0F 10 4C 24 20 F2 0F 10 54 24 28 48 8B 4C 24 30 48 83 C4 38 C3")


def prepare(image, interval_reader):
    if image.read(STOCK_THRESHOLD, 8) != pack("<d", STOCK_MINUTES):
        raise ValueError(f"{image.build}: unexpected original farm machine interval")
    return image.add_code(lambda origin: threshold_reader(origin, interval_reader),
                          unwind=bytes.fromhex("01 04 01 00 04 62 00 00"))


def cycle_gate(origin, threshold, start_cycle, continue_cycle):
    code = call(origin, threshold) + bytes.fromhex("66 0F 2F C8")  # COMISD xmm1, xmm0
    code += branch(0x86, origin + len(code), continue_cycle)
    return code + branch(0x87, origin + len(code), start_cycle)


def apply_gate(image, site, stock_test, continue_cycle, threshold):
    gate = image.add_code(lambda origin: cycle_gate(origin, threshold, site + len(stock_test), continue_cycle),
                          unwind_from=site)
    # CLC/JNC makes this a mid-function branch with the original stack frame.
    enter = b"\xF8" + branch(0x83, site + 1, gate)
    image.patch(site, stock_test, enter.ljust(len(stock_test), b"\x90"))
    return gate
