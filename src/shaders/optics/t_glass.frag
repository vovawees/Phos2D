#version 450
#extension GL_GOOGLE_include_directive : require
#include "common/phos_types.glsl"

layout(set = 0, binding = 0, std430) readonly buffer OccBuf { PhosGpuOccluder u_occ[]; };
layout(location = 0) in vec2 v_world;
layout(location = 1) flat in uint v_idx;
layout(location = 0) out vec4 out_glass;

void main() {
    PhosGpuOccluder o = u_occ[v_idx];
    float d = phos_sdf_eval(v_world, o);
    float cov = smoothstep(0.6, -0.4, d);
    if (cov <= 0.001) { out_glass = vec4(0.0); return; }
    vec2 rg = unpackHalf2x16(o.tr_rg_fp16);
    vec2 ba = unpackHalf2x16(o.tr_ba_fp16);
    out_glass = vec4(vec3(rg.x, rg.y, ba.x) * cov, cov * ba.y);
}
