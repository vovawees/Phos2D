#pragma once

#include <stddef.h>
#include <stdint.h>

#define PHOS_WORLD_W        512u
#define PHOS_WORLD_H        288u
#define PHOS_SDF_W          960u
#define PHOS_SDF_H          540u
#define PHOS_DIR_W          1280u
#define PHOS_DIR_H          720u
#define PHOS_GI_W           256u
#define PHOS_GI_H           144u
#define PHOS_GI_OUT_W       128u
#define PHOS_GI_OUT_H       72u
#define PHOS_RC_LEVELS      4u

#define PHOS_MAX_LIGHTS     4096u
#define PHOS_MAX_HERO       64u
#define PHOS_POLAR_RES      2048u
#define PHOS_POLAR_RINGS    32u
#define PHOS_POLAR_MM_W     512u
#define PHOS_POLAR_SEC_W    64u
#define PHOS_POLAR_MAX_DIST 600.0f
#define PHOS_MAX_OCCLUDERS  512u

#define PHOS_SDF_MIN_D      (-32.0f)
#define PHOS_SDF_MAX_D      (128.0f)
#define PHOS_SDF_RANGE      (160.0f)
#define PHOS_SDF_DYN_STAMP  (20.0f)

#define PHOS_SHAPE_CIRCLE   0u
#define PHOS_SHAPE_BOX      1u
#define PHOS_SHAPE_CAPSULE  2u

#define PHOS_OCC_GLASS      1u

#define PHOS_ANIM_NONE      0u
#define PHOS_ANIM_FLICKER   1u
#define PHOS_ANIM_PULSE     2u
#define PHOS_ANIM_NEON      3u
#define PHOS_ANIM_SWEEP     4u

typedef struct PhosGpuLight {
    alignas(16) float pos[2];
    float    cutoff_radius;
    uint32_t color_rgb9e5;
    uint32_t emit_sh_fall;
    uint32_t dir_cone_len;
    uint32_t ch_grp_flags_anim;
    uint32_t polar_or_seed;
} PhosGpuLight;
static_assert(sizeof(PhosGpuLight) == 32, "GpuLight must be 32 B");

typedef struct PhosStaticSegment {
    alignas(16) float x0;
    float y0, x1, y1;
} PhosStaticSegment;
static_assert(sizeof(PhosStaticSegment) == 16, "StaticSegment must be 16 B");

typedef struct PhosGpuOccluder {
    alignas(16) float pos[2];
    float    rot_cs[2];
    float    scale[2];
    uint32_t shape_id;
    uint32_t channel_mask;
    uint32_t flags_param;
    uint32_t tr_rg_fp16;
    uint32_t tr_ba_fp16;
    uint32_t mat_edge_meta;
} PhosGpuOccluder;
static_assert(sizeof(PhosGpuOccluder) == 48, "GpuOccluder must be 48 B");

typedef struct PhosM2Push {
    alignas(4) float inv_size[2];
    float    time_sec;
    float    s0;
    uint32_t count;
    uint32_t flags;
    uint32_t _pad[2];
} PhosM2Push;
static_assert(sizeof(PhosM2Push) == 32, "PhosM2Push must be 32 B");

typedef struct PhosM2RcPush {
    alignas(4) float inv_size[2];
    uint32_t w;
    uint32_t h;
    uint32_t cascade_idx;
    uint32_t max_cascade;
    float    base_len;
    uint32_t flags;
} PhosM2RcPush;
static_assert(sizeof(PhosM2RcPush) == 32, "PhosM2RcPush must be 32 B");

typedef struct PhosPolarPush {
    alignas(4) float world_size[2];
    float    inv_world[2];
    float    time_sec;
    uint32_t start_y;
    uint32_t count;
    uint32_t polar_res;
} PhosPolarPush;
static_assert(sizeof(PhosPolarPush) == 32, "PhosPolarPush must be 32 B");

typedef struct PhosAnalyticPush {
    alignas(4) float time_sec;
    uint32_t start_y;
    uint32_t hero_count;
    uint32_t static_count;
    uint32_t dyn_count;
    uint32_t flags;
    uint32_t _p0;
    uint32_t _p1;
} PhosAnalyticPush;
static_assert(sizeof(PhosAnalyticPush) == 32, "AnalyticPush must be 32 B");

typedef struct PhosDirectPush {
    alignas(4) float inv_out[2];
    uint32_t out_w;
    uint32_t out_h;
    uint32_t hero_count;
    uint32_t flags;
    uint32_t _p0;
    uint32_t _p1;
} PhosDirectPush;
static_assert(sizeof(PhosDirectPush) == 32, "DirectPush must be 32 B");
