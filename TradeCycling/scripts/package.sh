#!/usr/bin/env bash
set -euo pipefail

ABI="${1:-arm64-v8a}"
BUILD_ROOT="${BUILD_ROOT:-build}"
ANDROID_PLATFORM="${ANDROID_PLATFORM:-android-28}"
GENERATOR="${GENERATOR:-Ninja}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

resolve_ndk() {
  if [[ -n "${ANDROID_NDK_HOME:-}" && -d "${ANDROID_NDK_HOME}" ]]; then
    echo "${ANDROID_NDK_HOME}"
    return 0
  fi
  for sdk_root in "${ANDROID_HOME:-}" "${ANDROID_SDK_ROOT:-}" "${HOME}/.android/sdk" "/usr/local/lib/android/sdk"; do
    if [[ -n "${sdk_root}" && -d "${sdk_root}" ]]; then
      if [[ -d "${sdk_root}/ndk/28.2.13676358" ]]; then
        echo "${sdk_root}/ndk/28.2.13676358"
        return 0
      fi
      if [[ -d "${sdk_root}/ndk" ]]; then
        local latest
        latest="$(ls -1d "${sdk_root}/ndk"/* 2>/dev/null | sort -V | tail -n 1 || true)"
        if [[ -n "${latest}" && -d "${latest}" ]]; then
          echo "${latest}"
          return 0
        fi
      fi
    fi
  done
  echo "Android NDK not found. Set ANDROID_NDK_HOME, ANDROID_HOME, or ANDROID_SDK_ROOT." >&2
  exit 1
}

if [[ "${ABI}" != "arm64-v8a" ]]; then
  echo "Unsupported ABI '${ABI}'. Only arm64-v8a is supported for Minecraft 1.26.66." >&2
  exit 1
fi

CONFIG_BUILD_DIR="${REPO_ROOT}/${BUILD_ROOT}-config"
cmake -S "${REPO_ROOT}" -B "${CONFIG_BUILD_DIR}" -G "${GENERATOR}"
cmake --build "${CONFIG_BUILD_DIR}" --target levi_generate_config
GENERATED_CONFIG_DIR="${CONFIG_BUILD_DIR}/generated-config"

NDK_HOME="$(resolve_ndk)"
TOOLCHAIN_FILE="${NDK_HOME}/build/cmake/android.toolchain.cmake"
BUILD_DIR="${REPO_ROOT}/${BUILD_ROOT}-${ABI}"

cmake -S "${REPO_ROOT}" -B "${BUILD_DIR}" -G "${GENERATOR}" \
  -DCMAKE_TOOLCHAIN_FILE="${TOOLCHAIN_FILE}" \
  -DANDROID_ABI="${ABI}" \
  -DANDROID_PLATFORM="${ANDROID_PLATFORM}" \
  -DANDROID_STL="c++_shared" \
  -DCMAKE_BUILD_TYPE="Release" \
  -DLEVI_PACKAGE_CONFIG_DIR="${GENERATED_CONFIG_DIR}"

cmake --build "${BUILD_DIR}" --target levi_package

echo "Generated package:"
ls -lh "${BUILD_DIR}"/*.levipack
