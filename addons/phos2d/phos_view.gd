class_name PhosView
extends TextureRect
## Drop-in display node for PhosWorld2D. Binds all textures and dirty-syncs Inspector visual settings.

## Typed as the builtin base Node2D on purpose: exported builds can lack
## the editor class cache, so this script must not reference the
## PhosWorld2D class name at parse time. All API calls go through the
## untyped _w handle (dynamic dispatch to the extension instance).
@export var world: Node2D
var _w
@export var view_shader: Shader = preload("res://addons/phos2d/phos_m6_view.gdshader")

var mat: ShaderMaterial
var _cache: Dictionary = {}

func _ready() -> void:
	if world == null:
		world = get_parent().get_node_or_null("PhosWorld2D")
	if world == null:
		push_error("PhosView: assign `world` (PhosWorld2D).")
		return
	_w = world
	mat = ShaderMaterial.new()
	mat.shader = view_shader
	mat.set_shader_parameter("u_direct",   _w.get_direct_texture())
	mat.set_shader_parameter("u_sdf_view", _w.get_sdf_view_texture())
	mat.set_shader_parameter("u_sdf_stat", _w.get_sdf_static_texture())
	mat.set_shader_parameter("u_sdf_dyn",  _w.get_sdf_dyn_texture())
	mat.set_shader_parameter("u_sdf_gls",  _w.get_sdf_glass_texture())
	mat.set_shader_parameter("u_glass",    _w.get_glass_texture())
	mat.set_shader_parameter("u_gi",       _w.get_gi_texture())
	mat.set_shader_parameter("u_emit",     _w.get_emit_texture())
	texture = _w.get_direct_texture()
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
	if _w == null or mat == null:
		return
	_set_if_changed("u_mode",             _view_mode_to_shader(_w.view_mode))
	_set_if_changed("u_cam_subtex",       Vector2(_w.get_cam_subtex_x(), _w.get_cam_subtex_y()))
	_set_if_changed("u_cam_origin",       Vector2(_w.get_cam_origin_x(), _w.get_cam_origin_y()))
	_set_if_changed("u_s0",               _w.get_s0())
	_set_if_changed("u_exposure",         _w.exposure)
	_set_if_changed("u_gi_intensity",     _w.gi_intensity)
	_set_if_changed("u_emit_intensity",   _w.emit_intensity)
	_set_if_changed("u_ao_strength",      _w.ao_strength)
	_set_if_changed("u_subsurf_strength", _w.subsurf_strength)
	_set_if_changed("u_tonemap_mode",     _w.tonemap_mode)
	_set_if_changed("u_dither_strength",  _w.dither_strength)
	_set_if_changed("u_glass_boost",      _w.glass_tint_boost)
	_set_if_changed("u_tile_size",        _w.tile_size)
	_set_if_changed("u_vignette",         _w.vignette)
	_set_if_changed("u_wall_ambient",     _w.wall_ambient)
	_set_if_changed("u_floor_a",          _w.floor_color_a)
	_set_if_changed("u_floor_b",          _w.floor_color_b)

func _process(_delta: float) -> void:
	sync_all()
