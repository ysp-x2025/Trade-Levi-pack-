#include "TradeScreen.hpp"

#include <fstream>
#include <span>
#include <pl/Input.hpp>
#include <pl/Logger.hpp>
#include <pl/ModMenu.hpp>

namespace trade_cycling {

namespace {

constexpr std::string_view kModuleId = "trade_cycling";
constexpr std::string_view kRefreshButtonId = "trade_cycling.refresh_button";

constexpr const char* kFallbackRefreshSvg = R"svg(
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64">
  <path fill="#40E08A" d="M16 26 A18 18 0 0 1 46 18 L51 13 L53 27 L39 25 L43 21 A13 13 0 0 0 21 28 Z"/>
  <path fill="#F5C242" d="M48 38 A18 18 0 0 1 18 46 L13 51 L11 37 L25 39 L21 43 A13 13 0 0 0 43 36 Z"/>
</svg>
)svg";

} // namespace

void TradeScreenController::initialize(const std::filesystem::path& modDir, RefreshCallback onRefresh) {
    std::lock_guard<std::mutex> lock(mMutex);
    mOnRefresh = std::move(onRefresh);
    mSession = TradeSessionSnapshot{};
    loadRefreshIcon(modDir);
    mInitialized = true;
}

void TradeScreenController::shutdown() {
    unregisterOverlayButton();
    std::lock_guard<std::mutex> lock(mMutex);
    mSession = TradeSessionSnapshot{};
    mOnRefresh = nullptr;
    mInitialized = false;
}

bool TradeScreenController::loadRefreshIcon(const std::filesystem::path& modDir) {
    mRefreshIconPng.clear();
    const std::filesystem::path iconPath = modDir / "assets" / "refresh_icon.png";
    std::error_code ec;
    if (!std::filesystem::exists(iconPath, ec)) {
        return false;
    }
    std::ifstream in(iconPath, std::ios::binary | std::ios::ate);
    if (!in) {
        return false;
    }
    const auto size = in.tellg();
    if (size <= 0) {
        return false;
    }
    mRefreshIconPng.resize(static_cast<std::size_t>(size));
    in.seekg(0, std::ios::beg);
    in.read(reinterpret_cast<char*>(mRefreshIconPng.data()), size);
    return in.good();
}

void TradeScreenController::onTradeScreenOpened(const TradeSessionSnapshot& snapshot, const ModConfig& config) {
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mSession = snapshot;
        mSession.screenOpen = true;
    }
    if (config.enabled && config.showRefreshButton && config.buttonLocation != ButtonLocation::Hidden) {
        registerOverlayButton(config);
    }
}

void TradeScreenController::onTradeScreenClosed() {
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mSession = TradeSessionSnapshot{};
        mSession.screenOpen = false;
    }
    unregisterOverlayButton();
}

void TradeScreenController::syncConfig(const ModConfig& config) {
    const bool open = isTradeScreenOpen();
    if (!open || !config.enabled || !config.showRefreshButton || config.buttonLocation == ButtonLocation::Hidden) {
        unregisterOverlayButton();
        return;
    }
    unregisterOverlayButton();
    registerOverlayButton(config);
}

bool TradeScreenController::isTradeScreenOpen() const {
    std::lock_guard<std::mutex> lock(mMutex);
    return mSession.screenOpen;
}

TradeSessionSnapshot TradeScreenController::currentSnapshot() const {
    std::lock_guard<std::mutex> lock(mMutex);
    return mSession;
}

void TradeScreenController::updateSnapshot(const TradeSessionSnapshot& snapshot) {
    std::lock_guard<std::mutex> lock(mMutex);
    mSession = snapshot;
}

void TradeScreenController::registerOverlayButton(const ModConfig& config) {
    std::lock_guard<std::mutex> lock(mMutex);
    if (!mInitialized || mButtonRegistered) {
        return;
    }

    const auto surface = pl::modmenu::getHudSurfaceSize();
    float anchorX = 120.0f;
    float anchorY = 64.0f;
    if (surface.width > 0.0f && surface.height > 0.0f) {
        if (config.buttonLocation == ButtonLocation::TopLeft) {
            anchorX = surface.width * 0.34f;
            anchorY = surface.height * 0.14f;
        } else if (config.buttonLocation == ButtonLocation::TopRight) {
            anchorX = surface.width * 0.64f;
            anchorY = surface.height * 0.14f;
        } else if (config.buttonLocation == ButtonLocation::Custom) {
            anchorX = surface.width * 0.50f;
            anchorY = surface.height * 0.14f;
        }
    }
    anchorX += static_cast<float>(config.buttonOffsetX);
    anchorY += static_cast<float>(config.buttonOffsetY);

    pl::modmenu::HudEditorElement hudElement{
        .elementId = std::string(kRefreshButtonId),
        .displayName = "Cycle Trades Button",
        .positionKeyX = "buttonOffsetX",
        .positionKeyY = "buttonOffsetY",
        .snapGroup = "trade_cycling",
        .x = anchorX,
        .y = anchorY,
        .width = 48.0f,
        .height = 48.0f,
        .gridSize = 8.0f,
        .snapThreshold = 12.0f,
        .gridGap = 4.0f,
        .snapFlags = pl::modmenu::HudSnapGrid | pl::modmenu::HudSnapScreenCenter,
    };
    pl::modmenu::submitHudEditorElements(kModuleId, std::span<const pl::modmenu::HudEditorElement>(&hudElement, 1));

    pl::modmenu::ButtonBuilder builder(std::string(kRefreshButtonId), "Cycle Trades");
    builder.moduleId(std::string(kModuleId))
           .modId(std::string(kModuleId))
           .label("Cycle")
           .androidKeyCode(config.keybindKeyCode)
           .behavior(pl::modmenu::ButtonBehavior::Click)
           .defaultVisible(true)
           .stylePreset(pl::modmenu::ButtonStylePreset::Accent)
           .sizeScale(1.1f, 1.1f)
           .onEvent([this](std::string_view, pl::modmenu::ButtonEvent event, float) {
               if (event == pl::modmenu::ButtonEvent::Click && mOnRefresh) {
                   mOnRefresh();
               }
           });

    if (!mRefreshIconPng.empty()) {
        builder.pngIcon(mRefreshIconPng, true);
    } else {
        builder.svgIcon(kFallbackRefreshSvg, true);
    }

    mButtonRegistered = builder.registerButton();
    if (config.debugLogging) {
        pl::log::Logger::getOrCreate("TradeCycling")
            .debug("Trade refresh button registration: {}", mButtonRegistered ? "ok" : "failed");
    }
}

void TradeScreenController::unregisterOverlayButton() {
    std::lock_guard<std::mutex> lock(mMutex);
    if (!mButtonRegistered) {
        return;
    }
    pl::modmenu::unregisterButton(kRefreshButtonId);
    pl::modmenu::submitHudEditorElements(kModuleId, {});
    mButtonRegistered = false;
}

CycleResult TradeScreenController::triggerRefreshFromUi(const ModConfig& config, TradeRefreshEngine& engine) {
    TradeSessionSnapshot snapshot = currentSnapshot();
    auto result = engine.tryCycleTrades(snapshot, config);
    updateSnapshot(snapshot);
    return result;
}

CycleResult TradeScreenController::triggerRefreshFromKeybind(int keyCode,
                                                             bool isKeyDown,
                                                             const ModConfig& config,
                                                             TradeRefreshEngine& engine) {
    if (!isKeyDown || keyCode != config.keybindKeyCode || keyCode == 0) {
        return CycleResult{.cycled = false, .blockReason = CycleBlockReason::None, .message = {}};
    }
    if (!isTradeScreenOpen()) {
        return CycleResult{
            .cycled = false,
            .blockReason = CycleBlockReason::ScreenNotOpen,
            .message = std::string(TradeRefreshEngine::describeBlockReason(CycleBlockReason::ScreenNotOpen)),
        };
    }
    return triggerRefreshFromUi(config, engine);
}

} // namespace trade_cycling
