#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
: "${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME to your Android NDK directory}"
API="${ANDROID_API:-24}"
HOST_TAG="linux-x86_64"
CC="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/$HOST_TAG/bin/aarch64-linux-android${API}-clang"

mkdir -p "$ROOT/addons/phos2d/bin"
python3 "$ROOT/tools/compile_shaders.py"

"$CC" -std=c23 -O3 -flto=thin -fPIC -shared -fvisibility=hidden \
    -I"$ROOT/src" -I"$ROOT/third_party" \
    "$ROOT/src/phos_unity.c" -lm \
    -o "$ROOT/addons/phos2d/bin/libphos2d.android.arm64.so"

echo "[OK] Built $ROOT/addons/phos2d/bin/libphos2d.android.arm64.so"
