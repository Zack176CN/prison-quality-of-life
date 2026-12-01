"""Adjust the native elapsed timers for the automatic harvester and scythe."""

from . import elapsed


HARVESTER_SITE = 0x58DAB9
SCYTHE_SITE = 0x58FF9B
SITES = (
    (HARVESTER_SITE, bytes.fromhex("66 0F 2F 0D 87 E0 58 00 76 14"), 0x58DAD7),
    (SCYTHE_SITE, bytes.fromhex("66 0F 2F 0D A5 BB 58 00 76 1B"), 0x58FFC0),
)


def apply(image, read_interval, threshold=None):
    if threshold is None:
        threshold = elapsed.prepare(image, read_interval)
    for site, stock, inactive in SITES:
        elapsed.apply_gate(image, site, stock, inactive, threshold)
