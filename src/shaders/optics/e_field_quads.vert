#version 450
#extension GL_GOOGLE_include_directive : require
#include "common/phos_types.glsl"

layout(set = 0, binding = 0, std430) readonly buffer LightBuf {
    PhosGpuLight u_lights[];
};

layout(push_constant) uniform Push {
    vec2  inv_size;
    float time_sec;
    float s0;
    uint  count;
    uint  flags;
    uint  _pad0;
    uint  _pad1;
} pc;

layout(location = 0) out vec2 v_local;
layout(location = 1) flat out vec3 v_color;
layout(location = 2) flat out float v_emit_r;

const vec2 k_quad[6] = vec2[](
    vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
                              vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0)
);

void main() {
    PhosGpuLight L = u_lights[uint(gl_InstanceIndex)];
    float emit_r = max(unpackHalf2x16(L.emit_sh_fall).x, 1.25);
    vec2 rel = k_quad[gl_VertexIndex] * (emit_r + 1.5);
    vec2 wpos = L.pos + rel;
    gl_Position = vec4(wpos * pc.inv_size * 2.0 - 1.0, 0.0, 1.0);

    uint anim_mode = (L.ch_grp_flags_anim >> 24) & 0xFFu;
    float mod_v = phos_anim_mod(anim_mode, pc.time_sec, L.polar_or_seed);
    v_color  = phos_unpack_rgb9e5(L.color_rgb9e5) * mod_v;
    v_local  = rel;
    v_emit_r = emit_r;
}
