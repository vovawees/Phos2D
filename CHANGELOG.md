# Changelog

All notable changes to Phos2D. Dates are release dates; benchmark numbers are
always tied to the hardware they were measured on (see README).

## Unreleased

- Removed GitHub Actions workflows (`.github/workflows/`) — builds/tests/
  releases are manual via `build/build_linux.sh`, `tests/smoke_test.sh`,
  `tools/bench.sh`, `tools/package_release.sh` (see CONTRIBUTING).
- Android arm64 **built and verified on device** (Galaxy SM-A165F,
  Mali-G57 MC2, Android 17): `libphos2d.android.arm64.so` links `-lm` now
  (without it: `dlopen failed: cannot locate symbol "log2"`). Phone bench
  via new `tests/bench_android/` sequential runner — vanilla PCF13 9.6 FPS
  vs Phos2D mode=0 29.7 / mode=1 30.0 / 64-hero stress 22.6 FPS.
- Exported-build GDScript fix: `phos_view.gd` and the examples no longer
  reference the `PhosWorld2D` class name at parse time (Node2D-typed
  export + untyped handle, local constant mirrors) — exported games
  without an editor class cache parse cleanly.
- Expanded vanilla comparison matrix (`tests/vanilla_cmp/` env knobs
  `PHOS_VANILLA_FILTER=off|none|pcf5|pcf13`, `PHOS_VANILLA_LIGHTS`,
  `PHOS_VANILLA_CRATES`; deterministic seeded layout) and Phos2D ablation
  rows (GI off / polar off) in `tools/bench.sh`. Fresh numbers (same iGPU):
  vanilla shadows-off 79 FPS / PCF5 33 / PCF13 22 / PCF13×64 lights 16 FPS
  vs Phos2D mode=0 100 FPS and 64-hero stress 62 FPS.

## v0.1.0 — 2027-01-01

First public release: a drag-and-drop `addons/phos2d/` for Godot 4.8
(Forward+, Vulkan 1.0+).

### Highlights
- Exact analytical polar shadows: 2048 rays per hero light (up to 64),
  circle/OBB/capsule primitives, no SDF stair-stepping on the shadow path.
- Beer-Lambert stained glass with exact chord transmittance and stacking.
- Contact-hardening soft shadows: Bowling (2009) 1-fetch Gaussian CDF with
  paired `textureGather` PCF fallback on grazing angles.
- 4-cascade Radiance Cascades GI fed by up to 4096 emissive sparks
  (2000-spark scene measured at essentially zero extra GPU cost vs 4 sparks).
- ACES / AgX Soft / Reinhard / Linear tonemapping, rim subsurface, IGN dither.
- Pure C23 unity-build GDExtension, zero runtime dependencies,
  `< 32 KB` shared-memory budget (29,472 B worst shader).

### Release packaging
- Portable Linux x86_64 binary (`-march=x86-64-v2`, no AVX2 SIGILL risk);
  `PHOS_MARCH=x86-64-v3` remains available for local builds.
- Windows x86_64 DLL built with MinGW-w64 (link-verified; runtime on Windows
  hardware not yet tested — see README platform status).
- Self-contained addon layout: libraries now resolve under
  `res://addons/phos2d/bin/...` (`phos2d.gdextension` fixed accordingly).
- `tools/package_release.sh` builds `dist/phos2d-<version>-godot4.8.zip`
  with `INSTALL.md`, quickstart example, and `SHA256SUMS.txt`.

### Cleanup
- Removed dead legacy shaders (M0–M2 composites, IQ/fan/penumbra optics,
  `polar_tiled_direct`, single-tile polar atlas, `sdf_iq_pack`, …) and the
  long-dead `phos_m3_view`/`phos_m5_view` presentation shaders.
- Removed never-created GPU resources from `PhosGpuState`
  (`sh_pen`/`pipe_pen_*`/`uset_pen`, `sh_pvr`/`pipe_pvr`/`uset_pvr`, `tex_pvis`).
  Renamed the live Pass-B fields `sh_fan` → `sh_dhb` (polar resolve-edge).
- `gi_interleave` Inspector property now reflects the effective value under
  `auto_device_profile` (e.g. all-cascades-every-frame on discrete GPUs).
- Build is warning-free (`-Wall -Wextra -Wpedantic`, verified with `-Werror`).

### Verified on this release (Intel HD 530 iGPU, 1920×1080, vsync off)
- Vanilla `PointLight2D` PCF13 (11 lights / 57 occluders): **22 FPS**
- Phos2D mode=0 (11 hero + GI + glass + subsurf): **101 FPS**, GPU 6.57 ms
- Phos2D mode=1 (+2000 sparks): **99 FPS**, GPU 6.63 ms
- Max stress (64 hero + 256 dyn + 2000 sparks): **62.5 FPS**, GPU 12.95 ms
- Paused idle: CPU pack ≈ 0.001 ms, GPU tot = 0.000 ms

Full methodology: `tools/bench.sh`, `tests/smoke_test.sh`, `tests/vanilla_cmp/`.
