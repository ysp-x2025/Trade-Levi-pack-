#pragma once

#include <string>
#include <string_view>

#include <nlohmann/json.hpp>
#include <pl/Config.hpp>

namespace trade_cycling {

enum class ButtonLocation {
    TopLeft,
    TopRight,
    Custom,
    Hidden,
};

struct ModConfig {
    int version = 1;
    bool enabled = true;
    bool showRefreshButton = true;
    ButtonLocation buttonLocation = ButtonLocation::TopLeft;
    int buttonOffsetX = 0;
    int buttonOffsetY = 0;
    int keybindKeyCode = 31; // Android AKEYCODE_C
    bool protectTradedVillagers = true;
    bool requireWorkstation = true;
    bool bypassWorkHours = true;
    bool preventExploitWhenSlotsFilled = true;
    bool debugLogging = false;
};

nlohmann::json makeDefaultConfigJson();
nlohmann::json makeConfigSchemaJson();
std::string buildModMenuSchemaJson(const ModConfig& config);

} // namespace trade_cycling

template <>
struct pl::config::Schema<trade_cycling::ModConfig> {
    static constexpr std::string_view title = "Trade Cycling Configuration";
    static constexpr std::string_view description =
        "Native Bedrock 1.26.66 trade cycling settings for LeviLauncher Android.";

    static constexpr FieldSchema field(std::string_view name) {
        if (name == "version") {
            return {.title = "Config Version", .readOnly = true};
        }
        if (name == "enabled") {
            return {.title = "Enable Mod", .description = "Master toggle for Trade Cycling hooks and logic."};
        }
        if (name == "showRefreshButton") {
            return {.title = "Show Refresh Button", .description = "Display touch refresh button inside the Villager Trade screen."};
        }
        if (name == "buttonLocation") {
            return {.title = "Button Location", .description = "Placement preset: TopLeft, TopRight, Custom, or Hidden."};
        }
        if (name == "buttonOffsetX") {
            return {.title = "Button Offset X", .description = "Horizontal offset in HUD coordinates.", .minimum = -400.0, .maximum = 400.0};
        }
        if (name == "buttonOffsetY") {
            return {.title = "Button Offset Y", .description = "Vertical offset in HUD coordinates.", .minimum = -400.0, .maximum = 400.0};
        }
        if (name == "keybindKeyCode") {
            return {.title = "Keybind KeyCode", .description = "Android KeyEvent keycode (31 = C).", .minimum = 0.0, .maximum = 300.0};
        }
        if (name == "protectTradedVillagers") {
            return {.title = "Protect Traded Villagers", .description = "Prevent cycling trades once villager XP > 0."};
        }
        if (name == "requireWorkstation") {
            return {.title = "Require Workstation", .description = "Require villager to remain linked to a job site block."};
        }
        if (name == "bypassWorkHours") {
            return {.title = "Bypass Work Hours", .description = "Allow trade cycling outside villager scheduled work hours."};
        }
        if (name == "preventExploitWhenSlotsFilled") {
            return {.title = "Anti-Dupe Input Guard", .description = "Block cycling while items remain in trade input slots."};
        }
        if (name == "debugLogging") {
            return {.title = "Debug Logging", .description = "Emit detailed diagnostics to Android logcat."};
        }
        return {};
    }
};
