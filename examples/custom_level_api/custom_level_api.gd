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
## Minimal custom level built entirely from GDScript through the PhosWorld2D
## public API. This is the fastest way to see how to drive Phos2D in your own
## game: clear_scene() + add_occluder() / add_glass_box() / add_hero_light() /
## add_spark(), then tweak Inspector properties (tonemap_mode, exposure, ...).
## World units are pixels of the fixed 512x288 world (see AI_AGENT_BRIEF.md).

@onready var world = $PhosWorld2D

func _ready() -> void:
	world.clear_scene()  # also disables cursor_follows_mouse: lights stay put

	# --- Static room: four outer walls + a central pillar ---
	world.add_occluder(256, 6, 256, 6, SHAPE_BOX, 0, 0, 0, 0, true)     # top wall
	world.add_occluder(256, 282, 256, 6, SHAPE_BOX, 0, 0, 0, 0, true)   # bottom wall
	world.add_occluder(6, 144, 6, 144, SHAPE_BOX, 0, 0, 0, 0, true)     # left wall
	world.add_occluder(506, 144, 6, 144, SHAPE_BOX, 0, 0, 0, 0, true)   # right wall
	world.add_occluder(180, 144, 14, 14, SHAPE_CIRCLE, 0, 0, 0, 0, true) # round pillar
	world.add_occluder(332, 144, 8, 34, SHAPE_BOX, 0, 0, 0, 0, true)    # wall segment

	# --- Stained glass: Beer-Lambert absorb RGB + alpha ---
	world.add_glass_box(256, 144, 6, 28, 0.90, 0.45, 0.05, 1.0)  # amber pane
	world.add_glass_box(256, 62, 30, 5, 0.08, 0.35, 0.95, 1.0)   # blue pane

	# --- One dynamic spinning crate (moves + rotates every frame) ---
	world.add_occluder(320, 110, 8, 5, SHAPE_BOX, 0.3, 1.5, 6, 3, false)
	world.add_occluder(120, 210, 6, 6, SHAPE_CAPSULE, 0.0, -0.8, -4, 0, false)

	# --- Hero lights: flickering torch, sweeping spotlight, cool omni ---
	world.add_hero_light(110, 144, 260, 5.0, 1.8, 0.9, 0.35, 0.0, 0.0, ANIM_FLICKER)
	world.add_hero_light(400, 60, 280, 3.5, 1.2, 1.5, 1.9, 1.57, 0.45, ANIM_SWEEP)
	world.add_hero_light(430, 230, 240, 4.0, 0.3, 1.1, 1.7, 0.0, 0.0, ANIM_PULSE)

	# --- A spark: cheap emissive point feeding the Radiance Cascades GI ---
	world.add_spark(110, 144, 3.5, 1.0, 0.5, 0.15, 0, 0, ANIM_FLICKER)
	world.add_spark(256, 150, 2.5, 0.9, 0.6, 0.2, 4, -2, ANIM_NEON)

	# --- Look: AgX tonemap at a slightly lifted exposure ---
	world.tonemap_mode = TONEMAP_AGX
	world.exposure = 1.0

	print("[Phos2D] custom level ready: Hero=%d Sparks=%d Occ=%d" % [
		world.get_hero_count(), world.get_spark_count(), world.get_occluder_count()])
