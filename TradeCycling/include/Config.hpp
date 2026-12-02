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

} // namespace trade_cycling

template <>
struct pl::config::Schema<trade_cycling::ModConfig> {
    static constexpr std::string_view title = "Trade Cycling Configuration";
    static constexpr std::string_view description =
        "Native Bedrock 1.26.66 trade cycling settings for LeviLauncher Android.";

    static constexpr FieldSchema field(std::string_view name) {
        FieldSchema fs{};
        if (name == "version") {
            fs.title = "Config Version";
            fs.readOnly = true;
            return fs;
        }
        if (name == "enabled") {
            fs.title = "Enable Mod";
            fs.description = "Master toggle for Trade Cycling hooks and logic.";
            return fs;
        }
        if (name == "showRefreshButton") {
            fs.title = "Show Refresh Button";
            fs.description = "Display touch refresh button inside the Villager Trade screen.";
            return fs;
        }
        if (name == "buttonLocation") {
            fs.title = "Button Location";
            fs.description = "Placement preset: TopLeft, TopRight, Custom, or Hidden.";
            return fs;
        }
        if (name == "buttonOffsetX") {
            fs.title = "Button Offset X";
            fs.description = "Horizontal offset in HUD coordinates.";
            fs.minimum = -400.0;
            fs.maximum = 400.0;
            return fs;
        }
        if (name == "buttonOffsetY") {
            fs.title = "Button Offset Y";
            fs.description = "Vertical offset in HUD coordinates.";
            fs.minimum = -400.0;
            fs.maximum = 400.0;
            return fs;
        }
        if (name == "keybindKeyCode") {
            fs.title = "Keybind KeyCode";
            fs.description = "Android KeyEvent keycode (31 = C).";
            fs.minimum = 0.0;
            fs.maximum = 300.0;
            return fs;
        }
        if (name == "protectTradedVillagers") {
            fs.title = "Protect Traded Villagers";
            fs.description = "Prevent cycling trades once villager XP > 0.";
            return fs;
        }
        if (name == "requireWorkstation") {
            fs.title = "Require Workstation";
            fs.description = "Require villager to remain linked to a job site block.";
            return fs;
        }
        if (name == "bypassWorkHours") {
            fs.title = "Bypass Work Hours";
            fs.description = "Allow trade cycling outside villager scheduled work hours.";
            return fs;
        }
        if (name == "preventExploitWhenSlotsFilled") {
            fs.title = "Anti-Dupe Input Guard";
            fs.description = "Block cycling while items remain in trade input slots.";
            return fs;
        }
        if (name == "debugLogging") {
            fs.title = "Debug Logging";
            fs.description = "Emit detailed diagnostics to Android logcat.";
            return fs;
        }
        return fs;
    }
};
