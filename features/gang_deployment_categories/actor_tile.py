"""Apply gang eligibility before native food, task and room reservations."""

from .crisis import branch, redirect


LEGACY_ALLOW = 0x70E22B
NATIVE_ALLOW = 0x70E26C
NATIVE_EPILOGUE = 0x70E2BC
NO_SECTOR_BRANCH = 0x70E249
FIND_SECTOR = 0x70CE50
ROOM_ADMISSION_FALLBACK = 0x6A95EB


def _check_legacy_tile(start, gang_admission):
    # The original classifier already validated this prisoner and saved RBX/RDI.
    # RCX/EDX/R8 still hold the map and destination coordinates on this branch.
    code = bytearray(bytes.fromhex("48 8B 87 98 01 00 00 48 85 C0"))
    code.extend(branch(start + len(code), b"\x0f\x84", NATIVE_ALLOW))
    code.extend(bytes.fromhex("83 B8 44 46 00 00 01"))
    code.extend(branch(start + len(code), b"\x0f\x85", NATIVE_ALLOW))
    code.extend(branch(start + len(code), b"\xe8", FIND_SECTOR))
    code.extend(bytes.fromhex("48 85 C0"))
    code.extend(branch(start + len(code), b"\x0f\x84", NATIVE_ALLOW))
    code.extend(bytes.fromhex("8B 88 CC 01 00 00 F6 C1 E0"))
    code.extend(branch(start + len(code), b"\x0f\x84", NATIVE_ALLOW))
    code.extend(bytes.fromhex("48 8B D3"))
    code.extend(branch(start + len(code), b"\xe8", gang_admission))
    code.extend(bytes.fromhex("48 8B 7C 24 30 84 C0"))
    code.extend(branch(start + len(code), b"\x0f\x84", NATIVE_EPILOGUE))
    code.extend(branch(start + len(code), b"\x0f\x85", NATIVE_EPILOGUE))
    return code


def apply(image, housing_symbols):
    gang_admission = housing_symbols["CanEnterGangHousing"]
    redirect(image, LEGACY_ALLOW, bytes.fromhex("B0 01 48 8B 7C 24 30 48 83 C4 20 5B C3"),
             lambda start: _check_legacy_tile(start, gang_admission))
    # A missing sector from the stock Modern branch needs no gang check.
    image.patch(NO_SECTOR_BRANCH, b"\x74\xe0", b"\x74\x21")
    # The nearby-room search may fall back to admission after its fast tile check fails.
    site = ROOM_ADMISSION_FALLBACK
    image.patch(site, branch(site, b"\xe8", 0x5C6840), branch(site, b"\xe8", gang_admission))
