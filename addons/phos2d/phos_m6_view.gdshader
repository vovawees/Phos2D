shader_type canvas_item;

uniform sampler2D u_direct   : filter_linear, repeat_disable;
uniform sampler2D u_sdf_view : filter_linear, repeat_disable; /* 960x540 RG16_UNORM (.r=occ, .g=glass) */
uniform sampler2D u_sdf_stat : filter_linear, repeat_disable; /* debug mode 5 */
uniform sampler2D u_sdf_dyn  : filter_linear, repeat_disable; /* debug mode 6 */
uniform sampler2D u_sdf_gls  : filter_linear, repeat_disable; /* debug mode 7 */
uniform sampler2D u_glass    : filter_linear, repeat_disable;
uniform sampler2D u_gi       : filter_linear, repeat_disable;
uniform sampler2D u_emit     : filter_linear, repeat_disable;

uniform int   u_mode = 0;
uniform vec2  u_cam_subtex = vec2(0.0);
uniform vec2  u_cam_origin = vec2(0.0);
uniform float u_s0 = 1.0;

/* Visual settings (defaults match M15-P11 1:1!) */
uniform float u_exposure         = 0.92;
uniform float u_gi_intensity     = 0.34;
uniform float u_emit_intensity   = 0.30;
uniform float u_ao_strength      = 0.34;
uniform float u_subsurf_strength = 0.95;
uniform int   u_tonemap_mode     = 0; /* 0=ACES, 1=AgX Soft, 2=Reinhard, 3=Linear */
uniform float u_dither_strength  = 1.0;
uniform float u_glass_boost      = 1.50;
uniform float u_tile_size        = 16.0;
uniform float u_vignette         = 0.0;
uniform vec4  u_wall_ambient     = vec4(0.014, 0.016, 0.024, 1.0);
uniform vec4  u_floor_a          = vec4(0.68, 0.67, 0.72, 1.0);
uniform vec4  u_floor_b          = vec4(0.80, 0.79, 0.84, 1.0);

const vec2 WORLD_SZ  = vec2(512.0, 288.0);
const vec2 INV_WORLD = vec2(1.0 / 512.0, 1.0 / 288.0);

float decode_sdf(float u) { return fma(u, 160.0, -32.0); }
float ign(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }

vec3 tonemap_agx_soft(vec3 x) {
    /* Fast LUT-free AgX-inspired inset + sigmoid shoulder (preserves saturated neon/glass hues!) */
    const mat3 inset = mat3(
        vec3(0.84247906, 0.04232824, 0.04237565),
        vec3(0.07843360, 0.87846864, 0.07843360),
        vec3(0.07922375, 0.07916613, 0.87914297)
    );
    const mat3 outset = mat3(
        vec3( 1.19687900, -0.05289685, -0.05297163),
        vec3(-0.09802088,  1.15190313, -0.09804345),
        vec3(-0.09902974, -0.09896118,  1.15107368)
    );
    vec3 v = max(inset * max(x, vec3(0.0)), vec3(1e-6));
    v = clamp((log2(v) + 12.47393) / 16.5, 0.0, 1.0);
    vec3 v2 = v * v;
    vec3 v4 = v2 * v2;
    v = 15.5 * v4 * v2 - 40.14 * v4 * v + 31.96 * v4 - 6.868 * v2 * v + 0.4298 * v2 + 0.1191 * v - 0.00232;
    v = max(outset * v, vec3(0.0));
    return clamp(pow(v, vec3(2.2)), vec3(0.0), vec3(1.0));
}

vec3 apply_tonemap(vec3 c) {
    c *= u_exposure;
    if (u_tonemap_mode == 1) return tonemap_agx_soft(c);
    if (u_tonemap_mode == 2) return clamp(c / (c + vec3(1.0)), vec3(0.0), vec3(1.0));
    if (u_tonemap_mode == 3) return clamp(c, vec3(0.0), vec3(1.0));
    /* Default: ACES Filmic */
    return clamp((c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14), vec3(0.0), vec3(1.0));
}

void fragment() {
    vec2 wpos = UV * WORLD_SZ + u_cam_subtex;
    vec2 uv   = wpos * INV_WORLD;
    vec2 sv   = texture(u_sdf_view, uv).rg;
    float d_occ = decode_sdf(sv.r);

    if (u_mode == 2) {
        float cont = 0.06 * smoothstep(0.90, 1.0, sin(d_occ * 0.785398));
        vec3 col = vec3(0.03, 0.04, 0.07) + vec3(cont * 0.7, cont * 1.1, cont * 1.5);
        if (d_occ < 0.0) col = mix(vec3(0.05, 0.02, 0.08), vec3(0.25, 0.85, 1.0), exp(d_occ * 0.45));
        float d_g = decode_sdf(sv.g);
        if (d_g < 0.2) col = mix(col, exp(-texture(u_glass, uv).rgb * 1.6), 0.75);
        col += texture(u_gi, uv).rgb * 0.6 + texture(u_emit, uv).rgb * 0.5;
        COLOR = vec4(col / (col + 1.0), 1.0);
    } else if (u_mode == 4) {
        COLOR = vec4(apply_tonemap(texture(u_direct, UV).rgb), 1.0);
    } else if (u_mode == 5) {
        float v = texture(u_sdf_stat, uv).r;
        COLOR = vec4(v, v, v, 1.0);
    } else if (u_mode == 6) {
        float v = texture(u_sdf_dyn, uv).r;
        COLOR = vec4(v, v, v, 1.0);
    } else if (u_mode == 7) {
        float v = texture(u_sdf_gls, uv).r;
        COLOR = vec4(v, v, v, 1.0);
    } else if (u_mode == 8) {
        COLOR = vec4(texture(u_glass, uv).rgb, 1.0);
    } else if (u_mode == 9) {
        COLOR = vec4(apply_tonemap(texture(u_gi, uv).rgb), 1.0);
    } else if (u_mode == 10) {
        COLOR = vec4(apply_tonemap(texture(u_emit, uv).rgb), 1.0);
    } else {
        float aa = clamp(fwidth(d_occ) * 0.75, 0.12, 0.55);
        float wall_mask = smoothstep(aa, -aa, d_occ);

        vec3 floor_col = vec3(0.0);
        if (wall_mask < 0.999) {
            vec3 gi = texture(u_gi, uv).rgb * u_gi_intensity;
            vec3 emit_core = texture(u_emit, uv).rgb * u_emit_intensity;
            vec2 abs_w = u_cam_origin + wpos * u_s0;
            float inv_ts = 1.0 / max(u_tile_size, 1.0);
            vec2 tile = floor(abs_w * inv_ts);
            float checker = mod(tile.x + tile.y, 2.0);
            vec2 tf = fract(abs_w * inv_ts);
            float md = min(min(tf.x, 1.0 - tf.x), min(tf.y, 1.0 - tf.y));
            float mw = max(fwidth(md) * 1.1, 0.008);
            float mortar = smoothstep(0.04 - mw, 0.04 + mw, md);
            vec3 floor_alb = mix(u_floor_a.rgb, u_floor_b.rgb, checker) * mix(0.70, 1.0, mortar);

            float ao = mix(1.0 - u_ao_strength, 1.0, smoothstep(0.0, 7.5, max(d_occ, 0.0)));
            vec3 direct = texture(u_direct, UV).rgb;
            floor_col = floor_alb * (direct + gi) * ao + emit_core;

            float d_g = decode_sdf(sv.g);
            if (d_g < aa * 1.5) {
                float gm = smoothstep(aa, -aa, d_g);
                vec3 g_col = exp(-texture(u_glass, uv).rgb * 1.5);
                floor_col = mix(floor_col, floor_col * g_col * u_glass_boost + g_col * 0.18, gm * 0.85);
            }
        }

        vec3 wall_col = u_wall_ambient.rgb;
        if (wall_mask > 0.001) {
            float depth = max(-d_occ, 0.0);
            if (depth < 3.8 && u_subsurf_strength > 0.001) {
                vec2 dx = vec2(2.0 / 960.0, 0.0);
                vec2 dy = vec2(0.0, 2.0 / 540.0);
                float dL = decode_sdf(texture(u_sdf_view, uv - dx).r);
                float dR = decode_sdf(texture(u_sdf_view, uv + dx).r);
                float dU = decode_sdf(texture(u_sdf_view, uv - dy).r);
                float dD = decode_sdf(texture(u_sdf_view, uv + dy).r);
                vec2 g_raw = vec2(dR - dL, dD - dU) * 0.5;
                float glen = length(g_raw);
                vec2 n = g_raw / max(glen, 1e-4);

                vec2 tang = vec2(-n.y, n.x) * 0.004;
                vec2 suv = clamp((wpos + n * (depth + 1.8)) * INV_WORLD, vec2(0.0), vec2(1.0));
                vec3 d_rim = 0.50 * texture(u_direct, suv).rgb
                           + 0.25 * texture(u_direct, clamp(suv - tang, vec2(0.0), vec2(1.0))).rgb
                           + 0.25 * texture(u_direct, clamp(suv + tang, vec2(0.0), vec2(1.0))).rgb;
                vec3 l_edge = d_rim + texture(u_gi, suv).rgb * u_gi_intensity;

                vec3 sigma_stone = vec3(0.55, 0.68, 0.85);
                float rim_fade = 1.0 - smoothstep(1.8, 3.8, depth);
                vec3 subsurf = l_edge * exp(-depth * sigma_stone) * rim_fade;
                float bevel  = exp(-depth * 1.65) * 0.42;
                vec3 wall_alb = vec3(0.62, 0.60, 0.68);
                wall_col += wall_alb * (subsurf * u_subsurf_strength + l_edge * bevel * rim_fade);
            }
        }

        vec3 col = mix(floor_col, wall_col, wall_mask);
        if (u_vignette > 0.001) {
            vec2 vc = UV - vec2(0.5);
            col *= clamp(1.0 - u_vignette * dot(vc, vc) * 2.5, 0.0, 1.0);
        }
        col = apply_tonemap(col);
        if (u_dither_strength > 0.001) {
            col += (ign(FRAGCOORD.xy) - ign(FRAGCOORD.xy + vec2(17.0, 59.0))) * (u_dither_strength / 255.0);
        }
        COLOR = vec4(max(col, vec3(0.0)), 1.0);
    }
}
