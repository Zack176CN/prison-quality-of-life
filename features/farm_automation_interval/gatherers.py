"""Select the original or policy interval before either collector starts a cycle."""

from . import elapsed


INTERVAL_TEST = 0x59B415
STOCK_TEST = bytes.fromhex("66 0F 2F 0D 2B 07 58 00 76 32")
CONTINUE_CURRENT_CYCLE = 0x59B451


def apply(image, interval_reader, *, threshold=None):
    """Leave the collector's power, capacity and active-cycle handling in stock code."""
    if threshold is None:
        threshold = elapsed.prepare(image, interval_reader)
    return elapsed.apply_gate(image, INTERVAL_TEST, STOCK_TEST, CONTINUE_CURRENT_CYCLE, threshold)
