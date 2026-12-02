#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "Compatibility.hpp"
#include "Config.hpp"

namespace trade_cycling {

enum class WorldAuthority {
    Unknown,
    LocalIntegratedServer, // Single-player or LAN Host (server logic runs in process)
    RemoteAuthoritative,   // Dedicated Server (BDS), Realm, or LAN Guest
};

enum class CycleBlockReason {
    None,
    ModDisabled,
    ScreenNotOpen,
    IncompatibleBinary,
    ServerAuthorityRequired,
    NotATradeableVillager,
    AlreadyTraded,
    MissingWorkstation,
    InputSlotsOccupied,
    CooldownActive,
    InternalHookMissing,
};

struct TradeSessionSnapshot {
    bool screenOpen{false};
    bool isVillagerEntity{false};
    bool showsProgressBar{false}; // False for Wandering Traders
    int32_t villagerXp{0};
    int32_t villagerLevel{1};
    bool hasJobSite{false};
    bool inputSlotsOccupied{false};
    WorldAuthority authority{WorldAuthority::Unknown};
    void* screenControllerPtr{nullptr};
    void* tradeManagerModelPtr{nullptr};
    void* villagerActorPtr{nullptr};
    void* playerPtr{nullptr};
};

struct CycleResult {
    bool cycled{false};
    CycleBlockReason blockReason{CycleBlockReason::None};
    std::string message;
};

class TradeRefreshEngine {
public:
    void setCompatibility(const CompatibilityReport& report);
    [[nodiscard]] CycleBlockReason checkEligibility(const TradeSessionSnapshot& session,
                                                    const ModConfig& config) const noexcept;
    CycleResult tryCycleTrades(TradeSessionSnapshot& session, const ModConfig& config);

    [[nodiscard]] static std::string_view describeBlockReason(CycleBlockReason reason) noexcept;

private:
    CompatibilityReport mCompatibility;
    uint64_t mLastCycleMs{0};
};

} // namespace trade_cycling
