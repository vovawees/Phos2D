#!/usr/bin/env bash
# Build the Phos2D GDExtension for Windows x86_64 (MinGW-w64 cross-compile).
# Output: addons/phos2d/bin/phos2d.windows.x86_64.dll
#
# Requirements: clang with a MinGW-w64 target, or x86_64-w64-mingw32-gcc
# (Arch: `pacman -S mingw-w64-gcc` / `mingw-w64-clang`; Debian/Ubuntu:
# `apt install gcc-mingw-w64-x86-64 clang-mingw-w64` — name varies by distro).
# On native Windows use build/build_win_clang.ps1 (LLVM-MinGW) instead.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT_DIR="$ROOT/addons/phos2d/bin"
mkdir -p "$OUT_DIR"

PY="${PYTHON:-python3}"
command -v "$PY" >/dev/null 2>&1 || PY=python
"$PY" "$ROOT/tools/compile_shaders.py"
if [[ ! -f "$ROOT/src/generated/phos_gd_gen.h" ]]; then
    echo "Missing src/generated/phos_gd_gen.h — run tools/gen_bindings.py first (see CONTRIBUTING.md)."
    exit 1
fi

OUT="$OUT_DIR/phos2d.windows.x86_64.dll"
if command -v x86_64-w64-mingw32-clang >/dev/null 2>&1; then
    echo "[build_windows] using x86_64-w64-mingw32-clang"
    x86_64-w64-mingw32-clang -std=c23 -O3 -flto=thin -fPIC -shared -fvisibility=hidden \
        -Wall -Wextra -Wpedantic -Wno-unused-parameter \
        -I"$ROOT/src" -I"$ROOT/third_party" \
        "$ROOT/src/phos_unity.c" -o "$OUT"
elif command -v x86_64-w64-mingw32-gcc >/dev/null 2>&1; then
    echo "[build_windows] using x86_64-w64-mingw32-gcc"
    x86_64-w64-mingw32-gcc -std=c23 -O3 -flto -fPIC -shared -fvisibility=hidden \
        -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation \
        -I"$ROOT/src" -I"$ROOT/third_party" \
        "$ROOT/src/phos_unity.c" -o "$OUT"
else
    echo "ERROR: install MinGW-w64 (x86_64-w64-mingw32-clang or -gcc) first." >&2
    exit 1
fi

echo "[OK] Built $OUT"
