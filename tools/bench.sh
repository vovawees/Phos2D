#!/usr/bin/env bash
# Phos2D benchmark runner — real runs on local hardware, median-of-lines stats.
#
# Compares, at 1920x1080 window (vsync off):
#   * Vanilla Godot PointLight2D PCF13 (tests/vanilla_cmp: 11 lights, 57 occluders)
#   * Phos2D mode=0 / mode=1 (dungeon_showcase)
#   * Phos2D max stress: 64 hero + 256 dyn + 2000 sparks (examples/stress_test preset 3)
#   * Phos2D direct-light micro-breakdown via PHOS_BENCH_FLAGS=0/8/16/32/64
#   * Phos2D paused idle (PHOS_PAUSED=1)
#   * Vanilla vs Phos2D matrix: vanilla shadow filter off/pcf5/pcf13,
#     vanilla light-count scaling 32/64, Phos2D ablation (GI off, polar off)
#
# Prints a Markdown table and saves it to dist/bench-<timestamp>.md.
# Godot binary: $GODOT_BIN, else `godot4`/`godot` on PATH.
# Durations (seconds, incl. startup): BENCH_SECS (default 12), FLAGS_SECS (default 7).
set -uo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
mkdir -p dist
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
BENCH_SECS="${BENCH_SECS:-12}"
FLAGS_SECS="${FLAGS_SECS:-7}"

find_godot() {
    if [[ -n "${GODOT_BIN:-}" ]]; then echo "$GODOT_BIN"; return; fi
    command -v godot4 godot 2>/dev/null | head -1 || true
}
GODOT="$(find_godot)"
if [[ -z "$GODOT" ]]; then
    echo "ERROR: no Godot binary found. Set GODOT_BIN=/path/to/godot (Godot 4.8)." >&2
    exit 1
fi
echo "Using Godot: $GODOT ($("$GODOT" --version 2>/dev/null | head -1))" >&2

run_godot() { # <secs> <log> <scene> ; env vars inherited
    local secs="$1" log="$2" scene="$3"
    if [[ -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]] && command -v xvfb-run >/dev/null 2>&1; then
        timeout "$secs" xvfb-run -a "$GODOT" --path "$ROOT" "$scene" --resolution 1920x1080 > "$log" 2>&1 || true
    else
        timeout "$secs" "$GODOT" --path "$ROOT" "$scene" --resolution 1920x1080 > "$log" 2>&1 || true
    fi
}

# Parse one log -> TSV: fps_med frame_ms_med tot sdf gi pol dir cpu_med (medians, warmup line dropped)
parse_phos() {
    python3 - "$1" <<'PY'
import re, statistics, sys
rows = []
for line in open(sys.argv[1], errors="ignore"):
    m = re.search(r"FPS=(\d+) \(([\d.]+)ms\) \| GPU tot=([\d.]+)ms \(sdf=([\d.]+) gi=([\d.]+) pol=([\d.]+) dir=([\d.]+)\) \| CPU=([\d.]+)ms", line)
    if m: rows.append([float(x) for x in m.groups()])
if len(rows) > 1: rows = rows[1:]  # drop warmup line
if not rows: print("\t".join(["n/a"] * 8)); sys.exit()
med = lambda i: statistics.median(r[i] for r in rows)
print("\t".join(f"{v:.2f}" for v in [med(0), med(1), med(2), med(3), med(4), med(5), med(6), med(7)]))
PY
}
parse_vanilla() {
    python3 - "$1" <<'PY'
import re, statistics, sys
fps = []
for line in open(sys.argv[1], errors="ignore"):
    m = re.search(r"\[VANILLA[^\]]*\] FPS=(\d+) \(([\d.]+)ms\)", line)
    if m: fps.append(float(m.group(1)))
if len(fps) > 1: fps = fps[1:]
if not fps: print("n/a\tn/a"); sys.exit()
print(f"{statistics.median(fps):.0f}\t{1000.0/statistics.median(fps):.2f}")
PY
}

DUNGEON="res://examples/dungeon_showcase/dungeon_showcase.tscn"
VANILLA="res://tests/vanilla_cmp/vanilla_cmp.tscn"
STRESS="res://examples/stress_test/stress_test.tscn"
OUT="$ROOT/dist/bench-$(date +%Y%m%d-%H%M%S).md"

row() { printf '%s\n' "$@" >> "$OUT"; }

echo "== vanilla (11 PointLight2D PCF13, 57 occluders) ==" >&2
run_godot "$BENCH_SECS" "$TMP/vanilla.log" "$VANILLA"
IFS=$'\t' read -r V_FPS V_MS <<< "$(parse_vanilla "$TMP/vanilla.log")"
DEV_LINE="$(grep -m1 '\[Phos2D\] DEV:' "$TMP/vanilla.log" || true)"

echo "== phos mode=0 ==" >&2
PHOS_BENCH_MODE=0 run_godot "$BENCH_SECS" "$TMP/m0.log" "$DUNGEON"
IFS=$'\t' read -r M0_FPS M0_MS M0_TOT M0_SDF M0_GI M0_POL M0_DIR M0_CPU <<< "$(parse_phos "$TMP/m0.log")"
DEV_LINE="$(grep -m1 '\[Phos2D\] DEV:' "$TMP/m0.log" || echo "$DEV_LINE")"
CAPS_LINE="$(grep -m1 '\[Phos2D\] M15' "$TMP/m0.log" || true)"

echo "== phos mode=1 (2000 sparks) ==" >&2
PHOS_BENCH_MODE=1 run_godot "$BENCH_SECS" "$TMP/m1.log" "$DUNGEON"
IFS=$'\t' read -r M1_FPS M1_MS M1_TOT M1_SDF M1_GI M1_POL M1_DIR M1_CPU <<< "$(parse_phos "$TMP/m1.log")"

echo "== phos stress preset 3 (64 hero + 256 dyn + 2000 sparks) ==" >&2
PHOS_STRESS_PRESET=3 run_godot "$BENCH_SECS" "$TMP/stress.log" "$STRESS"
IFS=$'\t' read -r S_FPS S_MS S_TOT S_SDF S_GI S_POL S_DIR S_CPU <<< "$(parse_phos "$TMP/stress.log")"

echo "== vanilla matrix: filter off / pcf5, lights 32 / 64 ==" >&2
PHOS_VANILLA_FILTER=off run_godot "$BENCH_SECS" "$TMP/v_off.log" "$VANILLA"
IFS=$'\t' read -r VOFF_FPS VOFF_MS <<< "$(parse_vanilla "$TMP/v_off.log")"
PHOS_VANILLA_FILTER=pcf5 run_godot "$BENCH_SECS" "$TMP/v_pcf5.log" "$VANILLA"
IFS=$'\t' read -r VPCF5_FPS VPCF5_MS <<< "$(parse_vanilla "$TMP/v_pcf5.log")"
PHOS_VANILLA_FILTER=pcf13 PHOS_VANILLA_LIGHTS=32 run_godot "$BENCH_SECS" "$TMP/v32.log" "$VANILLA"
IFS=$'\t' read -r V32_FPS V32_MS <<< "$(parse_vanilla "$TMP/v32.log")"
PHOS_VANILLA_FILTER=pcf13 PHOS_VANILLA_LIGHTS=64 run_godot "$BENCH_SECS" "$TMP/v64.log" "$VANILLA"
IFS=$'\t' read -r V64_FPS V64_MS <<< "$(parse_vanilla "$TMP/v64.log")"

echo "== phos ablation: GI off / polar off (mode=0) ==" >&2
PHOS_BENCH_MODE=0 PHOS_GI_ENABLED=0 run_godot "$FLAGS_SECS" "$TMP/nogi.log" "$DUNGEON"
IFS=$'\t' read -r NG_FPS NG_MS NG_TOT _s _g _p _d NG_CPU <<< "$(parse_phos "$TMP/nogi.log")"
PHOS_BENCH_MODE=0 PHOS_POLAR_ENABLED=0 run_godot "$FLAGS_SECS" "$TMP/nopol.log" "$DUNGEON"
IFS=$'\t' read -r NP_FPS NP_MS NP_TOT _s2 _g2 _p2 _d2 NP_CPU <<< "$(parse_phos "$TMP/nopol.log")"

echo "== phos micro-breakdown PHOS_BENCH_FLAGS ==" >&2
declare -A FLAG_TOT FLAG_DIR
for fl in 0 8 16 32 64; do
    PHOS_BENCH_MODE=0 PHOS_BENCH_FLAGS=$fl run_godot "$FLAGS_SECS" "$TMP/flags$fl.log" "$DUNGEON"
    IFS=$'\t' read -r _f _m f_tot _s _g _p f_dir _c <<< "$(parse_phos "$TMP/flags$fl.log")"
    FLAG_TOT[$fl]="$f_tot"; FLAG_DIR[$fl]="$f_dir"
    echo "   flags=$fl tot=$f_tot dir=$f_dir" >&2
done

echo "== phos paused idle ==" >&2
PHOS_PAUSED=1 run_godot "$FLAGS_SECS" "$TMP/paused.log" "$DUNGEON"
IFS=$'\t' read -r P_FPS _pm P_TOT _ps _pg _pp _pd P_CPU <<< "$(parse_phos "$TMP/paused.log")"

{
echo "# Phos2D benchmark — $(date '+%Y-%m-%d %H:%M %Z')"
echo
echo "- Godot: \`$("$GODOT" --version 2>/dev/null | head -1)\`"
echo "- Window: 1920x1080, vsync off (\`--resolution 1920x1080\`)"
[[ -n "$CAPS_LINE" ]] && echo "- $CAPS_LINE"
[[ -n "$DEV_LINE" ]] && echo "- $DEV_LINE"
echo "- Stats: median of per-second lines (first warmup line dropped), runs of ${BENCH_SECS}s (flags/idle ${FLAGS_SECS}s)"
echo "- Reproduce: \`GODOT_BIN=/path/to/godot ./tools/bench.sh\`"
echo
echo "| Scene | FPS | Frame ms | GPU tot ms | sdf | gi | pol | dir | CPU pack ms |"
echo "|---|---:|---:|---:|---:|---:|---:|---:|---:|"
echo "| Vanilla PointLight2D PCF13 — 11 lights, 57 occluders, no GI/glass | $V_FPS | $V_MS | n/a | n/a | n/a | n/a | n/a | n/a |"
echo "| Phos2D mode=0 — 11 hero + 48 dyn + 4 glass + GI + subsurf | $M0_FPS | $M0_MS | $M0_TOT | $M0_SDF | $M0_GI | $M0_POL | $M0_DIR | $M0_CPU |"
echo "| Phos2D mode=1 — 11 hero + 2000 sparks + 48 dyn + 4 glass + GI | $M1_FPS | $M1_MS | $M1_TOT | $M1_SDF | $M1_GI | $M1_POL | $M1_DIR | $M1_CPU |"
echo "| Phos2D stress — 64 hero + 256 dyn + 2000 sparks | $S_FPS | $S_MS | $S_TOT | $S_SDF | $S_GI | $S_POL | $S_DIR | $S_CPU |"
echo "| Phos2D paused idle | $P_FPS | n/a | $P_TOT | n/a | n/a | n/a | n/a | $P_CPU |"
echo
echo "Vanilla vs Phos2D matrix (same scenes/configs as above unless noted):"
echo
echo "| Variant | FPS | Frame ms | GPU tot ms | Notes |"
echo "|---|---:|---:|---:|---|"
echo "| Vanilla shadows OFF, 11 lights, 57 occluders | $VOFF_FPS | $VOFF_MS | n/a | lower bound: no shadow cost at all |"
echo "| Vanilla PCF5, 11 lights, 57 occluders | $VPCF5_FPS | $VPCF5_MS | n/a | 5-tap filter |"
echo "| Vanilla PCF13, 11 lights, 57 occluders | $V_FPS | $V_MS | n/a | 13-tap filter (main table) |"
echo "| Vanilla PCF13, 32 lights, 57 occluders | $V32_FPS | $V32_MS | n/a | light-count scaling |"
echo "| Vanilla PCF13, 64 lights, 57 occluders | $V64_FPS | $V64_MS | n/a | vs Phos2D stress 64 hero below |"
echo "| Phos2D mode=0, GI OFF ablation | $NG_FPS | $NG_MS | $NG_TOT | direct+glass only, no RC GI |"
echo "| Phos2D mode=0, polar OFF ablation | $NP_FPS | $NP_MS | $NP_TOT | no analytical shadows |"
echo
echo "Direct-light micro-breakdown (\`PHOS_BENCH_FLAGS\`, mode=0, GPU ms):"
echo
echo "| flags | meaning | GPU tot | dir |"
echo "|---:|---|---:|---:|"
echo "| 0 | full (Bowling CDF + textureGather PCF fallback) | ${FLAG_TOT[0]} | ${FLAG_DIR[0]} |"
echo "| 8 | 1-tap hard shadow | ${FLAG_TOT[8]} | ${FLAG_DIR[8]} |"
echo "| 16 | flat unshadowed | ${FLAG_TOT[16]} | ${FLAG_DIR[16]} |"
echo "| 32 | no glass attenuation | ${FLAG_TOT[32]} | ${FLAG_DIR[32]} |"
echo "| 64 | write-only (bandwidth floor) | ${FLAG_TOT[64]} | ${FLAG_DIR[64]} |"
} > "$OUT"

cat "$OUT"
echo "Saved: $OUT" >&2
