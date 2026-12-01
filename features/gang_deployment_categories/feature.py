"""Add native prisoner sectors for the three gangs and their union."""

from .actor_tile import apply as extend_actor_tiles
from .crisis import apply as add_emergency_categories
from .custom_sector import apply as add_custom_sector_categories
from .food import apply as restrict_automatic_food_assignment
from .housing import apply as extend_housing
from .housing_retention import apply as recheck_gang_housing
from .legacy import apply as enable_legacy_admission
from .overlay import apply as use_native_gang_colors
from .rollcall import apply as extend_roll_call
from .schedule import apply as add_schedule_categories
from .scheduled_search import apply as add_scheduled_search_categories
from .ui import apply as add_deployment_tools
from .weapons_free import apply as extend_weapons_free


def apply(image):
    enable_legacy_admission(image)
    housing_symbols = extend_housing(image)
    recheck_gang_housing(image, housing_symbols)
    extend_actor_tiles(image, housing_symbols)
    restrict_automatic_food_assignment(image)
    use_native_gang_colors(image)
    toolbar_symbols = add_deployment_tools(image)
    add_custom_sector_categories(image)
    action_symbols = add_emergency_categories(image, toolbar_symbols)
    extend_weapons_free(image, action_symbols)
    extend_roll_call(image, action_symbols)
    add_schedule_categories(image)
    add_scheduled_search_categories(image, toolbar_symbols, action_symbols)
