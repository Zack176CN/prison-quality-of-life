"""Link the optional in-game panel, map selection, and transaction entry."""

from patch_image import near_jump


def apply(image, optional_bindings=None):
    from features.cheat_area.feature import apply as add_area
    from features.cheat_funds.feature import prepare as add_funds
    from features.cheat_panel.feature import apply as add_panel
    from features.cheat_panel.services import prepare as add_services

    no_input = bytes.fromhex("31 c0 c3 90 90")
    input_gate = image.add_code(lambda _: no_input)
    services = add_services(image, optional_bindings)
    area = add_area(image, input_gate, services)
    funds = add_funds(image, services["RunExtendedCheat"])
    panel = add_panel(image, area, funds, suite_symbols=services)

    offset = input_gate - image.new_section_rva
    if image.payload[offset:offset + len(no_input)] != no_input:
        raise ValueError(f"{image.build}: unexpected cheats panel input binding")
    image.payload[offset:offset + len(no_input)] = near_jump(input_gate, panel["CheatPanelInput"])
    return area | panel | services | {"CheatPanelAddFunds": funds}
