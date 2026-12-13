"""Maintain selected floors after ordinary decay, flooding, inmate dirt and animal droppings."""
from struct import pack

from ..farm_automation_interval.elapsed import branch, call
from patch_image import near_jump


# The writes have completed and the next native instructions establish any
# branch flags they need. The fire, terrain replacement and damage code is separate.
UPDATES = (
    (0x5D1BDA, "F3 0F 10 47 28", True),   # GrowthSystem, RDI is the current cell.
    (0x76C593, "F3 0F 10 41 28", False),  # WaterSystem, RCX is the current cell.
    (0x6381B0, "FF C2 41 3B D3", False),  # PrisonerNeedsSystem, first kind of waste.
    (0x638440, "FF C2 41 3B D3", False),  # PrisonerNeedsSystem, second kind of waste.
    (0x644C59, "FF C2 66 0F 6E C2", False),  # AnimalDroppings.
)


def _preserve_and_clean(origin, callback, cell_in_rdi):
    # All caller-save integer and vector registers are live across some of these
    # mid-loop sites. The only persistent operation is the per-cell rule check.
    code = bytearray(bytes.fromhex("48 81 EC B8 00 00 00"))
    gprs = ((0x48, 0), (0x48, 1), (0x48, 2), (0x4c, 0), (0x4c, 1), (0x4c, 2), (0x4c, 3))
    for n, (rex, reg) in enumerate(gprs):
        code.extend((rex, 0x89, 0x44 | reg << 3, 0x24, 0x20 + 8*n))
    def xmm(op, n):
        return bytes((0x0f, op, 0x84 | n << 3, 0x24)) + pack("<I", 0x58 + 16*n)
    for n in range(6):
        code.extend(xmm(0x11, n))
    if cell_in_rdi:
        code.extend(bytes.fromhex("48 8B CF"))
    code.extend(call(origin + len(code), callback))
    for n in range(6):
        code.extend(xmm(0x10, n))
    for n, (rex, reg) in enumerate(gprs):
        code.extend((rex, 0x8B, 0x44 | reg << 3, 0x24, 0x20 + 8*n))
    return code + bytes.fromhex("48 81 C4 B8 00 00 00 C3")


def region_mask(origin, active, mask):
    return bytes.fromhex("F6 05") + pack("<i", active-origin-7) + bytes((mask,))


def install(image, active, callback, tree_probe):
    wrappers = {
        src: image.add_code(lambda origin: _preserve_and_clean(origin, callback, src),
                            unwind=bytes.fromhex("01 07 02 00 07 01 17 00"))
        for src in (False, True)
    }
    for site, signature, cell_in_rdi in UPDATES:
        stock = bytes.fromhex(signature)
        def body(origin):
            code = region_mask(origin, active, 1)
            code += branch(0x84, origin+len(code), origin+len(code)+11)
            code += call(origin+len(code), wrappers[cell_in_rdi]) + stock
            return code + near_jump(origin+len(code), site+len(stock))
        gate = image.add_code(body, unwind_from=site)
        image.patch(site, stock, near_jump(site, gate).ljust(len(stock), b"\x90"))
    # Tree::Update has chosen a target. Check it before the ordinary occupancy,
    # terrain and construction-clearance predicates, keeping all three in sequence.
    site = 0x745D03
    stock = bytes.fromhex("44 8B 44 B7 04 8B 14 B7")
    def spread(origin):
        code = region_mask(origin, active, 2)
        probe = bytes.fromhex("8B 0C B7 8B 54 B7 04")
        probe += call(origin+len(code)+6+len(probe), tree_probe) + bytes.fromhex("84 C0")
        probe += branch(0x85, origin+len(code)+6+len(probe), 0x745D9C)
        code += branch(0x84, origin+len(code), origin+len(code)+6+len(probe)) + probe + stock
        return code + near_jump(origin+len(code), site+len(stock))
    gate = image.add_code(spread, unwind_from=site)
    image.patch(site, stock, near_jump(site, gate).ljust(len(stock), b"\x90"))
