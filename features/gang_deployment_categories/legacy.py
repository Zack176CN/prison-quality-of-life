"""Apply native gang-sector restrictions in both classic and modern gangs."""

import struct

from patch_image import PatchImage, near_jump


GAME = 0xD57900
ROUTE_SITE = 0x540E29
ROUTE_RESUME = 0x540E31
DIRECT_SITE = 0x5C6877
DIRECT_ALLOW = 0x5C6874
DIRECT_RESUME = 0x5C687F
FILTER_SITE = 0x61B657
FILTER_MASK = 0x61B65C
FILTER_DENIED = 0x61B6B2
FILTER_ALLOWED = 0x61B6BF
ROUTE_GATE = 0x61BBD5
ROUTE_CHECK_SECTOR = 0x61BBE4
ROUTE_SKIP_GANGS = 0x61BC04
ROUTE_STOCK = bytes.fromhex("8B 8F F8 0E 00 00 85 C9")
DIRECT_STOCK = bytes.fromhex("8D 42 FE 83 F8 02 76 F5")
ROUTE_GATE_STOCK = bytes.fromhex("48 B8 00 00 00 80 07 00 00 00 48 85 F8 74 20")


def _branch(origin: int, opcode: bytes, target: int) -> bytes:
    return opcode + struct.pack("<i", target - origin - len(opcode) - 4)


def _branch_in_frame(origin: int, target: int) -> bytes:
    # A native-frame E9 may be mistaken for an epilogue by Windows unwind.
    return _branch(origin, b"\x0f\x84", target) + _branch(origin + 6, b"\x0f\x85", target)


def _entry(origin: int, target: int) -> bytes:
    # Both signed sequences recompute flags before any stock consumer.
    return b"\x39\xc0" + _branch(origin + 2, b"\x0f\x84", target)


def _route(origin: int) -> bytes:
    code = bytearray(ROUTE_STOCK[:6])            # mov ecx,[rdi+0xef8]
    code.extend(bytes.fromhex("8D 41 FE 83 F8 02"))  # uint32_t(gang - 2) <= 2
    code.extend(bytes.fromhex("77 24"))          # ja native_test
    code.extend(_branch(origin + len(code), b"\x48\x8b\x05", GAME))
    code.extend(bytes.fromhex(
        "48 85 C0 74 18 "                       # if (!Game) goto native_test
        "48 8B 80 98 01 00 00 48 85 C0 74 0C "   # if (!world) goto native_test
        "83 B8 44 46 00 00 01 75 03 "           # if (world.GangsMode != Legacy) goto native_test
        "83 C1 03 "                             # IDs 2/3/4 -> native route slots 5/6/7
        "85 C9"                                # original test ecx,ecx
    ))
    code.extend(_branch_in_frame(origin + len(code), ROUTE_RESUME))
    return bytes(code)


def _direct(origin: int) -> bytes:
    # r8d is the stock sector mask and edx is the actor gang ID. In Legacy
    # allow the stock admission function to inspect the corresponding slot.
    code = bytearray(DIRECT_STOCK[:6])
    code.extend(_branch(origin + len(code), b"\x0f\x87", DIRECT_RESUME))  # ja stock_check
    code.extend(_branch(origin + len(code), b"\x48\x8b\x05", GAME))
    code.extend(bytes.fromhex(
        "48 85 C0 74 1D "                       # if (!Game) goto stock_allow
        "48 8B 80 98 01 00 00 48 85 C0 74 11 "   # if (!world) goto stock_allow
        "83 B8 44 46 00 00 01 75 08 "           # if (world.GangsMode != Legacy) goto stock_allow
        "83 C2 03"                             # remap legacy membership for the next stock check
    ))
    code.extend(_branch(origin + len(code), b"\xe9", DIRECT_RESUME))
    code.extend(_branch(origin + len(code), b"\xe9", DIRECT_ALLOW))
    return bytes(code)


def _filter(origin: int) -> bytes:
    # Reuse bit 24 from the stock prisoner branch of ActorRouteFlags. Non-prisoner
    # routes and explicit native gang-route flags still follow the stock test.
    code = bytearray.fromhex("75 15")             # jnz native_mask
    code.extend(bytes.fromhex("41 F6 C1 E0"))      # test r9b, gang sector bits
    code.extend(_branch(origin + len(code), b"\x0f\x84", FILTER_ALLOWED))
    code.extend(bytes.fromhex("49 0F BA E2 18"))   # bt r10, prisoner bit
    code.extend(_branch(origin + len(code), b"\x0f\x82", FILTER_DENIED))
    code.extend(_branch(origin + len(code), b"\xe9", FILTER_ALLOWED))
    code[1] = len(code) - 2
    code.extend(bytes.fromhex("83 E1 20"))         # and ecx, 0x20
    code.extend(_branch(origin + len(code), b"\xe9", FILTER_MASK))
    return bytes(code)


def _route_gate(origin: int) -> bytes:
    # A prisoner without gang route flags still needs the native entrance
    # check when crossing into a configured gang district.
    code = bytearray(ROUTE_GATE_STOCK[:-2])
    code.extend(_branch(origin + len(code), b"\x0f\x85", ROUTE_CHECK_SECTOR))
    code.extend(bytes.fromhex("F6 C1 E0"))        # test cl, gang sector bits
    code.extend(_branch(origin + len(code), b"\x0f\x84", ROUTE_SKIP_GANGS))
    code.extend(bytes.fromhex("F7 C7 00 00 00 01")) # test edi, prisoner route bit
    code.extend(_branch(origin + len(code), b"\x0f\x85", ROUTE_CHECK_SECTOR))
    code.extend(_branch(origin + len(code), b"\x0f\x84", ROUTE_SKIP_GANGS))
    return bytes(code)


def apply(image: PatchImage) -> None:
    rva = image.add_code(_route, unwind_from=ROUTE_SITE)
    image.patch(ROUTE_SITE, ROUTE_STOCK, _entry(ROUTE_SITE, rva))
    rva = image.add_code(_direct)
    image.patch(DIRECT_SITE, DIRECT_STOCK, _entry(DIRECT_SITE, rva))
    rva = image.add_code(_filter)
    image.patch(FILTER_SITE, bytes.fromhex("74 66 83 E1 20"), near_jump(FILTER_SITE, rva))
    rva = image.add_code(_route_gate, unwind_from=ROUTE_GATE)
    image.patch(ROUTE_GATE, ROUTE_GATE_STOCK, _entry(ROUTE_GATE, rva).ljust(len(ROUTE_GATE_STOCK), b"\x90"))
