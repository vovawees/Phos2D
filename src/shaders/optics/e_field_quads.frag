#version 450

layout(location = 0) in vec2 v_local;
layout(location = 1) flat in vec3 v_color;
layout(location = 2) flat in float v_emit_r;

layout(location = 0) out vec4 out_e;

void main() {
    float d = length(v_local);
    float edge = 1.0 - smoothstep(v_emit_r - 0.8, v_emit_r + 1.2, d);
    out_e = vec4(v_color * edge, 1.0);
}
