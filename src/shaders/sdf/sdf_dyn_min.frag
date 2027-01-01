#version 450
#extension GL_GOOGLE_include_directive : require
#include "common/phos_types.glsl"

layout(set = 0, binding = 0, std430) readonly buffer OccBuf { PhosGpuOccluder u_occ[]; };
layout(location = 0) in vec2 v_world;
layout(location = 1) flat in uint v_idx;
layout(location = 0) out float out_sdf;

void main() {
    float d = phos_sdf_eval(v_world, u_occ[v_idx]);
    out_sdf = phos_sdf_encode(min(d, 20.0));
}
