#ifndef PHOS_TYPES_GLSL
#define PHOS_TYPES_GLSL

const float PHOS_SDF_MIN_D     = -32.0;
const float PHOS_SDF_RANGE     = 160.0;
const float PHOS_SDF_DYN_STAMP = 20.0;

struct PhosGpuLight {
    vec2  pos;
    float cutoff_radius;
    uint  color_rgb9e5;
    uint  emit_sh_fall;
    uint  dir_cone_len;
    uint  ch_grp_flags_anim;
    uint  polar_or_seed;
};

struct PhosGpuOccluder {
    vec2 pos;
    vec2 rot_cs;
    vec2 scale;
    uint shape_id;
    uint channel_mask;
    uint flags_param;
    uint tr_rg_fp16;
    uint tr_ba_fp16;
    uint mat_edge_meta;
};

vec3 phos_unpack_rgb9e5(uint p) {
    int e = int(p >> 27) - 24;
    float s = exp2(float(e));
    return vec3(float(p & 0x1FFu), float((p >> 9) & 0x1FFu), float((p >> 18) & 0x1FFu)) * s;
}

float phos_anim_mod(uint mode, float t, uint seed_u) {
    if (mode == 0u || mode == 4u) return 1.0;
    float ph = float(seed_u & 0xFFFFu) * (6.2831853 / 65535.0);
    if (mode == 1u) { /* Flicker (candle / fire) */
        return 0.84 + 0.10 * sin(t * 8.7 + ph) + 0.06 * sin(t * 19.3 + ph * 1.9);
    }
    if (mode == 2u) { /* Breathing pulse */
        return 0.72 + 0.28 * sin(t * 2.2 + ph);
    }
    /* Smooth neon hum */
    return 0.90 + 0.06 * sin(t * 14.0 + ph) + 0.04 * sin(t * 5.7 + ph * 1.3);
}

float phos_sdf_eval(vec2 p, PhosGpuOccluder o) {
    vec2 d = p - o.pos;
    vec2 l = vec2(d.x * o.rot_cs.x + d.y * o.rot_cs.y,
                 -d.x * o.rot_cs.y + d.y * o.rot_cs.x);
    if (o.shape_id == 0u) return length(l) - o.scale.x;
    if (o.shape_id == 1u) {
        vec2 q = abs(l) - o.scale;
        return length(max(q, vec2(0.0))) + min(max(q.x, q.y), 0.0);
    }
    l.x -= clamp(l.x, -o.scale.x, o.scale.x);
    return length(l) - o.scale.y;
}

float phos_sdf_encode(float d) { return clamp((d - PHOS_SDF_MIN_D) / PHOS_SDF_RANGE, 0.0, 1.0); }
float phos_sdf_decode(float u) { return u * PHOS_SDF_RANGE + PHOS_SDF_MIN_D; }

#endif
