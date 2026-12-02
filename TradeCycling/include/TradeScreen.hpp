#pragma once

#include <filesystem>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

#include "Config.hpp"
#include "TradeRefresh.hpp"

namespace trade_cycling {

class TradeScreenController {
public:
    using RefreshCallback = std::function<CycleResult()>;

    void initialize(const std::filesystem::path& modDir, RefreshCallback onRefresh);
    void shutdown();

    void onTradeScreenOpened(const TradeSessionSnapshot& snapshot, const ModConfig& config);
    void onTradeScreenClosed();
    void syncConfig(const ModConfig& config);

    [[nodiscard]] bool isTradeScreenOpen() const;
    [[nodiscard]] TradeSessionSnapshot currentSnapshot() const;
    void updateSnapshot(const TradeSessionSnapshot& snapshot);

    CycleResult triggerRefreshFromUi(const ModConfig& config, TradeRefreshEngine& engine);
    CycleResult triggerRefreshFromKeybind(int keyCode, bool isKeyDown, const ModConfig& config, TradeRefreshEngine& engine);

private:
    void registerOverlayButton(const ModConfig& config);
    void unregisterOverlayButton();
    bool loadRefreshIcon(const std::filesystem::path& modDir);

    mutable std::mutex mMutex;
    bool mInitialized{false};
    bool mButtonRegistered{false};
    TradeSessionSnapshot mSession{};
    RefreshCallback mOnRefresh;
    std::vector<unsigned char> mRefreshIconPng;
};

} // namespace trade_cycling
