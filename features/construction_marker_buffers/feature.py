"""Release temporary OpenGL buffers after the native Clone markers are drawn."""

import struct


VBO_VTABLE = 0xAB6BC8
GL_DELETE_BUFFERS = 0xD25DD8
UNWIND = bytes.fromhex("01 04 01 00 04 42 00 00")  # UWOP_ALLOC_SMALL, 0x28 bytes

DESTRUCTOR_CALLS = (
    (0x4DFF35, "48 8b 03 be 01 00 00 00 8b d6 48 8b cb ff 10", "be 01 00 00 00 8b d6 48 8b cb"),
    (0x4E00CD, "49 8b 06 8b d6 49 8b ce ff 10", "8b d6 49 8b ce"),
)


def cleanup_code(origin):
    def rip_relative(prefix, target):
        instruction = bytes.fromhex(prefix)
        after = origin + len(code) + len(instruction) + 4
        code.extend(instruction + struct.pack("<i", target - after))

    code = bytearray.fromhex("48 83 ec 28")                 # sub rsp, 0x28
    rip_relative("48 8d 05", VBO_VTABLE)                   # lea rax, [vbo_vtable]
    code.extend(bytes.fromhex("48 39 01"))                  # cmp [rcx], rax
    skip_non_vbo = len(code)
    code.extend(bytes.fromhex("75 00"))                     # jne original_destructor
    rip_relative("48 8b 05", GL_DELETE_BUFFERS)             # mov rax, [glDeleteBuffersARB]
    code.extend(bytes.fromhex("48 85 c0"))                  # test rax, rax
    skip_missing_gl = len(code)
    code.extend(bytes.fromhex("74 00"))                     # jz original_destructor
    # Preserve the destructor's arguments in this procedure's incoming home area.
    code.extend(bytes.fromhex("48 89 4c 24 30 89 54 24 38")) # save object and delete flag
    code.extend(bytes.fromhex("48 8d 51 78 b9 04 00 00 00")) # glDeleteBuffers(4, object->names)
    code.extend(bytes.fromhex("ff d0"))                     # call rax
    code.extend(bytes.fromhex("48 8b 4c 24 30 8b 54 24 38")) # restore object and delete flag
    for skip in (skip_non_vbo, skip_missing_gl):
        code[skip + 1] = len(code) - (skip + 2)
    code.extend(bytes.fromhex("48 8b 01 48 83 c4 28 ff 20")) # original virtual destructor
    return code


def apply(image):
    signatures = (
        (VBO_VTABLE, "50 36 14 40 01 00 00 00 90 36 14 40 01 00 00 00"),
        (0x1436ED, "ff 15 e5 26 be 00"),  # The stock VBO cleanup uses this same OpenGL entry.
        (0x4DFF2C, "48 8b 03 48 8b cb ff 50 48"),
        (0x4E00C4, "49 8b 06 49 8b ce ff 50 48"),
    )
    for rva, signature in signatures:
        expected = bytes.fromhex(signature)
        if image.read(rva, len(expected)) != expected:
            raise ValueError(f"{image.build}: unexpected construction buffer layout at RVA 0x{rva:X}")

    helper = image.add_code(cleanup_code, unwind=UNWIND)
    for rva, signature, arguments in DESTRUCTOR_CALLS:
        expected = bytes.fromhex(signature)
        relative_call = b"\xe8" + struct.pack("<i", helper - rva - len(expected))
        image.patch(rva, expected, bytes.fromhex(arguments) + relative_call)
    return helper
