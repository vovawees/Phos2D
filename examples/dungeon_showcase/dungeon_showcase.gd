extends Node
## Phos2D dungeon showcase — the main interactive demo / profiler harness.
##
## Shows the built-in dungeon (11 hero lights, spinning crates, stained glass,
## optional 2000 sparks via PHOS_BENCH_MODE=1). Keys: 1–0 view modes,
## T tonemap, [ ] exposure, F1–F6 pipeline toggles, SPACE pause,
## WASD + mouse wheel camera, mouse moves hero light 0.
##
## Automation env vars (used by tests/smoke_test.sh, tools/bench.sh and the
## screenshot tool): PHOS_PAUSED=1, PHOS_SCREENSHOT=<png path>,
## PHOS_SHOT_VIEW=<0..9>, PHOS_SHOT_TONEMAP=<0..3>,
## PHOS_GI_ENABLED/PHOS_POLAR_ENABLED/PHOS_DIRECT_ENABLED=0|1 (ablation).

@onready var world = $PhosWorld2D
@onready var preview: TextureRect = $TextureRect

var cam := Vector2(256.0, 144.0)
var zoom: float = 1.0
var dbg_flags: int = 0
var mat: ShaderMaterial
var _printed: bool = false
var _t: float = 0.0
var _shot_t: float = 0.0
var _cache: Dictionary = {}

func _ready() -> void:
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	var sh: Shader = load("res://addons/phos2d/phos_m6_view.gdshader")
	mat = ShaderMaterial.new()
	mat.shader = sh
	mat.set_shader_parameter("u_direct",   world.get_direct_texture())
	mat.set_shader_parameter("u_sdf_view", world.get_sdf_view_texture())
	mat.set_shader_parameter("u_sdf_stat", world.get_sdf_static_texture())
	mat.set_shader_parameter("u_sdf_dyn",  world.get_sdf_dyn_texture())
	mat.set_shader_parameter("u_sdf_gls",  world.get_sdf_glass_texture())
	mat.set_shader_parameter("u_glass",    world.get_glass_texture())
	mat.set_shader_parameter("u_gi",       world.get_gi_texture())
	mat.set_shader_parameter("u_emit",     world.get_emit_texture())
	preview.texture = world.get_direct_texture()
	preview.material = mat
	if world.get_mode() == 1:
		world.view_mode = 1
	# Automation hooks (smoke test / bench / screenshots).
	if OS.get_environment("PHOS_GI_ENABLED") != "":
		world.gi_enabled = OS.get_environment("PHOS_GI_ENABLED") == "1"
	if OS.get_environment("PHOS_POLAR_ENABLED") != "":
		world.polar_enabled = OS.get_environment("PHOS_POLAR_ENABLED") == "1"
	if OS.get_environment("PHOS_DIRECT_ENABLED") != "":
		world.direct_enabled = OS.get_environment("PHOS_DIRECT_ENABLED") == "1"
	if OS.get_environment("PHOS_PAUSED") == "1":
		world.paused = true
	if OS.get_environment("PHOS_SHOT_VIEW") != "":
		world.view_mode = int(OS.get_environment("PHOS_SHOT_VIEW"))
	if OS.get_environment("PHOS_SHOT_TONEMAP") != "":
		world.tonemap_mode = int(OS.get_environment("PHOS_SHOT_TONEMAP"))
	zoom = world.zoom_value

func _set_p(k: String, v: Variant) -> void:
	if _cache.get(k) != v:
		_cache[k] = v
		mat.set_shader_parameter(k, v)

func _vm_to_shader(vm: int) -> int:
	if vm == 0 or vm == 1: return 0
	if vm == 2: return 2
	return vm + 1

func _unhandled_input(ev: InputEvent) -> void:
	if ev is InputEventKey and ev.pressed:
		match ev.keycode:
			KEY_1: world.view_mode = 0
			KEY_2: world.view_mode = 1
			KEY_3: world.view_mode = 2
			KEY_4: world.view_mode = 3
			KEY_5: world.view_mode = 4
			KEY_6: world.view_mode = 5
			KEY_7: world.view_mode = 6
			KEY_8: world.view_mode = 7
			KEY_9: world.view_mode = 8
			KEY_0: world.view_mode = 9
			KEY_SPACE: world.paused = not world.paused
			KEY_F1: world.gi_enabled = not world.gi_enabled
			KEY_F2: world.polar_enabled = not world.polar_enabled
			KEY_F3: world.direct_enabled = not world.direct_enabled
			KEY_F4: dbg_flags ^= 8; world.set_dbg_flags(dbg_flags)
			KEY_F5: dbg_flags ^= 16; world.set_dbg_flags(dbg_flags)
			KEY_F6: world.gi_interleave = not world.gi_interleave
			KEY_T:  world.tonemap_mode = (world.tonemap_mode + 1) % 4
			KEY_BRACKETLEFT:  world.exposure = clamp(world.exposure - 0.1, 0.1, 4.0)
			KEY_BRACKETRIGHT: world.exposure = clamp(world.exposure + 0.1, 0.1, 4.0)
	elif ev is InputEventMouseButton and ev.pressed:
		if ev.button_index == MOUSE_BUTTON_WHEEL_UP:
			zoom = clamp(zoom * 1.15, 0.25, 4.0)
			world.zoom_value = zoom
		elif ev.button_index == MOUSE_BUTTON_WHEEL_DOWN:
			zoom = clamp(zoom / 1.15, 0.25, 4.0)
			world.zoom_value = zoom

func _process(delta: float) -> void:
	zoom = world.zoom_value
	var spd := 180.0 / zoom
	if Input.is_key_pressed(KEY_A) or Input.is_key_pressed(KEY_LEFT):  cam.x -= spd * delta
	if Input.is_key_pressed(KEY_D) or Input.is_key_pressed(KEY_RIGHT): cam.x += spd * delta
	if Input.is_key_pressed(KEY_W) or Input.is_key_pressed(KEY_UP):    cam.y -= spd * delta
	if Input.is_key_pressed(KEY_S) or Input.is_key_pressed(KEY_DOWN):  cam.y += spd * delta
	world.set_camera(cam.x, cam.y, zoom)

	var vp := get_viewport().get_visible_rect().size
	var uv := preview.get_local_mouse_position() / vp
	var s0: float = world.get_s0()  # explicit: world is untyped (export-safe)
	world.set_cursor_world(cam.x + (uv.x - 0.5) * 512.0 * s0, cam.y + (uv.y - 0.5) * 288.0 * s0)

	_set_p("u_mode",             _vm_to_shader(world.view_mode))
	_set_p("u_cam_subtex",       Vector2(world.get_cam_subtex_x(), world.get_cam_subtex_y()))
	_set_p("u_cam_origin",       Vector2(world.get_cam_origin_x(), world.get_cam_origin_y()))
	_set_p("u_s0",               s0)
	_set_p("u_exposure",         world.exposure)
	_set_p("u_gi_intensity",     world.gi_intensity)
	_set_p("u_emit_intensity",   world.emit_intensity)
	_set_p("u_ao_strength",      world.ao_strength)
	_set_p("u_subsurf_strength", world.subsurf_strength)
	_set_p("u_tonemap_mode",     world.tonemap_mode)
	_set_p("u_dither_strength",  world.dither_strength)
	_set_p("u_glass_boost",      world.glass_tint_boost)
	_set_p("u_tile_size",        world.tile_size)
	_set_p("u_vignette",         world.vignette)
	_set_p("u_wall_ambient",     world.wall_ambient)
	_set_p("u_floor_a",          world.floor_color_a)
	_set_p("u_floor_b",          world.floor_color_b)

	if not _printed and world.is_gpu_ready():
		print("[Phos2D] ", world.get_caps_summary())
		print("[Phos2D] DEV: ", world.get_device_info())
		print("[Phos2D] Keys: 1-0 views | SPACE pause | T tonemap | [/] exposure | F1 GI | F2 Polar | F3 Dir | F4 1-tap | F5 flat | F6 GI-interleave | WASD+Wheel")
		_printed = true

	_t += delta
	if _t >= 1.0:
		_t = 0.0
		var fps := Engine.get_frames_per_second()
		var ms := 1000.0 / float(max(fps, 1))
		print("[Phos2D] mode=%d vm=%d tm=%d il=%d | FPS=%d (%.2fms) | GPU %s | CPU=%.3fms | Hero=%d Sparks=%d Occ=%d s0=%.2f RCsk=%d PolSk=%d" % [
			world.get_mode(), world.view_mode, world.tonemap_mode, int(world.gi_interleave),
			fps, ms, world.get_gpu_prof_str(), world.get_cpu_pack_ms(),
			world.get_hero_count(), world.get_spark_count(), world.get_occluder_count(),
			s0, world.get_rc_skipped(), world.get_polar_skipped()
		])

	# Screenshot automation: PHOS_SCREENSHOT=<abs path>.png (after ~2.5 s).
	var shot := OS.get_environment("PHOS_SCREENSHOT")
	if shot != "":
		_shot_t += delta
		if _shot_t >= 2.5:
			var img := get_viewport().get_texture().get_image()
			img.save_png(shot)
			print("[Phos2D] screenshot saved: ", shot)
			get_tree().quit()
