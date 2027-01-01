#version 450
#extension GL_GOOGLE_include_directive : require
#include "common/phos_types.glsl"

layout(set = 0, binding = 0, std430) readonly buffer OccBuf { PhosGpuOccluder u_occ[]; };
layout(push_constant) uniform Push { vec2 inv_size; float time_sec; float s0; uint count; uint flags; uint _p0; uint _p1; } pc;

layout(location = 0) out vec2 v_world;
layout(location = 1) flat out uint v_idx;

const vec2 k_quad[6] = vec2[]( vec2(-1,-1), vec2(1,-1), vec2(1,1), vec2(-1,-1), vec2(1,1), vec2(-1,1) );

void main() {
    uint idx = uint(gl_InstanceIndex);
    PhosGpuOccluder o = u_occ[idx];
    if ((o.flags_param & 1u) == 0u) {
        gl_Position = vec4(2.0, 2.0, 0.0, 1.0);
        v_world = vec2(0.0); v_idx = 0u; return;
    }
    vec2 local = k_quad[gl_VertexIndex] * (o.scale + vec2(21.5));
    vec2 wpos = o.pos + vec2(o.rot_cs.x * local.x - o.rot_cs.y * local.y,
                             o.rot_cs.y * local.x + o.rot_cs.x * local.y);
    gl_Position = vec4(wpos * pc.inv_size * 2.0 - 1.0, 0.0, 1.0);
    v_world = wpos; v_idx = idx;
}
