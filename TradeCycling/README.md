# Trade Cycling for LeviLauncher Android (Minecraft Bedrock 1.26.66)

Clean-room C++20 native mod project built on the official **LiteLDev/preloader-android (`0.2.3`)** SDK and **QYCottage/levilauncher-android-mod-template** packaging structure.

> **Important License Notice**: The original Java Edition mod (`henkelmax/trade-cycling`) is licensed under **All Rights Reserved**. No Java source code or original icons (`icon.png`, `cycle_trades.png`) were copied. To use the original mod's exact icon assets, obtain explicit permission from Max Henkel. This repository ships original custom PNG assets (`assets/mod_icon.png`, `assets/refresh_icon.png`).

---

## Project Structure

```text
TradeCycling/
├── .github/workflows/build.yml      # Ubuntu ARM64 NDK + .levipack CI/CD workflow
├── assets/
│   ├── mod_icon.png                 # Custom 256x256 mod icon
│   └── refresh_icon.png             # Custom 64x64 transparent refresh button icon
├── config/
│   └── signatures_1_26_66.json      # Minecraft 1.26.66 arm64-v8a symbol manifest
├── include/
│   ├── Compatibility.hpp            # Binary & signature verification probe
│   ├── Config.hpp                   # Typed pl::config::ConfigFile + Schema
│   ├── TradeCycling.hpp             # PL_REGISTER_MOD lifecycle & ModMenu integration
│   ├── TradeRefresh.hpp             # Trade eligibility, protection & anti-dupe engine
│   └── TradeScreen.hpp              # Trade screen overlay button & keybind controller
├── manifest/
│   └── manifest.json.in             # LeviLauncher preload-native manifest
├── scripts/
│   ├── package.ps1                  # Windows PowerShell ARM64 build script
│   └── package.sh                   # Linux/macOS ARM64 build script
├── src/
│   ├── Compatibility.cpp
│   ├── Config.cpp
│   ├── TradeCycling.cpp
│   ├── TradeRefresh.cpp
│   ├── TradeScreen.cpp
│   ├── config_generator.cpp         # Host config.json & config.schema.json generator
│   └── main.cpp                     # PL_REGISTER_MOD entrypoint
├── CMakeLists.txt
├── COMPATIBILITY_1_26_66.md
├── LICENSE
└── README.md
```

---

## Pre-Release Verification Status (Read Before Installing)

In accordance with strict engineering safety rules:
1. **1.26.66 Binary Symbols (`config/signatures_1_26_66.json`)**: All `libminecraftpe.so` symbols are initialized with `"verified": false` because a `1.26.66` ARM64 APK binary must be inspected locally (e.g. via Ghidra/IDA/objdump) to extract exact byte patterns or RTTI vtable slot indices. Until populated and marked `"verified": true`, `CompatibilityChecker::probe()` **safely skips hook installation** rather than risking a game crash from guessed offsets.
2. **Compilation & CI**: This source tree has not yet been compiled with Android NDK `28.2.13676358` or executed in GitHub Actions inside this sandbox because Android NDK/CMake/Ninja are not present in the web container. Push to GitHub to run `.github/workflows/build.yml`.
3. **Server Compatibility**: See `COMPATIBILITY_1_26_66.md` for why Dedicated Servers and Remote Servers require a server-side plugin (e.g., LeviLamina BDS / Endstone) and cannot be cycled client-side alone.

---

## Building `trade_cycling-0.1.0-arm64-v8a.levipack`

### Option A: GitHub Actions (Recommended)
1. Push the `TradeCycling/` directory as the root of a GitHub repository.
2. Open **Actions → Build Trade Cycling (arm64-v8a)** and run the workflow (or push a tag like `v0.1.0` to attach `.levipack` to a GitHub Release).
3. Download the `trade_cycling-0.1.0-arm64-v8a` artifact containing `trade_cycling-0.1.0-arm64-v8a.levipack` and `libtrade_cycling.so`.

### Option B: Local Linux/macOS Build
Requirements:
- Android SDK + NDK `28.2.13676358` (`ANDROID_HOME` or `ANDROID_NDK_HOME` set)
- CMake `3.22+`
- Ninja
- C++20 host compiler (for `levi_config_generator`)

```bash
chmod +x scripts/package.sh
./scripts/package.sh arm64-v8a
```

Output package: `build-arm64-v8a/trade_cycling-0.1.0-arm64-v8a.levipack`.

### Option C: LeviLauncher Installation
1. Transfer `trade_cycling-0.1.0-arm64-v8a.levipack` to your `arm64-v8a` Android device.
2. Open **LeviLauncher** → **Mods** → **Import**, select the `.levipack` file, and enable **Trade Cycling**.
3. Ensure Minecraft Bedrock **1.26.66** (`arm64-v8a`) is selected.
