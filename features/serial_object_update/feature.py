"""Reuse unchanged definition lookups and a satisfied worker update guard."""


WORLD_DEFINITION = (
    "48 63 43 40 85 C0 78 18 3B 05 87 CA 64 00 7D 10 48 69 C0 98 01 00 00 "
    "48 03 05 4B 11 63 00 EB 07 48 8B 05 42 11 63 00 8B 80 98 00 00 00 48 C1 E8 0C A8 01 74 0C"
)
# Resolve into RCX for the no-callback path. The callback path still resolves
# the definition again after calling the original virtual function.
WORLD_REUSE = (
    "48 63 4B 40 85 C9 78 18 3B 0D 87 CA 64 00 7D 10 48 69 C9 98 01 00 00 "
    "48 03 0D 4B 11 63 00 EB 07 48 8B 0D 42 11 63 00 8B 81 98 00 00 00 48 C1 E8 0C A8 01 74 33"
)

DEPTH_LOOKUPS = (
    (0x7D921D, "85 FF 78 18 3B 3D A5 F3 62 00 7D 10 48 69 CF 98 01 00 00 48 03 0D 69 3A 61 00 "
               "EB 07 48 8B 0D 60 3A 61 00"),
    (0x7D9471, "85 FF 78 18 3B 3D 51 F1 62 00 7D 10 48 69 CF 98 01 00 00 48 03 0D 15 38 61 00 "
               "EB 07 48 8B 0D 0C 38 61 00"),
)
WORKER_GUARD = "0F 2F 63 68 77 0C F7 83 E8 09 00 00 00 00 00 04 74 0D"


def apply(image):
    image.patch(0x7BBB37, bytes.fromhex(WORLD_DEFINITION), bytes.fromhex(WORLD_REUSE))

    # The first lookup already resolved the captured type into nonvolatile RSI.
    # Keep the later fresh type read, distinct carrier lookups and all depth math.
    for site, signature in DEPTH_LOOKUPS:
        original = bytes.fromhex(signature)
        reuse = bytes.fromhex("48 8B CE EB 1E")  # mov rcx,rsi; jump to the original flag load
        image.patch(site, original, reuse + original[len(reuse):])

    # Earlier equivalent guards dominate this block. The intervening callees
    # only read the tested fields and preserve the threshold in XMM4.
    original = bytes.fromhex(WORKER_GUARD)
    image.patch(0x791368, original, b"\xeb\x10" + original[2:])
