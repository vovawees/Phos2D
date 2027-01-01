#version 450
#extension GL_GOOGLE_include_directive : require
#include "common/phos_types.glsl"

layout(location = 0) in vec2 v_local;
layout(location = 1) flat in float v_emit_r;
layout(location = 0) out float out_sdf;

void main() {
    out_sdf = phos_sdf_encode(min(length(v_local) - v_emit_r, 20.0));
}
