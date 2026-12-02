#include "Config.hpp"

#ifndef PL_CONFIG_NO_RUNTIME
#include <magic_enum/magic_enum.hpp>
#include <pl/ModMenuConfig.hpp>
#endif

namespace trade_cycling {

nlohmann::json makeDefaultConfigJson() {
    return pl::config::defaultJson(ModConfig{});
}

nlohmann::json makeConfigSchemaJson() {
    return pl::config::schema(ModConfig{});
}

std::string buildModMenuSchemaJson(const ModConfig& config) {
#ifdef PL_CONFIG_NO_RUNTIME
    (void)config;
    return "{}";
#else
    using namespace pl::modmenu;

    ConfigSchemaBuilder builder;
    builder.category("general", "General", "Core Trade Cycling behavior and status")
           .category("button", "Trade Button", "Refresh button visibility, placement, and keybind")
           .category("safety", "Safety & Rules", "Villager protection, workstation, and anti-exploit rules")
           .defaultCategory("general");

    builder.node({
        .id = "enabled",
        .key = "enabled",
        .category = "general",
        .title = "Enable Trade Cycling",
        .description = "Turns Trade Cycling hooks and overlay button integration on or off.",
        .type = ConfigControlTypeV2::Toggle,
        .defaultValue = "true",
        .currentValue = config.enabled ? "true" : "false",
        .hasCurrentValue = true,
    });

    builder.node({
        .id = "debugLogging",
        .key = "debugLogging",
        .category = "general",
        .title = "Debug Logging",
        .description = "Logs signature probing, trade screen lifecycle, and cycle eligibility.",
        .type = ConfigControlTypeV2::Toggle,
        .defaultValue = "false",
        .currentValue = config.debugLogging ? "true" : "false",
        .hasCurrentValue = true,
        .advanced = true,
    });

    builder.node({
        .id = "showRefreshButton",
        .key = "showRefreshButton",
        .category = "button",
        .title = "Show Refresh Button",
        .description = "Displays the touch-friendly refresh button while a Villager Trade screen is open.",
        .type = ConfigControlTypeV2::Toggle,
        .defaultValue = "true",
        .currentValue = config.showRefreshButton ? "true" : "false",
        .hasCurrentValue = true,
    });

    builder.node({
        .id = "buttonLocation",
        .key = "buttonLocation",
        .category = "button",
        .title = "Button Position",
        .description = "Choose where the Refresh Button anchors in the Trade Screen.",
        .type = ConfigControlTypeV2::Choice,
        .choiceStyle = ConfigChoiceStyleV2::Segmented,
        .defaultValue = "TopLeft",
        .currentValue = std::string(magic_enum::enum_name(config.buttonLocation)),
        .hasCurrentValue = true,
        .options = {
            {.value = "TopLeft", .label = "Top Left"},
            {.value = "TopRight", .label = "Top Right"},
            {.value = "Custom", .label = "Custom"},
            {.value = "Hidden", .label = "Hidden"},
        },
    });

    builder.node({
        .id = "buttonOffsetX",
        .key = "buttonOffsetX",
        .category = "button",
        .title = "Horizontal Offset",
        .description = "Fine-tune button X offset on the HUD surface.",
        .type = ConfigControlTypeV2::SliderInt,
        .defaultValue = "0",
        .currentValue = std::to_string(config.buttonOffsetX),
        .hasCurrentValue = true,
        .minValue = "-400",
        .maxValue = "400",
        .step = "4",
        .unit = "px",
    });

    builder.node({
        .id = "buttonOffsetY",
        .key = "buttonOffsetY",
        .category = "button",
        .title = "Vertical Offset",
        .description = "Fine-tune button Y offset on the HUD surface.",
        .type = ConfigControlTypeV2::SliderInt,
        .defaultValue = "0",
        .currentValue = std::to_string(config.buttonOffsetY),
        .hasCurrentValue = true,
        .minValue = "-400",
        .maxValue = "400",
        .step = "4",
        .unit = "px",
    });

    builder.node({
        .id = "keybindKeyCode",
        .key = "keybindKeyCode",
        .category = "button",
        .title = "Cycle Trades Keybind",
        .description = "Hardware keyboard keybind (default Android KEYCODE_C = 31).",
        .type = ConfigControlTypeV2::Keybind,
        .defaultValue = "31",
        .currentValue = std::to_string(config.keybindKeyCode),
        .hasCurrentValue = true,
    });

    builder.node({
        .id = "protectTradedVillagers",
        .key = "protectTradedVillagers",
        .category = "safety",
        .title = "Protect Traded Villagers",
        .description = "Blocks cycling once a villager has accumulated XP (> 0).",
        .type = ConfigControlTypeV2::Toggle,
        .defaultValue = "true",
        .currentValue = config.protectTradedVillagers ? "true" : "false",
        .hasCurrentValue = true,
    });

    builder.node({
        .id = "requireWorkstation",
        .key = "requireWorkstation",
        .category = "safety",
        .title = "Require Workstation",
        .description = "Requires the villager to remain linked to a job site block.",
        .type = ConfigControlTypeV2::Toggle,
        .defaultValue = "true",
        .currentValue = config.requireWorkstation ? "true" : "false",
        .hasCurrentValue = true,
    });

    builder.node({
        .id = "bypassWorkHours",
        .key = "bypassWorkHours",
        .category = "safety",
        .title = "Bypass Work Hours",
        .description = "Allows cycling trades outside scheduled villager work hours (local world host only).",
        .type = ConfigControlTypeV2::Toggle,
        .defaultValue = "true",
        .currentValue = config.bypassWorkHours ? "true" : "false",
        .hasCurrentValue = true,
    });

    builder.node({
        .id = "preventExploitWhenSlotsFilled",
        .key = "preventExploitWhenSlotsFilled",
        .category = "safety",
        .title = "Anti-Dupe Input Guard",
        .description = "Prevents cycling while items remain inside the trade input slots.",
        .type = ConfigControlTypeV2::Toggle,
        .defaultValue = "true",
        .currentValue = config.preventExploitWhenSlotsFilled ? "true" : "false",
        .hasCurrentValue = true,
    });

    return builder.toJson();
#endif
}

} // namespace trade_cycling
