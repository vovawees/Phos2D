class_name PhosView
extends TextureRect
## Drop-in display node for PhosWorld2D. Binds all textures and dirty-syncs Inspector visual settings.

@export var world: PhosWorld2D
@export var view_shader: Shader = preload("res://addons/phos2d/phos_m6_view.gdshader")

var mat: ShaderMaterial
var _cache: Dictionary = {}

func _ready() -> void:
	if world == null:
		world = get_parent().get_node_or_null("PhosWorld2D") as PhosWorld2D
	if world == null:
		push_error("PhosView: assign `world` (PhosWorld2D).")
		return
	mat = ShaderMaterial.new()
	mat.shader = view_shader
	mat.set_shader_parameter("u_direct",   world.get_direct_texture())
	mat.set_shader_parameter("u_sdf_view", world.get_sdf_view_texture())
	mat.set_shader_parameter("u_sdf_stat", world.get_sdf_static_texture())
	mat.set_shader_parameter("u_sdf_dyn",  world.get_sdf_dyn_texture())
	mat.set_shader_parameter("u_sdf_gls",  world.get_sdf_glass_texture())
	mat.set_shader_parameter("u_glass",    world.get_glass_texture())
	mat.set_shader_parameter("u_gi",       world.get_gi_texture())
	mat.set_shader_parameter("u_emit",     world.get_emit_texture())
	texture = world.get_direct_texture()
	material = mat
	sync_all()

func _set_if_changed(key: String, val: Variant) -> void:
	if _cache.get(key) != val:
		_cache[key] = val
		mat.set_shader_parameter(key, val)

func _view_mode_to_shader(vm: int) -> int:
	if vm == 0 or vm == 1:
		return 0
	if vm == 2:
		return 2
	return vm + 1

func sync_all() -> void:
	if world == null or mat == null:
		return
	_set_if_changed("u_mode",             _view_mode_to_shader(world.view_mode))
	_set_if_changed("u_cam_subtex",       Vector2(world.get_cam_subtex_x(), world.get_cam_subtex_y()))
	_set_if_changed("u_cam_origin",       Vector2(world.get_cam_origin_x(), world.get_cam_origin_y()))
	_set_if_changed("u_s0",               world.get_s0())
	_set_if_changed("u_exposure",         world.exposure)
	_set_if_changed("u_gi_intensity",     world.gi_intensity)
	_set_if_changed("u_emit_intensity",   world.emit_intensity)
	_set_if_changed("u_ao_strength",      world.ao_strength)
	_set_if_changed("u_subsurf_strength", world.subsurf_strength)
	_set_if_changed("u_tonemap_mode",     world.tonemap_mode)
	_set_if_changed("u_dither_strength",  world.dither_strength)
	_set_if_changed("u_glass_boost",      world.glass_tint_boost)
	_set_if_changed("u_tile_size",        world.tile_size)
	_set_if_changed("u_vignette",         world.vignette)
	_set_if_changed("u_wall_ambient",     world.wall_ambient)
	_set_if_changed("u_floor_a",          world.floor_color_a)
	_set_if_changed("u_floor_b",          world.floor_color_b)

func _process(_delta: float) -> void:
	sync_all()
