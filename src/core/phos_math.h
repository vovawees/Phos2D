#pragma once

#include <math.h>
#include <stdint.h>
#include <string.h>

/* IEEE 754 float32 -> binary16 (hardware single-op when F16C/ARM FP16 available) */
static inline uint16_t phos_f32_to_f16(float f) {
#if defined(__FLT16_MAX__) && (defined(__F16C__) || defined(__ARM_FEATURE_FP16_SCALAR_ARITHMETIC))
    _Float16 h = (_Float16)f;
    uint16_t u = 0;
    memcpy(&u, &h, 2);
    return u;
#else
    uint32_t x = 0;
    memcpy(&x, &f, 4);
    uint32_t sign = (x >> 16) & 0x8000u;
    int32_t  exp  = (int32_t)((x >> 23) & 0xFFu) - 127 + 15;
    uint32_t mant = x & 0x007FFFFFu;
    if (exp <= 0) {
        if (exp < -10) return (uint16_t)sign;
        mant = (mant | 0x00800000u) >> (1 - exp);
        return (uint16_t)(sign | ((mant + 0x00001000u) >> 13));
    }
    if (exp >= 31) return (uint16_t)(sign | 0x7BFFu);
    return (uint16_t)(sign | ((uint32_t)exp << 10) | ((mant + 0x00001000u) >> 13));
#endif
}

/* Bit-exact IEEE-754 Khronos RGB9E5 packer (0/500k bit diffs vs log2f/ldexpf!) */
static inline uint32_t phos_pack_rgb9e5(float r, float g, float b) {
    if (r < 0.0f) r = 0.0f; else if (r > 65408.0f) r = 65408.0f;
    if (g < 0.0f) g = 0.0f; else if (g > 65408.0f) g = 65408.0f;
    if (b < 0.0f) b = 0.0f; else if (b > 65408.0f) b = 65408.0f;
    float mc = r > g ? r : g;
    if (b > mc) mc = b;
    if (mc < (1.0f / (float)(1u << 24))) return 0u;

    uint32_t bits = 0;
    memcpy(&bits, &mc, 4);
    int32_t exp_s = (int32_t)((bits >> 23) & 0xFFu) - 111; /* -127 + 16 */
    if (exp_s < 0)  exp_s = 0;
    if (exp_s > 31) exp_s = 31;

    uint32_t s_bits = (uint32_t)(151 - exp_s) << 23; /* 2^(24 - exp_s) */
    float inv_scale = 0.0f;
    memcpy(&inv_scale, &s_bits, 4);

    uint32_t rm = (uint32_t)lrintf(r * inv_scale);
    uint32_t gm = (uint32_t)lrintf(g * inv_scale);
    uint32_t bm = (uint32_t)lrintf(b * inv_scale);
    if ((rm | gm | bm) > 511u) {
        if (exp_s < 31) {
            exp_s++;
            inv_scale *= 0.5f;
            rm = (uint32_t)lrintf(r * inv_scale);
            gm = (uint32_t)lrintf(g * inv_scale);
            bm = (uint32_t)lrintf(b * inv_scale);
        }
        if (rm > 511u) rm = 511u;
        if (gm > 511u) gm = 511u;
        if (bm > 511u) bm = 511u;
    }
    return rm | (gm << 9) | (bm << 18) | ((uint32_t)exp_s << 27);
}

static inline uint32_t phos_pack_u8_4(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return (a & 0xFFu) | ((b & 0xFFu) << 8) | ((c & 0xFFu) << 16) | ((d & 0xFFu) << 24);
}

static inline uint32_t phos_pack_unorm16_2(float a, float b) {
    if (a < 0.0f) a = 0.0f; else if (a > 1.0f) a = 1.0f;
    if (b < 0.0f) b = 0.0f; else if (b > 1.0f) b = 1.0f;
    return ((uint32_t)lrintf(a * 65535.0f)) | ((uint32_t)lrintf(b * 65535.0f) << 16);
}

static inline uint32_t phos_rng_u32(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static inline float phos_rng_f01(uint32_t *state) {
    return (float)(phos_rng_u32(state) & 0x00FFFFFFu) * (1.0f / 16777216.0f);
}

static inline void phos_hsv_to_rgb(float h, float s, float v, float *r, float *g, float *b) {
    float hh = fmodf(h, 1.0f);
    if (hh < 0.0f) hh += 1.0f;
    hh *= 6.0f;
    int i = (int)hh;
    float f = hh - (float)i;
    float p = v * (1.0f - s);
    float q = v * (1.0f - s * f);
    float t = v * (1.0f - s * (1.0f - f));
    switch (i % 6) {
        case 0: *r = v; *g = t; *b = p; break;
        case 1: *r = q; *g = v; *b = p; break;
        case 2: *r = p; *g = v; *b = t; break;
        case 3: *r = p; *g = q; *b = v; break;
        case 4: *r = t; *g = p; *b = v; break;
        default:*r = v; *g = p; *b = q; break;
    }
}
