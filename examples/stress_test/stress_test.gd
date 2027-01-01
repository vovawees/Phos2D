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
## Phos2D stress test — three presets, switchable live with keys 1 / 2 / 3:
##   1: built-in dungeon, 11 hero lights (mode=0)
##   2: built-in dungeon + 2000 bouncing sparks (mode=1)
##   3: max stress — 64 hero lights + 256 spinning occluders + 2000 sparks,
##      all placed from GDScript through the public API.
## For automation (tools/bench.sh) set PHOS_STRESS_PRESET=1|2|3.

@onready var world = $PhosWorld2D
@onready var label: Label = $HUD/PresetLabel

var _t: float = 0.0
var _shot_t: float = 0.0
var _printed: bool = false

func _ready() -> void:
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	var p := 1
	if OS.get_environment("PHOS_STRESS_PRESET") != "":
		p = int(OS.get_environment("PHOS_STRESS_PRESET"))
	apply_preset(p)

func _unhandled_input(ev: InputEvent) -> void:
	if ev is InputEventKey and ev.pressed:
		match ev.keycode:
			KEY_1: apply_preset(1)
			KEY_2: apply_preset(2)
			KEY_3: apply_preset(3)

func apply_preset(p: int) -> void:
	match p:
		1:
			world.rebuild_demo(0)
			label.text = "Preset 1 — dungeon: 11 hero lights (keys 1/2/3 switch)"
		2:
			world.rebuild_demo(1)
			label.text = "Preset 2 — dungeon + 2000 sparks (keys 1/2/3 switch)"
		_:
			apply_max_stress()
			label.text = "Preset 3 — MAX: 64 hero + 256 spinning occluders + 2000 sparks (keys 1/2/3 switch)"
	print("[Phos2D] stress preset %d: Hero=%d Sparks=%d Occ=%d" % [
		p, world.get_hero_count(), world.get_spark_count(), world.get_occluder_count()])

func apply_max_stress() -> void:
	world.clear_scene()
	# Room shell (static).
	world.add_occluder(256, 6, 256, 6, SHAPE_BOX, 0, 0, 0, 0, true)
	world.add_occluder(256, 282, 256, 6, SHAPE_BOX, 0, 0, 0, 0, true)
	world.add_occluder(6, 144, 6, 144, SHAPE_BOX, 0, 0, 0, 0, true)
	world.add_occluder(506, 144, 6, 144, SHAPE_BOX, 0, 0, 0, 0, true)
	var rng := RandomNumberGenerator.new()
	rng.seed = 12345
	# 256 dynamic spinning occluders.
	for i in range(256):
		var sh := i % 3
		world.add_occluder(rng.randf_range(24, 488), rng.randf_range(24, 264),
			6.0 if sh == 0 else 5.0, 5.0 if sh == 0 else 3.4, sh,
			rng.randf_range(0, 6.28), rng.randf_range(-2.4, 2.4),
			rng.randf_range(-12, 12), rng.randf_range(-12, 12), false)
	# 64 hero lights in an 8x8 grid, cycling colors/animations.
	for gy in range(8):
		for gx in range(8):
			var c := Color.from_hsv(float(gx + gy * 8) / 64.0, 0.85, 1.0)
			var anim := (gx + gy) % 5
			var cone := 0.45 if anim == ANIM_SWEEP else 0.0
			world.add_hero_light(32 + gx * 64, 24 + gy * 33, 190, 3.5,
				c.r * 1.6, c.g * 1.6, c.b * 1.6, float(gx), cone, anim)
	# 2000 moving sparks.
	for i in range(2000):
		var c2 := Color.from_hsv(rng.randf(), 0.9, 1.0)
		var a := rng.randf_range(0, 6.283)
		var sp := rng.randf_range(10, 45)
		world.add_spark(rng.randf_range(16, 496), rng.randf_range(16, 272),
			rng.randf_range(1.6, 3.2), c2.r * 1.6, c2.g * 1.6, c2.b * 1.6,
			cos(a) * sp, sin(a) * sp, i % 4)

func _process(delta: float) -> void:
	if not _printed and world.is_gpu_ready():
		print("[Phos2D] ", world.get_caps_summary())
		print("[Phos2D] DEV: ", world.get_device_info())
		_printed = true
	_t += delta
	if _t >= 1.0:
		_t = 0.0
		var fps := Engine.get_frames_per_second()
		print("[Phos2D] mode=%d vm=%d tm=%d il=%d | FPS=%d (%.2fms) | GPU %s | CPU=%.3fms | Hero=%d Sparks=%d Occ=%d s0=%.2f RCsk=%d PolSk=%d" % [
			world.get_mode(), world.view_mode, world.tonemap_mode, int(world.gi_interleave),
			fps, 1000.0 / float(max(fps, 1)), world.get_gpu_prof_str(), world.get_cpu_pack_ms(),
			world.get_hero_count(), world.get_spark_count(), world.get_occluder_count(),
			world.get_s0(), world.get_rc_skipped(), world.get_polar_skipped()
		])
	# Screenshot automation (same contract as dungeon_showcase).
	var shot := OS.get_environment("PHOS_SCREENSHOT")
	if shot != "":
		_shot_t += delta
		if _shot_t >= 2.5:
			var img := get_viewport().get_texture().get_image()
			img.save_png(shot)
			print("[Phos2D] screenshot saved: ", shot)
			get_tree().quit()
