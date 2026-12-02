#pragma once

#include <memory>
#include <optional>
#include <vector>

#include <pl/Mod.hpp>
#include <pl/memory/Hook.hpp>

#include "Compatibility.hpp"
#include "Config.hpp"
#include "TradeRefresh.hpp"
#include "TradeScreen.hpp"

namespace trade_cycling {

class TradeCyclingMod {
public:
    static TradeCyclingMod& instance();

    TradeCyclingMod();

    [[nodiscard]] pl::mod::NativeMod& getSelf() const noexcept { return mSelf; }

    bool load();
    bool enable();
    bool disable();
    bool unload();

    [[nodiscard]] const ModConfig& config() const noexcept { return mConfig; }
    [[nodiscard]] const CompatibilityReport& compatibility() const noexcept { return mCompatibility; }

private:
    void registerModMenu();
    void unregisterModMenu();
    bool installGameHooks();
    void removeGameHooks();
    void handleConfigChange(std::string_view key, std::string_view value);

    pl::mod::NativeMod& mSelf;
    ModConfig mConfig;
    std::optional<pl::config::ConfigFile<ModConfig>> mConfigFile;
    CompatibilityReport mCompatibility;
    TradeRefreshEngine mRefreshEngine;
    TradeScreenController mScreenController;
    std::vector<pl::memory::HookHandle> mHookHandles;
    bool mModMenuRegistered{false};
    bool mKeyCallbackRegistered{false};
    bool mActive{false};
};

} // namespace trade_cycling
