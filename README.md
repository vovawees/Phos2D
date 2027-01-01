# Phos2D

**[English](README.md) | [Русский](README.ru.md)**

[![License](https://img.shields.io/badge/License-MIT--0-blue.svg)](LICENSE)
[![Godot](https://img.shields.io/badge/Godot-4.8%2B-478cbf.svg)](https://godotengine.org/download/)
[![Vulkan](https://img.shields.io/badge/Vulkan-1.0%20Core%20%2F%20GLSL%20450-8a2be2.svg)](#)
[![C23](https://img.shields.io/badge/C23-unity%20build-555555.svg)](#build-from-source)
[![Release](https://img.shields.io/github/v/release/vovawees/Phos2D)](https://github.com/vovawees/Phos2D/releases)

**Real-time 2D lighting for Godot 4.8 — exact analytical polar shadows,
Beer-Lambert stained glass, and Radiance Cascades GI in a pure-C23
GDExtension (Vulkan 1.0+, zero dependencies).**

![Phos2D dungeon showcase](docs/media/hero_dungeon.png)

*Real screenshot, Intel HD 530 iGPU: 11 hero lights, sweeping spotlights,
stained-glass panes, 48 spinning occluders, 4-cascade GI.*

## Key features

- **2048-ray exact analytical polar shadows** per hero light (up to 64):
  circle / OBB / capsule primitives tested analytically — zero SDF
  stair-stepping on the shadow path.
- **Beer-Lambert stained glass**: exact chord transmittance
  `exp(-σ · chord)` per pane, overlapping panes stack correctly.
- **Contact-hardening soft shadows**: theorem-proven 1-fetch Bowling (2009)
  Gaussian CDF (`0.068 LSB` max error) with automatic paired `textureGather`
  PCF fallback on grazing angles and thin slits.
- **Radiance Cascades GI**: 4 cascades fed by up to **2,000 emissive sparks**
  (4,096 max) at near-zero marginal cost — see the `mode=1` benchmark below.
- **ACES / AgX Soft / Reinhard / Linear** tonemapping, rim subsurface
  scattering, mortar-antialiased tiling, triangular-PDF dithering.
- **Mobile-safe budget**: `< 32 KB` shared memory worst-case shader
  (29,472 B), `mediump` GI, Vulkan 1.0 core / GLSL 450 only.

## Quick start — drop-in install (3 steps)

1. Download the zip from the [latest release](https://github.com/vovawees/Phos2D/releases).
2. Unzip and copy **`addons/`** (and optionally `examples/`) into your Godot
   project root. Everything lives in `addons/phos2d/` — `.gdextension`,
   binary, `PhosView`, view shader, `LICENSE`. No build step.
3. Add a **`PhosWorld2D`** node and a **`PhosView`** child (its `world`
   property auto-finds the sibling). Tweak the Inspector — or drive it
   from code:

```gdscript
var world := $PhosWorld2D
world.clear_scene()
world.add_occluder(256, 6, 256, 6, PhosWorld2D.SHAPE_BOX, 0, 0, 0, 0, true)  # wall
world.add_glass_box(256, 144, 6, 28, 0.90, 0.45, 0.05, 1.0)                   # stained glass
world.add_hero_light(110, 144, 260, 5.0, 1.8, 0.9, 0.35, 0.0, 0.0,
    PhosWorld2D.ANIM_FLICKER)                                                # torch
world.add_spark(110, 144, 3.5, 1.0, 0.5, 0.15, 0, 0, PhosWorld2D.ANIM_FLICKER)
world.tonemap_mode = PhosWorld2D.TONEMAP_AGX
```

Requirements: **Godot 4.8, Forward+ renderer** (Vulkan 1.0+,
`RenderingDevice`). Open the project in the editor once so the import scan
registers `PhosWorld2D`/`PhosView` (CLI-only: `godot --headless --path . --import`).

![2000 sparks feeding the GI](docs/media/sparks_2000.png)
![SDF debug view](docs/media/sdf_debug.png)

## Benchmarks vs vanilla Godot `PointLight2D`

Measured 2027-01-01 with `./tools/bench.sh` (medians of per-second lines,
first warmup line dropped): **Intel HD Graphics 530 (SKL GT2, 24 EU)**,
Mesa 26.3.3, Godot 4.8.stable, **1920×1080 window, vsync off**, Phos2D light
buffers at 1280×720. Vanilla baseline: 11× `PointLight2D` PCF13 + 57
occluders (`tests/vanilla_cmp/`) — no GI, no glass, no subsurface.

| Scene | FPS | GPU tot | sdf | gi | pol | dir | CPU pack |
|---|---:|---:|---:|---:|---:|---:|---:|
| Vanilla PointLight2D PCF13 | **22** | n/a | – | – | – | – | – |
| Phos2D mode=0 (11 hero + 48 dyn + 4 glass + GI + subsurf) | **100** | 6.38 ms | 0.71 | 1.13 | 0.26 | 4.05 | 0.04 ms |
| Phos2D mode=1 (+2000 sparks) | **98.5** | 6.68 ms | 0.73 | 1.13 | 0.22 | 4.29 | 0.12 ms |
| Phos2D max stress (64 hero + 256 dyn + 2000 sparks) | **62** | 12.65 ms | 2.04 | 1.23 | 2.17 | 7.15 | 0.13 ms |
| Phos2D paused idle | 284 | **0.000 ms** | – | – | – | – | **0.001 ms** |

Vanilla-vs-Phos2D matrix (same run; env knobs in `tests/vanilla_cmp/`):

| Variant | FPS | Notes |
|---|---:|---|
| Vanilla shadows **OFF**, 11 lights, 57 occluders | 79 | lower bound — still slower than Phos2D mode=0 with everything on |
| Vanilla PCF5, 11 lights | 33 | 5-tap filter |
| Vanilla PCF13, 11 lights | 22 | 13-tap filter |
| Vanilla PCF13, 32 lights | 17 | scaling |
| Vanilla PCF13, 64 lights | 16 | vs Phos2D stress (64 hero): **62 FPS** |
| Phos2D mode=0, GI OFF ablation | 111 | RC GI costs ≈1.2 ms |
| Phos2D mode=0, polar OFF ablation | 159 | analytical shadows + shadowed direct ≈4 ms |

### On Android (verified on device)

Samsung Galaxy SM-A165F (MediaTek MT6789 / Helio G99, **Mali-G57 MC2**,
Android 17, Vulkan 1.3.303, `SLM=32KB`, tier `BALANCED_IGPU`, all storage
formats supported), landscape viewport 1560×720 (expand stretch),
Phos2D light buffers 1280×720. Single sequential run via
`tests/bench_android/` (9 s per scenario, frame samples from 2–8 s,
cool→hot order; later scenarios may already feel thermal limits).
Average FPS is below `1000/GPU` here: mobile presentation/compositor
pacing costs extra vs the raw GPU timestamps quoted.

| Scenario | avg FPS | p1% low | GPU tot | CPU pack |
|---|---:|---:|---:|---:|
| Vanilla PCF13, 11 lights | 9.6 | 9.4 | n/a | – |
| Vanilla PCF5, 11 lights | 13.5 | 13.5 | n/a | – |
| Vanilla PCF13, 64 lights | 9.2 | 8.7 | n/a | – |
| Phos2D mode=0 (11 hero + GI + glass) | **29.7** | 22.5 | 13.82 ms | 0.29 ms |
| Phos2D mode=1 (+2000 sparks) | **30.0** | 30.0 | 13.10 ms | 0.48 ms |
| Phos2D stress (64 hero + 256 dyn + 2000 sparks) | **22.6** | 22.0 | 31.71 ms | 2.38 ms |
| Phos2D paused | – | – | (stale) | **0.003 ms** |

![Phos2D mode=1 on Android (Mali-G57)](docs/media/android_phos_mode1.png)

Direct-light micro-breakdown (`PHOS_BENCH_FLAGS`, GPU `dir` ms):
write-only **0.46** → flat unshadowed **1.25** → 1-tap hard **2.94** →
no-glass **3.64** → full Bowling CDF + PCF fallback **4.49**.
The analytic soft shadow costs +1.55 ms over a hard 1-tap — and replaces
13-tap PCF entirely.

![Vanilla vs Phos2D](docs/media/vanilla_vs_phos2d.png)
![Tonemap comparison](docs/media/tonemap_compare.png)

*Optimization history (same iGPU, earlier series in
[`AI_AGENT_BRIEF.md`](AI_AGENT_BRIEF.md) §7): M14 baseline ~80–86 FPS →
P6 116 FPS → P10 (2-pass + Bowling CDF) 132 FPS → P11 (+SDF view pack,
`mediump` GI) 128–133 FPS, mode=1 at 125–130 FPS.*

## Inspector settings & public API

Pipeline: `view_mode` (0–9 debug views), `paused`, `gi_enabled`,
`polar_enabled`, `direct_enabled`, `gi_interleave`, `auto_device_profile`
(discrete GPUs automatically disable GI interleaving), `cursor_follows_mouse`.
Visuals: `tonemap_mode`, `exposure`, `gi_intensity`, `emit_intensity`,
`ao_strength`, `subsurf_strength`, `glass_tint_boost`, `dither_strength`,
`tile_size`, `vignette`, `wall_ambient`, `floor_color_a/b`. Camera: `zoom_value`.

Constants: `SHAPE_CIRCLE=0`, `SHAPE_BOX=1`, `SHAPE_CAPSULE=2`;
`ANIM_NONE/FLICKER/PULSE/NEON/SWEEP=0..4`;
`TONEMAP_ACES/AGX/REINHARD/LINEAR=0..3`; limits `MAX_HERO_LIGHTS=64`,
`MAX_SPARKS=4096`, `MAX_OCCLUDERS=512`.

Methods: `clear_scene()`, `rebuild_demo(mode)`,
`add_hero_light(x,y,cutoff,emit_r,r,g,b,angle,cone_half,anim)`,
`set_hero_light(idx, ...)`,
`add_spark(x,y,emit_r,r,g,b,vx,vy,anim)`,
`add_occluder(x,y,sx,sy,shape,angle,spin,vx,vy,is_static)`,
`add_glass_box(x,y,sx,sy,absorb_r,absorb_g,absorb_b,alpha)`,
`set_camera(x,y,zoom)`, `set_cursor_world(x,y)`, `set_mode(m)`, `set_dbg_flags(f)`,
texture getters (`get_direct_texture()`, `get_gi_texture()`, …) and telemetry
(`get_gpu_prof_str()`, `get_cpu_pack_ms()`, `get_rc_skipped()`, …).
World units are pixels of the fixed 512×288 world. Full reference:
[`AI_AGENT_BRIEF.md`](AI_AGENT_BRIEF.md) §5.

## Architecture

```mermaid
flowchart LR
    subgraph A["Branch A — SDF + Radiance Cascades GI"]
        A1["SDF stamping<br/>stat / glass / dyn"] --> A2["sdf_view_pack<br/>RG16 occ+glass"]
        E1["e_field_quads<br/>256×144 sparks"] --> A3["sdf_gi_pack EDT"]
        A2 --> A3
        A3 --> A4["rc_trace_merge<br/>4 cascades k=3..0"]
        A4 --> A5["gi_resolve_smooth<br/>128×72"]
    end
    subgraph B["Branch B — Analytical polar + direct"]
        B1["polar_stat_bake<br/>(static only)"] --> B2["polar_atlas_analytic<br/>2048 rays × heroes"]
        B3["dynamic occluders"] --> B2
        B2 --> B4["Pass A: polar_half_classify<br/>640×360 + edge mask"]
        B4 --> B5["Pass B: polar_resolve_edge<br/>Bowling CDF / textureGather PCF"]
    end
    A2 --> V["phos_m6_view composite<br/>ACES / AgX / Reinhard / Linear"]
    A5 --> V
    B5 --> V
```

Two independent RenderGraph branches (no false dependencies, so a discrete
GPU can overlap them). Branch B's Pass A/B split is what makes the
1-fetch Bowling CDF cheap: interior pixels never re-test shadows, edge
pixels evaluate the analytic CDF exactly once.

## 🤖 AI-agent ready

Attach **[`AI_AGENT_BRIEF.md`](AI_AGENT_BRIEF.md)** to any AI coding agent —
that single file contains the full architecture, API, file map, constants,
binding maps, verified benchmarks, and a graveyard of already-failed
approaches (§8), so the agent understands the project immediately.

## Build from source

```sh
export GODOT_BIN=/path/to/Godot_v4.8-stable_linux.x86_64
# Dump the Godot 4.8 ABI into third_party/ (once, or after a Godot upgrade):
godot --headless --dump-extension-api && godot --headless --dump-gdextension-interface
cp extension_api.json gdextension_interface.h third_party/
python3 tools/gen_bindings.py        # → src/generated/phos_gd_gen.h
./build/build_linux.sh               # portable -march=x86-64-v2 (PHOS_MARCH=x86-64-v3 for local)
./tests/smoke_test.sh                # spirv-val + 0 warnings + load + idle checks
./tools/bench.sh                     # benchmark table → dist/
```

Windows: `build/build_windows.sh` (MinGW-w64 cross) or
`build/build_win_clang.ps1` (LLVM-MinGW on Windows).
Android (arm64): `ANDROID_NDK_HOME=... ./build/build_android.sh`.
Release zip: `./tools/package_release.sh 0.1.0`. Details: [CONTRIBUTING](CONTRIBUTING.md).

### Platform status (honest)

| Platform | Status |
|---|---|
| Linux x86_64 | **Built & verified** (this machine, Godot 4.8, Intel HD 530) |
| Windows x86_64 | DLL in the release zip, built with MinGW-w64 GCC and link-/export-verified; **runtime on Windows hardware not yet tested** |
| Android arm64 | **Built & verified on device** (Galaxy SM-A165F / Mali-G57; see bench above). Binary is included in the release zip |

## Examples & tests

- `examples/dungeon_showcase/` — main interactive demo (keys `1–0` views,
  `T` tonemap, `[ ]` exposure, `F1–F6` toggles, `SPACE` pause, `WASD`+wheel).
- `examples/custom_level_api/` — minimal level built purely from GDScript.
- `examples/stress_test/` — presets on keys `1/2/3`: 11 heroes, +2000 sparks,
  max stress (64 hero + 256 dyn + 2000 sparks).
- `tests/vanilla_cmp/` — vanilla `PointLight2D` PCF13 baseline scene.
- `tests/smoke_test.sh` / `tools/bench.sh` — smoke test and benchmark runner.

## Roadmap

Handle-based removal API + `PhosLight2D`/`PhosOccluder2D` helper nodes;
sprite/TileMap albedo pipeline (light arbitrary textures, optional normals);
ancient-mobile fallbacks (`rgba8` tiers, `<16 KB` SLM variants); opt-in
`B10G11R11` 4K/mobile tier; world-space resolution decoupling (any aspect
ratio); PSO cache to remove first-frame hitches. See brief §9.

## License

[MIT-0](LICENSE) — use it anywhere, no attribution required.
