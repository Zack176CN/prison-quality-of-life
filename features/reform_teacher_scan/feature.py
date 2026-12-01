"""Check instructor type before reading the role flag during reform scheduling."""


CHECK = 0x6DC85C
ORIGINAL = bytes.fromhex(
    "48 63 4E 40 85 C9 78 14 3B 0D 62 BD 72 00 7D 0C "
    "48 69 D1 98 01 00 00 49 03 D0 EB 03 49 8B D0 0F B6 82 98 00 00 00 "
    "D0 E8 A8 01 0F 84 D4 00 00 00 41 3B CA 0F 85 CB 00 00 00"
)
TYPE_FIRST = bytes.fromhex(
    "48 63 4E 40 "              # Load the object's type with the original signed extension.
    "41 3B CA 0F 85 F7 00 00 00 "
    "85 C9 78 14 3B 0D 59 BD 72 00 7D 0C "
    "48 69 D1 98 01 00 00 49 03 D0 EB 03 49 8B D0 0F B6 82 98 00 00 00 "
    "D0 E8 A8 01 0F 84 CB 00 00 00"  # Use the original definition and role flag on matching types.
)


def apply(image) -> None:
    # Both rejections reach the stock next-slot block. Matching objects use
    # the stock instructor availability checks and scheduling order.
    image.patch(CHECK, ORIGINAL, TYPE_FIRST)
