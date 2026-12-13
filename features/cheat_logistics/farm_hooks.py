"""Connect farm rules at the stock harvest decision and both collector radius lookups."""

from struct import pack, unpack
from ..farm_automation_interval.elapsed import branch, call
from patch_image import near_jump


REGROW_SITE = 0x59345A
REGROW_STOCK = bytes.fromhex("48 8B 83 68 02 00 00 80 78 18 00 74 18")
KEEP_PLANT = 0x59347F
SCAN_RADIUS_SITE = 0x59BBF5
SCAN_STOCK = bytes.fromhex("81 79 40 A3 01 00 00 75 0A F3 0F 10 1D EA FD 57 00 EB 08 F3 0F 10 1D B4 FF 57 00")
DISPLAY_RADIUS_SITE = 0x59BD89
DISPLAY_STOCK = bytes.fromhex("81 F9 A3 01 00 00 75 0A F3 0F 10 1D 57 FC 57 00 EB 08 F3 0F 10 1D 21 FE 57 00")
ELAPSED_SITE = 0x59B40E
ELAPSED_STOCK = bytes.fromhex("0F 28 CA F2 0F 5C C8")
WATER_RADIUS_SITE = 0x628DC9
WATER_RADIUS_STOCK = bytes.fromhex("F3 0F 10 35 4F 2B 4F 00 4C 8B F1")
WATER_PREVIEW_SITE = 0x6292DB
WATER_PREVIEW_STOCK = bytes.fromhex("F3 0F 10 1D E1 28 4F 00")
WATER_CORNER_SITE = 0x62930E
WATER_CORNER_STOCK = bytes.fromhex("F3 0F 5C 15 0A 26 4F 00 F3 0F 5C 0D 02 26 4F 00")


def _regrow(origin, probe):
    # Perennials already use KEEP_PLANT. Only annuals need the per-prison check.
    code = REGROW_STOCK[:11] + branch(0x84, origin + 11, KEEP_PLANT)
    code += bytes.fromhex("48 8B CB")  # crop in RBX
    code += call(origin + len(code), probe) + bytes.fromhex("84 C0")
    code += branch(0x84, origin + len(code), REGROW_SITE + len(REGROW_STOCK))
    return code + REGROW_STOCK[:7] + near_jump(origin + len(code) + 7, KEEP_PLANT)


def _elapsed(origin, probe, site):
    # The native update keeps the collector in RBX and game in RDI. Reload the
    # original time operands after the C callback, also restoring live XMM2.
    code = bytes.fromhex("48 8B CB") + call(origin + 3, probe)
    if site == ELAPSED_SITE:
        code += bytes.fromhex("48 8B 97 98 01 00 00")  # collector keeps Game in RDI
    else:
        code += bytes.fromhex("48 8B 0D") + pack("<i", 0xD57900 - (origin + len(code) + 7))
        code += bytes.fromhex("48 8B 91 98 01 00 00")  # scythe keeps Game live in RCX
    code += bytes.fromhex("F2 0F 10 92 80 00 00 00 F3 0F 10 83")
    code += pack("<I", {ELAPSED_SITE: 0x250, 0x58FF94: 0x258, 0x58DAB2: 0x260}[site]) + bytes.fromhex("0F 5A C0") + ELAPSED_STOCK
    # 2048 exceeds both the stock 360-minute and maximum 1440-minute interval.
    code += bytes.fromhex("84 C0 74 09 B8 00 08 00 00 F2 0F 2A C8")
    return code + near_jump(origin + len(code), site + len(ELAPSED_STOCK))


def _water_radius(origin, get_radius):
    # The native area enumerator has already saved XMM6; R14 retains the device.
    code = bytes.fromhex("4C 8B F1 B9 8B 01 00 00")
    code += call(origin + len(code), get_radius)
    code += bytes.fromhex("0F 28 F0 F3 41 0F 10 56 48 0F 28 C2")
    return code + near_jump(origin + len(code), WATER_RADIUS_SITE + len(WATER_RADIUS_STOCK))


def _water_preview(origin, get_radius):
    # The rectangle covers (2*radius+1) tiles around its centered placement tile.
    # Preserve packed XY for the drawing code and recover its stack base in R11.
    code = bytes.fromhex("48 89 4C 24 70 B9 8B 01 00 00")
    code += call(origin + len(code), get_radius)
    code += bytes.fromhex("48 8B 4C 24 70 4C 8D 5C 24 58 0F 28 E0 0F 28 D8 F3 0F 58 D8")
    code += bytes.fromhex("B8 01 00 00 00 F3 0F 2A E8 F3 0F 58 DD")
    return code + near_jump(origin + len(code), WATER_PREVIEW_SITE + len(WATER_PREVIEW_STOCK))


def install(image, entries, settings):
    scythe_delta = settings + 16
    # Crop visitor only, after the physical obstruction visitor approved this step.
    site=0x58E114
    stock=bytes.fromhex("48 8b 01 ff 50 10")
    def rail_crop(origin):
        code=bytes.fromhex("49 89 d8 45 89 f1")  # R8=device, R9D=stock lateral index.
        code+=call(origin+len(code),entries["CheatVisitRailCropTile"])
        return code+near_jump(origin+len(code),site+len(stock))
    gate=image.add_code(rail_crop,unwind_from=site)
    image.patch(site,stock,near_jump(site,gate).ljust(len(stock),b"\x90"))
    # Reproduce the original 1440-minute comparison. The live crop in R10 is
    # saved outside Win64's shadow space, and Game in RCX is restored for the
    # stock fertilizer lookup. The original dry return remains intact.
    dry_site = 0x591C2E
    dry_stock = bytes.fromhex("0f 2f 05 63 a2 58 00 72 08")
    def dry_growth(origin):
        limit = dry_site + 7 + unpack("<i",dry_stock[3:7])[0]
        code = bytes.fromhex("0f 2f 05") + pack("<i",limit-origin-7)
        code += branch(0x82,origin+len(code),0x591C3F)
        # High byte of FarmRules.options holds DryVegetables and DryFieldCrops.
        code += bytes.fromhex("f6 05") + pack("<i",settings+61-(origin+len(code)+7)) + b"\x03"
        code += branch(0x84,origin+len(code),0x591C37)
        code += bytes.fromhex("4c 89 54 24 20 49 8b ca")
        code += call(origin+len(code),entries["CheatGrowDryCrop"])
        code += bytes.fromhex("4c 8b 54 24 20 84 c0")
        code += branch(0x84,origin+len(code),0x591C37)
        code += bytes.fromhex("48 8b 0d") + pack("<i",0xD57900-(origin+len(code)+7))
        return code + near_jump(origin+len(code),0x591C3F)
    gate = image.add_code(dry_growth,unwind_from=dry_site)
    image.patch(dry_site,dry_stock,near_jump(dry_site,gate).ljust(len(dry_stock),b"\x90"))
    site = 0x5933B2
    epilogue = bytes.fromhex("48 83 C4 70 5B")
    stock = epilogue + near_jump(site+len(epilogue), 0x7BAAF0)
    def harvest(origin):
        # Preserve the source plant as the fourth argument while returning the
        # caller's original nonvolatile RBX and original stack to World::Add.
        code = bytes.fromhex("4C 8B CB") + epilogue
        return code + near_jump(origin+len(code), entries["CheatStoreHarvest"])
    gate = image.add_code(harvest, unwind_from=site)
    image.patch(site, stock, near_jump(site, gate).ljust(len(stock), b"\x90"))
    for site in (0x59B3C9, 0x58FF31, 0x58DA71):
        image.patch(site, call(site, 0x52DFB0), call(site, entries["CheatUpdateFarmPower"]))
    gate = image.add_code(lambda origin: _regrow(origin, entries["CheatRegrowsAfterHarvest"]), unwind_from=REGROW_SITE)
    image.patch(REGROW_SITE, REGROW_STOCK, near_jump(REGROW_SITE, gate).ljust(len(REGROW_STOCK), b"\x90"))
    stock = bytes.fromhex("8B 00 89 83 44 02 00 00")
    image.patch(KEEP_PLANT, stock, bytes.fromhex("48 8B CB") + call(KEEP_PLANT + 3, entries["CheatResetPerennial"]))
    for site in (ELAPSED_SITE, 0x58FF94, 0x58DAB2):
        gate = image.add_code(lambda origin: _elapsed(origin, entries["CheatFarmDeviceCanRestart"], site), unwind_from=site)
        image.patch(site, ELAPSED_STOCK, near_jump(site, gate).ljust(len(ELAPSED_STOCK), b"\x90"))
    # Both the working scanner and the game's coverage preview use the same rule.
    for site, stock, prefix, suffix in (
        (SCAN_RADIUS_SITE, SCAN_STOCK, bytes.fromhex("8B 4D 40"), bytes.fromhex("48 8B CD")),
        (DISPLAY_RADIUS_SITE, DISPLAY_STOCK, b"", b""),
    ):
        replacement = prefix + call(site + len(prefix), entries["CheatFarmDeviceRadius"])
        replacement += bytes.fromhex("0F 28 D8") + suffix
        image.patch(site, stock, replacement.ljust(len(stock), b"\x90"))
    for site, stock, make in ((WATER_RADIUS_SITE, WATER_RADIUS_STOCK, _water_radius),
                              (WATER_PREVIEW_SITE, WATER_PREVIEW_STOCK, _water_preview)):
        gate = image.add_code(lambda origin: make(origin, entries["CheatFarmDeviceRadius"]), unwind_from=site)
        image.patch(site, stock, near_jump(site, gate).ljust(len(stock), b"\x90"))
    # XMM4 carries the same radius from the preview helper to the rectangle origin.
    image.patch(WATER_CORNER_SITE, WATER_CORNER_STOCK,
                bytes.fromhex("F3 0F 5C D4 F3 0F 5C CC").ljust(len(WATER_CORNER_STOCK), b"\x90"))
    # Adjust exactly the scythe's crop coverage test, working scan, preview width and corners.
    for site, signature, change in (
        (0x58FE67, "F3 0F 10 2D B1 BA 58 00", scythe_delta),
        (0x5901F9, "F3 0F 10 1D 1F B7 58 00", scythe_delta),
        (0x5905D7, "F3 0F 10 1D E5 B5 58 00", scythe_delta + 4),
        (0x59060A, "F3 0F 5C 0D DE B3 58 00", scythe_delta),
        (0x590612, "F3 0F 5C 15 D6 B3 58 00", scythe_delta),
    ):
        stock = bytes.fromhex(signature)
        original = site + len(stock) + unpack("<i", stock[4:])[0]
        def adjust(origin):
            # Native MOVSS loads the base extent; native SUBSS subtracts the base corner.
            code = stock[:4] + pack("<i", original - origin - 8)
            opcode = 0x58 if stock[2] == 0x10 else 0x5C
            code += bytes((0xF3, 0x0F, opcode, stock[3])) + pack("<i", change - origin - 16)
            return code + near_jump(origin + len(code), site + len(stock))
        gate = image.add_code(adjust, unwind_from=site)
        image.patch(site, stock, near_jump(site, gate).ljust(len(stock), b"\x90"))
