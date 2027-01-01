extends Node

# Mirrors of the C-registered PhosWorld2D constants (AI_AGENT_BRIEF §5).
# Local copies on purpose: exported builds may lack the editor class cache,
# so scripts must not reference the extension class name at compile time.
const SHAPE_CIRCLE := 0
const SHAPE_BOX := 1
const SHAPE_CAPSULE := 2
const ANIM_NONE := 0
const ANIM_FLICKER := 1
const ANIM_PULSE := 2
const ANIM_NEON := 3
const ANIM_SWEEP := 4
const TONEMAP_ACES := 0
const TONEMAP_AGX := 1
const TONEMAP_REINHARD := 2
const TONEMAP_LINEAR := 3
## Sequential on-device benchmark runner (Android APK / desktop alike).
##
## Runs each scenario for 9 s (frame-time samples collected between 2–8 s,
## i.e. after shader-compile warmup), prints one machine-readable line per
## scenario, then quits:
##   [BENCH] id=<id> avg_fps=.. p1low_fps=.. frames=.. | <extra>
## Phos2D scenarios append the raw GPU profiler string. Order is
## cool→hot on purpose: vanilla baselines first, max-stress last, so
## thermal throttling hurts the last scenario least unfairly — still,
## treat late-scenario numbers on a hot phone with care.
##
## Desktop equivalent: tools/bench.sh (per-second medians at 1920×1080).

@onready var world = $PhosWorld2D
@onready var view: TextureRect = $PhosView
@onready var label: Label = $HUD/Label

const DUR := 9.0
const WARMUP := 2.0
const SAMPLE_END := 8.0

var _scenarios: Array = [
	{"id": "vanilla_pcf13_11", "kind": "vanilla", "filter": "pcf13"},
	{"id": "vanilla_pcf5_11", "kind": "vanilla", "filter": "pcf5"},
	{"id": "vanilla_pcf13_64", "kind": "vanilla", "filter": "pcf13", "lights": 64},
	{"id": "phos_mode0", "kind": "phos", "mode": 0},
	{"id": "phos_mode1_sparks2000", "kind": "phos", "mode": 1},
	{"id": "phos_paused", "kind": "phos", "paused": true},
	{"id": "phos_stress64", "kind": "phos", "stress": true},
]
var _idx := -1
var _t := 0.0
var _samples: Array[float] = []
var _vanilla_inst: Node = null

func _ready() -> void:
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	print("[BENCH] header viewport=%s screen=%s" % [
		str(get_viewport().get_visible_rect().size),
		str(DisplayServer.screen_get_size())])
	# Pretouch the world so device caps are known before the first scenario.
	world.paused = true
	await get_tree().create_timer(1.5).timeout
	world.paused = false
	if world.is_gpu_ready():
		print("[BENCH] device ", world.get_device_info())
	_next()

func _next() -> void:
	_finish_current()  # reports the scenario that is ending (no-op at start)
	_idx += 1
	if _idx >= _scenarios.size():
		print("[BENCH] ALL DONE")
		label.text = "Benchmark done — check logcat [BENCH] lines."
		await get_tree().create_timer(2.0).timeout
		get_tree().quit()
		return
	_t = 0.0
	_samples.clear()
	var sc: Dictionary = _scenarios[_idx]
	label.text = "Scenario %d/%d: %s" % [_idx + 1, _scenarios.size(), str(sc["id"])]
	match str(sc.get("kind", "")):
		"vanilla":
			world.process_mode = Node.PROCESS_MODE_DISABLED
			view.visible = false
			var packed: PackedScene = load("res://tests/vanilla_cmp/vanilla_cmp.tscn")
			_vanilla_inst = packed.instantiate()
			_vanilla_inst.set("filter_override", str(sc.get("filter", "pcf13")))
			if sc.has("lights"):
				_vanilla_inst.set("light_count_override", int(sc["lights"]))
			add_child(_vanilla_inst)
		"phos":
			world.process_mode = Node.PROCESS_MODE_INHERIT
			view.visible = true
			world.paused = false
			world.gi_enabled = true
			world.polar_enabled = true
			world.direct_enabled = true
			if sc.get("stress", false):
				_apply_max_stress()
			else:
				world.rebuild_demo(int(sc.get("mode", 0)))
			if sc.get("paused", false):
				world.paused = true

func _process(delta: float) -> void:
	if _idx < 0 or _idx >= _scenarios.size():
		return
	_t += delta
	if _t > WARMUP and _t < SAMPLE_END:
		_samples.append(delta)
	if _t >= DUR:
		_next()

func _finish_current(report: bool = true) -> void:
	if _idx < 0 or _idx >= _scenarios.size():
		return
	var sc: Dictionary = _scenarios[_idx]
	if report and _samples.size() > 10:
		var total := 0.0
		for d in _samples:
			total += d
		var avg_fps := float(_samples.size()) / total
		var sorted := _samples.duplicate()
		sorted.sort()
		var p99: float = sorted[int(float(sorted.size()) * 0.99)]
		var p1low := 1.0 / maxf(p99, 0.0001)
		var extra := ""
		if str(sc.get("kind", "")) == "phos":
			extra = " | GPU %s | CPU=%.3fms Hero=%d Sparks=%d Occ=%d" % [
				world.get_gpu_prof_str(), world.get_cpu_pack_ms(),
				world.get_hero_count(), world.get_spark_count(),
				world.get_occluder_count()]
		print("[BENCH] id=%s avg_fps=%.2f p1low_fps=%.2f frames=%d%s" % [
			str(sc["id"]), avg_fps, p1low, _samples.size(), extra])
	if _vanilla_inst != null:
		_vanilla_inst.queue_free()
		_vanilla_inst = null

func _apply_max_stress() -> void:
	# Same construction as examples/stress_test preset 3 (kept in sync by hand).
	world.clear_scene()
	world.add_occluder(256, 6, 256, 6, SHAPE_BOX, 0, 0, 0, 0, true)
	world.add_occluder(256, 282, 256, 6, SHAPE_BOX, 0, 0, 0, 0, true)
	world.add_occluder(6, 144, 6, 144, SHAPE_BOX, 0, 0, 0, 0, true)
	world.add_occluder(506, 144, 6, 144, SHAPE_BOX, 0, 0, 0, 0, true)
	var rng := RandomNumberGenerator.new()
	rng.seed = 12345
	for i in range(256):
		var sh := i % 3
		world.add_occluder(rng.randf_range(24, 488), rng.randf_range(24, 264),
			6.0 if sh == 0 else 5.0, 5.0 if sh == 0 else 3.4, sh,
			rng.randf_range(0, 6.28), rng.randf_range(-2.4, 2.4),
			rng.randf_range(-12, 12), rng.randf_range(-12, 12), false)
	for gy in range(8):
		for gx in range(8):
			var c := Color.from_hsv(float(gx + gy * 8) / 64.0, 0.85, 1.0)
			var anim := (gx + gy) % 5
			var cone := 0.45 if anim == ANIM_SWEEP else 0.0
			world.add_hero_light(32 + gx * 64, 24 + gy * 33, 190, 3.5,
				c.r * 1.6, c.g * 1.6, c.b * 1.6, float(gx), cone, anim)
	for i in range(2000):
		var c2 := Color.from_hsv(rng.randf(), 0.9, 1.0)
		var a := rng.randf_range(0, 6.283)
		var sp := rng.randf_range(10, 45)
		world.add_spark(rng.randf_range(16, 496), rng.randf_range(16, 272),
			rng.randf_range(1.6, 3.2), c2.r * 1.6, c2.g * 1.6, c2.b * 1.6,
			cos(a) * sp, sin(a) * sp, i % 4)
