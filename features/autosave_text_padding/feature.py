"""Batch adjacent save-text padding insertions on the native buffered file stream."""

import struct

from patch_image import PatchImage


INSERT = 0x139220
FILEBUF_VTABLE = 0xA64F88
MAX_INSERTIONS = 64
PADDING_SIZE = 4 * MAX_INSERTIONS
SITES = {
    0x1653D0: "48 8d 15 3d a3 94 00 48 8b cb e8 41 3e fd ff 48 83 ef 01 75 eb",
    0x165410: "48 8d 15 5d a4 94 00 48 8b cb e8 01 3e fd ff 48 83 ef 01 75 eb",
    0x1654D0: "48 8d 15 3d a2 94 00 48 8b cb e8 41 3d fd ff 48 83 ef 01 75 eb",
    0x165520: "48 8d 15 4d a3 94 00 48 8b cb e8 f1 3c fd ff 48 83 ef 01 75 eb",
    0x1656D0: "48 8d 15 3d a0 94 00 48 8b cb e8 41 3b fd ff 48 83 ef 01 75 eb",
}


def _jump_in_frame(origin: int, target: int) -> bytes:
    # Windows treats an out-of-range E9 as a tail epilogue during unwind.
    # Complementary branches retain flags and keep the original frame active.
    return (
        b"\x0f\x84" + struct.pack("<i", target - origin - 6)
        + b"\x0f\x85" + struct.pack("<i", target - origin - 12)
    )


def _emit_padding(origin: int, continuation: int, original: bytes,
                  literal: int, padding_end: int, unit_width: int) -> bytes:
    code = bytearray()
    fallbacks = []

    def emit(instruction):
        code.extend(bytes.fromhex(instruction))

    def relative(instruction, target):
        emit(instruction)
        code.extend(struct.pack("<i", target - (origin + len(code) + 4)))

    def fallback(opcode):
        emit(opcode)
        fallbacks.append(len(code))
        code.append(0)

    emit("48 83 ff")
    code.append(MAX_INSERTIONS)                 # cmp rdi, 64
    fallback("77")                              # ja stock_loop
    emit("48 8b 03 48 63 48 04 48 01 d9")        # ios = stream + signed vbase displacement
    emit("83 79 10 00")                          # Stream state is good.
    fallback("75")
    emit("83 79 14 00")                          # No custom exception mask.
    fallback("75")
    emit("48 83 79 28 00")                       # No width to consume.
    fallback("75")
    emit("48 83 79 50 00")                       # No tied stream to flush.
    fallback("75")
    emit("f7 41 18 02 00 00 00")                 # No per-insertion flush.
    fallback("75")
    emit("48 8b 41 48 48 85 c0")                 # ios.rdbuf
    fallback("74")
    emit("4c 8d 43 08 49 39 c0")                 # Require the stream's own buffer.
    fallback("75")
    relative("48 8d 15", FILEBUF_VTABLE)
    emit("48 39 10")                             # Native basic_filebuf<char> only.
    fallback("75")
    emit("48 89 f8")                             # rax = number of insertions
    if unit_width == 4:
        emit("48 c1 e0 02")
    relative("48 8d 15", padding_end)
    emit("48 29 c2 48 8b cb")                    # Last N spaces of the static string.
    relative("e8", INSERT)
    emit("29 ff")                                 # Stock loop exhausted the count.
    code.extend(_jump_in_frame(origin + len(code), continuation))

    for position in fallbacks:
        struct.pack_into("<b", code, position, len(code) - position - 1)
    relative("48 8d 15", literal)
    emit("48 8b cb")
    relative("e8", INSERT)
    code.extend(original[15:])                    # sub rdi, 1 and repeat the stock loop.
    code.extend(_jump_in_frame(origin + len(code), continuation))
    return bytes(code)


def apply(image: PatchImage) -> None:
    if image.read(0x119AA7, 7) != bytes.fromhex("48 8d 05 da b4 94 00"):
        raise ValueError(f"{image.build}: unexpected native filebuf vtable initializer")

    padding = image.add_code(lambda _: b" " * PADDING_SIZE + b"\x00")
    for site, signature in SITES.items():
        original = bytes.fromhex(signature)
        literal = site + 7 + struct.unpack_from("<i", original, 3)[0]
        text = image.read(literal, 5).split(b"\x00", 1)[0]
        if text not in (b" ", b"    "):
            raise ValueError(f"{image.build}: unexpected save text padding at {site:#x}")
        continuation = site + len(original)
        target = image.add_code(
            lambda rva: _emit_padding(rva, continuation, original, literal, padding + PADDING_SIZE, len(text)),
            unwind_from=site,
        )
        image.patch(site, original, _jump_in_frame(site, target).ljust(len(original), b"\x90"))
