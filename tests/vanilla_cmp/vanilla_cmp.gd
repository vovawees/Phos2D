extends Node2D
## Vanilla Godot comparison scene: 11 PointLight2D (PCF13 shadows) + 57
## LightOccluder2D (9 walls + 48 spinning crates) at 1920x1080.
## No GI, no glass, no subsurface — the baseline Phos2D is benchmarked
## against in tools/bench.sh. Prints one FPS line per second.


var crates: Array[Node2D] = []
var spins: Array[float] = []
var vels: Array[Vector2] = []
var _t := 0.0
var _shot_t := 0.0

func _ready() -> void:
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	var bg := ColorRect.new()
	bg.color = Color(0.75, 0.74, 0.79)
	bg.size = Vector2(1920, 1080)
	add_child(bg)
	var mod := CanvasModulate.new()
	mod.color = Color(0.05, 0.06, 0.09)
	add_child(mod)

	var grad := GradientTexture2D.new()
	grad.width = 256; grad.height = 256
	grad.fill = GradientTexture2D.FILL_RADIAL
	grad.fill_from = Vector2(0.5, 0.5); grad.fill_to = Vector2(1.0, 0.5)
	var g := Gradient.new()
	g.colors = PackedColorArray([Color(1,1,1,1), Color(0,0,0,1)])
	grad.gradient = g

	var sx := 1920.0 / 512.0; var sy := 1080.0 / 288.0
	var walls := [
		[256,6,256,6],[256,282,256,6],[6,144,6,144],[506,144,6,144],
		[72,144,60,4],[256,144,76,4],[440,144,60,4],[256,44,4,34],[256,244,4,34]
	]
	for w in walls:
		var o := LightOccluder2D.new()
		var p := OccluderPolygon2D.new()
		p.polygon = PackedVector2Array([
			Vector2((w[0]-w[2])*sx, (w[1]-w[3])*sy), Vector2((w[0]+w[2])*sx, (w[1]-w[3])*sy),
			Vector2((w[0]+w[2])*sx, (w[1]+w[3])*sy), Vector2((w[0]-w[2])*sx, (w[1]+w[3])*sy)
		])
		o.occluder = p; add_child(o)

	for i in range(48):
		var n := Node2D.new()
		n.position = Vector2(randf_range(120, 1800), randf_range(120, 960))
		var o := LightOccluder2D.new()
		var p := OccluderPolygon2D.new()
		p.polygon = PackedVector2Array([Vector2(-22,-12), Vector2(22,-12), Vector2(22,12), Vector2(-22,12)])
		o.occluder = p; n.add_child(o); add_child(n)
		crates.append(n); spins.append(randf_range(-2.4, 2.4))
		vels.append(Vector2(randf_range(-60,60), randf_range(-60,60)))

	var lamps := [
		[256,100,240,Color(1.0,0.85,0.68)],[68,52,240,Color(1.0,0.45,0.14)],
		[195,92,200,Color(1.0,0.40,0.12)],[435,58,250,Color(0.15,0.65,1.0)],
		[325,102,200,Color(0.14,0.60,1.0)],[72,228,240,Color(0.16,1.0,0.3)],
		[188,195,190,Color(0.15,1.0,0.28)],[442,224,250,Color(1.0,0.2,0.88)],
		[320,196,190,Color(0.85,0.18,1.0)],[156,36,270,Color(1,0.95,0.8)],
		[356,252,270,Color(0.95,1,0.95)]
	]
	for l in lamps:
		var pl := PointLight2D.new()
		pl.position = Vector2(l[0]*sx, l[1]*sy)
		pl.texture = grad
		pl.texture_scale = (l[2] * 2.0 * sx) / 256.0
		pl.color = l[3]; pl.energy = 1.6
		pl.shadow_enabled = true
		pl.shadow_filter = Light2D.SHADOW_FILTER_PCF13
		add_child(pl)

func _process(delta: float) -> void:
	for i in range(crates.size()):
		crates[i].rotation += spins[i] * delta
		crates[i].position += vels[i] * delta
		if crates[i].position.x < 80 or crates[i].position.x > 1840: vels[i].x = -vels[i].x
		if crates[i].position.y < 80 or crates[i].position.y > 1000: vels[i].y = -vels[i].y
	_t += delta
	_shot_t += delta
	if OS.get_environment("PHOS_SCREENSHOT") != "" and _shot_t >= 2.5:
		var img := get_viewport().get_texture().get_image()
		img.save_png(OS.get_environment("PHOS_SCREENSHOT"))
		print("[VANILLA] screenshot saved")
		get_tree().quit()
	if _t >= 1.0:
		_t = 0.0
		var fps := Engine.get_frames_per_second()
		print("[VANILLA PointLight2D PCF13] FPS=%d (%.2fms) | 11 lights | 57 occluders | NO glass/GI/subsurf!" % [fps, 1000.0/max(fps,1)])
