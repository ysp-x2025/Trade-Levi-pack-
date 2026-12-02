#include "Compatibility.hpp"

#include <fstream>
#include <nlohmann/json.hpp>
#include <pl/Logger.hpp>
#include <pl/memory/Signature.hpp>
#include <pl/memory/Vtable.hpp>

#ifdef __ANDROID__
#include <dlfcn.h>
#endif

namespace trade_cycling {

namespace {

uintptr_t probeEntry(const nlohmann::json& entry, bool debugLogging, pl::log::Logger& logger, const char* name) {
    if (!entry.is_object()) {
        return 0;
    }

    const bool verified = entry.value("verified", false);
    if (!verified) {
        if (debugLogging) {
            logger.debug("Symbol '{}' is marked unverified in signatures_1_26_66.json; skipping unsafe resolution.", name);
        }
        return 0;
    }

    const std::string kind = entry.value("kind", "");
    if (kind == "signature") {
        const std::string pattern = entry.value("pattern", "");
        if (pattern.empty()) {
            return 0;
        }
        const uintptr_t addr = pl::memory::resolveSignature(pattern, kGameLibraryName);
        if (debugLogging) {
            logger.debug("Signature probe '{}' -> 0x{:x}", name, addr);
        }
        return addr;
    }

    if (kind == "vtable") {
        const std::string typeInfo = entry.value("typeinfo", "");
        const std::size_t slot = entry.value("slot", static_cast<std::size_t>(0));
        if (typeInfo.empty()) {
            return 0;
        }
        const uintptr_t addr = pl::memory::resolveVtableFunction(typeInfo, slot, kGameLibraryName);
        if (debugLogging) {
            logger.debug("Vtable probe '{}' ({}[{}]) -> 0x{:x}", name, typeInfo, slot, addr);
        }
        return addr;
    }

    return 0;
}

} // namespace

std::string_view CompatibilityChecker::statusLabel(CompatibilityStatus status) noexcept {
    switch (status) {
        case CompatibilityStatus::Unchecked:
            return "Unchecked";
        case CompatibilityStatus::CompatibleVerified:
            return "Compatible (1.26.66 Verified)";
        case CompatibilityStatus::IncompleteSignatures:
            return "Incomplete 1.26.66 Signatures (Hooks Disabled Safely)";
        case CompatibilityStatus::UnsupportedArchitecture:
            return "Unsupported Architecture (Requires arm64-v8a)";
        case CompatibilityStatus::GameLibraryNotLoaded:
            return "libminecraftpe.so Not Loaded";
        case CompatibilityStatus::VersionMismatch:
            return "Minecraft Version Mismatch (Requires 1.26.66)";
    }
    return "Unknown";
}

CompatibilityReport CompatibilityChecker::probe(const std::filesystem::path& configDir,
                                                bool debugLogging) {
    auto& logger = pl::log::Logger::getOrCreate("TradeCycling");
    CompatibilityReport report;

#if defined(__aarch64__)
    report.detectedAbi = "arm64-v8a";
#else
    report.detectedAbi = "non-arm64";
    report.status = CompatibilityStatus::UnsupportedArchitecture;
    report.summary = "Trade Cycling requires Android arm64-v8a.";
    return report;
#endif

#ifdef __ANDROID__
    void* gameHandle = dlopen("libminecraftpe.so", RTLD_NOLOAD);
    if (!gameHandle) {
        report.status = CompatibilityStatus::GameLibraryNotLoaded;
        report.summary = "libminecraftpe.so is not mapped yet; native hooks skipped.";
        return report;
    }
#endif

    const std::filesystem::path sigPath = configDir / "signatures_1_26_66.json";
    if (!std::filesystem::exists(sigPath)) {
        report.status = CompatibilityStatus::IncompleteSignatures;
        report.summary =
            "Missing signatures_1_26_66.json; refusing to guess memory offsets for Minecraft 1.26.66.";
        logger.warn("{}", report.summary);
        return report;
    }

    nlohmann::json sigJson;
    try {
        std::ifstream in(sigPath, std::ios::binary);
        in >> sigJson;
    } catch (const std::exception& ex) {
        report.status = CompatibilityStatus::IncompleteSignatures;
        report.summary = std::string("Failed to parse signatures_1_26_66.json: ") + ex.what();
        logger.error("{}", report.summary);
        return report;
    }

    const std::string targetVer = sigJson.value("minecraft_version", "");
    if (targetVer != kTargetMinecraftVersion) {
        report.status = CompatibilityStatus::VersionMismatch;
        report.summary = "Signature manifest target version does not match 1.26.66.";
        logger.error("{}", report.summary);
        return report;
    }

    const auto& syms = sigJson.value("symbols", nlohmann::json::object());
    report.symbols.tradeScreenOpenAddr =
        probeEntry(syms.value("Trade2ScreenController_onOpen", nlohmann::json::object()), debugLogging, logger, "Trade2ScreenController_onOpen");
    report.symbols.tradeScreenCloseAddr =
        probeEntry(syms.value("Trade2ScreenController_onLeave", nlohmann::json::object()), debugLogging, logger, "Trade2ScreenController_onLeave");
    report.symbols.tradeManagerInitAddr =
        probeEntry(syms.value("TradeContainerManagerModel_init", nlohmann::json::object()), debugLogging, logger, "TradeContainerManagerModel_init");
    report.symbols.villagerGetOffersAddr =
        probeEntry(syms.value("EconomyTradeableComponent_getOffers", nlohmann::json::object()), debugLogging, logger, "EconomyTradeableComponent_getOffers");
    report.symbols.villagerResupplyTradesAddr =
        probeEntry(syms.value("EconomyTradeableComponent_resupplyTrades", nlohmann::json::object()), debugLogging, logger, "EconomyTradeableComponent_resupplyTrades");
    report.symbols.economyTradeableNotifyAddr =
        probeEntry(syms.value("EconomyTradeableComponent_notifyTrade", nlohmann::json::object()), debugLogging, logger, "EconomyTradeableComponent_notifyTrade");
    report.symbols.updateTradePacketSendAddr =
        probeEntry(syms.value("EconomyTradeableComponent_sendUpdateTradePacket", nlohmann::json::object()), debugLogging, logger, "EconomyTradeableComponent_sendUpdateTradePacket");
    report.symbols.levelIsClientSideAddr =
        probeEntry(syms.value("Level_isClientSide", nlohmann::json::object()), debugLogging, logger, "Level_isClientSide");

    if (report.symbols.hasScreenHooks() && report.symbols.hasServerRefreshPipeline()) {
        report.status = CompatibilityStatus::CompatibleVerified;
        report.summary = "All Minecraft 1.26.66 screen and trade-refresh symbols resolved cleanly.";
    } else {
        report.status = CompatibilityStatus::IncompleteSignatures;
        report.summary =
            "1.26.66 symbol database is unverified or incomplete on this binary; "
            "unsafe hooks were NOT installed. Populate verified ARM64 patterns in config/signatures_1_26_66.json.";
        logger.warn("{}", report.summary);
    }

    return report;
}

} // namespace trade_cycling
