# Phos2D — AI Agent & Developer Master Brief (vM15-P12)

> **Purpose:** Attach or paste this single file to ANY chat AI or coding agent. It contains everything required to understand, debug, optimize, extend, and build games with **Phos2D** without wasting time on dead files or already-failed approaches.

---

## 1. TL;DR
- **What:** Real-time 2D physically-inspired lighting & GI engine implemented as a **pure C23 unity-build Godot 4.8 GDExtension** (`addons/phos2d/bin/libphos2d.linux.x86_64.so` (drag-and-drop addon layout)), zero third-party runtime dependencies, using Godot `RenderingDevice` (Vulkan 1.0 core + pure GLSL 450).
- **Features:**
  - Up to **64 shadow-casting "hero" lights** (omni + sweeping/fixed spotlights) at **2048-ray exact analytical polar visibility** (`~1e-13 wpx` accuracy, circle/OBB/capsule primitives, zero SDF discretization/stair-stepping).
  - **Stained glass** with exact analytical **Beer-Lambert chord transmittance** (`exp(-sigma * 0.42 * chord)`), stacking multiple overlapping panes automatically.
  - **Contact-hardening soft shadows** via theorem-proven **1-fetch Bowling (2009) analytical Gaussian CDF** (`0.068 LSB` max error, `C∞` smooth, zero banding) with automatic **paired `textureGather` `W4/W8` PCF fallback** on grazing slopes/thin slits/glass edges.
  - Up to **4,096 emissive "sparks"** (tested at **2,000 bouncing sparks** at essentially zero extra GPU cost!) feeding **4-cascade Radiance Cascades Global Illumination** (`256×144` → `128×72`).
  - Vector-sharp **SDF AA walls/glass**, rim subsurface scattering, mortar-antialiased tiling, **ACES Filmic / AgX Soft / Reinhard / Linear** tonemapping, triangular-PDF IGN dithering.
  - **Cross-platform target:** Linux, Windows, Android; dGPU, iGPU, weak/strong mobile (ARM Mali / Qualcomm Adreno / Apple). Pure Vulkan 1.0 core, **`< 32 KB` max SLM (`29,472 B`)**, `mediump` (`RelaxedPrecision`) on colors/GI.
- **Hard Rule:** **No quality regression.** All optimizations must preserve or improve visual quality and be verified with real GPU timestamps (`get_gpu_prof_str()`).

---

## 2. Active Rendering Pipeline (M15-P12 Dataflow)

Two **independent** RenderGraph branches (zero false dependencies so Godot 4.3–4.8 DAG can overlap them on dGPU):

### Branch A — Dynamic SDF & Radiance Cascades GI
1. **[On `static_gen` only — 0.000 ms steady-state]**
   - `sdf_dyn_min.vert/frag` → `tex_sdf_stat` (`960×540 R16_UNORM`, `BLEND_OP_MINIMUM`)
   - `t_glass_sdf.vert` + `sdf_dyn_min.frag` → `tex_sdf_glass` (`960×540 R16_UNORM`)
   - `t_glass.vert/frag` → `tex_glass` (`960×540 RGBA8`)
2. **[Per `scene_dirty` frame]**
   - `sdf_dyn_min.vert/frag` → `tex_sdf_dyn` (`960×540 R16_UNORM`, `PHOS_SDF_DYN_STAMP = 20.0`)
   - `sdf_view_pack.comp` (`16×16`) → `tex_sdf_view` (`960×540 RG16_UNORM`: `.r = min(stat,dyn)`, `.g = glass`, raw monotonic — no decode/encode!)
   - `e_field_quads.vert/frag` → `tex_e` (`256×144 RGBA16F`, additive emissive sparks/lamps)
3. **[GI — interleaved by default on iGPU/mobile (`k=3+emit+pack` | `k=2,1,0+resolve`), all 4 every frame on `DISCRETE_GPU`]**
   - `sdf_emit_min.vert/frag` (`r = emit_r + 4.0` seed only!) → `tex_sdf_emit` (`256×144 R16_UNORM`)
   - `sdf_gi_pack.comp` (`16×16`, `36×36` SLM 2-pass exact squared-Euclidean EDT, conservative `-0.25` GI-px offset) → `tex_sdf_gi` (`256×144 RG8_UNORM`, **73.7 KB**, GI-texel units `[-16..+64]`)
   - `rc_trace_merge.comp` (`8×8`, `t_oob` early-out skipping 38.5% of `k=3` rays, incremental 2D rotation `8→2` trig, `mediump`) → ping-pong `tex_rc_a` / `tex_rc_b` (`256×144 RGBA16F`, 4 cascades `k=3..0`)
   - `gi_resolve_smooth.comp` (`8×8`, `10×10` SLM halo tile, `45→7.8` fetches/px, `mediump`) → `tex_gi` (`128×72 RGBA16F`)

### Branch B — Analytical Polar Shadows & Direct Lighting
1. **[On `static_gen` only — 0.000 ms steady-state]**
   - `polar_stat_bake.comp` (`64×1`) → `tex_pstat_dist` (`2048×64 RG16_UNORM`, `[0..600]` wpx) + `tex_pstat_tint` (`2048×64 RGBA8`, exact Beer-Lambert chord!)
2. **[Per dirty frame; `upd_cnt=1` if only cursor moved]**
   - `polar_atlas_analytic.comp` (`256×1`, **`29,472 B` SLM `< 32 KB`**, 1 WG = 1 light):
     - Loads `tex_pstat_dist` for `ly > 0` (traces static walls+glass analytically only for moving `ly == 0` cursor!).
     - Load-balanced `atomicMin` (`floatBitsToUint`) splatting of `ssbo_dyn` into `s_dist[2048]`.
     - Outputs **fused** in the same WG (zero extra dispatches!):
       - `tex_pocc` (`2048×64 R16_UNORM`, 2 B/px)
       - `tex_pgls` (`2048×64 R16_UNORM`, 2 B/px)
       - `tex_ptint` (`2048×64 RGBA8`)
       - `tex_pmm` (`512×64 RGBA16_UNORM`: `d_min, d_max, g_min, g_max`, `±12` ray halo)
       - `tex_psil` (`512×64 RGBA16_UNORM`: `lo_max, hi_min, rel_epos, sign`, theorem-proven separated silhouette!)
       - `tex_psec` (`64×64 R16_UNORM`, 8 KB sector `rmax` culling, `0.0` outside spotlight cones)
       - `tex_hero` (`64×3 RGBA32F`: animated pos/cut/emit, color/cone, dir/cos_cone)
3. **[2-Pass Zero-Barrier Direct Light — `13.5×` less DRAM @ 11 lights, `78×` @ 64 lights vs forward AABB!]**
   - **Pass A:** `polar_half_classify.comp` (`640×360`, `16×16` tiles, `0` PCF, `0` gather, `0` barriers in loop, `d_stat < -2.2` skip, `sec64` culling, `inv_cut2`/`inversesqrt`, `mediump`):
     - Writes `tex_dhalf` (`640×360 RGBA16F`, smooth open + uniform-glass sum) + `tex_emask` (`640×360 RG32_UINT`, 64-bit edge/core mask).
   - **Pass B:** `polar_resolve_edge.comp` (`1280×720`, `16×8`, `0` SLM, `0` barriers, `d_stat < -1.4` skip):
     - `m_or == 0` → 1 bilinear fetch (`0.003 LSB`, 0 lights).
     - `m_or == m_and` → bilinear + `findLSB` over `m_or`.
     - Else → `texelFetch(h)` + `m_h` (`0` double-count!).
     - Inside edge: **1-fetch Bowling (2009) Gaussian CDF** (`0.068 LSB`!) when separated silhouette (`!need_glass || all_glass`); fallback to **paired `textureGather` `W4/W8` PCF** otherwise.
     - Outputs `tex_dir` (`1280×720 RGBA16F`, W-only!).

### Presentation (Godot `CanvasItem`)
- `addons/phos2d/phos_m6_view.gdshader` (or drop-in `addons/phos2d/phos_view.gd` `class_name PhosView`): reads `u_sdf_view` (1 fetch on floor, 4 on wall rims with `depth < 3.8`), `u_direct`, `u_gi` (only when `wall_mask < 0.999`), `u_emit`, `u_glass`, applies tonemap (`ACES / AgX Soft / Reinhard / Linear`), vignette, and triangular-PDF IGN dither.

---

## 3. Repository File Map (Active vs Legacy)

### ACTIVE (Edit these)
| Path | Role |
| :--- | :--- |
| `src/phos_unity.c` | Unity build entry (`#include "godot/phos_gd_entry.c"`) |
| `src/godot/phos_gd_entry.c` | GDExtension entry, `PhosWorld2D`, `PhosGpuState`, `RenderingDevice` orchestration, GPU timestamps, Inspector props, public API |
| `src/scene/phos_contracts.h` | Shared dimensions, limits, `PhosGpuLight` (32 B), `PhosGpuOccluder` (48 B), push structs (32 B each) |
| `src/core/phos_math.h` | Bit-exact IEEE-754 `phos_pack_rgb9e5`, `_Float16` `phos_f32_to_f16`, xorshift32, HSV |
| `src/core/phos_arena.h`, `phos_pool.h`, `phos_ring.h`, `phos_platform.h`, `phos_types.h` | VM arena allocator, dense slotmap, lock-free 4-slot SPSC upload ring |
| `src/shaders/common/phos_types.glsl` | GLSL structs, `phos_unpack_rgb9e5`, `phos_anim_mod`, `phos_sdf_eval`, `phos_sdf_encode/decode` |
| `src/shaders/sdf/sdf_dyn_min.{vert,frag}`, `t_glass_sdf.vert`, `sdf_emit_min.{vert,frag}` | SDF stamping |
| `src/shaders/sdf/sdf_view_pack.comp` | Merges `stat+dyn+gls` → `RG16_UNORM` for view shader |
| `src/shaders/sdf/sdf_gi_pack.comp` | `16×16` shared-mem 2-pass EDT + packs `RG8_UNORM` GI SDF |
| `src/shaders/optics/t_glass.{vert,frag}`, `e_field_quads.{vert,frag}` | Glass color & emissive field |
| `src/shaders/solve/rc_trace_merge.comp`, `gi_resolve_smooth.comp` | Radiance Cascades GI + `10×10` SLM resolve |
| `src/shaders/solve/polar_stat_bake.comp`, `polar_atlas_analytic.comp` | Analytical polar ray-primitive shadows + fused `mm`/`sil`/`sec64` |
| `src/shaders/optics/polar_half_classify.comp`, `polar_resolve_edge.comp` | 2-pass direct light + Bowling CDF + `textureGather` PCF |
| `addons/phos2d/phos_m6_view.gdshader` | Final composite + visual controls + 4 tonemappers |
| `addons/phos2d/phos_view.gd` | Reusable `class_name PhosView extends TextureRect` helper |
| `addons/phos2d/phos2d.gdextension` | GDExtension manifest (`compatibility_minimum = "4.8"`) |
| `tools/gen_bindings.py` | Generates `src/generated/phos_gd_gen.h` from `third_party/extension_api.json` |
| `tools/compile_shaders.py` | Compiles active GLSL → `.spv` + C `.inc` (`glslangValidator -V --target-env vulkan1.0`) |
| `build/build_linux.sh` | Builds `addons/phos2d/bin/libphos2d.linux.x86_64.so` (`clang -std=c23 -O3 -flto=thin -march=${PHOS_MARCH:-x86-64-v2}` — portable baseline; `PHOS_MARCH=x86-64-v3` for local builds) |
| `examples/dungeon_showcase/` | Main interactive demo & profiler harness (HUD hints, `PHOS_PAUSED`/`PHOS_SCREENSHOT` automation hooks) |
| `examples/custom_level_api/` | Minimal custom level built entirely from GDScript via the public API |
| `examples/stress_test/` | Stress presets via keys 1/2/3 or `PHOS_STRESS_PRESET` (11 hero / +2000 sparks / 64 hero + 256 dyn + 2000 sparks) |
| `tests/vanilla_cmp/` | Vanilla Godot `PointLight2D` PCF13 comparison baseline (11 lights, 57 occluders) |
| `tests/smoke_test.sh`, `tools/bench.sh` | Smoke test (spirv-val, 0 warnings, Godot load, paused idle) + median-based benchmark table generator |
| `tools/package_release.sh` | Builds portable release binaries + drag-and-drop `dist/phos2d-<ver>-godot4.8.zip` + `SHA256SUMS.txt` |

### REMOVED in v0.1.0 cleanup (2027-01-01) — do not resurrect without reprofiling
Deleted after grep-verifying zero references in `src/godot/phos_gd_entry.c` (active pipeline = the 17 shaders embedded in C + `tools/compile_shaders.py` list):
- `src/shaders/m0_dummy.comp`, `composite/{m1_debug_view,m2_composite,phos_tiled_1080p}.comp`
- `src/shaders/optics/{iq_light_quads,penumbra_fin,visibility_fan,polar_light_quads}.{vert,frag}`
- `src/shaders/optics/polar_tiled_direct.comp` (replaced by 2-pass `polar_half_classify` + `polar_resolve_edge`)
- `src/shaders/sdf/sdf_iq_pack.comp`
- `src/shaders/solve/{polar_atlas,polar_minmax,polar_vis_rings,soft_shadow_aa}.comp` (note: `polar_atlas`/`polar_light_quads` were still compiled but never embedded — removed from `compile_shaders.py` too)
- `addons/phos2d/{phos_m3_view,phos_m5_view}.gdshader`
- Dead `PhosGpuState` fields never created: `sh_pen`/`pipe_pen_add`/`pipe_pen_sub`/`uset_pen`, `sh_pvr`/`pipe_pvr`/`uset_pvr`, `tex_pvis` (+ their `f_*` flags). **Warning:** `sh_fan` was NOT dead — it is the live `polar_resolve_edge` Pass B; renamed to `sh_dhb`/`pipe_dhb`/`uset_dhb` in the same cleanup.
- `gi_interleave` getter now returns the effective `gs->gi_interleave` while `auto_device_profile=true` (discrete GPUs run all GI cascades; Inspector reflects reality).

---

## 4. Key Constants, Formats & Threading Contract
- **World / Targets:** `WORLD = 512×288` | `SDF = 960×540` (`R16_UNORM` / `RG16_UNORM`) | `DIR = 1280×720` (`RGBA16F`) | `DHALF = 640×360` (`RGBA16F` + `RG32_UINT`) | `GI = 256×144` (`RG8_UNORM`, `RGBA16F`) → `128×72` (`RGBA16F`) | `POLAR = 2048×64` (`R16_UNORM` occ, `R16_UNORM` gls, `RGBA8` tint) | `MM/SIL = 512×64` (`RGBA16_UNORM`) | `SEC = 64×64` (`R16_UNORM`).
- **Limits:** `PHOS_MAX_HERO = 64`, `PHOS_MAX_LIGHTS = 4096`, `PHOS_MAX_OCCLUDERS = 512`, `PHOS_POLAR_MAX_DIST = 600.0`, `PHOS_SDF_MIN_D = -32.0`, `PHOS_SDF_RANGE = 160.0`, `PHOS_SDF_DYN_STAMP = 20.0`.
- **Upload Ring Safety:** `phos_step_pack` packs `static_occs` whenever `static_gen != ack_static_gen`, and `lights`/`dyn_occs` whenever `scene_gen != ack_scene_gen` (race-free even when `phos_ring_acquire_latest` skips frames). When idle (`paused && unchanged`), `phos_step_pack` returns immediately without waking render thread.
- **Shader Binding Maps:**
  - `polar_stat_bake`: `0` Hero SSBO, `1` Stat SSBO, `2` `rg16` stat_dist, `3` `rgba8` stat_tint.
  - `polar_atlas_analytic`: `0` Hero SSBO, `1` Stat SSBO, `2` Dyn SSBO, `3` stat_dist, `4` stat_tint, `5` `r16` occ, `6` `r16` gls, `7` `rgba8` tint, `8` `rgba16` mm, `9` `r16` sec64, `10` `rgba32f` hero_out, `11` `rgba16` sil.
  - `polar_half_classify`: `0` sdf_stat, `1` mm, `2` sec64, `3` tint, `4` hero, `5` `rgba16f` dir_half, `6` `rg32ui` edge_mask.
  - `polar_resolve_edge`: `0` sdf_stat, `1` dir_half, `2` edge_mask (`usampler2D`), `3` occ_rep, `4` gls_rep, `5` mm, `6` tint, `7` hero, `8` `rgba16f` direct, `9` sil.
  - `sdf_view_pack`: `0` stat, `1` dyn, `2` gls, `3` `rg16` sdf_view.
- **Godot 4.8 Device Query Note:** `get_current_rendering_driver_name()`, `get_video_adapter_api_version()`, `get_video_adapter_type()` live on `RenderingServer`; `get_device_name()` and `limit_get(LIMIT_MAX_COMPUTE_SHARED_MEMORY_SIZE)` live on `RenderingDevice`.

---

## 5. `PhosWorld2D` Public API & Inspector Reference

### Inspector Properties
- **Pipeline:** `view_mode` (0..9 enum), `paused`, `gi_enabled`, `polar_enabled`, `direct_enabled`, `gi_interleave`, `auto_device_profile`, `cursor_follows_mouse`.
- **Visuals:** `tonemap_mode` (`0` ACES, `1` AgX Soft, `2` Reinhard, `3` Linear), `exposure` (`0.92`), `gi_intensity` (`0.34`), `emit_intensity` (`0.30`), `ao_strength` (`0.34`), `subsurf_strength` (`0.95`), `glass_tint_boost` (`1.50`), `dither_strength` (`1.0`), `tile_size` (`16.0`), `vignette` (`0.0`), `wall_ambient`, `floor_color_a`, `floor_color_b`.
- **Camera:** `zoom_value` (`0.25..4.0`).

### Constants
`SHAPE_CIRCLE=0`, `SHAPE_BOX=1`, `SHAPE_CAPSULE=2`, `ANIM_NONE=0`, `ANIM_FLICKER=1`, `ANIM_PULSE=2`, `ANIM_NEON=3`, `ANIM_SWEEP=4`, `TONEMAP_ACES=0`, `TONEMAP_AGX=1`, `TONEMAP_REINHARD=2`, `TONEMAP_LINEAR=3`, `MAX_HERO_LIGHTS=64`, `MAX_SPARKS=4096`, `MAX_OCCLUDERS=512`.

### Methods
- Scene building:
  - `clear_scene()` (disables `cursor_follows_mouse`, resets all slots & bumps gens)
  - `rebuild_demo(mode: int)` (`0` = 4 lamps, `1` = 2000 sparks)
  - `add_hero_light(x, y, cutoff, emit_r, r, g, b, angle_rad, cone_half_rad, anim_mode) -> int`
  - `set_hero_light(idx, x, y, cutoff, emit_r, r, g, b, angle_rad, cone_half_rad, anim_mode)`
  - `add_spark(x, y, emit_r, r, g, b, vx, vy, anim_mode) -> int`
  - `add_occluder(x, y, sx, sy, shape, angle_rad, spin, vx, vy, is_static) -> int` (order-independent static/dyn swap; returned int is dense index at insertion time)
  - `add_glass_box(x, y, sx, sy, absorb_r, absorb_g, absorb_b, alpha) -> int`
- Camera/control: `set_camera(x, y, zoom)`, `set_cursor_world(x, y)`, `set_mode(m)`, `set_dbg_flags(f)`.
- Textures: `get_direct_texture()`, `get_sdf_view_texture()`, `get_sdf_static_texture()`, `get_sdf_dyn_texture()`, `get_sdf_glass_texture()`, `get_glass_texture()`, `get_gi_texture()`, `get_emit_texture()`.
- Telemetry: `is_gpu_ready()`, `get_mode()`, `get_caps_summary()`, `get_device_info()`, `get_device_tier()`, `get_max_shared_mem_kb()`, `get_gpu_prof_str()`, `get_cpu_pack_ms()`, `get_rc_skipped()`, `get_polar_skipped()`.

### Minimal Custom Level Example (GDScript)
```gdscript
extends Node
@onready var world: PhosWorld2D = $PhosWorld2D # add PhosView child pointing to world!

func _ready() -> void:
    world.clear_scene()
    # Static outer room + pillar + stained glass
    world.add_occluder(256, 6, 256, 6, PhosWorld2D.SHAPE_BOX, 0, 0, 0, 0, true)
    world.add_occluder(180, 144, 14, 14, PhosWorld2D.SHAPE_CIRCLE, 0, 0, 0, 0, true)
    world.add_glass_box(256, 144, 6, 28, 0.90, 0.45, 0.05, 1.0) # blue pane
    # Dynamic spinning crate
    world.add_occluder(320, 120, 8, 4, PhosWorld2D.SHAPE_BOX, 0.3, 1.5, 0, 0, false)
    # Hero warm torch + sweeping spotlight + spark
    world.add_hero_light(110, 144, 260, 5.0, 1.8, 0.9, 0.35, 0, 0, PhosWorld2D.ANIM_FLICKER)
    world.add_hero_light(400, 60, 280, 3.5, 1.2, 1.5, 1.9, 1.57, 0.45, PhosWorld2D.ANIM_SWEEP)
    world.add_spark(110, 144, 3.5, 1.0, 0.5, 0.15, 0, 0, PhosWorld2D.ANIM_FLICKER)
    world.tonemap_mode = PhosWorld2D.TONEMAP_AGX
    world.exposure = 1.0
```

---

## 6. Build, Debug & Profiling
- Regenerate Godot ABI hashes (if changing Godot version): `python3 tools/gen_bindings.py`
- Compile shaders + build `.so`: `./build/build_linux.sh` (portable `-march=x86-64-v2` default; `PHOS_MARCH=x86-64-v3` local)
- Smoke test: `./tests/smoke_test.sh` (`GODOT_BIN=...`) · Benchmarks: `./tools/bench.sh` · Release zip: `./tools/package_release.sh 0.1.0`
- Validate SPIR-V: `for f in src/generated/*.spv; do spirv-val --target-env vulkan1.0 "$f"; done`
- Env overrides for automated runs:
  - `PHOS_BENCH_MODE=0|1` (4 lamps vs 2000 sparks)
  - `PHOS_BENCH_FLAGS=0|8|16|32|64` (`8`=1-tap hard shadow, `16`=flat unshadowed, `32`=no glass, `64`=write-only)
  - `PHOS_VULKAN=1.0`, `PHOS_SPV_OPT=0|1`, `PHOS_PREFER_GLSLC=0|1`
- Demo hotkeys: `1–0` view modes, `SPACE` pause, `T` cycle tonemap, `[` `]` exposure, `F1` GI, `F2` Polar, `F3` Direct, `F4` 1-tap shadow, `F5` flat, `F6` GI interleave, `WASD`+wheel camera.
- Backups from the M14→P12 optimization series were archived out of the repo (archived outside the repo locally) and are git-ignored (`.phos_bak_*/`).

---

## 7. Verified Hardware Benchmarks (Intel HD 530 SKL GT2, 24 EU, 1920×1080 window, 1280×720 light)

### v0.1.0 fresh run (2027-01-01, Godot 4.8.stable.mono, Mesa 26.3.3, medians via `tools/bench.sh`)
| Scene | FPS | GPU tot | `sdf` | `gi` | `pol` | `dir` | CPU |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Vanilla `PointLight2D` PCF13 (11 lights, 57 occluders) | **22** (`45.45 ms`) | n/a | — | — | — | — | — |
| Phos2D `mode=0` (11 hero + 48 dyn + 4 glass + GI + subsurf) | **100** (`10.00 ms`) | 6.38 | 0.71 | 1.13 | 0.26 | 4.05 | 0.04 |
| Phos2D `mode=1` (+ 2000 sparks) | **98.5** (`10.15 ms`) | 6.68 | 0.73 | 1.13 | 0.22 | 4.29 | 0.12 |
| Phos2D stress (64 hero + 256 dyn + 2000 sparks) | **62** (`16.13 ms`) | 12.65 | 2.04 | 1.23 | 2.17 | 7.15 | 0.13 |
| Paused idle | 284 | 0.00 | — | — | — | — | 0.00 |
| `dir` flags: `64` write-only / `16` flat / `8` 1-tap / `32` no-glass / `0` full | — | 2.68 / 3.44 / 5.13 / 6.12 / 6.41 | — | — | — | 0.46 / 1.25 / 2.94 / 3.64 / 4.49 | — |
| Vanilla matrix: shadows OFF / PCF5 / PCF13×32 / PCF13×64 (11 lights, 57 occ) | **79 / 33 / 17 / 16** | n/a | — | — | — | — | — |
| Phos2D ablation: GI OFF / polar OFF (mode=0) | **111 / 159** | 5.21 / 2.39 | — | — | — | — | — |

### Android verified (2027-01-01, Galaxy SM-A165F / MT6789 Helio G99, Mali-G57 MC2, Android 17, Vulkan 1.3.303, SLM=32KB, tier BALANCED_IGPU, viewport 1560×720 expand)
Sequential in-app runner `tests/bench_android/` (9 s/scenario, samples 2–8 s, cool→hot order; exported debug APK):
| Scenario | avg FPS | p1% low | GPU tot | `sdf`/`gi`/`pol`/`dir` | CPU |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Vanilla PCF13 11 lights / 57 occ | 9.63 | 9.44 | n/a | — | — |
| Vanilla PCF5 11 lights | 13.54 | 13.47 | n/a | — | — |
| Vanilla PCF13 64 lights | 9.23 | 8.70 | n/a | — | — |
| Phos2D mode=0 | 29.68 | 22.50 | 13.82 | 1.51/2.14/1.04/9.13 | 0.29 |
| Phos2D mode=1 (+2000 sparks) | 30.00 | 30.00 | 13.10 | 1.20/1.90/1.13/8.86 | 0.48 |
| Phos2D stress (64 hero + 256 dyn + 2000 sparks) | 22.61 | 21.99 | 31.71 | 3.52/2.81/8.99/16.41 | 2.38 |
| Phos2D paused | 45.01 (pacing) | 45.00 | stale (pre-pause frame) | — | 0.003 |
Notes: avg FPS < 1000/GPU-tot on mobile (present/compositor + 90 Hz pacing). Paused GPU prof is the last pre-pause capture by construction — CPU pack is the idle proof.

### Historical optimization series (M14 → P12)

| Stage | FPS (`mode=0`) | GPU tot | `sdf` | `gi` | `pol` | `dir` | CPU |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| M14 Baseline (`P1`) | ~80–86 (`12.2 ms`) | 7.1–10.0 | 0.29 | 2.07 / 0.01 | 0.48–0.57 | 6.4–7.5 | 0.04 |
| `P6` (`1`-pass tiled, `R16` split, `g_max`) | 116 (`8.62 ms`) | 7.55 | 0.32 | 1.19 | 0.24 | 5.80 | 0.06 |
| `P10` (`2`-pass + Bowling CDF) | 132 (`7.58 ms`) | 5.29–5.44 | 0.34 | 1.03–1.19 | 0.22 | 3.53–3.72 | 0.04 |
| **`P11` (+ `sdf_view_pack` + `mediump` GI)** | **128–133 (`7.52 ms`)** | **5.63** | 0.55 | **0.92–1.01** | **0.23** | **3.58–3.84** | 0.04–0.08 |
| **`P11` `mode=1` (2,000 sparks!)** | **125–130 (`7.69 ms`)** | **5.43–6.45** | 0.64 | **0.93** | **0.26–0.28** | **3.58** | **0.09–0.13** |

*(In `P10/P11` `dir` micro-breakdown: `WRITE_ONLY=0.45 ms`, `FLAT_HALF=1.22 ms`, `1TAP_HARD=2.55 ms`, `NO_GLASS=3.10 ms`, `FULL_CDF=3.53 ms` — Bowling CDF cut PCF from `+2.27 ms` down to `+0.55 ms`!)*

---

## 8. DO-NOT-REPEAT Graveyard (Proven Dead Ends)
1. **`glslc -O --target-env=vulkan1.1`** caused `VkResult -13` (`VK_ERROR_UNKNOWN`) in Mesa ANV on every shader using `sampler2D`. Keep `glslangValidator -V --target-env vulkan1.0` unless guarded by runtime fallback pipeline creation!
2. **Manual unrolling `8× textureGather` in `polar_tiled_direct`** blew Intel Gen9 128-GRF register file → `2×` slower (`5.8 → 11.5 ms`). Keep compact loops!
3. **`8×8` tile + `b0..b1` `u_polar_minmax` culling loop** added `+4 ms` pure culling overhead (`14,400` WGs).
4. **Runtime `for (k < taps)` loop** prevented sampler pipelining (`+4.7 ms`). Use separate constant `4` / `8` loops.
5. **Per-light `barrier()`s + partial-WG `tid < 81`** inside `16×16` killed warp latency hiding (`FLAT 2.64 → 5.36 ms`).
6. **`8×8` + `s_wg_todo` barriers inside `Pass B`** slowed `FLAT_HALF 1.26 → 2.20 ms` and `FULL_PCF 5.20 → 5.91 ms`. Keep `16×8` zero-barrier `Pass B`!
7. **Replacing paired `textureGather` with single-ray `texelFetch`** caused `36–46 LSB` stair-stepping. Never do it!
8. **Shrinking `PHOS_SDF_DYN_STAMP` `20 → 10 wpx`** increased RC steps by `+20.7%`.
9. **Using `> 32 KB` SLM** breaks mobile GPUs (keep `polar_atlas_analytic` at `29,472 B`).
10. **Prefixing GLSL identifiers with `gl_`** fails compilation (`gl_d` → `glass_d`).
11. **Vulkan format mismatch** (e.g., binding `R16G16_SFLOAT` to `rgba16f` image) breaks validation. Always match format & check `phos_fmt_ok`.
12. **Defaulting to `B10G11R11_UFLOAT_PACK32`** introduces up to `1.8 LSB` error in blue after ACES; keep opt-in only.
13. **Calling `get_device_api_name`/`get_device_api_version`/`get_device_type` on `RenderingDevice`** fails — in Godot 4.8 those are on `RenderingServer` (`get_current_rendering_driver_name`, `get_video_adapter_api_version`, `get_video_adapter_type`).
14. **Android dlopen `cannot locate symbol "log2"`** (2027-01-01, Mali-G57): `build/build_android.sh` must link `-lm` (DT_NEEDED libm.so); stripped `.so` otherwise loads on desktop NDK linking but dies at dlopen on device. Verify with `llvm-readelf -d | grep NEEDED`.
15. **Exported builds have no editor class cache for extension classes**: GDScript referencing `PhosWorld2D` (typed vars, `PhosWorld2D.SHAPE_*`) fails to parse in exported games (`Could not find type`). Shipped `phos_view.gd` + examples use Node2D-typed `@export var world` + untyped handle and file-local constant mirrors — keep it that way.
16. **Open visual check:** Verify user-flagged point `(957, 393)` inside the blue glass pane with `KEY_6` (`u_sdf_dyn`) to confirm whether the cursor core glow hides a moving `dyn_occ` or if there is a glass-entry edge issue.

---

## 9. Recommended Next Steps (Roadmap)
1. ~~**Prune dead legacy shaders** + dead `PhosGpuState` fields~~ — **DONE in v0.1.0 cleanup** (see §3 REMOVED list; `sh_fan`→`sh_dhb` rename).
2. **Real-world game integration:** Expose `remove_hero_light`/`remove_spark`/`remove_occluder` via packed `PhosHandle`, plus optional `PhosLight2D` / `PhosOccluder2D` helper nodes reading `Node2D.global_transform`.
3. **Sprite / TileMap albedo pipeline:** Add a Godot `SubViewport` or `CanvasItem` shader reading `u_direct` + `u_gi` + `u_emit` so arbitrary game textures + optional normal maps get full Phos2D lighting.
4. **Device fallbacks for ancient Android GPUs:** Compile secondary `rgba16f`/`rgba8` + `<16 KB` SLM (no `s_dir[2048]`) shader variants selected automatically when `phos_fmt_ok(...)` fails or `max_slm < 32768`.
5. **Opt-in `B10G11R11` Mobile/4K tier**. (Windows MinGW + Android NDK build scripts and the 64-hero/256-dyn/2000-spark stress preset now exist: `build/build_windows.sh`, `build/build_android.sh`, `examples/stress_test/` preset 3.)
6. **Optional Vulkan 1.1 `subgroupMin/Max` variant** for `polar_atlas_analytic` with runtime `compute_pipeline_create` probe and silent `vulkan1.0` fallback.
7. **World-space camera/resolution decoupling:** Parameterize `WORLD_W/H`, `SDF_W/H`, `DIR_W/H` instead of hardcoded `512×288` in shaders so any aspect ratio (16:10, 21:9, mobile) works natively.
8. **PSO / binary shader cache** using `RenderingDevice` binary cache to eliminate first-frame stutter.
