#!/usr/bin/env bash
# Phos2D smoke test:
#   1. spirv-val --target-env vulkan1.0 for every active shader
#   2. release build with zero compiler warnings (-Werror syntax check + build log scan)
#   3. Godot run: extension loads, dungeon renders, GPU profiler answers
#   4. paused idle check: CPU pack ~0 ms and GPU tot = 0.000 ms
#
# Godot binary: $GODOT_BIN, else `godot4`/`godot` on PATH. Without a Godot
# binary (or display) steps 3-4 are reported as SKIP and steps 1-2 still gate.
set -uo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
FAIL=0
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT

echo "== 1/4 spirv-val (vulkan1.0) =="
python3 tools/compile_shaders.py > "$TMP/shaders.log" 2>&1 || { cat "$TMP/shaders.log"; FAIL=1; }
for f in src/generated/*.spv; do
    spirv-val --target-env vulkan1.0 "$f" || { echo "spirv-val FAILED: $f"; FAIL=1; }
done
echo "   $(ls src/generated/*.spv | wc -l) shaders validated"

echo "== 2/4 build, 0 warnings =="
BUILD_LOG="$TMP/build.log"
./build/build_linux.sh > "$BUILD_LOG" 2>&1 || { cat "$BUILD_LOG"; FAIL=1; }
if grep -q "warning:" "$BUILD_LOG"; then echo "WARNINGS IN BUILD:"; grep "warning:" "$BUILD_LOG"; FAIL=1; fi
if ! clang -std=c23 -fsyntax-only -Werror -Wall -Wextra -Wpedantic -Wno-unused-parameter \
        -I src -I third_party src/phos_unity.c 2> "$TMP/werror.log"; then
    echo "-Werror syntax check FAILED:"; cat "$TMP/werror.log"; FAIL=1
fi
[[ $FAIL -eq 0 ]] && echo "   clean"

find_godot() {
    if [[ -n "${GODOT_BIN:-}" ]]; then echo "$GODOT_BIN"; return; fi
    command -v godot4 godot 2>/dev/null | head -1 || true
}
GODOT="$(find_godot)"
run_godot() { # <seconds> <log> <scene> -- env passed via environment
    local secs="$1" log="$2" scene="$3"
    if [[ -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]] && command -v xvfb-run >/dev/null 2>&1; then
        timeout "$secs" xvfb-run -a "$GODOT" --path "$ROOT" "$scene" --resolution 1920x1080 > "$log" 2>&1 || true
    else
        timeout "$secs" "$GODOT" --path "$ROOT" "$scene" --resolution 1920x1080 > "$log" 2>&1 || true
    fi
}

if [[ -z "$GODOT" ]]; then
    echo "== 3/4 Godot run == SKIP (no Godot binary; set GODOT_BIN=/path/to/godot)"
    echo "== 4/4 paused idle == SKIP"
else
    echo "== 3/4 Godot load + render (dungeon_showcase, 14s) =="
    run_godot 14 "$TMP/run.log" res://examples/dungeon_showcase/dungeon_showcase.tscn
    grep -q "\[Phos2D\] DEV:" "$TMP/run.log" || { echo "FAIL: no GPU-ready banner"; sed -n '1,40p' "$TMP/run.log"; FAIL=1; }
    grep -q "\[Phos2D\] mode=" "$TMP/run.log" || { echo "FAIL: no FPS/profiler lines"; FAIL=1; }
    if grep -qiE "SCRIPT ERROR|Failed to load.*gdextension|phos2d.*\.so.*(cannot|failed)" "$TMP/run.log"; then
        echo "FAIL: errors in Godot log:"; grep -iE "SCRIPT ERROR|Failed to load" "$TMP/run.log" | head; FAIL=1
    fi
    grep "\[Phos2D\] mode=" "$TMP/run.log" | tail -1 || true

    echo "== 4/4 paused idle (PHOS_PAUSED=1, 9s) =="
    PHOS_PAUSED=1 run_godot 9 "$TMP/paused.log" res://examples/dungeon_showcase/dungeon_showcase.tscn
    LAST="$(grep "\[Phos2D\] mode=" "$TMP/paused.log" | tail -1)"
    echo "   $LAST"
    CPU="$(echo "$LAST" | sed -n 's/.*CPU=\([0-9.]*\)ms.*/\1/p')"
    TOT="$(echo "$LAST" | sed -n 's/.*GPU tot=\([0-9.]*\)ms.*/\1/p')"
    awk "BEGIN{exit !($CPU < 0.05)}" || { echo "FAIL: paused CPU pack $CPU ms not ~0"; FAIL=1; }
    awk "BEGIN{exit !($TOT == 0)}"   || { echo "FAIL: paused GPU tot $TOT ms not 0"; FAIL=1; }
fi

if [[ $FAIL -eq 0 ]]; then echo "SMOKE TEST: PASS"; else echo "SMOKE TEST: FAIL"; exit 1; fi
