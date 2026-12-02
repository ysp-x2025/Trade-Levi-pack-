#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace trade_cycling {

inline constexpr std::string_view kTargetMinecraftVersion = "1.26.66";
inline constexpr std::string_view kTargetAbi = "arm64-v8a";
inline constexpr std::string_view kGameLibraryName = "libminecraftpe.so";

enum class CompatibilityStatus {
    Unchecked,
    CompatibleVerified,
    IncompleteSignatures,
    UnsupportedArchitecture,
    GameLibraryNotLoaded,
    VersionMismatch,
};

struct ResolvedSymbols {
    uintptr_t tradeScreenOpenAddr{};
    uintptr_t tradeScreenCloseAddr{};
    uintptr_t tradeManagerInitAddr{};
    uintptr_t villagerGetOffersAddr{};
    uintptr_t villagerResupplyTradesAddr{};
    uintptr_t economyTradeableNotifyAddr{};
    uintptr_t updateTradePacketSendAddr{};
    uintptr_t levelIsClientSideAddr{};

    [[nodiscard]] bool hasScreenHooks() const noexcept {
        return tradeScreenOpenAddr != 0 && tradeScreenCloseAddr != 0;
    }

    [[nodiscard]] bool hasServerRefreshPipeline() const noexcept {
        return tradeManagerInitAddr != 0 &&
               villagerResupplyTradesAddr != 0 &&
               updateTradePacketSendAddr != 0;
    }
};

struct CompatibilityReport {
    CompatibilityStatus status{CompatibilityStatus::Unchecked};
    std::string targetVersion{std::string(kTargetMinecraftVersion)};
    std::string detectedAbi;
    std::string summary;
    ResolvedSymbols symbols;
};

class CompatibilityChecker {
public:
    static CompatibilityReport probe(const std::filesystem::path& configDir,
                                     bool debugLogging);
    static std::string_view statusLabel(CompatibilityStatus status) noexcept;
};

} // namespace trade_cycling
