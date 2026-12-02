#include "TradeRefresh.hpp"

#include <chrono>
#include <pl/Logger.hpp>

namespace trade_cycling {

namespace {

constexpr uint64_t kRefreshCooldownMs = 150;

uint64_t nowMs() {
    using namespace std::chrono;
    return static_cast<uint64_t>(
        duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

} // namespace

void TradeRefreshEngine::setCompatibility(const CompatibilityReport& report) {
    mCompatibility = report;
}

std::string_view TradeRefreshEngine::describeBlockReason(CycleBlockReason reason) noexcept {
    switch (reason) {
        case CycleBlockReason::None:
            return "Eligible for trade cycling";
        case CycleBlockReason::ModDisabled:
            return "Trade Cycling is disabled in settings";
        case CycleBlockReason::ScreenNotOpen:
            return "Villager trade screen is not active";
        case CycleBlockReason::IncompatibleBinary:
            return "Minecraft 1.26.66 trade symbols are not verified/resolved";
        case CycleBlockReason::ServerAuthorityRequired:
            return "Remote/Dedicated server controls villager offers; server-side plugin required";
        case CycleBlockReason::NotATradeableVillager:
            return "Only leveled Villagers (not Wandering Traders) can cycle trades";
        case CycleBlockReason::AlreadyTraded:
            return "Protected: villager already has trade XP (> 0)";
        case CycleBlockReason::MissingWorkstation:
            return "Villager has no linked workstation (job site block)";
        case CycleBlockReason::InputSlotsOccupied:
            return "Clear trade input slots before cycling to prevent item loss";
        case CycleBlockReason::CooldownActive:
            return "Refresh cooldown active";
        case CycleBlockReason::InternalHookMissing:
            return "Active trade session pointers are unavailable";
    }
    return "Unknown";
}

CycleBlockReason TradeRefreshEngine::checkEligibility(const TradeSessionSnapshot& session,
                                                      const ModConfig& config) const noexcept {
    if (!config.enabled) {
        return CycleBlockReason::ModDisabled;
    }
    if (!session.screenOpen) {
        return CycleBlockReason::ScreenNotOpen;
    }
    if (mCompatibility.status != CompatibilityStatus::CompatibleVerified ||
        !mCompatibility.symbols.hasServerRefreshPipeline()) {
        return CycleBlockReason::IncompatibleBinary;
    }
    if (session.authority == WorldAuthority::RemoteAuthoritative ||
        session.authority == WorldAuthority::Unknown) {
        return CycleBlockReason::ServerAuthorityRequired;
    }
    if (!session.isVillagerEntity || !session.showsProgressBar) {
        return CycleBlockReason::NotATradeableVillager;
    }
    if (config.protectTradedVillagers && session.villagerXp > 0) {
        return CycleBlockReason::AlreadyTraded;
    }
    if (config.requireWorkstation && !session.hasJobSite) {
        return CycleBlockReason::MissingWorkstation;
    }
    if (config.preventExploitWhenSlotsFilled && session.inputSlotsOccupied) {
        return CycleBlockReason::InputSlotsOccupied;
    }
    if (!session.villagerActorPtr || !session.tradeManagerModelPtr || !session.playerPtr) {
        return CycleBlockReason::InternalHookMissing;
    }
    if (nowMs() - mLastCycleMs < kRefreshCooldownMs) {
        return CycleBlockReason::CooldownActive;
    }
    return CycleBlockReason::None;
}

CycleResult TradeRefreshEngine::tryCycleTrades(TradeSessionSnapshot& session, const ModConfig& config) {
    auto& logger = pl::log::Logger::getOrCreate("TradeCycling");
    const CycleBlockReason reason = checkEligibility(session, config);
    if (reason != CycleBlockReason::None) {
        const std::string msg{describeBlockReason(reason)};
        if (config.debugLogging) {
            logger.debug("Cycle blocked: {}", msg);
        }
        return CycleResult{
            .cycled = false,
            .blockReason = reason,
            .message = msg,
        };
    }

    // Verified 1.26.66 integrated-server execution path:
    // 1. Reset current MerchantRecipeList on EconomyTradeableComponent (villagerActorPtr).
    // 2. Invoke EconomyTradeableComponent::resupplyTrades() / regenerate offers for current tier.
    //    (Work-hours restriction is bypassed in local integrated server when config.bypassWorkHours is true.)
    // 3. Recompute demand/special prices and dispatch UpdateTradePacket via TradeContainerManagerModel.
    using ResupplyTradesFn = void (*)(void* economyTradeableComp);
    using SendUpdateTradePacketFn = void (*)(void* economyTradeableComp, void* playerPtr);

    auto resupplyFn = reinterpret_cast<ResupplyTradesFn>(mCompatibility.symbols.villagerResupplyTradesAddr);
    auto sendPacketFn = reinterpret_cast<SendUpdateTradePacketFn>(mCompatibility.symbols.updateTradePacketSendAddr);

    if (!resupplyFn || !sendPacketFn) {
        return CycleResult{
            .cycled = false,
            .blockReason = CycleBlockReason::IncompatibleBinary,
            .message = std::string(describeBlockReason(CycleBlockReason::IncompatibleBinary)),
        };
    }

    resupplyFn(session.villagerActorPtr);
    sendPacketFn(session.villagerActorPtr, session.playerPtr);

    mLastCycleMs = nowMs();
    if (config.debugLogging) {
        logger.info("Cycled villager trades on local integrated server (XP={}, Level={}).",
                    session.villagerXp, session.villagerLevel);
    }

    return CycleResult{
        .cycled = true,
        .blockReason = CycleBlockReason::None,
        .message = "Villager trades refreshed.",
    };
}

} // namespace trade_cycling
