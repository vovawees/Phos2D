#!/usr/bin/env bash
# Build the Phos2D GDExtension for Linux x86_64.
# Output: addons/phos2d/bin/libphos2d.linux.x86_64.so (drag-and-drop addon layout).
#
# Default target is the portable x86-64-v2 baseline so the .so does not SIGILL
# on older CPUs. For a local build on modern hardware use:
#   PHOS_MARCH=x86-64-v3 ./build/build_linux.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT_DIR="$ROOT/addons/phos2d/bin"
mkdir -p "$OUT_DIR"

python3 "$ROOT/tools/compile_shaders.py"
if [[ ! -f "$ROOT/src/generated/phos_gd_gen.h" ]]; then
    echo "Missing src/generated/phos_gd_gen.h — generate it first:"
    echo "  godot --headless --dump-extension-api   # writes extension_api.json"
    echo "  cp extension_api.json third_party/"
    echo "  python3 tools/gen_bindings.py"
    exit 1
fi

PHOS_MARCH="${PHOS_MARCH:-x86-64-v2}"
CC="${CC:-clang}"
echo "[build_linux] CC=$CC PHOS_MARCH=$PHOS_MARCH"
"$CC" -std=c23 -O3 -flto=thin -march="$PHOS_MARCH" -fPIC -shared -fvisibility=hidden \
    -Wall -Wextra -Wpedantic -Wno-unused-parameter \
    -I"$ROOT/src" -I"$ROOT/third_party" \
    "$ROOT/src/phos_unity.c" \
    -lm -o "$OUT_DIR/libphos2d.linux.x86_64.so"

echo "[OK] Built $OUT_DIR/libphos2d.linux.x86_64.so"
