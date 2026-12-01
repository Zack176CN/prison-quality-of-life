"""Apply the saved agricultural policy to the native automation schedules."""

from .gatherers import apply as set_gatherer_interval
from .harvesters import apply as set_harvester_interval
from .sprinkler import apply as set_sprinkler_interval
from .elapsed import prepare as prepare_elapsed_threshold


def apply(image, interval_reader):
    set_sprinkler_interval(image, interval_reader)
    threshold = prepare_elapsed_threshold(image, interval_reader)
    set_gatherer_interval(image, interval_reader, threshold=threshold)
    set_harvester_interval(image, interval_reader, threshold=threshold)
