#include "TradeCycling.hpp"

#include <filesystem>
#include <magic_enum/magic_enum.hpp>
#include <pl/Input.hpp>
#include <pl/ModMenu.hpp>

namespace trade_cycling {

namespace {

constexpr std::string_view kModuleId = "trade_cycling";

void (*gOrigTradeScreenOpen)(void* self) = nullptr;
void (*gOrigTradeScreenClose)(void* self) = nullptr;

TradeScreenController* gActiveScreenController = nullptr;
const ModConfig* gActiveConfig = nullptr;

void hookTradeScreenOpen(void* self) {
    if (gOrigTradeScreenOpen) {
        gOrigTradeScreenOpen(self);
    }
    if (gActiveScreenController && gActiveConfig) {
        TradeSessionSnapshot snapshot{};
        snapshot.screenOpen = true;
        snapshot.screenControllerPtr = self;
        // Entity/model fields are populated by TradeContainerManagerModel hooks when 1.26.66 symbols are verified.
        gActiveScreenController->onTradeScreenOpened(snapshot, *gActiveConfig);
    }
}

void hookTradeScreenClose(void* self) {
    if (gActiveScreenController) {
        gActiveScreenController->onTradeScreenClosed();
    }
    if (gOrigTradeScreenClose) {
        gOrigTradeScreenClose(self);
    }
}

} // namespace

TradeCyclingMod& TradeCyclingMod::instance() {
    static TradeCyclingMod inst;
    return inst;
}

TradeCyclingMod::TradeCyclingMod() : mSelf(*pl::mod::NativeMod::current()) {}

bool TradeCyclingMod::load() {
    auto& self = getSelf();
    auto& logger = self.getLogger();
    logger.info("Loading Trade Cycling {} for Minecraft {}", self.getVersion(), kTargetMinecraftVersion);

    std::error_code ec;
    std::filesystem::create_directories(self.getDataDir(), ec);
    if (ec) {
        logger.error("Failed to create data directory {}: {}", self.getDataDir().string(), ec.message());
        return false;
    }
    std::filesystem::create_directories(self.getConfigDir(), ec);
    if (ec) {
        logger.error("Failed to create config directory {}: {}", self.getConfigDir().string(), ec.message());
        return false;
    }

    mConfigFile.emplace(
        ModConfig{},
        self.getConfigDir() / "config.json",
        self.getConfigDir() / "config.schema.json");
    if (!mConfigFile->load()) {
        logger.warn("Failed to load config.json; defaults applied.");
    }
    mConfig = mConfigFile->value();
    return true;
}

bool TradeCyclingMod::enable() {
    auto& self = getSelf();
    auto& logger = self.getLogger();

    mCompatibility = CompatibilityChecker::probe(self.getConfigDir(), mConfig.debugLogging);
    mRefreshEngine.setCompatibility(mCompatibility);

    mScreenController.initialize(self.getModDir(), [this]() {
        return mScreenController.triggerRefreshFromUi(mConfig, mRefreshEngine);
    });

    gActiveScreenController = &mScreenController;
    gActiveConfig = &mConfig;
    mActive = true;

    registerModMenu();

    if (!mKeyCallbackRegistered) {
        mKeyCallbackRegistered = true;
        pl::input::registerKeyCallback([this](const pl::input::KeyEvent& event) {
            if (!mActive || !mConfig.enabled || !mScreenController.isTradeScreenOpen()) {
                return false;
            }
            const auto result = mScreenController.triggerRefreshFromKeybind(
                event.keyCode, event.isKeyDown, mConfig, mRefreshEngine);
            return result.cycled;
        });
    }

    if (!mConfig.enabled) {
        logger.info("Trade Cycling is disabled in configuration; hooks skipped.");
        return true;
    }

    if (mCompatibility.status == CompatibilityStatus::CompatibleVerified) {
        if (!installGameHooks()) {
            logger.error("Compatibility verified, but hook installation failed; reverting hooks.");
            removeGameHooks();
        }
    } else {
        logger.warn("Compatibility status: {} ({})",
                    CompatibilityChecker::statusLabel(mCompatibility.status),
                    mCompatibility.summary);
    }

    return true;
}

bool TradeCyclingMod::disable() {
    mActive = false;
    removeGameHooks();
    mScreenController.shutdown();
    unregisterModMenu();
    gActiveScreenController = nullptr;
    gActiveConfig = nullptr;
    return true;
}

bool TradeCyclingMod::unload() {
    mActive = false;
    removeGameHooks();
    mScreenController.shutdown();
    unregisterModMenu();
    mConfigFile.reset();
    return true;
}

void TradeCyclingMod::registerModMenu() {
    if (mModMenuRegistered) {
        return;
    }

    const std::string desc = std::string("Cycle villager trades in Trade GUI (Target: MC ") +
                             std::string(kTargetMinecraftVersion) + " | Status: " +
                             std::string(CompatibilityChecker::statusLabel(mCompatibility.status)) + ")";

    pl::modmenu::ModuleBuilder builder(std::string(kModuleId), "Trade Cycling");
    builder.modId(getSelf().getId())
           .description(desc)
           .defaultEnabled(mConfig.enabled)
           .config("showRefreshButton", "Show Refresh Button", pl::modmenu::ConfigType::Toggle,
                   mConfig.showRefreshButton ? "true" : "false")
           .config("buttonLocation", "Button Location", pl::modmenu::ConfigType::Radio,
                   std::string(magic_enum::enum_name(mConfig.buttonLocation)))
           .config("buttonOffsetX", "Offset X", pl::modmenu::ConfigType::SliderInt,
                   std::to_string(mConfig.buttonOffsetX), "-400", "400")
           .config("buttonOffsetY", "Offset Y", pl::modmenu::ConfigType::SliderInt,
                   std::to_string(mConfig.buttonOffsetY), "-400", "400")
           .config("keybindKeyCode", "Cycle Trades Key", pl::modmenu::ConfigType::Keybind,
                   std::to_string(mConfig.keybindKeyCode))
           .config("protectTradedVillagers", "Protect Traded Villagers", pl::modmenu::ConfigType::Toggle,
                   mConfig.protectTradedVillagers ? "true" : "false")
           .config("requireWorkstation", "Require Workstation", pl::modmenu::ConfigType::Toggle,
                   mConfig.requireWorkstation ? "true" : "false")
           .config("bypassWorkHours", "Bypass Work Hours", pl::modmenu::ConfigType::Toggle,
                   mConfig.bypassWorkHours ? "true" : "false")
           .config("preventExploitWhenSlotsFilled", "Anti-Dupe Input Guard", pl::modmenu::ConfigType::Toggle,
                   mConfig.preventExploitWhenSlotsFilled ? "true" : "false")
           .config("debugLogging", "Debug Logging", pl::modmenu::ConfigType::Toggle,
                   mConfig.debugLogging ? "true" : "false")
           .onToggle([this](std::string_view, bool enabled) {
               mConfig.enabled = enabled;
               if (mConfigFile) {
                   mConfigFile->value() = mConfig;
                   mConfigFile->save();
               }
               if (!enabled) {
                   removeGameHooks();
                   mScreenController.onTradeScreenClosed();
               } else if (mCompatibility.status == CompatibilityStatus::CompatibleVerified) {
                   installGameHooks();
               }
           })
           .onConfigChanged([this](std::string_view, std::string_view key, std::string_view value) {
               handleConfigChange(key, value);
           });

    mModMenuRegistered = builder.registerModule();
}

void TradeCyclingMod::unregisterModMenu() {
    if (!mModMenuRegistered) {
        return;
    }
    pl::modmenu::unregisterModule(kModuleId);
    mModMenuRegistered = false;
}

void TradeCyclingMod::handleConfigChange(std::string_view key, std::string_view value) {
    auto parseBool = [](std::string_view v) { return v == "true" || v == "1"; };

    if (key == "showRefreshButton") {
        mConfig.showRefreshButton = parseBool(value);
    } else if (key == "buttonLocation") {
        if (auto parsed = magic_enum::enum_cast<ButtonLocation>(value)) {
            mConfig.buttonLocation = *parsed;
        }
    } else if (key == "buttonOffsetX") {
        try {
            mConfig.buttonOffsetX = std::stoi(std::string(value));
        } catch (...) {
        }
    } else if (key == "buttonOffsetY") {
        try {
            mConfig.buttonOffsetY = std::stoi(std::string(value));
        } catch (...) {
        }
    } else if (key == "keybindKeyCode") {
        try {
            mConfig.keybindKeyCode = std::stoi(std::string(value));
        } catch (...) {
        }
    } else if (key == "protectTradedVillagers") {
        mConfig.protectTradedVillagers = parseBool(value);
    } else if (key == "requireWorkstation") {
        mConfig.requireWorkstation = parseBool(value);
    } else if (key == "bypassWorkHours") {
        mConfig.bypassWorkHours = parseBool(value);
    } else if (key == "preventExploitWhenSlotsFilled") {
        mConfig.preventExploitWhenSlotsFilled = parseBool(value);
    } else if (key == "debugLogging") {
        mConfig.debugLogging = parseBool(value);
    }

    if (mConfigFile) {
        mConfigFile->value() = mConfig;
        mConfigFile->save();
    }
    mScreenController.syncConfig(mConfig);
}

bool TradeCyclingMod::installGameHooks() {
    if (!mHookHandles.empty()) {
        return true;
    }
    if (mCompatibility.status != CompatibilityStatus::CompatibleVerified) {
        return false;
    }

    const auto& syms = mCompatibility.symbols;
    pl::memory::HookHandle openHook(
        reinterpret_cast<pl::memory::FuncPtr>(syms.tradeScreenOpenAddr),
        reinterpret_cast<pl::memory::FuncPtr>(&hookTradeScreenOpen),
        reinterpret_cast<pl::memory::FuncPtr*>(&gOrigTradeScreenOpen));

    pl::memory::HookHandle closeHook(
        reinterpret_cast<pl::memory::FuncPtr>(syms.tradeScreenCloseAddr),
        reinterpret_cast<pl::memory::FuncPtr>(&hookTradeScreenClose),
        reinterpret_cast<pl::memory::FuncPtr*>(&gOrigTradeScreenClose));

    if (!openHook.installed() || !closeHook.installed()) {
        return false;
    }

    mHookHandles.push_back(std::move(openHook));
    mHookHandles.push_back(std::move(closeHook));
    return true;
}

void TradeCyclingMod::removeGameHooks() {
    mHookHandles.clear();
    gOrigTradeScreenOpen = nullptr;
    gOrigTradeScreenClose = nullptr;
}

} // namespace trade_cycling
