"""Skip the allocation immediately discarded before taking a job snapshot."""


RESERVE_BRANCH = 0x79888B


def apply(image):
    # Both original paths continue at 0x7988F3, which frees the old buffer
    # and clears its capacity and count. The actual snapshot is built after
    # that reset, so reserving and copying the old entries here is redundant.
    image.patch(RESERVE_BRANCH, bytes.fromhex("7E 66"), bytes.fromhex("EB 66"))
