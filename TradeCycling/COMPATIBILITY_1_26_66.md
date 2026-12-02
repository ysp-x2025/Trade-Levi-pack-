# Minecraft Bedrock 1.26.66 Compatibility & Architecture Report

- **Target Game**: Minecraft Bedrock Edition `1.26.66`
- **Target ABI**: Android `arm64-v8a` (`libminecraftpe.so`)
- **Preloader SDK**: `LiteLDev/preloader-android` tag `0.2.3`
- **Mod ID / Type**: `trade_cycling` / `preload-native`

---

## 1. LeviLauncher Preloader SDK API Verification

All C++ calls in this project were verified directly against `LiteLDev/preloader-android` public headers (`include/pl/*`):

| Capability | Verified SDK Header & Symbol |
| :--- | :--- |
| Mod Entry & Lifecycle | `<pl/Mod.hpp>` — `PL_REGISTER_MOD`, `pl::mod::NativeMod::current()`, `load()`, `enable()`, `disable()`, `unload()` |
| Typed JSON Config | `<pl/Config.hpp>` — `pl::config::ConfigFile<ModConfig>`, `pl::config::Schema<ModConfig>`, `defaultJson()`, `schema()` |
| Mod Menu & Overlay UI | `<pl/ModMenu.hpp>` & `<pl/ModMenuConfig.hpp>` — `ModuleBuilder`, `ButtonBuilder`, `ConfigSchemaBuilder`, `setConfigSchemaJson`, `unregisterButton`, `submitHudEditorElements`, `getHudSurfaceSize` |
| Keybinds & Touch Input | `<pl/Input.hpp>` + `ModMenu.hpp` — `ConfigType::Keybind` + `onKeybind` (default Android `AKEYCODE_C = 31`) |
| Native Hooking & RTTI | `<pl/memory/Hook.hpp>`, `<pl/memory/Signature.hpp>`, `<pl/memory/Vtable.hpp>` — `HookHandle`, `resolveSignature`, `resolveVtableFunction` |

---

## 2. World & Server Compatibility Matrix

Because `preloader-android` runs exclusively inside the **Android client game process**, authority over `MerchantRecipeList` depends on who hosts the simulation:

| Environment | Authority | Status | Technical Explanation |
| :--- | :--- | :--- | :--- |
| **Single-player World** | Local Integrated Server (`ServerLevel` inside client process) | **Supported (pending 1.26.66 signatures)** | Client process owns `EconomyTradeableComponent` & `MerchantRecipeList`; native hooks can regenerate offers and dispatch `UpdateTradePacket` locally. |
| **LAN World (as Host)** | Local Integrated Server (Host device) | **Supported (pending 1.26.66 signatures)** | Host owns server entities and pushes updated `UpdateTradePacket` to connected LAN guests. |
| **LAN World (as Guest)** | Remote Host Device | **Unsupported (Client-Only)** | Guest cannot mutate host entity memory; Bedrock protocol has no vanilla client-to-server "reroll villager offers" packet. |
| **Multiplayer / Realms** | Remote Server | **Unsupported (Client-Only)** | Server is authoritative; modifying client UI memory alone would be a fake visual desync and is intentionally blocked. |
| **Dedicated Server (BDS)** | Remote BDS Process | **Requires Server-Side Plugin** | Requires a companion server mod (e.g. LeviLamina BDS or Endstone plugin) listening for a custom packet/request and regenerating offers server-side. |

---

## 3. Required `libminecraftpe.so` (`1.26.66`) Symbols

To avoid crashing Minecraft with guessed offsets or signatures from other versions, `src/Compatibility.cpp` reads `config/signatures_1_26_66.json` at startup and **refuses to install hooks** unless entries are marked `"verified": true` and resolve cleanly on `libminecraftpe.so`:

1. `Trade2ScreenController_onOpen` — Opens overlay Refresh Button when villager trade screen enters.
2. `Trade2ScreenController_onLeave` — Unregisters overlay Refresh Button immediately when trade screen exits.
3. `TradeContainerManagerModel_init` — Captures active `TradeContainerManagerModel*`, `Player*`, and `EconomyTradeableComponent*` session context.
4. `EconomyTradeableComponent_getOffers` — Reads current `MerchantRecipeList` and `showsProgressBar` / `traderXp` state.
5. `EconomyTradeableComponent_resupplyTrades` — Regenerates villager trade offers without breaking the workstation block.
6. `EconomyTradeableComponent_notifyTrade` — Tracks trade XP / already-traded protection (`villagerXp > 0`).
7. `EconomyTradeableComponent_sendUpdateTradePacket` — Syncs regenerated `MerchantRecipeList` cleanly to UI and LAN clients.
8. `Level_isClientSide` — Distinguishes `LocalIntegratedServer` from `RemoteAuthoritative` sessions.

---

## 4. Test & Verification Ledger

No test below is marked Passed until executed on real hardware / CI:

| Test Item | Status | Notes |
| :--- | :--- | :--- |
| GitHub Actions `arm64-v8a` Build | Pending CI Run | Workflow written at `.github/workflows/build.yml`; not yet executed on GitHub Actions. |
| `libtrade_cycling.so` ELF `aarch64` Validation | Pending CI Run | Verified in CI step via `file`. |
| `.levipack` Archive Import in LeviLauncher | Pending Device Test | Requires Android `arm64-v8a` device with LeviLauncher. |
| Minecraft `1.26.66` Clean Launch | Pending Device Test | Safe fallback active while `signatures_1_26_66.json` is unverified. |
| Mod Menu Detection & Config Save/Load | Pending Device Test | Uses verified `pl::config::ConfigFile` & `pl::modmenu::ModuleBuilder`. |
| Trade Screen Detection & Button Visibility | Pending 1.26.66 Signatures | Needs `Trade2ScreenController` RTTI slot / signature from `1.26.66`. |
| Actual Trade Refresh & Villager Protection | Pending 1.26.66 Signatures | Needs `EconomyTradeableComponent` signatures from `1.26.66`. |
| Dedicated Server Compatibility | Unsupported Client-Only | Requires separate server-side BDS plugin. |
