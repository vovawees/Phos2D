#define _POSIX_C_SOURCE 200809L
#include "core/phos_arena.h"
#include "core/phos_math.h"
#include "core/phos_pool.h"
#include "core/phos_ring.h"
#include "generated/phos_gd_gen.h"
#include "gdextension_interface.h"
#include "scene/phos_contracts.h"

#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef __has_embed
static const uint8_t k_sdf_v[]  = {
#embed "../generated/sdf_dyn_min_vert.spv"
};
static const uint8_t k_sdf_f[]  = {
#embed "../generated/sdf_dyn_min_frag.spv"
};
static const uint8_t k_glss_v[] = {
#embed "../generated/t_glass_sdf_vert.spv"
};
static const uint8_t k_gls_v[]  = {
#embed "../generated/t_glass_vert.spv"
};
static const uint8_t k_gls_f[]  = {
#embed "../generated/t_glass_frag.spv"
};
static const uint8_t k_emit_v[] = {
#embed "../generated/sdf_emit_min_vert.spv"
};
static const uint8_t k_emit_f[] = {
#embed "../generated/sdf_emit_min_frag.spv"
};
static const uint8_t k_ef_v[]   = {
#embed "../generated/e_field_quads_vert.spv"
};
static const uint8_t k_ef_f[]   = {
#embed "../generated/e_field_quads_frag.spv"
};
static const uint8_t k_sgip_c[] = {
#embed "../generated/sdf_gi_pack.spv"
};
static const uint8_t k_svp_c[]  = {
#embed "../generated/sdf_view_pack.spv"
};
static const uint8_t k_rc_c[]   = {
#embed "../generated/rc_trace_merge.spv"
};
static const uint8_t k_gir_c[]  = {
#embed "../generated/gi_resolve_smooth.spv"
};
static const uint8_t k_psb_c[]  = {
#embed "../generated/polar_stat_bake.spv"
};
static const uint8_t k_paa_c[]  = {
#embed "../generated/polar_atlas_analytic.spv"
};
static const uint8_t k_dha_c[]  = {
#embed "../generated/polar_half_classify.spv"
};
static const uint8_t k_dhb_c[]  = {
#embed "../generated/polar_resolve_edge.spv"
};
#else
static const uint8_t k_sdf_v[]  = {
#include "../generated/sdf_dyn_min_vert_spv.inc"
};
static const uint8_t k_sdf_f[]  = {
#include "../generated/sdf_dyn_min_frag_spv.inc"
};
static const uint8_t k_glss_v[] = {
#include "../generated/t_glass_sdf_vert_spv.inc"
};
static const uint8_t k_gls_v[]  = {
#include "../generated/t_glass_vert_spv.inc"
};
static const uint8_t k_gls_f[]  = {
#include "../generated/t_glass_frag_spv.inc"
};
static const uint8_t k_emit_v[] = {
#include "../generated/sdf_emit_min_vert_spv.inc"
};
static const uint8_t k_emit_f[] = {
#include "../generated/sdf_emit_min_frag_spv.inc"
};
static const uint8_t k_ef_v[]   = {
#include "../generated/e_field_quads_vert_spv.inc"
};
static const uint8_t k_ef_f[]   = {
#include "../generated/e_field_quads_frag_spv.inc"
};
static const uint8_t k_sgip_c[] = {
#include "../generated/sdf_gi_pack_spv.inc"
};
static const uint8_t k_svp_c[]  = {
#include "../generated/sdf_view_pack_spv.inc"
};
static const uint8_t k_rc_c[]   = {
#include "../generated/rc_trace_merge_spv.inc"
};
static const uint8_t k_gir_c[]  = {
#include "../generated/gi_resolve_smooth_spv.inc"
};
static const uint8_t k_psb_c[]  = {
#include "../generated/polar_stat_bake_spv.inc"
};
static const uint8_t k_paa_c[]  = {
#include "../generated/polar_atlas_analytic_spv.inc"
};
static const uint8_t k_dha_c[]  = {
#include "../generated/polar_half_classify_spv.inc"
};
static const uint8_t k_dhb_c[]  = {
#include "../generated/polar_resolve_edge_spv.inc"
};
#endif

typedef struct { uint8_t data[PHOS_SIZE_STRINGNAME]; }       GdStringName;
typedef struct { uint8_t data[PHOS_SIZE_STRING]; }           GdString;
typedef struct { uint8_t data[PHOS_SIZE_RID]; }              GdRID;
typedef struct { uint8_t data[PHOS_SIZE_CALLABLE]; }         GdCallable;
typedef struct { uint8_t data[PHOS_SIZE_ARRAY]; }            GdArray;
typedef struct { uint8_t data[PHOS_SIZE_PACKEDBYTEARRAY]; }  GdPackedBytes;
typedef struct { uint8_t data[PHOS_SIZE_PACKEDCOLORARRAY]; } GdPackedColors;
typedef struct { uint8_t data[PHOS_SIZE_VARIANT]; }          GdVariant;
typedef struct { float r, g, b, a; }                         GdColor;
typedef struct { float x, y, w, h; }                         GdRect2;

typedef struct PhosGdApi {
    GDExtensionClassLibraryPtr library;
    GDExtensionInterfaceGetVariantFromTypeConstructor       variant_from_type;
    GDExtensionInterfaceGetVariantToTypeConstructor         variant_to_type;
    GDExtensionInterfaceVariantGetPtrConstructor            var_ctor;
    GDExtensionInterfaceVariantGetPtrDestructor             var_dtor;
    GDExtensionInterfaceVariantGetPtrBuiltinMethod          var_builtin_method;
    GDExtensionInterfaceVariantDestroy                      var_destroy;
    GDExtensionInterfaceStringNameNewWithUtf8Chars          sn_new_utf8;
    GDExtensionInterfaceStringNewWithUtf8Chars              str_new_utf8;
    GDExtensionInterfaceStringToUtf8Chars                   str_to_utf8;
    GDExtensionInterfacePackedByteArrayOperatorIndex        pba_index;
    GDExtensionInterfacePackedColorArrayOperatorIndex       pca_index;
    GDExtensionInterfaceGlobalGetSingleton                  get_singleton;
    GDExtensionInterfaceClassdbGetMethodBind                get_method_bind;
    GDExtensionInterfaceClassdbConstructObject3             construct_obj3;
    GDExtensionInterfaceClassdbRegisterExtensionClass6      reg_class6;
    GDExtensionInterfaceClassdbUnregisterExtensionClass     unreg_class;
    GDExtensionInterfaceClassdbRegisterExtensionClassMethod reg_method;
    GDExtensionInterfaceClassdbRegisterExtensionClassProperty reg_prop;
    GDExtensionInterfaceClassdbRegisterExtensionClassPropertyGroup reg_prop_group;
    GDExtensionInterfaceClassdbRegisterExtensionClassIntegerConstant reg_iconst;
    GDExtensionInterfaceObjectSetInstance                   obj_set_instance;
    GDExtensionInterfaceObjectMethodBindPtrcall             ptrcall;
    GDExtensionInterfaceObjectDestroy                       obj_destroy;
    GDExtensionInterfaceCallableCustomCreate2               callable_create2;
    GDExtensionInterfacePrintError                          print_err;

    GDExtensionVariantFromTypeConstructorFunc from_object, from_bool, from_int, from_float, from_string, from_color;
    GDExtensionTypeFromVariantConstructorFunc to_int, to_bool, to_float, to_color;
    GDExtensionPtrConstructor    ctor_array, ctor_pba, ctor_pca, ctor_rid, ctor_str;
    GDExtensionPtrDestructor     dtor_sn, dtor_str, dtor_callable, dtor_array, dtor_pba, dtor_pca;
    GDExtensionPtrBuiltInMethod  fn_pba_resize, fn_pca_resize, fn_array_push_back;

    GDExtensionMethodBindPtr mb_rs_get_rd, mb_rs_call_on_rt;
    GDExtensionMethodBindPtr mb_rd_is_fmt_supported, mb_rd_tex_create;
    GDExtensionMethodBindPtr mb_rd_ssbo_create, mb_rd_buf_update;
    GDExtensionMethodBindPtr mb_rd_shader_from_spirv, mb_rd_cpipe_create, mb_rd_rpipe_create;
    GDExtensionMethodBindPtr mb_rd_fbfmt_create, mb_rd_fb_create, mb_rd_sampler_create, mb_rd_uset_create;
    GDExtensionMethodBindPtr mb_rd_cl_begin, mb_rd_cl_bind_pipe, mb_rd_cl_bind_uset, mb_rd_cl_push, mb_rd_cl_dispatch, mb_rd_cl_end;
    GDExtensionMethodBindPtr mb_rd_dl_begin, mb_rd_dl_bind_pipe, mb_rd_dl_bind_uset, mb_rd_dl_push, mb_rd_dl_draw, mb_rd_dl_end;
    GDExtensionMethodBindPtr mb_rd_free_rid;
    GDExtensionMethodBindPtr mb_rd_cap_ts, mb_rd_ts_cnt, mb_rd_ts_frame, mb_rd_ts_name, mb_rd_ts_gpu;
    GDExtensionMethodBindPtr mb_rs_drv_name, mb_rs_api_ver, mb_rs_dev_type, mb_rd_dev_name, mb_rd_limit_get;
    GDExtensionMethodBindPtr mb_fmt_set_format, mb_fmt_set_width, mb_fmt_set_height, mb_fmt_set_type, mb_fmt_set_usage;
    GDExtensionMethodBindPtr mb_att_set_format, mb_att_set_usage;
    GDExtensionMethodBindPtr mb_rast_set_cull, mb_cbs_set_atts;
    GDExtensionMethodBindPtr mb_cba_en, mb_cba_sc, mb_cba_dc, mb_cba_cop, mb_cba_sa, mb_cba_da, mb_cba_aop;
    GDExtensionMethodBindPtr mb_samp_mag, mb_samp_min, mb_samp_ru, mb_samp_rv;
    GDExtensionMethodBindPtr mb_spirv_set_bc, mb_uni_set_type, mb_uni_set_binding, mb_uni_add_id;
    GDExtensionMethodBindPtr mb_tex2drd_set_rid, mb_node_set_process, mb_ref_unref;
} PhosGdApi;

typedef struct { PhosGdApi api; PhosArena perm_arena, level_arena, frame_arena; } PhosPluginState;
static PhosPluginState g_phos;

static inline double phos_now_ms(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec * 1e-6;
}

typedef struct PhosGpuState {
    GDExtensionObjectPtr rd;
    GDExtensionObjectPtr tex_obj_view, tex_obj_stat, tex_obj_dyn, tex_obj_sgls, tex_obj_glass, tex_obj_gi, tex_obj_emit, tex_obj_dir;

    GdRID tex_sdf_view, tex_sdf_stat, tex_sdf_dyn, tex_sdf_glass, tex_glass, tex_sdf_emit, tex_sdf_gi, tex_e, tex_rc_a, tex_rc_b, tex_gi;
    GdRID tex_pstat_dist, tex_pstat_tint, tex_pocc, tex_pgls, tex_ptint, tex_pmm, tex_psil, tex_psec, tex_hero, tex_dhalf, tex_emask, tex_dir;
    GdRID fb_sdf_stat, fb_sdf_dyn, fb_sdf_glass, fb_glass, fb_sdf_emit, fb_e, fb_dir;
    GdRID ssbo_lights, ssbo_heroes, ssbo_stat, ssbo_dyn, sampler_lin, sampler_near, sampler_pol, sampler_pol_near;
    GdRID sh_sdf, pipe_sdf, uset_stat, uset_dyn;
    GdRID sh_glss, pipe_glss, uset_glss;
    GdRID sh_gls, pipe_gls, uset_gls;
    GdRID sh_emit, pipe_emit, uset_emit;
    GdRID sh_ef, pipe_ef, uset_ef;
    GdRID sh_sgip, pipe_sgip, uset_sgip;
    GdRID sh_svp, pipe_svp, uset_svp;
    GdRID sh_rc, pipe_rc, uset_rc_ab, uset_rc_ba;
    GdRID sh_gir, pipe_gir, uset_gir;
    GdRID sh_psb, pipe_psb, uset_psb;
    GdRID sh_pol, pipe_pol, uset_pol;
    GdRID sh_dha, pipe_dha, uset_dha;
    GdRID sh_dhb, pipe_dhb, uset_dhb;

    bool f_stat, f_dyn, f_sgls, f_glass, f_emit, f_sgip, f_e, f_rc_a, f_rc_b, f_gi, f_psd, f_pst, f_pocc, f_pgls, f_ptint, f_pmm, f_psil, f_psec, f_hero, f_dhalf, f_emask, f_dir;
    bool f_fb_st, f_fb_dy, f_fb_gs, f_fb_gl, f_fb_em, f_fb_e, f_fb_dir;
    bool f_ss_l, f_ss_h, f_ss_st, f_ss_dy, f_smp, f_smpn, f_smpp, f_smppn;
    bool f_sh_sdf, f_p_sdf, f_u_st, f_u_dy;
    bool f_sh_glss, f_p_glss, f_u_glss;
    bool f_sh_gls, f_p_gls, f_u_gls;
    bool f_sh_emit, f_p_emit, f_u_emit;
    bool f_sh_ef, f_p_ef, f_u_ef;
    bool f_sh_sgip, f_p_sgip, f_u_sgip;
    bool f_sview, f_sh_svp, f_p_svp, f_u_svp;
    bool f_sh_rc, f_p_rc, f_u_ra, f_u_rb;
    bool f_sh_gir, f_p_gir, f_u_gir;
    bool f_sh_psb, f_p_psb, f_u_psb;
    bool f_sh_pol, f_p_pol, f_u_pol;
    bool f_sh_dha, f_p_dha, f_u_dha;
    bool f_sh_dhb, f_p_dhb, f_u_dhb;

    GdPackedBytes  pba_lights, pba_heroes, pba_stat, pba_dyn, pba_push;
    GdPackedColors clear_sdf, clear_zero;
    bool           buffers_ready, initialized, has_rd;
    uint64_t       last_static_gen, last_scene_gen, last_cursor_gen, gi_tick;
    char           summary[256];
    char           dev_info[320];
    char           dev_tier[32];
    _Atomic int64_t max_slm_bytes;
    _Atomic bool   gi_interleave;
    _Atomic bool   auto_profile;
    GdString       ts_str[5];
    bool           ts_ready;
    int64_t        prof_last_frame;
    PhosUploadRing ring;
    _Atomic uint64_t rc_skipped, polar_skipped;
    _Atomic uint64_t ack_static_gen, ack_scene_gen;
    _Atomic uint64_t gpu_ns_sdf, gpu_ns_gi, gpu_ns_pol, gpu_ns_dir, gpu_ns_tot;
    _Atomic bool     alive;
} PhosGpuState;

typedef struct PhosWorld2D {
    GDExtensionObjectPtr owner;
    PhosGpuState        *gpu;
    PhosSlotMap          spark_slots, occ_slots;
    float               *l_px, *l_py, *l_vx, *l_vy, *l_emit_r, *l_r, *l_g, *l_b;
    uint8_t             *l_anim; uint32_t *l_seed;
    uint32_t             hero_count;
    float                h_px[PHOS_MAX_HERO], h_py[PHOS_MAX_HERO], h_cut[PHOS_MAX_HERO], h_emit_r[PHOS_MAX_HERO];
    float                h_r[PHOS_MAX_HERO], h_g[PHOS_MAX_HERO], h_b[PHOS_MAX_HERO];
    float                h_ang[PHOS_MAX_HERO], h_cone[PHOS_MAX_HERO];
    uint8_t              h_anim[PHOS_MAX_HERO]; uint32_t h_seed[PHOS_MAX_HERO];
    float               *o_px, *o_py, *o_vx, *o_vy, *o_ang, *o_spin, *o_cos, *o_sin, *o_sx, *o_sy;
    float               *o_sr, *o_sg, *o_sb, *o_sa;
    uint8_t             *o_shape, *o_flags;
    double               cam_x, cam_y, zoom, s0, cam_sub_x, cam_sub_y, cam_orig_x, cam_orig_y, cursor_wx, cursor_wy;
    double               prev_ox, prev_oy;
    uint64_t             static_gen, scene_gen, cursor_gen;
    uint64_t             last_sent_static_gen, last_sent_scene_gen, last_sent_cursor_gen;
    uint32_t             mode, dbg_flags;
    int32_t              view_mode, tonemap_mode;
    bool                 paused, in_tree, cursor_follows_mouse, auto_device_profile, gi_interleave;
    float                exposure, gi_intensity, emit_intensity, ao_strength, subsurf_strength;
    float                dither_strength, glass_tint_boost, tile_size, vignette;
    GdColor              wall_ambient, floor_color_a, floor_color_b;
    double               elapsed_sec, last_cpu_ms;
    int                  octave_exp;
    uint32_t             static_occ_end;
} PhosWorld2D;

static inline GdStringName phos_sn(const char *s) { GdStringName sn = {0}; g_phos.api.sn_new_utf8(&sn, s); return sn; }
static inline void phos_sn_free(GdStringName *sn) { g_phos.api.dtor_sn(sn); }
static inline GDExtensionMethodBindPtr phos_bind(const char *c, const char *m, int64_t h) {
    GdStringName cn = phos_sn(c), mn = phos_sn(m);
    GDExtensionMethodBindPtr mb = g_phos.api.get_method_bind(&cn, &mn, h);
    phos_sn_free(&mn); phos_sn_free(&cn);
    if (!mb) g_phos.api.print_err("Phos2D: bind fail", m, __FILE__, __LINE__, 1);
    return mb;
}
static inline GDExtensionObjectPtr phos_new(const char *c) {
    GdStringName cn = phos_sn(c); GDExtensionObjectPtr o = g_phos.api.construct_obj3(&cn); phos_sn_free(&cn); return o;
}
static inline void phos_unref(GDExtensionObjectPtr o) {
    if (!o) return; uint8_t d = 0; g_phos.api.ptrcall(g_phos.api.mb_ref_unref, o, NULL, &d); if (d) g_phos.api.obj_destroy(o);
}
static inline bool phos_rid_ok(const GdRID *r) { uint64_t id = 0; memcpy(&id, r, 8); return id != 0; }
static inline void phos_rd_free(GDExtensionObjectPtr rd, GdRID *r, bool *f) {
    if (rd && f && *f && phos_rid_ok(r)) { const void *a[1] = { r }; g_phos.api.ptrcall(g_phos.api.mb_rd_free_rid, rd, a, NULL); }
    if (r) memset(r, 0, sizeof(*r)); if (f) *f = false;
}
static inline bool phos_fmt_ok(GDExtensionObjectPtr rd, int64_t fmt, int64_t usage) {
    uint8_t ok = 0; const void *a[2] = { &fmt, &usage };
    g_phos.api.ptrcall(g_phos.api.mb_rd_is_fmt_supported, rd, a, &ok); return ok != 0;
}
static inline void phos_pba_resize(GdPackedBytes *p, size_t n) {
    int64_t sz = (int64_t)n, e = 0; const void *a[1] = { &sz }; g_phos.api.fn_pba_resize(p, a, &e, 1);
}
static inline void phos_pba_write(GdPackedBytes *p, const void *src, size_t n) {
    phos_pba_resize(p, n); uint8_t *d = g_phos.api.pba_index(p, 0); if (d && n) memcpy(d, src, n);
}
static inline void phos_push_uni(GdArray *arr, int64_t ut, int64_t b, const GdRID *i1, const GdRID *i2) {
    GDExtensionObjectPtr u = phos_new("RDUniform"); const void *a[1];
    a[0] = &ut; g_phos.api.ptrcall(g_phos.api.mb_uni_set_type, u, a, NULL);
    a[0] = &b;  g_phos.api.ptrcall(g_phos.api.mb_uni_set_binding, u, a, NULL);
    if (i1) { a[0] = i1; g_phos.api.ptrcall(g_phos.api.mb_uni_add_id, u, a, NULL); }
    if (i2) { a[0] = i2; g_phos.api.ptrcall(g_phos.api.mb_uni_add_id, u, a, NULL); }
    GdVariant v = {0}; g_phos.api.from_object(&v, &u);
    const void *pb[1] = { &v }; g_phos.api.fn_array_push_back(arr, pb, NULL, 1);
    g_phos.api.var_destroy(&v); phos_unref(u);
}
static inline void phos_bind_tex_rd(GDExtensionObjectPtr obj, const GdRID *rid) {
    if (obj && rid) { const void *sa[1] = { rid }; g_phos.api.ptrcall(g_phos.api.mb_tex2drd_set_rid, obj, sa, NULL); }
}

static GdRID phos_tex2d(GDExtensionObjectPtr rd, int64_t fmt, int64_t w, int64_t h, int64_t usage, bool *ok) {
    GDExtensionObjectPtr f = phos_new("RDTextureFormat"), vw = phos_new("RDTextureView");
    int64_t tt = PHOS_TEXTURE_TYPE_2D; const void *a[1];
    a[0] = &fmt;   g_phos.api.ptrcall(g_phos.api.mb_fmt_set_format, f, a, NULL);
    a[0] = &w;     g_phos.api.ptrcall(g_phos.api.mb_fmt_set_width, f, a, NULL);
    a[0] = &h;     g_phos.api.ptrcall(g_phos.api.mb_fmt_set_height, f, a, NULL);
    a[0] = &tt;    g_phos.api.ptrcall(g_phos.api.mb_fmt_set_type, f, a, NULL);
    a[0] = &usage; g_phos.api.ptrcall(g_phos.api.mb_fmt_set_usage, f, a, NULL);
    GdArray emp = {0}; g_phos.api.ctor_array(&emp, NULL);
    GdRID r = {0}; const void *ca[3] = { &f, &vw, &emp };
    g_phos.api.ptrcall(g_phos.api.mb_rd_tex_create, rd, ca, &r);
    g_phos.api.dtor_array(&emp); phos_unref(vw); phos_unref(f); *ok = phos_rid_ok(&r); return r;
}
static GdRID phos_sh_comp(GDExtensionObjectPtr rd, const uint8_t *spv, size_t sz, const char *name, bool *ok) {
    GDExtensionObjectPtr s = phos_new("RDShaderSPIRV");
    GdPackedBytes bc = {0}; g_phos.api.ctor_pba(&bc, NULL); phos_pba_write(&bc, spv, sz);
    int64_t st = PHOS_SHADER_STAGE_COMPUTE; const void *sb[2] = { &st, &bc };
    g_phos.api.ptrcall(g_phos.api.mb_spirv_set_bc, s, sb, NULL); g_phos.api.dtor_pba(&bc);
    GdString nm = {0}; g_phos.api.str_new_utf8(&nm, name);
    GdRID r = {0}; const void *sc[2] = { &s, &nm };
    g_phos.api.ptrcall(g_phos.api.mb_rd_shader_from_spirv, rd, sc, &r);
    g_phos.api.dtor_str(&nm); phos_unref(s); *ok = phos_rid_ok(&r); return r;
}
static GdRID phos_sh_vf(GDExtensionObjectPtr rd, const uint8_t *vs, size_t vsz, const uint8_t *fs, size_t fsz, const char *name, bool *ok) {
    GDExtensionObjectPtr s = phos_new("RDShaderSPIRV");
    GdPackedBytes bc = {0}; g_phos.api.ctor_pba(&bc, NULL);
    phos_pba_write(&bc, vs, vsz); int64_t st = PHOS_SHADER_STAGE_VERTEX; const void *sb[2] = { &st, &bc };
    g_phos.api.ptrcall(g_phos.api.mb_spirv_set_bc, s, sb, NULL);
    phos_pba_write(&bc, fs, fsz); st = PHOS_SHADER_STAGE_FRAGMENT;
    g_phos.api.ptrcall(g_phos.api.mb_spirv_set_bc, s, sb, NULL);
    g_phos.api.dtor_pba(&bc);
    GdString nm = {0}; g_phos.api.str_new_utf8(&nm, name);
    GdRID r = {0}; const void *sc[2] = { &s, &nm };
    g_phos.api.ptrcall(g_phos.api.mb_rd_shader_from_spirv, rd, sc, &r);
    g_phos.api.dtor_str(&nm); phos_unref(s); *ok = phos_rid_ok(&r); return r;
}
static GdRID phos_cpipe(GDExtensionObjectPtr rd, const GdRID *sh, bool *ok) {
    GdArray specs = {0}; g_phos.api.ctor_array(&specs, NULL);
    GdRID r = {0}; const void *ca[2] = { sh, &specs };
    g_phos.api.ptrcall(g_phos.api.mb_rd_cpipe_create, rd, ca, &r);
    g_phos.api.dtor_array(&specs); *ok = phos_rid_ok(&r); return r;
}
static GdRID phos_rpipe(GDExtensionObjectPtr rd, const GdRID *sh, int64_t fbfmt, int64_t blend_op, bool *ok) {
    GDExtensionObjectPtr rast = phos_new("RDPipelineRasterizationState"), ms = phos_new("RDPipelineMultisampleState"),
        ds = phos_new("RDPipelineDepthStencilState"), cbs = phos_new("RDPipelineColorBlendState"),
        att = phos_new("RDPipelineColorBlendStateAttachment");
    int64_t cull = PHOS_POLYGON_CULL_DISABLED, one = PHOS_BLEND_FACTOR_ONE; uint8_t en = 1; const void *a[1];
    a[0] = &cull; g_phos.api.ptrcall(g_phos.api.mb_rast_set_cull, rast, a, NULL);
    a[0] = &en;   g_phos.api.ptrcall(g_phos.api.mb_cba_en, att, a, NULL);
    a[0] = &one;  g_phos.api.ptrcall(g_phos.api.mb_cba_sc, att, a, NULL);
    a[0] = &one;  g_phos.api.ptrcall(g_phos.api.mb_cba_dc, att, a, NULL);
    a[0] = &blend_op; g_phos.api.ptrcall(g_phos.api.mb_cba_cop, att, a, NULL);
    a[0] = &one;  g_phos.api.ptrcall(g_phos.api.mb_cba_sa, att, a, NULL);
    a[0] = &one;  g_phos.api.ptrcall(g_phos.api.mb_cba_da, att, a, NULL);
    a[0] = &blend_op; g_phos.api.ptrcall(g_phos.api.mb_cba_aop, att, a, NULL);
    GdArray atts = {0}; g_phos.api.ctor_array(&atts, NULL);
    GdVariant av = {0}; g_phos.api.from_object(&av, &att);
    const void *pb[1] = { &av }; g_phos.api.fn_array_push_back(&atts, pb, NULL, 1); g_phos.api.var_destroy(&av);
    a[0] = &atts; g_phos.api.ptrcall(g_phos.api.mb_cbs_set_atts, cbs, a, NULL); g_phos.api.dtor_array(&atts);
    int64_t vf = -1, pr = PHOS_RENDER_PRIMITIVE_TRIANGLES, dyn = 0, rp = 0;
    GdArray sp = {0}; g_phos.api.ctor_array(&sp, NULL);
    GdRID r = {0}; const void *args[11] = { sh, &fbfmt, &vf, &pr, &rast, &ms, &ds, &cbs, &dyn, &rp, &sp };
    g_phos.api.ptrcall(g_phos.api.mb_rd_rpipe_create, rd, args, &r);
    g_phos.api.dtor_array(&sp); phos_unref(att); phos_unref(cbs); phos_unref(ds); phos_unref(ms); phos_unref(rast);
    *ok = phos_rid_ok(&r); return r;
}
static GdRID phos_fb(GDExtensionObjectPtr rd, const GdRID *tex, int64_t fmt, int64_t usage, int64_t *out_ff, bool *ok) {
    GDExtensionObjectPtr af = phos_new("RDAttachmentFormat"); const void *a[1];
    a[0] = &fmt; g_phos.api.ptrcall(g_phos.api.mb_att_set_format, af, a, NULL);
    a[0] = &usage; g_phos.api.ptrcall(g_phos.api.mb_att_set_usage, af, a, NULL);
    GdArray afs = {0}; g_phos.api.ctor_array(&afs, NULL);
    GdVariant av = {0}; g_phos.api.from_object(&av, &af);
    const void *pb[1] = { &av }; g_phos.api.fn_array_push_back(&afs, pb, NULL, 1); g_phos.api.var_destroy(&av);
    int64_t vw = 1, ff = -1; const void *fa[2] = { &afs, &vw };
    g_phos.api.ptrcall(g_phos.api.mb_rd_fbfmt_create, rd, fa, &ff);
    g_phos.api.dtor_array(&afs); phos_unref(af); *out_ff = ff;
    GdArray ts = {0}; g_phos.api.ctor_array(&ts, NULL);
    GdVariant tv = {0}; g_phos.api.variant_from_type(GDEXTENSION_VARIANT_TYPE_RID)(&tv, (void *)tex);
    const void *tp[1] = { &tv }; g_phos.api.fn_array_push_back(&ts, tp, NULL, 1); g_phos.api.var_destroy(&tv);
    GdRID fb = {0}; const void *ca[3] = { &ts, &ff, &vw };
    g_phos.api.ptrcall(g_phos.api.mb_rd_fb_create, rd, ca, &fb);
    g_phos.api.dtor_array(&ts); *ok = phos_rid_ok(&fb); return fb;
}
static inline GDExtensionObjectPtr phos_get_rs(void) {
    GdStringName n = phos_sn("RenderingServer"); GDExtensionObjectPtr rs = g_phos.api.get_singleton(&n); phos_sn_free(&n); return rs;
}

static void phos_rt_init(PhosGpuState *gs) {
    if (gs->initialized || !atomic_load_explicit(&gs->alive, memory_order_acquire)) return;
    GDExtensionObjectPtr rs = phos_get_rs(), rd = NULL;
    if (rs) g_phos.api.ptrcall(g_phos.api.mb_rs_get_rd, rs, NULL, &rd);
    if (!rd) { snprintf(gs->summary, sizeof(gs->summary), "HEADLESS (no RD)"); gs->initialized = true; return; }
    gs->rd = rd; gs->has_rd = true;

    const int64_t u_rw  = PHOS_TEXTURE_USAGE_SAMPLING_BIT | PHOS_TEXTURE_USAGE_STORAGE_BIT | PHOS_TEXTURE_USAGE_CAN_COPY_FROM_BIT | PHOS_TEXTURE_USAGE_CAN_COPY_TO_BIT;
    const int64_t u_att = PHOS_TEXTURE_USAGE_SAMPLING_BIT | PHOS_TEXTURE_USAGE_COLOR_ATTACHMENT_BIT | PHOS_TEXTURE_USAGE_CAN_COPY_TO_BIT;
    int64_t sdf_fmt = phos_fmt_ok(rd, PHOS_DATA_FORMAT_R16_UNORM, u_att) ? PHOS_DATA_FORMAT_R16_UNORM : PHOS_DATA_FORMAT_R8_UNORM;
    int64_t hdr_fmt = PHOS_DATA_FORMAT_R16G16B16A16_SFLOAT;
    int64_t rgba8   = PHOS_DATA_FORMAT_R8G8B8A8_UNORM;
    int64_t rgba32f = PHOS_DATA_FORMAT_R32G32B32A32_SFLOAT;

    if (!phos_fmt_ok(rd, PHOS_DATA_FORMAT_R16G16_UNORM, u_rw))
        g_phos.api.print_err("Phos2D: tex_sdf_view R16G16_UNORM unsupported", "phos_rt_init", __FILE__, __LINE__, 1);
    gs->tex_sdf_view  = phos_tex2d(rd, PHOS_DATA_FORMAT_R16G16_UNORM, PHOS_SDF_W, PHOS_SDF_H, u_rw, &gs->f_sview);
    gs->tex_sdf_stat  = phos_tex2d(rd, sdf_fmt, PHOS_SDF_W,     PHOS_SDF_H,     u_att, &gs->f_stat);
    gs->tex_sdf_dyn   = phos_tex2d(rd, sdf_fmt, PHOS_SDF_W,     PHOS_SDF_H,     u_att, &gs->f_dyn);
    gs->tex_sdf_glass = phos_tex2d(rd, sdf_fmt, PHOS_SDF_W,     PHOS_SDF_H,     u_att, &gs->f_sgls);
    gs->tex_glass     = phos_tex2d(rd, rgba8,   PHOS_SDF_W,     PHOS_SDF_H,     u_att, &gs->f_glass);
    gs->tex_sdf_emit  = phos_tex2d(rd, sdf_fmt, PHOS_GI_W,      PHOS_GI_H,      u_att, &gs->f_emit);
    char api_nm[32] = "?", api_vr[32] = "?", dev_nm[128] = "GPU";
    int64_t dev_type = 0, max_slm = 0;
    if (rs && g_phos.api.mb_rs_drv_name) {
        GdString t = {0}; g_phos.api.ctor_str(&t, NULL); g_phos.api.ptrcall(g_phos.api.mb_rs_drv_name, rs, NULL, &t);
        g_phos.api.str_to_utf8(&t, api_nm, sizeof(api_nm) - 1); g_phos.api.dtor_str(&t);
    }
    if (rs && g_phos.api.mb_rs_api_ver) {
        GdString t = {0}; g_phos.api.ctor_str(&t, NULL); g_phos.api.ptrcall(g_phos.api.mb_rs_api_ver, rs, NULL, &t);
        g_phos.api.str_to_utf8(&t, api_vr, sizeof(api_vr) - 1); g_phos.api.dtor_str(&t);
    }
    if (rs && g_phos.api.mb_rs_dev_type) g_phos.api.ptrcall(g_phos.api.mb_rs_dev_type, rs, NULL, &dev_type);
    if (g_phos.api.mb_rd_dev_name) {
        GdString t = {0}; g_phos.api.ctor_str(&t, NULL); g_phos.api.ptrcall(g_phos.api.mb_rd_dev_name, rd, NULL, &t);
        g_phos.api.str_to_utf8(&t, dev_nm, sizeof(dev_nm) - 1); g_phos.api.dtor_str(&t);
    }
    if (g_phos.api.mb_rd_limit_get) {
        int64_t lim = PHOS_LIMIT_MAX_COMPUTE_SHARED_MEMORY_SIZE; const void *la[1] = { &lim };
        g_phos.api.ptrcall(g_phos.api.mb_rd_limit_get, rd, la, &max_slm);
    }
    atomic_store_explicit(&gs->max_slm_bytes, max_slm, memory_order_relaxed);
    const char *dt_str = (dev_type == PHOS_DEVICE_TYPE_DISCRETE_GPU) ? "DGPU"
                       : (dev_type == PHOS_DEVICE_TYPE_INTEGRATED_GPU) ? "IGPU"
                       : (dev_type == PHOS_DEVICE_TYPE_CPU) ? "CPU" : "OTHER";
    if (dev_type == PHOS_DEVICE_TYPE_DISCRETE_GPU) {
        snprintf(gs->dev_tier, sizeof(gs->dev_tier), "HIGH_DISCRETE");
        if (atomic_load_explicit(&gs->auto_profile, memory_order_relaxed))
            atomic_store_explicit(&gs->gi_interleave, false, memory_order_relaxed);
    } else if (max_slm >= 32768) {
        snprintf(gs->dev_tier, sizeof(gs->dev_tier), "BALANCED_%s", dt_str);
    } else {
        snprintf(gs->dev_tier, sizeof(gs->dev_tier), "COMPAT_LOW");
    }
    int64_t gi_sdf_fmt = PHOS_DATA_FORMAT_R8G8_UNORM;
    if (!phos_fmt_ok(rd, gi_sdf_fmt, u_rw)) {
        g_phos.api.print_err("Phos2D: R8G8_UNORM storage unsupported", "phos_rt_init", __FILE__, __LINE__, 1);
        gi_sdf_fmt = rgba8;
    }
    gs->tex_sdf_gi    = phos_tex2d(rd, gi_sdf_fmt, PHOS_GI_W,   PHOS_GI_H,      u_rw,  &gs->f_sgip);
    gs->tex_e         = phos_tex2d(rd, hdr_fmt, PHOS_GI_W,      PHOS_GI_H,      u_att, &gs->f_e);
    gs->tex_rc_a      = phos_tex2d(rd, hdr_fmt, PHOS_GI_W,      PHOS_GI_H,      u_rw,  &gs->f_rc_a);
    gs->tex_rc_b      = phos_tex2d(rd, hdr_fmt, PHOS_GI_W,      PHOS_GI_H,      u_rw,  &gs->f_rc_b);
    gs->tex_gi        = phos_tex2d(rd, hdr_fmt, PHOS_GI_OUT_W,  PHOS_GI_OUT_H,  u_rw,  &gs->f_gi);
    int64_t pd_fmt  = PHOS_DATA_FORMAT_R16G16_UNORM;
    int64_t mm_fmt  = PHOS_DATA_FORMAT_R16G16B16A16_UNORM;
    int64_t sec_fmt = PHOS_DATA_FORMAT_R16_UNORM;
    if (!phos_fmt_ok(rd, pd_fmt, u_rw))  g_phos.api.print_err("Phos2D: R16G16_UNORM storage unsupported", "phos_rt_init", __FILE__, __LINE__, 1);
    if (!phos_fmt_ok(rd, mm_fmt, u_rw))  g_phos.api.print_err("Phos2D: RGBA16_UNORM storage unsupported", "phos_rt_init", __FILE__, __LINE__, 1);
    if (!phos_fmt_ok(rd, sec_fmt, u_rw)) g_phos.api.print_err("Phos2D: R16_UNORM storage unsupported", "phos_rt_init", __FILE__, __LINE__, 1);
    gs->tex_pstat_dist = phos_tex2d(rd, pd_fmt,  PHOS_POLAR_RES,  PHOS_MAX_HERO, u_rw, &gs->f_psd);
    gs->tex_pstat_tint = phos_tex2d(rd, rgba8,   PHOS_POLAR_RES,  PHOS_MAX_HERO, u_rw, &gs->f_pst);
    gs->tex_pocc       = phos_tex2d(rd, sec_fmt, PHOS_POLAR_RES,  PHOS_MAX_HERO, u_rw, &gs->f_pocc);
    gs->tex_pgls       = phos_tex2d(rd, sec_fmt, PHOS_POLAR_RES,  PHOS_MAX_HERO, u_rw, &gs->f_pgls);
    gs->tex_ptint      = phos_tex2d(rd, rgba8,   PHOS_POLAR_RES,  PHOS_MAX_HERO, u_rw, &gs->f_ptint);
    gs->tex_pmm        = phos_tex2d(rd, mm_fmt,  PHOS_POLAR_MM_W, PHOS_MAX_HERO, u_rw, &gs->f_pmm);
    gs->tex_psil       = phos_tex2d(rd, mm_fmt,  PHOS_POLAR_MM_W, PHOS_MAX_HERO, u_rw, &gs->f_psil);
    gs->tex_psec       = phos_tex2d(rd, sec_fmt, PHOS_POLAR_SEC_W,PHOS_MAX_HERO, u_rw, &gs->f_psec);
    gs->tex_hero       = phos_tex2d(rd, rgba32f, PHOS_MAX_HERO,   3,             u_rw, &gs->f_hero);
    int64_t dir_fmt = hdr_fmt;
    gs->tex_dhalf      = phos_tex2d(rd, hdr_fmt, PHOS_DIR_W / 2u, PHOS_DIR_H / 2u, u_rw, &gs->f_dhalf);
    gs->tex_emask      = phos_tex2d(rd, PHOS_DATA_FORMAT_R32G32_UINT, PHOS_DIR_W / 2u, PHOS_DIR_H / 2u, u_rw, &gs->f_emask);
    gs->tex_dir        = phos_tex2d(rd, dir_fmt, PHOS_DIR_W,      PHOS_DIR_H,    u_rw, &gs->f_dir);

    int64_t ff_sdf = -1, ff_gs = -1, ff_gl = -1, ff_em = -1, ff_e = -1, ff_dir = -1;
    gs->fb_sdf_stat  = phos_fb(rd, &gs->tex_sdf_stat,  sdf_fmt, u_att, &ff_sdf, &gs->f_fb_st);
    gs->fb_sdf_dyn   = phos_fb(rd, &gs->tex_sdf_dyn,   sdf_fmt, u_att, &ff_sdf, &gs->f_fb_dy);
    gs->fb_sdf_glass = phos_fb(rd, &gs->tex_sdf_glass, sdf_fmt, u_att, &ff_gs,  &gs->f_fb_gs);
    gs->fb_glass     = phos_fb(rd, &gs->tex_glass,     rgba8,   u_att, &ff_gl,  &gs->f_fb_gl);
    gs->fb_sdf_emit  = phos_fb(rd, &gs->tex_sdf_emit,  sdf_fmt, u_att, &ff_em,  &gs->f_fb_em);
    gs->fb_e         = phos_fb(rd, &gs->tex_e,         hdr_fmt, u_att, &ff_e,   &gs->f_fb_e);
    (void)ff_dir; (void)dir_fmt; gs->f_fb_dir = false;

    GdPackedBytes ep = {0}; g_phos.api.ctor_pba(&ep, NULL); int64_t z = 0;
    int64_t sl = (int64_t)(PHOS_MAX_LIGHTS * sizeof(PhosGpuLight));
    int64_t sh = (int64_t)(PHOS_MAX_HERO   * sizeof(PhosGpuLight));
    int64_t so = (int64_t)(PHOS_MAX_OCCLUDERS * sizeof(PhosGpuOccluder));
    const void *al[4] = { &sl, &ep, &z, &z }, *ah[4] = { &sh, &ep, &z, &z }, *ao[4] = { &so, &ep, &z, &z };
    g_phos.api.ptrcall(g_phos.api.mb_rd_ssbo_create, rd, al, &gs->ssbo_lights);
    g_phos.api.ptrcall(g_phos.api.mb_rd_ssbo_create, rd, ah, &gs->ssbo_heroes);
    g_phos.api.ptrcall(g_phos.api.mb_rd_ssbo_create, rd, ao, &gs->ssbo_stat);
    g_phos.api.ptrcall(g_phos.api.mb_rd_ssbo_create, rd, ao, &gs->ssbo_dyn);
    gs->f_ss_l = phos_rid_ok(&gs->ssbo_lights); gs->f_ss_h = phos_rid_ok(&gs->ssbo_heroes);
    gs->f_ss_st = phos_rid_ok(&gs->ssbo_stat);  gs->f_ss_dy = phos_rid_ok(&gs->ssbo_dyn);
    g_phos.api.dtor_pba(&ep);

    GDExtensionObjectPtr ss = phos_new("RDSamplerState");
    int64_t lin = PHOS_SAMPLER_FILTER_LINEAR, near_f = PHOS_SAMPLER_FILTER_NEAREST, clp = PHOS_SAMPLER_REPEAT_MODE_CLAMP_TO_EDGE;
    const void *a[1];
    a[0] = &lin; g_phos.api.ptrcall(g_phos.api.mb_samp_mag, ss, a, NULL);
    a[0] = &lin; g_phos.api.ptrcall(g_phos.api.mb_samp_min, ss, a, NULL);
    a[0] = &clp; g_phos.api.ptrcall(g_phos.api.mb_samp_ru,  ss, a, NULL);
    a[0] = &clp; g_phos.api.ptrcall(g_phos.api.mb_samp_rv,  ss, a, NULL);
    a[0] = &ss;  g_phos.api.ptrcall(g_phos.api.mb_rd_sampler_create, rd, a, &gs->sampler_lin);
    gs->f_smp = phos_rid_ok(&gs->sampler_lin); phos_unref(ss);
    GDExtensionObjectPtr ssn = phos_new("RDSamplerState");
    a[0] = &near_f; g_phos.api.ptrcall(g_phos.api.mb_samp_mag, ssn, a, NULL);
    a[0] = &near_f; g_phos.api.ptrcall(g_phos.api.mb_samp_min, ssn, a, NULL);
    a[0] = &clp;    g_phos.api.ptrcall(g_phos.api.mb_samp_ru,  ssn, a, NULL);
    a[0] = &clp;    g_phos.api.ptrcall(g_phos.api.mb_samp_rv,  ssn, a, NULL);
    a[0] = &ssn;    g_phos.api.ptrcall(g_phos.api.mb_rd_sampler_create, rd, a, &gs->sampler_near);
    gs->f_smpn = phos_rid_ok(&gs->sampler_near); phos_unref(ssn);
    GDExtensionObjectPtr ssp = phos_new("RDSamplerState");
    int64_t rep = PHOS_SAMPLER_REPEAT_MODE_REPEAT;
    a[0] = &lin; g_phos.api.ptrcall(g_phos.api.mb_samp_mag, ssp, a, NULL);
    a[0] = &lin; g_phos.api.ptrcall(g_phos.api.mb_samp_min, ssp, a, NULL);
    a[0] = &rep; g_phos.api.ptrcall(g_phos.api.mb_samp_ru,  ssp, a, NULL);
    a[0] = &clp; g_phos.api.ptrcall(g_phos.api.mb_samp_rv,  ssp, a, NULL);
    a[0] = &ssp; g_phos.api.ptrcall(g_phos.api.mb_rd_sampler_create, rd, a, &gs->sampler_pol);
    gs->f_smpp = phos_rid_ok(&gs->sampler_pol); phos_unref(ssp);
    GDExtensionObjectPtr sspn = phos_new("RDSamplerState");
    a[0] = &near_f; g_phos.api.ptrcall(g_phos.api.mb_samp_mag, sspn, a, NULL);
    a[0] = &near_f; g_phos.api.ptrcall(g_phos.api.mb_samp_min, sspn, a, NULL);
    a[0] = &rep;    g_phos.api.ptrcall(g_phos.api.mb_samp_ru,  sspn, a, NULL);
    a[0] = &clp;    g_phos.api.ptrcall(g_phos.api.mb_samp_rv,  sspn, a, NULL);
    a[0] = &sspn;   g_phos.api.ptrcall(g_phos.api.mb_rd_sampler_create, rd, a, &gs->sampler_pol_near);
    gs->f_smppn = phos_rid_ok(&gs->sampler_pol_near); phos_unref(sspn);

    gs->sh_sdf  = phos_sh_vf(rd, k_sdf_v,  sizeof(k_sdf_v),  k_sdf_f,  sizeof(k_sdf_f),  "phos_sdf_occ",  &gs->f_sh_sdf);
    gs->sh_glss = phos_sh_vf(rd, k_glss_v, sizeof(k_glss_v), k_sdf_f,  sizeof(k_sdf_f),  "phos_sdf_gls",  &gs->f_sh_glss);
    gs->sh_gls  = phos_sh_vf(rd, k_gls_v,  sizeof(k_gls_v),  k_gls_f,  sizeof(k_gls_f),  "phos_glass",    &gs->f_sh_gls);
    gs->sh_emit = phos_sh_vf(rd, k_emit_v, sizeof(k_emit_v), k_emit_f, sizeof(k_emit_f), "phos_sdf_emit", &gs->f_sh_emit);
    gs->sh_ef   = phos_sh_vf(rd, k_ef_v,   sizeof(k_ef_v),   k_ef_f,   sizeof(k_ef_f),   "phos_ef",       &gs->f_sh_ef);
    gs->sh_sgip = phos_sh_comp(rd, k_sgip_c,sizeof(k_sgip_c),"phos_sgip",   &gs->f_sh_sgip);
    gs->sh_svp  = phos_sh_comp(rd, k_svp_c, sizeof(k_svp_c), "phos_svp",    &gs->f_sh_svp);
    gs->sh_rc   = phos_sh_comp(rd, k_rc_c,  sizeof(k_rc_c),  "phos_gi_rc",  &gs->f_sh_rc);
    gs->sh_gir  = phos_sh_comp(rd, k_gir_c, sizeof(k_gir_c), "phos_gi_res", &gs->f_sh_gir);
    gs->sh_psb  = phos_sh_comp(rd, k_psb_c, sizeof(k_psb_c), "phos_pol_bake",  &gs->f_sh_psb);
    gs->sh_pol  = phos_sh_comp(rd, k_paa_c, sizeof(k_paa_c), "phos_pol_anal",  &gs->f_sh_pol);
    gs->sh_dha  = phos_sh_comp(rd, k_dha_c, sizeof(k_dha_c), "phos_pol_dhalf", &gs->f_sh_dha);
    gs->sh_dhb  = phos_sh_comp(rd, k_dhb_c, sizeof(k_dhb_c), "phos_pol_dres",  &gs->f_sh_dhb);

    if (gs->f_sh_sdf)  gs->pipe_sdf     = phos_rpipe(rd, &gs->sh_sdf,  ff_sdf, PHOS_BLEND_OP_MINIMUM,          &gs->f_p_sdf);
    if (gs->f_sh_glss) gs->pipe_glss    = phos_rpipe(rd, &gs->sh_glss, ff_gs,  PHOS_BLEND_OP_MINIMUM,          &gs->f_p_glss);
    if (gs->f_sh_gls)  gs->pipe_gls     = phos_rpipe(rd, &gs->sh_gls,  ff_gl,  PHOS_BLEND_OP_ADD,              &gs->f_p_gls);
    if (gs->f_sh_emit) gs->pipe_emit    = phos_rpipe(rd, &gs->sh_emit, ff_em,  PHOS_BLEND_OP_MINIMUM,          &gs->f_p_emit);
    if (gs->f_sh_ef)   gs->pipe_ef      = phos_rpipe(rd, &gs->sh_ef,   ff_e,   PHOS_BLEND_OP_ADD,              &gs->f_p_ef);
    if (gs->f_sh_sgip) gs->pipe_sgip    = phos_cpipe(rd, &gs->sh_sgip, &gs->f_p_sgip);
    if (gs->f_sh_svp)  gs->pipe_svp     = phos_cpipe(rd, &gs->sh_svp,  &gs->f_p_svp);
    if (gs->f_sh_rc)   gs->pipe_rc      = phos_cpipe(rd, &gs->sh_rc,   &gs->f_p_rc);
    if (gs->f_sh_gir)  gs->pipe_gir     = phos_cpipe(rd, &gs->sh_gir,  &gs->f_p_gir);
    if (gs->f_sh_psb)  gs->pipe_psb     = phos_cpipe(rd, &gs->sh_psb,  &gs->f_p_psb);
    if (gs->f_sh_pol)  gs->pipe_pol     = phos_cpipe(rd, &gs->sh_pol,  &gs->f_p_pol);
    if (gs->f_sh_dha)  gs->pipe_dha     = phos_cpipe(rd, &gs->sh_dha,  &gs->f_p_dha);
    if (gs->f_sh_dhb)  gs->pipe_dhb     = phos_cpipe(rd, &gs->sh_dhb,  &gs->f_p_dhb);

    int64_t set0 = 0;
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL); phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 0, &gs->ssbo_stat, NULL);
      const void *ua[3] = { &u, &gs->sh_sdf, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_stat); g_phos.api.dtor_array(&u); gs->f_u_st = phos_rid_ok(&gs->uset_stat); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL); phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 0, &gs->ssbo_dyn, NULL);
      const void *ua[3] = { &u, &gs->sh_sdf, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_dyn); g_phos.api.dtor_array(&u); gs->f_u_dy = phos_rid_ok(&gs->uset_dyn); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL); phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 0, &gs->ssbo_stat, NULL);
      const void *ua[3] = { &u, &gs->sh_glss, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_glss); g_phos.api.dtor_array(&u); gs->f_u_glss = phos_rid_ok(&gs->uset_glss); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL); phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 0, &gs->ssbo_stat, NULL);
      const void *ua[3] = { &u, &gs->sh_gls, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_gls); g_phos.api.dtor_array(&u); gs->f_u_gls = phos_rid_ok(&gs->uset_gls); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL); phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 0, &gs->ssbo_lights, NULL);
      const void *ua[3] = { &u, &gs->sh_emit, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_emit); g_phos.api.dtor_array(&u); gs->f_u_emit = phos_rid_ok(&gs->uset_emit); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL); phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 0, &gs->ssbo_lights, NULL);
      const void *ua[3] = { &u, &gs->sh_ef, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_ef); g_phos.api.dtor_array(&u); gs->f_u_ef = phos_rid_ok(&gs->uset_ef); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 0, &gs->sampler_lin, &gs->tex_sdf_stat);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 1, &gs->sampler_lin, &gs->tex_sdf_dyn);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 2, &gs->sampler_lin, &gs->tex_sdf_emit);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 3, &gs->tex_sdf_gi, NULL);
      const void *ua[3] = { &u, &gs->sh_sgip, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_sgip); g_phos.api.dtor_array(&u); gs->f_u_sgip = phos_rid_ok(&gs->uset_sgip); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 0, &gs->sampler_lin, &gs->tex_sdf_gi);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 1, &gs->sampler_lin, &gs->tex_e);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 2, &gs->sampler_lin, &gs->tex_rc_b);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 3, &gs->tex_rc_a, NULL);
      const void *ua[3] = { &u, &gs->sh_rc, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_rc_ba); g_phos.api.dtor_array(&u); gs->f_u_rb = phos_rid_ok(&gs->uset_rc_ba); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 0, &gs->sampler_lin, &gs->tex_sdf_gi);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 1, &gs->sampler_lin, &gs->tex_e);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 2, &gs->sampler_lin, &gs->tex_rc_a);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 3, &gs->tex_rc_b, NULL);
      const void *ua[3] = { &u, &gs->sh_rc, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_rc_ab); g_phos.api.dtor_array(&u); gs->f_u_ra = phos_rid_ok(&gs->uset_rc_ab); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 0, &gs->sampler_lin, &gs->tex_rc_a);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 1, &gs->sampler_lin, &gs->tex_sdf_gi);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 2, &gs->tex_gi, NULL);
      const void *ua[3] = { &u, &gs->sh_gir, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_gir); g_phos.api.dtor_array(&u); gs->f_u_gir = phos_rid_ok(&gs->uset_gir); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 0, &gs->ssbo_heroes, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 1, &gs->ssbo_stat,   NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 2, &gs->tex_pstat_dist, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 3, &gs->tex_pstat_tint, NULL);
      const void *ua[3] = { &u, &gs->sh_psb, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_psb); g_phos.api.dtor_array(&u); gs->f_u_psb = phos_rid_ok(&gs->uset_psb); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 0, &gs->ssbo_heroes, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 1, &gs->ssbo_stat,   NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_STORAGE_BUFFER, 2, &gs->ssbo_dyn,    NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 3, &gs->sampler_near, &gs->tex_pstat_dist);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 4, &gs->sampler_near, &gs->tex_pstat_tint);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 5, &gs->tex_pocc,  NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 6, &gs->tex_pgls,  NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 7, &gs->tex_ptint, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 8, &gs->tex_pmm,   NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 9, &gs->tex_psec,  NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 10, &gs->tex_hero, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 11, &gs->tex_psil, NULL);
      const void *ua[3] = { &u, &gs->sh_pol, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_pol); g_phos.api.dtor_array(&u); gs->f_u_pol = phos_rid_ok(&gs->uset_pol); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 0, &gs->sampler_lin,  &gs->tex_sdf_stat);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 1, &gs->sampler_near, &gs->tex_pmm);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 2, &gs->sampler_near, &gs->tex_psec);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 3, &gs->sampler_pol,  &gs->tex_ptint);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 4, &gs->sampler_near, &gs->tex_hero);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 5, &gs->tex_dhalf, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 6, &gs->tex_emask, NULL);
      const void *ua[3] = { &u, &gs->sh_dha, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_dha); g_phos.api.dtor_array(&u); gs->f_u_dha = phos_rid_ok(&gs->uset_dha); }
    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 0, &gs->sampler_lin,      &gs->tex_sdf_stat);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 1, &gs->sampler_lin,      &gs->tex_dhalf);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 2, &gs->sampler_near,     &gs->tex_emask);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 3, &gs->sampler_pol_near, &gs->tex_pocc);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 4, &gs->sampler_pol_near, &gs->tex_pgls);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 5, &gs->sampler_near,     &gs->tex_pmm);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 6, &gs->sampler_pol,      &gs->tex_ptint);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 7, &gs->sampler_near,     &gs->tex_hero);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 8, &gs->tex_dir, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 9, &gs->sampler_near, &gs->tex_psil);
      const void *ua[3] = { &u, &gs->sh_dhb, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_dhb); g_phos.api.dtor_array(&u); gs->f_u_dhb = phos_rid_ok(&gs->uset_dhb); }

    { GdArray u = {0}; g_phos.api.ctor_array(&u, NULL);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 0, &gs->sampler_near, &gs->tex_sdf_stat);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 1, &gs->sampler_near, &gs->tex_sdf_dyn);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, 2, &gs->sampler_near, &gs->tex_sdf_glass);
      phos_push_uni(&u, PHOS_UNIFORM_TYPE_IMAGE, 3, &gs->tex_sdf_view, NULL);
      const void *ua[3] = { &u, &gs->sh_svp, &set0 }; g_phos.api.ptrcall(g_phos.api.mb_rd_uset_create, rd, ua, &gs->uset_svp); g_phos.api.dtor_array(&u); gs->f_u_svp = phos_rid_ok(&gs->uset_svp); }
    phos_bind_tex_rd(gs->tex_obj_view,  &gs->tex_sdf_view);
    phos_bind_tex_rd(gs->tex_obj_stat,  &gs->tex_sdf_stat);
    phos_bind_tex_rd(gs->tex_obj_dyn,   &gs->tex_sdf_dyn);
    phos_bind_tex_rd(gs->tex_obj_sgls,  &gs->tex_sdf_glass);
    phos_bind_tex_rd(gs->tex_obj_glass, &gs->tex_glass);
    phos_bind_tex_rd(gs->tex_obj_gi,    &gs->tex_gi);
    phos_bind_tex_rd(gs->tex_obj_emit,  &gs->tex_e);
    phos_bind_tex_rd(gs->tex_obj_dir,   &gs->tex_dir);

    g_phos.api.ctor_pba(&gs->pba_lights, NULL); phos_pba_resize(&gs->pba_lights, PHOS_MAX_LIGHTS * sizeof(PhosGpuLight));
    g_phos.api.ctor_pba(&gs->pba_heroes, NULL); phos_pba_resize(&gs->pba_heroes, PHOS_MAX_HERO   * sizeof(PhosGpuLight));
    g_phos.api.ctor_pba(&gs->pba_stat,   NULL); phos_pba_resize(&gs->pba_stat,   PHOS_MAX_OCCLUDERS * sizeof(PhosGpuOccluder));
    g_phos.api.ctor_pba(&gs->pba_dyn,    NULL); phos_pba_resize(&gs->pba_dyn,    PHOS_MAX_OCCLUDERS * sizeof(PhosGpuOccluder));
    g_phos.api.ctor_pba(&gs->pba_push,   NULL); phos_pba_resize(&gs->pba_push,   32u);
    g_phos.api.ctor_pca(&gs->clear_sdf,  NULL); g_phos.api.ctor_pca(&gs->clear_zero, NULL);
    int64_t one = 1, err = 0; const void *ra[1] = { &one };
    g_phos.api.fn_pca_resize(&gs->clear_sdf, ra, &err, 1); g_phos.api.fn_pca_resize(&gs->clear_zero, ra, &err, 1);
    *(GdColor *)g_phos.api.pca_index(&gs->clear_sdf,  0) = (GdColor){ 0.325f, 0.325f, 0.325f, 1.0f };
    *(GdColor *)g_phos.api.pca_index(&gs->clear_zero, 0) = (GdColor){ 0, 0, 0, 0 };
    static const char *k_ts[5] = { "PHOS_BEG", "PHOS_SDF", "PHOS_GI", "PHOS_POL", "PHOS_DIR" };
    for (int i = 0; i < 5; ++i) g_phos.api.str_new_utf8(&gs->ts_str[i], k_ts[i]);
    gs->ts_ready = true; gs->prof_last_frame = -1;
    gs->buffers_ready = true; gs->initialized = true;

    snprintf(gs->dev_info, sizeof(gs->dev_info),
             "%s %s | %s | %s | SLM=%lldKB | tier=%s | R16=%d RG16=%d RG8=%d RGBA16=%d",
             api_nm, api_vr, dev_nm, dt_str, (long long)(max_slm / 1024), gs->dev_tier,
             phos_fmt_ok(rd, PHOS_DATA_FORMAT_R16_UNORM, u_rw) ? 1 : 0,
             phos_fmt_ok(rd, PHOS_DATA_FORMAT_R16G16_UNORM, u_rw) ? 1 : 0,
             phos_fmt_ok(rd, PHOS_DATA_FORMAT_R8G8_UNORM, u_rw) ? 1 : 0,
             phos_fmt_ok(rd, PHOS_DATA_FORMAT_R16G16B16A16_UNORM, u_rw) ? 1 : 0);
    snprintf(gs->summary, sizeof(gs->summary),
             "M15 %ux%u [%s] | %s %s | SLM=%lldKB",
             PHOS_DIR_W, PHOS_DIR_H, gs->dev_tier, api_nm, api_vr, (long long)(max_slm / 1024));
}

static void phos_draw_pass(GDExtensionObjectPtr rd, const GdRID *fb, int64_t flags, const GdPackedColors *clr,
                           const GdRID *pipe, const GdRID *uset, uint32_t instances, int64_t vcnt, const GdPackedBytes *push) {
    int64_t set0 = 0, stn = 0, brd = 0, pc_sz = 32, dl = 0;
    double depth = 1.0; GdRect2 reg = {0, 0, 0, 0}; uint8_t uidx = 0;
    const void *ba[7] = { fb, &flags, clr, &depth, &stn, &reg, &brd };
    g_phos.api.ptrcall(g_phos.api.mb_rd_dl_begin, rd, ba, &dl);
    if (instances > 0) {
        int64_t inst = (int64_t)instances;
        const void *bp[2] = { &dl, pipe }, *bu[3] = { &dl, uset, &set0 }, *pc[3] = { &dl, push, &pc_sz }, *dr[4] = { &dl, &uidx, &inst, &vcnt };
        g_phos.api.ptrcall(g_phos.api.mb_rd_dl_bind_pipe, rd, bp, NULL);
        g_phos.api.ptrcall(g_phos.api.mb_rd_dl_bind_uset, rd, bu, NULL);
        g_phos.api.ptrcall(g_phos.api.mb_rd_dl_push,      rd, pc, NULL);
        g_phos.api.ptrcall(g_phos.api.mb_rd_dl_draw,      rd, dr, NULL);
    }
    g_phos.api.ptrcall(g_phos.api.mb_rd_dl_end, rd, NULL, NULL);
}

static inline void phos_ts_mark(PhosGpuState *gs, int idx) {
    if (gs->ts_ready && g_phos.api.mb_rd_cap_ts) {
        const void *a[1] = { &gs->ts_str[idx] };
        g_phos.api.ptrcall(g_phos.api.mb_rd_cap_ts, gs->rd, a, NULL);
    }
}
static void phos_ts_harvest(PhosGpuState *gs) {
    if (!g_phos.api.mb_rd_ts_cnt || !g_phos.api.mb_rd_ts_frame || !g_phos.api.mb_rd_ts_name || !g_phos.api.mb_rd_ts_gpu) return;
    int64_t fr = -1; g_phos.api.ptrcall(g_phos.api.mb_rd_ts_frame, gs->rd, NULL, &fr);
    if (fr == gs->prof_last_frame || fr <= 0) return;
    gs->prof_last_frame = fr;
    int64_t cnt = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_ts_cnt, gs->rd, NULL, &cnt);
    if (cnt <= 0) return;
    uint64_t t[5] = {0}; bool seen[5] = {false};
    for (int64_t i = 0; i < cnt; ++i) {
        GdString nm = {0}; g_phos.api.ctor_str(&nm, NULL);
        const void *a[1] = { &i };
        g_phos.api.ptrcall(g_phos.api.mb_rd_ts_name, gs->rd, a, &nm);
        char buf[16] = {0};
        GDExtensionInt len = g_phos.api.str_to_utf8(&nm, buf, 15);
        g_phos.api.dtor_str(&nm);
        if (len < 7 || memcmp(buf, "PHOS_", 5) != 0) continue;
        int slot = -1;
        if (strcmp(buf, "PHOS_BEG") == 0) slot = 0;
        else if (strcmp(buf, "PHOS_SDF") == 0) slot = 1;
        else if (strcmp(buf, "PHOS_GI")  == 0) slot = 2;
        else if (strcmp(buf, "PHOS_POL") == 0) slot = 3;
        else if (strcmp(buf, "PHOS_DIR") == 0) slot = 4;
        if (slot >= 0) {
            int64_t gt = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_ts_gpu, gs->rd, a, &gt);
            if (gt > 0) { t[slot] = (uint64_t)gt; seen[slot] = true; }
        }
    }
    if (seen[0] && seen[1] && t[1] >= t[0]) atomic_store_explicit(&gs->gpu_ns_sdf, t[1] - t[0], memory_order_relaxed);
    if (seen[1] && seen[2] && t[2] >= t[1]) atomic_store_explicit(&gs->gpu_ns_gi,  t[2] - t[1], memory_order_relaxed);
    if (seen[2] && seen[3] && t[3] >= t[2]) atomic_store_explicit(&gs->gpu_ns_pol, t[3] - t[2], memory_order_relaxed);
    if (seen[3] && seen[4] && t[4] >= t[3]) atomic_store_explicit(&gs->gpu_ns_dir, t[4] - t[3], memory_order_relaxed);
    if (seen[0] && seen[4] && t[4] >= t[0]) atomic_store_explicit(&gs->gpu_ns_tot, t[4] - t[0], memory_order_relaxed);
}

static void phos_rt_render(PhosGpuState *gs) {
    if (!atomic_load_explicit(&gs->alive, memory_order_acquire)) return;
    if (!gs->initialized) phos_rt_init(gs);
    if (!gs->has_rd || !gs->f_p_pol || !gs->f_p_dhb) return;
    const PhosFramePacket *pkt = phos_ring_acquire_latest(&gs->ring);
    if (!pkt) return;

    int64_t set0 = 0, pc_sz = 32, zero = 0, bu_err = 0;
    phos_ts_harvest(gs);
    bool static_dirty = (pkt->static_gen != gs->last_static_gen);
    bool scene_dirty  = (pkt->scene_gen  != gs->last_scene_gen);
    bool cursor_dirty = (pkt->cursor_gen != gs->last_cursor_gen);
    phos_ts_mark(gs, 0);

    /* Static walls & glass baked ONCE (0.000 ms/frame forever!) */
    if (static_dirty && pkt->static_occ_count > 0) {
        size_t b = (size_t)pkt->static_occ_count * sizeof(PhosGpuOccluder); int64_t bsz = (int64_t)b;
        memcpy(g_phos.api.pba_index(&gs->pba_stat, 0), pkt->static_occs, b);
        const void *ua[4] = { &gs->ssbo_stat, &zero, &bsz, &gs->pba_stat };
        g_phos.api.ptrcall(g_phos.api.mb_rd_buf_update, gs->rd, ua, &bu_err);

        PhosM2Push mp = { { pkt->inv_world[0], pkt->inv_world[1] }, pkt->time_sec, pkt->s0, pkt->static_occ_count, 0, {0, 0} };
        memcpy(g_phos.api.pba_index(&gs->pba_push, 0), &mp, sizeof(mp));
        phos_draw_pass(gs->rd, &gs->fb_sdf_stat,  PHOS_DRAW_CLEAR_COLOR_0, &gs->clear_sdf,  &gs->pipe_sdf,  &gs->uset_stat, pkt->static_occ_count, 6, &gs->pba_push);
        phos_draw_pass(gs->rd, &gs->fb_sdf_glass, PHOS_DRAW_CLEAR_COLOR_0, &gs->clear_sdf,  &gs->pipe_glss, &gs->uset_glss, pkt->static_occ_count, 6, &gs->pba_push);
        phos_draw_pass(gs->rd, &gs->fb_glass,     PHOS_DRAW_CLEAR_COLOR_0, &gs->clear_zero, &gs->pipe_gls,  &gs->uset_gls,  pkt->static_occ_count, 6, &gs->pba_push);

        if (pkt->hero_count > 0 && gs->f_p_psb && gs->f_u_psb) {
            size_t hb = (size_t)pkt->hero_count * sizeof(PhosGpuLight); int64_t hbsz = (int64_t)hb;
            memcpy(g_phos.api.pba_index(&gs->pba_heroes, 0), pkt->heroes, hb);
            const void *uh[4] = { &gs->ssbo_heroes, &zero, &hbsz, &gs->pba_heroes };
            g_phos.api.ptrcall(g_phos.api.mb_rd_buf_update, gs->rd, uh, &bu_err);

            PhosAnalyticPush ap = { pkt->time_sec, 0u, pkt->hero_count, pkt->static_occ_count, 0u, 0u, 0u, 0u };
            memcpy(g_phos.api.pba_index(&gs->pba_push, 0), &ap, sizeof(ap));
            int64_t bx = (int64_t)(PHOS_POLAR_RES / 64u), by = (int64_t)pkt->hero_count, bz = 1;
            int64_t clb = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_cl_begin, gs->rd, NULL, &clb);
            const void *bpb[2] = { &clb, &gs->pipe_psb }, *bub[3] = { &clb, &gs->uset_psb, &set0 }, *pcb[3] = { &clb, &gs->pba_push, &pc_sz }, *dpb[4] = { &clb, &bx, &by, &bz };
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_pipe, gs->rd, bpb, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_uset, gs->rd, bub, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_push,      gs->rd, pcb, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_dispatch,  gs->rd, dpb, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_end,       gs->rd, NULL, NULL);
        }
        gs->last_static_gen = pkt->static_gen;
    }

    if (scene_dirty || static_dirty) {
        if (pkt->dyn_occ_count > 0) {
            size_t b = (size_t)pkt->dyn_occ_count * sizeof(PhosGpuOccluder); int64_t bsz = (int64_t)b;
            memcpy(g_phos.api.pba_index(&gs->pba_dyn, 0), pkt->dyn_occs, b);
            const void *ua[4] = { &gs->ssbo_dyn, &zero, &bsz, &gs->pba_dyn };
            g_phos.api.ptrcall(g_phos.api.mb_rd_buf_update, gs->rd, ua, &bu_err);
        }
        PhosM2Push mp = { { pkt->inv_world[0], pkt->inv_world[1] }, pkt->time_sec, pkt->s0, pkt->dyn_occ_count, 0, {0, 0} };
        memcpy(g_phos.api.pba_index(&gs->pba_push, 0), &mp, sizeof(mp));
        phos_draw_pass(gs->rd, &gs->fb_sdf_dyn, PHOS_DRAW_CLEAR_COLOR_0, &gs->clear_sdf, &gs->pipe_sdf, &gs->uset_dyn, pkt->dyn_occ_count, 6, &gs->pba_push);
        if (gs->f_p_svp && gs->f_u_svp) {
            int64_t vx = (int64_t)((PHOS_SDF_W + 15u) / 16u), vy = (int64_t)((PHOS_SDF_H + 15u) / 16u), vz = 1;
            int64_t clv = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_cl_begin, gs->rd, NULL, &clv);
            const void *bpv[2] = { &clv, &gs->pipe_svp }, *buv[3] = { &clv, &gs->uset_svp, &set0 }, *dpv[4] = { &clv, &vx, &vy, &vz };
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_pipe, gs->rd, bpv, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_uset, gs->rd, buv, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_dispatch,  gs->rd, dpv, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_end,       gs->rd, NULL, NULL);
        }
        phos_ts_mark(gs, 1);

        if (pkt->light_count > 0) {
            size_t b = (size_t)pkt->light_count * sizeof(PhosGpuLight); int64_t bsz = (int64_t)b;
            memcpy(g_phos.api.pba_index(&gs->pba_lights, 0), pkt->lights, b);
            const void *ua[4] = { &gs->ssbo_lights, &zero, &bsz, &gs->pba_lights };
            g_phos.api.ptrcall(g_phos.api.mb_rd_buf_update, gs->rd, ua, &bu_err);
        }
        mp.count = pkt->light_count;
        memcpy(g_phos.api.pba_index(&gs->pba_push, 0), &mp, sizeof(mp));
        phos_draw_pass(gs->rd, &gs->fb_e, PHOS_DRAW_CLEAR_COLOR_0, &gs->clear_zero, &gs->pipe_ef, &gs->uset_ef, pkt->light_count, 6, &gs->pba_push);

        if ((pkt->dbg_flags & 1u) == 0u) {
            bool first_gi = (gs->last_scene_gen == 0u);
            uint64_t phase = gs->gi_tick++ & 1u;
            bool interleave = atomic_load_explicit(&gs->gi_interleave, memory_order_relaxed);
            bool do_upper = first_gi || !interleave || (phase == 0u);
            bool do_lower = first_gi || !interleave || (phase == 1u);
            int64_t gx = (int64_t)((PHOS_GI_W + 7u) / 8u), gy = (int64_t)((PHOS_GI_H + 7u) / 8u), gz = 1;

            if (do_upper) {
                phos_draw_pass(gs->rd, &gs->fb_sdf_emit, PHOS_DRAW_CLEAR_COLOR_0, &gs->clear_sdf, &gs->pipe_emit, &gs->uset_emit, pkt->light_count, 6, &gs->pba_push);
                if (gs->f_p_sgip && gs->f_u_sgip) {
                    int64_t ix = (int64_t)((PHOS_GI_W + 15u) / 16u), iy = (int64_t)((PHOS_GI_H + 15u) / 16u), iz = 1;
                    int64_t cl0 = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_cl_begin, gs->rd, NULL, &cl0);
                    const void *bp0[2] = { &cl0, &gs->pipe_sgip }, *bu0[3] = { &cl0, &gs->uset_sgip, &set0 }, *dp0[4] = { &cl0, &ix, &iy, &iz };
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_pipe, gs->rd, bp0, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_uset, gs->rd, bu0, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_dispatch,  gs->rd, dp0, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_end,       gs->rd, NULL, NULL);
                }
                for (int k = (int)PHOS_RC_LEVELS - 1; k >= 3; --k) {
                    PhosM2RcPush rp = { { 1.0f / (float)PHOS_GI_W, 1.0f / (float)PHOS_GI_H }, PHOS_GI_W, PHOS_GI_H, (uint32_t)k, PHOS_RC_LEVELS - 1u, 3.0f, 0 };
                    memcpy(g_phos.api.pba_index(&gs->pba_push, 0), &rp, sizeof(rp));
                    const GdRID *us = ((k & 1) == 0) ? &gs->uset_rc_ba : &gs->uset_rc_ab;
                    int64_t cl = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_cl_begin, gs->rd, NULL, &cl);
                    const void *bp[2] = { &cl, &gs->pipe_rc }, *bu[3] = { &cl, us, &set0 }, *pc[3] = { &cl, &gs->pba_push, &pc_sz }, *dp[4] = { &cl, &gx, &gy, &gz };
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_pipe, gs->rd, bp, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_uset, gs->rd, bu, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_push,      gs->rd, pc, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_dispatch,  gs->rd, dp, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_end,       gs->rd, NULL, NULL);
                }
            }
            if (do_lower) {
                for (int k = 2; k >= 0; --k) {
                    PhosM2RcPush rp = { { 1.0f / (float)PHOS_GI_W, 1.0f / (float)PHOS_GI_H }, PHOS_GI_W, PHOS_GI_H, (uint32_t)k, PHOS_RC_LEVELS - 1u, 3.0f, 0 };
                    memcpy(g_phos.api.pba_index(&gs->pba_push, 0), &rp, sizeof(rp));
                    const GdRID *us = ((k & 1) == 0) ? &gs->uset_rc_ba : &gs->uset_rc_ab;
                    int64_t cl = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_cl_begin, gs->rd, NULL, &cl);
                    const void *bp[2] = { &cl, &gs->pipe_rc }, *bu[3] = { &cl, us, &set0 }, *pc[3] = { &cl, &gs->pba_push, &pc_sz }, *dp[4] = { &cl, &gx, &gy, &gz };
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_pipe, gs->rd, bp, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_uset, gs->rd, bu, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_push,      gs->rd, pc, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_dispatch,  gs->rd, dp, NULL);
                    g_phos.api.ptrcall(g_phos.api.mb_rd_cl_end,       gs->rd, NULL, NULL);
                }
                int64_t rx = (int64_t)((PHOS_GI_OUT_W + 7u) / 8u), ry = (int64_t)((PHOS_GI_OUT_H + 7u) / 8u);
                int64_t cl = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_cl_begin, gs->rd, NULL, &cl);
                const void *bp[2] = { &cl, &gs->pipe_gir }, *bu[3] = { &cl, &gs->uset_gir, &set0 }, *dp[4] = { &cl, &rx, &ry, &gz };
                g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_pipe, gs->rd, bp, NULL);
                g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_uset, gs->rd, bu, NULL);
                g_phos.api.ptrcall(g_phos.api.mb_rd_cl_dispatch,  gs->rd, dp, NULL);
                g_phos.api.ptrcall(g_phos.api.mb_rd_cl_end,       gs->rd, NULL, NULL);
            }
        }
        gs->last_scene_gen = pkt->scene_gen;
        phos_ts_mark(gs, 2);
    } else {
        phos_ts_mark(gs, 1);
        phos_ts_mark(gs, 2);
        atomic_fetch_add_explicit(&gs->rc_skipped, 1u, memory_order_relaxed);
    }

    if (scene_dirty || static_dirty || cursor_dirty) {
        bool do_pol = (pkt->dbg_flags & 2u) == 0u && pkt->hero_count > 0u;
        bool do_pen = (pkt->dbg_flags & 4u) == 0u;
        uint32_t upd_cnt = (scene_dirty || static_dirty) ? pkt->hero_count : (pkt->hero_count > 0u ? 1u : 0u);
        if (upd_cnt > 0u) {
            size_t b = (size_t)upd_cnt * sizeof(PhosGpuLight); int64_t bsz = (int64_t)b;
            memcpy(g_phos.api.pba_index(&gs->pba_heroes, 0), pkt->heroes, b);
            const void *ua[4] = { &gs->ssbo_heroes, &zero, &bsz, &gs->pba_heroes };
            g_phos.api.ptrcall(g_phos.api.mb_rd_buf_update, gs->rd, ua, &bu_err);
        }

        if (do_pol) {
            PhosAnalyticPush ap = { pkt->time_sec, 0u, upd_cnt, pkt->static_occ_count, pkt->dyn_occ_count, 0u, 0u, 0u };
            memcpy(g_phos.api.pba_index(&gs->pba_push, 0), &ap, sizeof(ap));
            int64_t px = 1, py = (int64_t)upd_cnt, gz = 1;
            int64_t cl = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_cl_begin, gs->rd, NULL, &cl);
            const void *bp[2] = { &cl, &gs->pipe_pol }, *bu[3] = { &cl, &gs->uset_pol, &set0 }, *pc[3] = { &cl, &gs->pba_push, &pc_sz }, *dp[4] = { &cl, &px, &py, &gz };
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_pipe, gs->rd, bp, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_uset, gs->rd, bu, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_push,      gs->rd, pc, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_dispatch,  gs->rd, dp, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_end,       gs->rd, NULL, NULL);
        }

        phos_ts_mark(gs, 3);
        /* 2-Pass zero-barrier 640x360 smooth + RG32_UINT mask -> 1280x720 edge-only PCF! */
        if (do_pen && gs->f_p_dha && gs->f_u_dha && gs->f_p_dhb && gs->f_u_dhb) {
            uint32_t dflags = (pkt->dbg_flags >> 3) & 15u;
            uint32_t hw = PHOS_DIR_W / 2u, hh = PHOS_DIR_H / 2u;
            PhosDirectPush dpa = { { 1.0f / (float)hw, 1.0f / (float)hh }, hw, hh, pkt->hero_count, dflags, 0u, 0u };
            memcpy(g_phos.api.pba_index(&gs->pba_push, 0), &dpa, sizeof(dpa));
            int64_t ax = (int64_t)((hw + 15u) / 16u), ay = (int64_t)((hh + 15u) / 16u), dz = 1;
            int64_t cla = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_cl_begin, gs->rd, NULL, &cla);
            const void *bpa[2] = { &cla, &gs->pipe_dha }, *bua[3] = { &cla, &gs->uset_dha, &set0 }, *pca[3] = { &cla, &gs->pba_push, &pc_sz }, *dpa_v[4] = { &cla, &ax, &ay, &dz };
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_pipe, gs->rd, bpa, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_uset, gs->rd, bua, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_push,      gs->rd, pca, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_dispatch,  gs->rd, dpa_v, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_end,       gs->rd, NULL, NULL);

            PhosDirectPush dpb = { { 1.0f / (float)PHOS_DIR_W, 1.0f / (float)PHOS_DIR_H }, PHOS_DIR_W, PHOS_DIR_H, pkt->hero_count, dflags, 0u, 0u };
            memcpy(g_phos.api.pba_index(&gs->pba_push, 0), &dpb, sizeof(dpb));
            int64_t bx = (int64_t)((PHOS_DIR_W + 15u) / 16u), by = (int64_t)((PHOS_DIR_H + 7u) / 8u);
            int64_t clb = 0; g_phos.api.ptrcall(g_phos.api.mb_rd_cl_begin, gs->rd, NULL, &clb);
            const void *bpb[2] = { &clb, &gs->pipe_dhb }, *bub[3] = { &clb, &gs->uset_dhb, &set0 }, *pcb[3] = { &clb, &gs->pba_push, &pc_sz }, *dpb_v[4] = { &clb, &bx, &by, &dz };
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_pipe, gs->rd, bpb, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_bind_uset, gs->rd, bub, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_push,      gs->rd, pcb, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_dispatch,  gs->rd, dpb_v, NULL);
            g_phos.api.ptrcall(g_phos.api.mb_rd_cl_end,       gs->rd, NULL, NULL);
        }
        phos_ts_mark(gs, 4);
        gs->last_cursor_gen = pkt->cursor_gen;
    } else {
        phos_ts_mark(gs, 3);
        phos_ts_mark(gs, 4);
        atomic_fetch_add_explicit(&gs->polar_skipped, 1u, memory_order_relaxed);
    }

    if (static_dirty) atomic_store_explicit(&gs->ack_static_gen, pkt->static_gen, memory_order_release);
    if (scene_dirty || static_dirty) atomic_store_explicit(&gs->ack_scene_gen, pkt->scene_gen, memory_order_release);
    phos_ring_commit_read(&gs->ring, pkt->seq);
}

static void phos_clr_t(GDExtensionObjectPtr *p) { if (*p) { GdRID e = {0}; g_phos.api.ctor_rid(&e, NULL); phos_bind_tex_rd(*p, &e); } }
static void phos_unr_t(GDExtensionObjectPtr *p) { if (*p) { phos_unref(*p); *p = NULL; } }

static void phos_rt_shutdown(PhosGpuState *gs) {
    phos_clr_t(&gs->tex_obj_view); phos_clr_t(&gs->tex_obj_stat); phos_clr_t(&gs->tex_obj_dyn); phos_clr_t(&gs->tex_obj_sgls);
    phos_clr_t(&gs->tex_obj_glass); phos_clr_t(&gs->tex_obj_gi); phos_clr_t(&gs->tex_obj_emit); phos_clr_t(&gs->tex_obj_dir);
    if (gs->rd) {
        phos_rd_free(gs->rd, &gs->uset_dhb, &gs->f_u_dhb); phos_rd_free(gs->rd, &gs->uset_dha, &gs->f_u_dha);
        phos_rd_free(gs->rd, &gs->uset_psb, &gs->f_u_psb); phos_rd_free(gs->rd, &gs->uset_pol, &gs->f_u_pol); phos_rd_free(gs->rd, &gs->uset_gir, &gs->f_u_gir);
        phos_rd_free(gs->rd, &gs->uset_rc_ab, &gs->f_u_ra); phos_rd_free(gs->rd, &gs->uset_rc_ba, &gs->f_u_rb);
        phos_rd_free(gs->rd, &gs->uset_svp, &gs->f_u_svp); phos_rd_free(gs->rd, &gs->uset_sgip, &gs->f_u_sgip);
        phos_rd_free(gs->rd, &gs->uset_ef, &gs->f_u_ef); phos_rd_free(gs->rd, &gs->uset_emit, &gs->f_u_emit);
        phos_rd_free(gs->rd, &gs->uset_gls, &gs->f_u_gls); phos_rd_free(gs->rd, &gs->uset_glss, &gs->f_u_glss);
        phos_rd_free(gs->rd, &gs->uset_dyn, &gs->f_u_dy); phos_rd_free(gs->rd, &gs->uset_stat, &gs->f_u_st);
        phos_rd_free(gs->rd, &gs->pipe_dhb, &gs->f_p_dhb); phos_rd_free(gs->rd, &gs->pipe_dha, &gs->f_p_dha);
        phos_rd_free(gs->rd, &gs->pipe_psb, &gs->f_p_psb); phos_rd_free(gs->rd, &gs->pipe_pol, &gs->f_p_pol);
        phos_rd_free(gs->rd, &gs->pipe_gir, &gs->f_p_gir); phos_rd_free(gs->rd, &gs->pipe_rc, &gs->f_p_rc);
        phos_rd_free(gs->rd, &gs->pipe_svp, &gs->f_p_svp); phos_rd_free(gs->rd, &gs->pipe_sgip, &gs->f_p_sgip);
        phos_rd_free(gs->rd, &gs->pipe_ef, &gs->f_p_ef); phos_rd_free(gs->rd, &gs->pipe_emit, &gs->f_p_emit);
        phos_rd_free(gs->rd, &gs->pipe_gls, &gs->f_p_gls); phos_rd_free(gs->rd, &gs->pipe_glss, &gs->f_p_glss);
        phos_rd_free(gs->rd, &gs->pipe_sdf, &gs->f_p_sdf);
        phos_rd_free(gs->rd, &gs->sh_dhb, &gs->f_sh_dhb); phos_rd_free(gs->rd, &gs->sh_dha, &gs->f_sh_dha);
        phos_rd_free(gs->rd, &gs->sh_psb, &gs->f_sh_psb); phos_rd_free(gs->rd, &gs->sh_pol, &gs->f_sh_pol); phos_rd_free(gs->rd, &gs->sh_gir, &gs->f_sh_gir);
        phos_rd_free(gs->rd, &gs->sh_rc, &gs->f_sh_rc);
        phos_rd_free(gs->rd, &gs->sh_svp, &gs->f_sh_svp); phos_rd_free(gs->rd, &gs->sh_sgip, &gs->f_sh_sgip); phos_rd_free(gs->rd, &gs->sh_ef, &gs->f_sh_ef);
        phos_rd_free(gs->rd, &gs->sh_emit, &gs->f_sh_emit); phos_rd_free(gs->rd, &gs->sh_gls, &gs->f_sh_gls);
        phos_rd_free(gs->rd, &gs->sh_glss, &gs->f_sh_glss); phos_rd_free(gs->rd, &gs->sh_sdf, &gs->f_sh_sdf);
        phos_rd_free(gs->rd, &gs->sampler_pol_near, &gs->f_smppn); phos_rd_free(gs->rd, &gs->sampler_pol, &gs->f_smpp);
        phos_rd_free(gs->rd, &gs->sampler_near, &gs->f_smpn); phos_rd_free(gs->rd, &gs->sampler_lin, &gs->f_smp);
        phos_rd_free(gs->rd, &gs->ssbo_dyn, &gs->f_ss_dy); phos_rd_free(gs->rd, &gs->ssbo_stat, &gs->f_ss_st);
        phos_rd_free(gs->rd, &gs->ssbo_heroes, &gs->f_ss_h); phos_rd_free(gs->rd, &gs->ssbo_lights, &gs->f_ss_l);
        phos_rd_free(gs->rd, &gs->fb_dir, &gs->f_fb_dir); phos_rd_free(gs->rd, &gs->fb_e, &gs->f_fb_e);
        phos_rd_free(gs->rd, &gs->fb_sdf_emit, &gs->f_fb_em); phos_rd_free(gs->rd, &gs->fb_glass, &gs->f_fb_gl);
        phos_rd_free(gs->rd, &gs->fb_sdf_glass, &gs->f_fb_gs); phos_rd_free(gs->rd, &gs->fb_sdf_dyn, &gs->f_fb_dy);
        phos_rd_free(gs->rd, &gs->fb_sdf_stat, &gs->f_fb_st);
        phos_rd_free(gs->rd, &gs->tex_dir, &gs->f_dir); phos_rd_free(gs->rd, &gs->tex_emask, &gs->f_emask); phos_rd_free(gs->rd, &gs->tex_dhalf, &gs->f_dhalf);
        phos_rd_free(gs->rd, &gs->tex_hero, &gs->f_hero);
        phos_rd_free(gs->rd, &gs->tex_psec, &gs->f_psec); phos_rd_free(gs->rd, &gs->tex_psil, &gs->f_psil); phos_rd_free(gs->rd, &gs->tex_pmm, &gs->f_pmm);
        phos_rd_free(gs->rd, &gs->tex_pstat_tint, &gs->f_pst); phos_rd_free(gs->rd, &gs->tex_pstat_dist, &gs->f_psd);
        phos_rd_free(gs->rd, &gs->tex_ptint, &gs->f_ptint); phos_rd_free(gs->rd, &gs->tex_pgls, &gs->f_pgls); phos_rd_free(gs->rd, &gs->tex_pocc, &gs->f_pocc);
        phos_rd_free(gs->rd, &gs->tex_gi, &gs->f_gi); phos_rd_free(gs->rd, &gs->tex_rc_b, &gs->f_rc_b);
        phos_rd_free(gs->rd, &gs->tex_rc_a, &gs->f_rc_a); phos_rd_free(gs->rd, &gs->tex_e, &gs->f_e);
        phos_rd_free(gs->rd, &gs->tex_sdf_gi, &gs->f_sgip);
        phos_rd_free(gs->rd, &gs->tex_sdf_emit, &gs->f_emit); phos_rd_free(gs->rd, &gs->tex_glass, &gs->f_glass);
        phos_rd_free(gs->rd, &gs->tex_sdf_glass, &gs->f_sgls); phos_rd_free(gs->rd, &gs->tex_sdf_dyn, &gs->f_dyn);
        phos_rd_free(gs->rd, &gs->tex_sdf_stat, &gs->f_stat); phos_rd_free(gs->rd, &gs->tex_sdf_view, &gs->f_sview);
        gs->rd = NULL;
    }
    if (gs->ts_ready) {
        for (int i = 0; i < 5; ++i) g_phos.api.dtor_str(&gs->ts_str[i]);
        gs->ts_ready = false;
    }
    if (gs->buffers_ready) {
        g_phos.api.dtor_pca(&gs->clear_zero); g_phos.api.dtor_pca(&gs->clear_sdf);
        g_phos.api.dtor_pba(&gs->pba_push); g_phos.api.dtor_pba(&gs->pba_dyn); g_phos.api.dtor_pba(&gs->pba_stat);
        g_phos.api.dtor_pba(&gs->pba_heroes); g_phos.api.dtor_pba(&gs->pba_lights);
        gs->buffers_ready = false;
    }
    phos_unr_t(&gs->tex_obj_view); phos_unr_t(&gs->tex_obj_stat); phos_unr_t(&gs->tex_obj_dyn); phos_unr_t(&gs->tex_obj_sgls);
    phos_unr_t(&gs->tex_obj_glass); phos_unr_t(&gs->tex_obj_gi); phos_unr_t(&gs->tex_obj_emit); phos_unr_t(&gs->tex_obj_dir);
    gs->initialized = false;
}

typedef void (*PhosRtFn)(PhosGpuState *);
typedef struct { PhosGpuState *gs; PhosRtFn fn; } PhosRtJob;
static PhosRtJob g_rt_r[16], g_rt_s[16];
static PhosGpuState g_gpu_slots[16];
static _Atomic uint32_t g_gpu_cur = 0;
static void phos_cb_call(void *u, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e) {
    (void)a; (void)n; (void)r; PhosRtJob *j = (PhosRtJob *)u; if (j && j->gs && j->fn) j->fn(j->gs); if (e) e->error = GDEXTENSION_CALL_OK;
}
static GDExtensionBool phos_cb_valid(void *u) { return u != NULL; }
static void phos_cb_free(void *u) { (void)u; }
static void phos_queue_rt(PhosRtJob *j) {
    GDExtensionObjectPtr rs = phos_get_rs(); if (!rs) return;
    GDExtensionCallableCustomInfo2 ci = { .callable_userdata = j, .token = g_phos.api.library, .call_func = phos_cb_call, .is_valid_func = phos_cb_valid, .free_func = phos_cb_free };
    GdCallable cb = {0}; g_phos.api.callable_create2(&cb, &ci);
    const void *a[1] = { &cb }; g_phos.api.ptrcall(g_phos.api.mb_rs_call_on_rt, rs, a, NULL);
    g_phos.api.dtor_callable(&cb);
}

static void add_occ(PhosWorld2D *w, float x, float y, float sx, float sy, uint8_t sh, float ang, float spin, float vx, float vy) {
    uint32_t d = 0; if (phos_slotmap_alloc(&w->occ_slots, &d) == PHOS_HANDLE_INVALID) return;
    w->o_px[d] = x; w->o_py[d] = y; w->o_sx[d] = sx; w->o_sy[d] = sy;
    w->o_shape[d] = sh; w->o_flags[d] = 0u; w->o_ang[d] = ang; w->o_spin[d] = spin; w->o_cos[d] = cosf(ang); w->o_sin[d] = sinf(ang); w->o_vx[d] = vx; w->o_vy[d] = vy;
    w->o_sr[d] = 0; w->o_sg[d] = 0; w->o_sb[d] = 0; w->o_sa[d] = 0;
}
static void add_glass(PhosWorld2D *w, float x, float y, float sx, float sy, float sr, float sg, float sb) {
    uint32_t d = 0; if (phos_slotmap_alloc(&w->occ_slots, &d) == PHOS_HANDLE_INVALID) return;
    w->o_px[d] = x; w->o_py[d] = y; w->o_sx[d] = sx; w->o_sy[d] = sy;
    w->o_shape[d] = PHOS_SHAPE_BOX; w->o_flags[d] = PHOS_OCC_GLASS;
    w->o_ang[d] = 0; w->o_spin[d] = 0; w->o_cos[d] = 1.0f; w->o_sin[d] = 0.0f; w->o_vx[d] = 0; w->o_vy[d] = 0;
    w->o_sr[d] = sr; w->o_sg[d] = sg; w->o_sb[d] = sb; w->o_sa[d] = 1.0f;
}
static void add_hero(PhosWorld2D *w, float x, float y, float cut, float er, float r, float g, float b, float ang, float cone, uint8_t anim, uint32_t seed) {
    if (w->hero_count >= PHOS_MAX_HERO) return;
    uint32_t i = w->hero_count++;
    w->h_px[i] = x; w->h_py[i] = y; w->h_cut[i] = cut; w->h_emit_r[i] = er;
    w->h_r[i] = r; w->h_g[i] = g; w->h_b[i] = b; w->h_ang[i] = ang; w->h_cone[i] = cone;
    w->h_anim[i] = anim; w->h_seed[i] = seed;
}
static void add_spark(PhosWorld2D *w, float x, float y, float er, float r, float g, float b, uint8_t anim, uint32_t seed, float vx, float vy) {
    uint32_t d = 0; if (phos_slotmap_alloc(&w->spark_slots, &d) == PHOS_HANDLE_INVALID) return;
    w->l_px[d] = x; w->l_py[d] = y; w->l_emit_r[d] = er;
    w->l_r[d] = r; w->l_g[d] = g; w->l_b[d] = b; w->l_anim[d] = anim; w->l_seed[d] = seed; w->l_vx[d] = vx; w->l_vy[d] = vy;
}

static void phos_build_dungeon(PhosWorld2D *w, uint32_t mode) {
    w->mode = mode; phos_slotmap_clear(&w->spark_slots); phos_slotmap_clear(&w->occ_slots); w->hero_count = 0;
    const float W = (float)PHOS_WORLD_W, H = (float)PHOS_WORLD_H; uint32_t rng = 0xD09E0771u;
    add_occ(w, W*0.5f, 6.0f,   W*0.5f, 6.0f,   PHOS_SHAPE_BOX, 0,0,0,0);
    add_occ(w, W*0.5f, H-6.0f, W*0.5f, 6.0f,   PHOS_SHAPE_BOX, 0,0,0,0);
    add_occ(w, 6.0f,   H*0.5f, 6.0f,   H*0.5f, PHOS_SHAPE_BOX, 0,0,0,0);
    add_occ(w, W-6.0f, H*0.5f, 6.0f,   H*0.5f, PHOS_SHAPE_BOX, 0,0,0,0);
    add_occ(w, 72.0f,  H*0.5f, 60.0f, 4.0f,  PHOS_SHAPE_BOX, 0,0,0,0);
    add_occ(w, 256.0f, H*0.5f, 76.0f, 4.0f,  PHOS_SHAPE_BOX, 0,0,0,0);
    add_occ(w, 440.0f, H*0.5f, 60.0f, 4.0f,  PHOS_SHAPE_BOX, 0,0,0,0);
    add_occ(w, W*0.5f, 44.0f,  4.0f,  34.0f, PHOS_SHAPE_BOX, 0,0,0,0);
    add_occ(w, W*0.5f, 244.0f, 4.0f,  34.0f, PHOS_SHAPE_BOX, 0,0,0,0);
    add_occ(w, 128, 72,  10, 10, PHOS_SHAPE_CIRCLE, 0,0,0,0);
    add_occ(w, 384, 72,  11, 11, PHOS_SHAPE_CIRCLE, 0,0,0,0);
    add_occ(w, 128, 216, 10, 10, PHOS_SHAPE_CIRCLE, 0,0,0,0);
    add_occ(w, 384, 216, 11, 11, PHOS_SHAPE_CIRCLE, 0,0,0,0);
    add_glass(w, 156, H*0.5f, 22, 5, 0.08f, 0.88f, 0.92f);
    add_glass(w, 356, H*0.5f, 22, 5, 0.85f, 0.12f, 0.82f);
    add_glass(w, W*0.5f, 106, 5, 22, 0.90f, 0.55f, 0.05f);
    add_glass(w, W*0.5f, 182, 5, 22, 0.08f, 0.35f, 0.95f);
    w->static_occ_end = w->occ_slots.count;

    for (int i = 0; i < 48; ++i) {
        float x = 30.0f + phos_rng_f01(&rng) * (W - 60.0f), y = 30.0f + phos_rng_f01(&rng) * (H - 60.0f);
        uint8_t sh = (uint8_t)(i % 3); float sx = (sh == 0) ? 5.0f : 6.0f, sy = (sh == 0) ? 5.0f : 3.2f;
        add_occ(w, x, y, sx, sy, sh, phos_rng_f01(&rng)*6.28f, (phos_rng_f01(&rng)-0.5f)*2.4f,
                (phos_rng_f01(&rng)-0.5f)*18.0f, (phos_rng_f01(&rng)-0.5f)*18.0f);
    }

    add_hero(w, (float)w->cursor_wx, (float)w->cursor_wy, 240.0f, 4.0f, 1.45f, 1.22f, 0.96f, 0, 0, PHOS_ANIM_FLICKER, 77u);
    add_hero(w, 68,  52,  240.0f, 5.0f, 1.85f, 0.78f, 0.24f, 0,     0,     PHOS_ANIM_FLICKER, 11u);
    add_hero(w, 195, 92,  200.0f, 3.5f, 1.20f, 0.48f, 0.16f, 0,     0,     PHOS_ANIM_FLICKER, 23u);
    add_hero(w, 435, 58,  250.0f, 5.0f, 0.24f, 1.15f, 1.90f, 0,     0,     PHOS_ANIM_PULSE,   37u);
    add_hero(w, 325, 102, 200.0f, 3.5f, 0.18f, 0.80f, 1.35f, 0,     0,     PHOS_ANIM_PULSE,   41u);
    add_hero(w, 72,  228, 240.0f, 5.0f, 0.24f, 1.65f, 0.42f, 0,     0,     PHOS_ANIM_NEON,    53u);
    add_hero(w, 188, 195, 190.0f, 3.5f, 0.20f, 1.05f, 0.30f, 0,     0,     PHOS_ANIM_PULSE,   61u);
    add_hero(w, 442, 224, 250.0f, 5.0f, 1.65f, 0.28f, 1.45f, 0,     0,     PHOS_ANIM_PULSE,   71u);
    add_hero(w, 320, 196, 190.0f, 3.5f, 1.15f, 0.22f, 1.45f, 0,     0,     PHOS_ANIM_NEON,    83u);
    add_hero(w, 156, 36,  270.0f, 3.5f, 1.60f, 1.48f, 1.25f,  1.57f, 0.45f, PHOS_ANIM_SWEEP,   101u);
    add_hero(w, 356, 252, 270.0f, 3.5f, 1.45f, 1.60f, 1.48f, -1.57f, 0.45f, PHOS_ANIM_SWEEP,   202u);

    if (mode == 1u) {
        for (int i = 0; i < 2000; ++i) {
            float r, g, b; phos_hsv_to_rgb(phos_rng_f01(&rng), 0.9f, 1.6f, &r, &g, &b);
            float ang = phos_rng_f01(&rng) * 6.2831853f, spd = 14.0f + phos_rng_f01(&rng) * 40.0f;
            add_spark(w, 20.0f + phos_rng_f01(&rng)*(W-40.0f), 20.0f + phos_rng_f01(&rng)*(H-40.0f),
                      1.8f + phos_rng_f01(&rng)*1.4f, r, g, b, (uint8_t)(i & 3), phos_rng_u32(&rng),
                      cosf(ang)*spd, sinf(ang)*spd);
        }
    } else {
        add_spark(w, 68,  52,  3.2f, 0.9f, 0.4f, 0.12f, PHOS_ANIM_FLICKER, 11u, 0, 0);
        add_spark(w, 435, 58,  3.2f, 0.15f, 0.6f, 1.0f,  PHOS_ANIM_PULSE,   37u, 0, 0);
        add_spark(w, 72,  228, 3.2f, 0.15f, 0.8f, 0.22f, PHOS_ANIM_NEON,    53u, 0, 0);
        add_spark(w, 442, 224, 3.2f, 0.8f, 0.15f, 0.75f, PHOS_ANIM_PULSE,   71u, 0, 0);
    }
    w->static_gen++; w->scene_gen++; w->cursor_gen++;
}

static void phos_update_octave_s0(PhosWorld2D *w) {
    int t_exp = (int)ceil(-log2(w->zoom)); if (t_exp < -2) t_exp = -2; if (t_exp > 3) t_exp = 3;
    double b = pow(2.0, -(double)w->octave_exp);
    if (t_exp != w->octave_exp && (w->zoom < b * 0.85 || w->zoom > b * 1.15)) {
        w->octave_exp = t_exp; w->s0 = pow(2.0, (double)w->octave_exp); w->static_gen++; w->scene_gen++;
    }
}
static void pack_light(PhosGpuLight *d, float x, float y, float cut, float er, float r, float g, float b, float ang, float cone, uint8_t anim, uint32_t seed) {
    d->pos[0] = x; d->pos[1] = y; d->cutoff_radius = cut; d->color_rgb9e5 = phos_pack_rgb9e5(r, g, b);
    d->emit_sh_fall = (uint32_t)phos_f32_to_f16(er);
    float na = fmodf(ang, 6.2831853f); if (na < 0) na += 6.2831853f;
    d->dir_cone_len = phos_pack_unorm16_2(na / 6.2831853f, cone / 3.14159265f);
    d->ch_grp_flags_anim = ((uint32_t)anim << 24); d->polar_or_seed = seed;
}
static void pack_occ(PhosGpuOccluder *g, const PhosWorld2D *w, uint32_t i, double ox, double oy, double inv_s0) {
    g->pos[0] = (float)(((double)w->o_px[i] - ox)*inv_s0); g->pos[1] = (float)(((double)w->o_py[i] - oy)*inv_s0);
    g->rot_cs[0] = w->o_cos[i]; g->rot_cs[1] = w->o_sin[i];
    g->scale[0] = (float)(w->o_sx[i]*inv_s0); g->scale[1] = (float)(w->o_sy[i]*inv_s0);
    g->shape_id = (uint32_t)w->o_shape[i]; g->channel_mask = 1u; g->flags_param = (uint32_t)w->o_flags[i];
    g->tr_rg_fp16 = (uint32_t)phos_f32_to_f16(w->o_sr[i]) | ((uint32_t)phos_f32_to_f16(w->o_sg[i]) << 16);
    g->tr_ba_fp16 = (uint32_t)phos_f32_to_f16(w->o_sb[i]) | ((uint32_t)phos_f32_to_f16(w->o_sa[i]) << 16);
    g->mat_edge_meta = 0u;
}

static void phos_step_pack(PhosWorld2D *w, float dt) {
    double t0 = phos_now_ms();
    const float W = (float)PHOS_WORLD_W, H = (float)PHOS_WORLD_H;
    phos_update_octave_s0(w);
    double vw = (double)PHOS_WORLD_W * w->s0, vh = (double)PHOS_WORLD_H * w->s0;
    double ox = floor((w->cam_x - vw * 0.5) / w->s0) * w->s0;
    double oy = floor((w->cam_y - vh * 0.5) / w->s0) * w->s0;
    if (ox != w->prev_ox || oy != w->prev_oy) { w->prev_ox = ox; w->prev_oy = oy; w->static_gen++; }
    w->cam_orig_x = ox; w->cam_orig_y = oy;
    w->cam_sub_x = ((w->cam_x - vw * 0.5) - ox) / w->s0;
    w->cam_sub_y = ((w->cam_y - vh * 0.5) - oy) / w->s0;

    if (!w->paused) {
        w->elapsed_sec += (double)dt;
        for (uint32_t i = 0; i < w->spark_slots.count; ++i) {
            if (w->l_vx[i] == 0 && w->l_vy[i] == 0) continue;
            float x = w->l_px[i] + w->l_vx[i] * dt, y = w->l_py[i] + w->l_vy[i] * dt;
            if (x < 16.0f || x > W - 16.0f) w->l_vx[i] = -w->l_vx[i];
            if (y < 16.0f || y > H - 16.0f) w->l_vy[i] = -w->l_vy[i];
            w->l_px[i] = x; w->l_py[i] = y;
        }
        for (uint32_t i = w->static_occ_end; i < w->occ_slots.count; ++i) {
            float x = w->o_px[i] + w->o_vx[i] * dt, y = w->o_py[i] + w->o_vy[i] * dt;
            if (x < 24.0f || x > W - 24.0f) w->o_vx[i] = -w->o_vx[i];
            if (y < 24.0f || y > H - 24.0f) w->o_vy[i] = -w->o_vy[i];
            w->o_px[i] = x; w->o_py[i] = y;
            if (w->o_spin[i] != 0.0f) { w->o_ang[i] += w->o_spin[i] * dt; w->o_cos[i] = cosf(w->o_ang[i]); w->o_sin[i] = sinf(w->o_ang[i]); }
        }
        w->scene_gen++;
    }
    if (w->cursor_follows_mouse && w->hero_count > 0u) { w->h_px[0] = (float)w->cursor_wx; w->h_py[0] = (float)w->cursor_wy; }

    if (w->static_gen == w->last_sent_static_gen &&
        w->scene_gen  == w->last_sent_scene_gen  &&
        w->cursor_gen == w->last_sent_cursor_gen) {
        w->last_cpu_ms = phos_now_ms() - t0;
        return;
    }

    uint64_t seq = 0;
    PhosFramePacket *pkt = phos_ring_begin_write(&w->gpu->ring, &seq);
    if (pkt) {
        double inv_s0 = 1.0 / w->s0;
        bool pack_stat  = (w->static_gen != atomic_load_explicit(&w->gpu->ack_static_gen, memory_order_acquire));
        bool pack_scene = pack_stat || (w->scene_gen != atomic_load_explicit(&w->gpu->ack_scene_gen, memory_order_acquire));
        pkt->static_gen = w->static_gen; pkt->scene_gen = w->scene_gen; pkt->cursor_gen = w->cursor_gen;
        pkt->inv_world[0] = 1.0f / W; pkt->inv_world[1] = 1.0f / H;
        pkt->cam_subtex[0] = (float)w->cam_sub_x; pkt->cam_subtex[1] = (float)w->cam_sub_y;
        pkt->cam_origin[0] = (float)ox; pkt->cam_origin[1] = (float)oy;
        pkt->time_sec = (float)w->elapsed_sec; pkt->s0 = (float)w->s0;
        pkt->light_count = w->spark_slots.count; pkt->hero_count = w->hero_count;
        pkt->static_occ_count = w->static_occ_end;
        pkt->dyn_occ_count    = w->occ_slots.count - w->static_occ_end;
        pkt->mode = w->mode; pkt->dbg_flags = w->dbg_flags;
        if (pack_scene) {
            for (uint32_t i = 0; i < pkt->light_count; ++i)
                pack_light(&pkt->lights[i], (float)(((double)w->l_px[i] - ox)*inv_s0), (float)(((double)w->l_py[i] - oy)*inv_s0),
                           (float)(w->l_emit_r[i]*inv_s0), (float)(w->l_emit_r[i]*inv_s0), w->l_r[i], w->l_g[i], w->l_b[i], 0, 0, w->l_anim[i], w->l_seed[i]);
            for (uint32_t i = 0; i < pkt->dyn_occ_count; ++i) pack_occ(&pkt->dyn_occs[i], w, w->static_occ_end + i, ox, oy, inv_s0);
        }
        if (pack_stat) {
            for (uint32_t i = 0; i < pkt->static_occ_count; ++i) pack_occ(&pkt->static_occs[i], w, i, ox, oy, inv_s0);
        }
        uint32_t h_cnt = pack_scene ? pkt->hero_count : (pkt->hero_count > 0u ? 1u : 0u);
        for (uint32_t i = 0; i < h_cnt; ++i)
            pack_light(&pkt->heroes[i], (float)(((double)w->h_px[i] - ox)*inv_s0), (float)(((double)w->h_py[i] - oy)*inv_s0),
                       (float)(w->h_cut[i]*inv_s0), (float)(w->h_emit_r[i]*inv_s0), w->h_r[i], w->h_g[i], w->h_b[i], w->h_ang[i], w->h_cone[i], w->h_anim[i], w->h_seed[i]);
        phos_ring_publish(&w->gpu->ring, seq);
        w->last_sent_static_gen = w->static_gen;
        w->last_sent_scene_gen  = w->scene_gen;
        w->last_sent_cursor_gen = w->cursor_gen;
        phos_queue_rt(&g_rt_r[(uint32_t)(w->gpu - g_gpu_slots)]);
    }
    w->last_cpu_ms = phos_now_ms() - t0;
}

static GDExtensionObjectPtr phos_world_create(void *ud, GDExtensionBool notify) {
    (void)ud; (void)notify;
    GDExtensionObjectPtr obj = phos_new("Node2D");
    PhosWorld2D *w = phos_push_struct(&g_phos.perm_arena, PhosWorld2D);
    w->owner = obj; w->cam_x = PHOS_WORLD_W * 0.5; w->cam_y = PHOS_WORLD_H * 0.5;
    w->zoom = 1.0; w->s0 = 1.0; w->octave_exp = 0; w->cursor_wx = 256.0; w->cursor_wy = 100.0;
    w->cursor_follows_mouse = true; w->auto_device_profile = true; w->gi_interleave = true;
    w->view_mode = 0; w->tonemap_mode = 0;
    w->exposure = 0.92f; w->gi_intensity = 0.34f; w->emit_intensity = 0.30f; w->ao_strength = 0.34f;
    w->subsurf_strength = 0.95f; w->dither_strength = 1.0f; w->glass_tint_boost = 1.50f;
    w->tile_size = 16.0f; w->vignette = 0.0f;
    w->wall_ambient  = (GdColor){ 0.014f, 0.016f, 0.024f, 1.0f };
    w->floor_color_a = (GdColor){ 0.68f, 0.67f, 0.72f, 1.0f };
    w->floor_color_b = (GdColor){ 0.80f, 0.79f, 0.84f, 1.0f };
    { const char *bf = getenv("PHOS_BENCH_FLAGS"); if (bf) w->dbg_flags = (uint32_t)atoi(bf); }
    phos_slotmap_init(&w->spark_slots, &g_phos.perm_arena, PHOS_MAX_LIGHTS);
    phos_slotmap_init(&w->occ_slots,   &g_phos.perm_arena, PHOS_MAX_OCCLUDERS);
    w->l_px = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_LIGHTS); w->l_py = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_LIGHTS);
    w->l_vx = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_LIGHTS); w->l_vy = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_LIGHTS);
    w->l_emit_r = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_LIGHTS);
    w->l_r = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_LIGHTS); w->l_g = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_LIGHTS); w->l_b = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_LIGHTS);
    w->l_anim = phos_push_array(&g_phos.perm_arena, uint8_t, PHOS_MAX_LIGHTS); w->l_seed = phos_push_array(&g_phos.perm_arena, uint32_t, PHOS_MAX_LIGHTS);
    w->o_px = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS); w->o_py = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS);
    w->o_vx = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS); w->o_vy = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS);
    w->o_ang = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS); w->o_spin = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS);
    w->o_cos = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS); w->o_sin  = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS);
    w->o_sx = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS); w->o_sy = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS);
    w->o_sr = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS); w->o_sg = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS);
    w->o_sb = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS); w->o_sa = phos_push_array(&g_phos.perm_arena, float, PHOS_MAX_OCCLUDERS);
    w->o_shape = phos_push_array(&g_phos.perm_arena, uint8_t, PHOS_MAX_OCCLUDERS); w->o_flags = phos_push_array(&g_phos.perm_arena, uint8_t, PHOS_MAX_OCCLUDERS);

    uint32_t slot = atomic_fetch_add_explicit(&g_gpu_cur, 1u, memory_order_relaxed) & 15u;
    PhosGpuState *gs = &g_gpu_slots[slot]; *gs = (PhosGpuState){0};
    phos_ring_init(&gs->ring, &g_phos.perm_arena);
    atomic_init(&gs->rc_skipped, 0); atomic_init(&gs->polar_skipped, 0);
    atomic_init(&gs->ack_static_gen, 0); atomic_init(&gs->ack_scene_gen, 0);
    atomic_init(&gs->gpu_ns_sdf, 0); atomic_init(&gs->gpu_ns_gi, 0); atomic_init(&gs->gpu_ns_pol, 0); atomic_init(&gs->gpu_ns_dir, 0); atomic_init(&gs->gpu_ns_tot, 0);
    atomic_init(&gs->gi_interleave, true); atomic_init(&gs->auto_profile, true);
    snprintf(gs->dev_tier, sizeof(gs->dev_tier), "PENDING");
    snprintf(gs->dev_info, sizeof(gs->dev_info), "PENDING");
    atomic_init(&gs->alive, true);
    gs->tex_obj_view = phos_new("Texture2DRD"); gs->tex_obj_stat = phos_new("Texture2DRD"); gs->tex_obj_dyn = phos_new("Texture2DRD"); gs->tex_obj_sgls = phos_new("Texture2DRD");
    gs->tex_obj_glass = phos_new("Texture2DRD"); gs->tex_obj_gi = phos_new("Texture2DRD"); gs->tex_obj_emit = phos_new("Texture2DRD"); gs->tex_obj_dir = phos_new("Texture2DRD");
    w->gpu = gs; g_rt_r[slot] = (PhosRtJob){ gs, phos_rt_render }; g_rt_s[slot] = (PhosRtJob){ gs, phos_rt_shutdown };
    { uint32_t m = 0u; const char *bm = getenv("PHOS_BENCH_MODE"); if (bm) m = (uint32_t)(atoi(bm) == 1); phos_build_dungeon(w, m); }
    GdStringName cls = phos_sn("PhosWorld2D");
    g_phos.api.obj_set_instance(obj, &cls, w); phos_sn_free(&cls);
    return obj;
}
static void phos_world_free(void *ud, GDExtensionClassInstancePtr inst) {
    (void)ud; PhosWorld2D *w = (PhosWorld2D *)inst; if (!w || !w->gpu) return;
    atomic_store_explicit(&w->gpu->alive, false, memory_order_release);
    phos_queue_rt(&g_rt_s[(uint32_t)(w->gpu - g_gpu_slots)]); w->gpu = NULL;
}
static void phos_world_notification(GDExtensionClassInstancePtr inst, int32_t what, GDExtensionBool rev) {
    (void)rev; PhosWorld2D *w = (PhosWorld2D *)inst; if (!w || !w->gpu) return;
    if (what == PHOS_Node_NOTIFICATION_ENTER_TREE) {
        w->in_tree = true; uint8_t en = 1; const void *a[1] = { &en };
        g_phos.api.ptrcall(g_phos.api.mb_node_set_process, w->owner, a, NULL);
    } else if (what == PHOS_Node_NOTIFICATION_EXIT_TREE) { w->in_tree = false; }
    else if (what == PHOS_Node_NOTIFICATION_PROCESS) { phos_arena_reset(&g_phos.frame_arena); phos_step_pack(w, 1.0f / 60.0f); }
}

#define DEF_TEX(fn, field) \
    static void fn##_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&w->gpu&&w->gpu->field) g_phos.api.from_object(r,&w->gpu->field); if(e) e->error=GDEXTENSION_CALL_OK; } \
    static void fn##_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(GDExtensionObjectPtr*)r=(w&&w->gpu)?w->gpu->field:NULL; }
DEF_TEX(m_tvw, tex_obj_view) DEF_TEX(m_tsta, tex_obj_stat) DEF_TEX(m_tdyn, tex_obj_dyn) DEF_TEX(m_tsgl, tex_obj_sgls) DEF_TEX(m_tgls, tex_obj_glass)
DEF_TEX(m_tgi,  tex_obj_gi)   DEF_TEX(m_temt, tex_obj_emit) DEF_TEX(m_tdir, tex_obj_dir)

#define DEF_INT(fn, expr) \
    static void fn##_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; int64_t v=(int64_t)(w?(expr):0); g_phos.api.from_int(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; } \
    static void fn##_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(int64_t*)r=(int64_t)(w?(expr):0); }
DEF_INT(m_gmod, w->mode) DEF_INT(m_hcnt, w->hero_count) DEF_INT(m_scnt, w->spark_slots.count) DEF_INT(m_ocnt, w->occ_slots.count)
DEF_INT(m_rsk,  (w->gpu ? atomic_load_explicit(&w->gpu->rc_skipped, memory_order_relaxed) : 0))
DEF_INT(m_psk,  (w->gpu ? atomic_load_explicit(&w->gpu->polar_skipped, memory_order_relaxed) : 0))

#define DEF_FLT(fn, expr) \
    static void fn##_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; double v=(double)(w?(expr):0.0); g_phos.api.from_float(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; } \
    static void fn##_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(double*)r=(double)(w?(expr):0.0); }
DEF_FLT(m_cpu, w->last_cpu_ms) DEF_FLT(m_s0, w->s0)
DEF_FLT(m_sx,  w->cam_sub_x)   DEF_FLT(m_sy, w->cam_sub_y)
DEF_FLT(m_ox,  w->cam_orig_x)  DEF_FLT(m_oy, w->cam_orig_y)

static void m_rdy_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; uint8_t v=(w&&w->gpu&&w->gpu->initialized&&w->gpu->has_rd)?1:0; g_phos.api.from_bool(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_rdy_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(uint8_t*)r=(w&&w->gpu&&w->gpu->initialized&&w->gpu->has_rd)?1:0; }
static void phos_fmt_prof(PhosWorld2D *w, char *buf, size_t n) {
    if (!w || !w->gpu) { snprintf(buf, n, "n/a"); return; }
    double sdf = (double)atomic_load_explicit(&w->gpu->gpu_ns_sdf, memory_order_relaxed) * 1e-6;
    double gi  = (double)atomic_load_explicit(&w->gpu->gpu_ns_gi,  memory_order_relaxed) * 1e-6;
    double pol = (double)atomic_load_explicit(&w->gpu->gpu_ns_pol, memory_order_relaxed) * 1e-6;
    double dir = (double)atomic_load_explicit(&w->gpu->gpu_ns_dir, memory_order_relaxed) * 1e-6;
    double tot = (double)atomic_load_explicit(&w->gpu->gpu_ns_tot, memory_order_relaxed) * 1e-6;
    snprintf(buf, n, "tot=%.3fms (sdf=%.3f gi=%.3f pol=%.3f dir=%.3f)", tot, sdf, gi, pol, dir);
}
static void m_prof_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; char buf[128]; phos_fmt_prof((PhosWorld2D*)i, buf, sizeof(buf)); GdString s={0}; g_phos.api.str_new_utf8(&s, buf); g_phos.api.from_string(r,&s); g_phos.api.dtor_str(&s); if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_prof_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; char buf[128]; phos_fmt_prof((PhosWorld2D*)i, buf, sizeof(buf)); g_phos.api.str_new_utf8(r, buf); }

static void m_dinfo_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; GdString s={0}; g_phos.api.str_new_utf8(&s,(w&&w->gpu)?w->gpu->dev_info:"PENDING"); g_phos.api.from_string(r,&s); g_phos.api.dtor_str(&s); if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_dinfo_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; g_phos.api.str_new_utf8(r,(w&&w->gpu)?w->gpu->dev_info:"PENDING"); }
static void m_dtier_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; GdString s={0}; g_phos.api.str_new_utf8(&s,(w&&w->gpu)?w->gpu->dev_tier:"PENDING"); g_phos.api.from_string(r,&s); g_phos.api.dtor_str(&s); if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_dtier_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; g_phos.api.str_new_utf8(r,(w&&w->gpu)?w->gpu->dev_tier:"PENDING"); }
DEF_INT(m_slmkb, (w->gpu ? (atomic_load_explicit(&w->gpu->max_slm_bytes, memory_order_relaxed) / 1024) : 0))

#define DEF_PROP_FLT(name, field, lo, hi)     static void g_##name##_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; double v=w?(double)w->field:0.0; g_phos.api.from_float(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; }     static void g_##name##_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(double*)r=w?(double)w->field:0.0; }     static void s_##name##_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ double v=0; g_phos.api.to_float(&v,(GDExtensionVariantPtr)a[0]); if(v<(lo))v=(lo); if(v>(hi))v=(hi); w->field=(float)v; } if(e) e->error=GDEXTENSION_CALL_OK; }     static void s_##name##_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]){ double v=*(const double*)a[0]; if(v<(lo))v=(lo); if(v>(hi))v=(hi); w->field=(float)v; } }

#define DEF_PROP_COL(name, field)     static void g_##name##_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; GdColor c=w?w->field:(GdColor){0,0,0,1}; g_phos.api.from_color(r,&c); if(e) e->error=GDEXTENSION_CALL_OK; }     static void g_##name##_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(GdColor*)r=w?w->field:(GdColor){0,0,0,1}; }     static void s_##name##_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ GdColor c={0,0,0,1}; g_phos.api.to_color(&c,(GDExtensionVariantPtr)a[0]); w->field=c; } if(e) e->error=GDEXTENSION_CALL_OK; }     static void s_##name##_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]) w->field=*(const GdColor*)a[0]; }

DEF_PROP_FLT(exp,     exposure,          0.05, 8.0)
DEF_PROP_FLT(gii,     gi_intensity,      0.0,  4.0)
DEF_PROP_FLT(emi,     emit_intensity,    0.0,  4.0)
DEF_PROP_FLT(aos,     ao_strength,       0.0,  1.0)
DEF_PROP_FLT(sss,     subsurf_strength,  0.0,  4.0)
DEF_PROP_FLT(dit,     dither_strength,   0.0,  4.0)
DEF_PROP_FLT(glb,     glass_tint_boost,  0.0,  4.0)
DEF_PROP_FLT(tsz,     tile_size,         2.0,  128.0)
DEF_PROP_FLT(vig,     vignette,          0.0,  1.0)
DEF_PROP_COL(wamb,    wall_ambient)
DEF_PROP_COL(flra,    floor_color_a)
DEF_PROP_COL(flrb,    floor_color_b)

static void g_tmm_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; int64_t v=w?w->tonemap_mode:0; g_phos.api.from_int(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; }
static void g_tmm_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(int64_t*)r=w?w->tonemap_mode:0; }
static void s_tmm_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ int64_t v=0; g_phos.api.to_int(&v,(GDExtensionVariantPtr)a[0]); if(v<0)v=0; if(v>3)v=3; w->tonemap_mode=(int32_t)v; } if(e) e->error=GDEXTENSION_CALL_OK; }
static void s_tmm_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]){ int64_t v=*(const int64_t*)a[0]; if(v<0)v=0; if(v>3)v=3; w->tonemap_mode=(int32_t)v; } }

static void g_vmod_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; int64_t v=w?w->view_mode:0; g_phos.api.from_int(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; }
static void g_vmod_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(int64_t*)r=w?w->view_mode:0; }
static void phos_apply_view_mode(PhosWorld2D *w, int64_t v) {
    if (v < 0) v = 0; if (v > 9) v = 9;
    if ((v == 0 || v == 1) && (uint32_t)v != w->mode) phos_build_dungeon(w, (uint32_t)v);
    w->view_mode = (int32_t)v;
}
static void s_vmod_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ int64_t v=0; g_phos.api.to_int(&v,(GDExtensionVariantPtr)a[0]); phos_apply_view_mode(w, v); } if(e) e->error=GDEXTENSION_CALL_OK; }
static void s_vmod_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]) phos_apply_view_mode(w, *(const int64_t*)a[0]); }

static void g_pau_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; uint8_t v=(w&&w->paused)?1:0; g_phos.api.from_bool(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; }
static void g_pau_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(uint8_t*)r=(w&&w->paused)?1:0; }

#define DEF_DBG_BOOL(name, bit_inv)     static void g_##name##_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; uint8_t v=(w&&((w->dbg_flags&(bit_inv))==0u))?1:0; g_phos.api.from_bool(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; }     static void g_##name##_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(uint8_t*)r=(w&&((w->dbg_flags&(bit_inv))==0u))?1:0; }     static void s_##name##_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ uint8_t en=1; g_phos.api.to_bool(&en,(GDExtensionVariantPtr)a[0]); if(en) w->dbg_flags &= ~(bit_inv); else w->dbg_flags |= (bit_inv); w->scene_gen++; w->cursor_gen++; } if(e) e->error=GDEXTENSION_CALL_OK; }     static void s_##name##_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]){ uint8_t en=*(const uint8_t*)a[0]; if(en) w->dbg_flags &= ~(bit_inv); else w->dbg_flags |= (bit_inv); w->scene_gen++; w->cursor_gen++; } }
DEF_DBG_BOOL(gien, 1u)
DEF_DBG_BOOL(polen, 2u)
DEF_DBG_BOOL(diren, 4u)

static void g_gii_il_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; bool eff = w && w->gi_interleave; if (w && w->gpu && w->auto_device_profile) eff = atomic_load_explicit(&w->gpu->gi_interleave, memory_order_relaxed); uint8_t v=eff?1:0; g_phos.api.from_bool(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; }
static void g_gii_il_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; bool eff = w && w->gi_interleave; if (w && w->gpu && w->auto_device_profile) eff = atomic_load_explicit(&w->gpu->gi_interleave, memory_order_relaxed); *(uint8_t*)r=eff?1:0; }
static void s_gii_il_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ uint8_t b=0; g_phos.api.to_bool(&b,(GDExtensionVariantPtr)a[0]); w->gi_interleave=(b!=0); if(w->gpu){ atomic_store_explicit(&w->gpu->auto_profile,false,memory_order_relaxed); atomic_store_explicit(&w->gpu->gi_interleave,w->gi_interleave,memory_order_relaxed); } } if(e) e->error=GDEXTENSION_CALL_OK; }
static void s_gii_il_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]){ w->gi_interleave=(*(const uint8_t*)a[0]!=0); if(w->gpu){ atomic_store_explicit(&w->gpu->auto_profile,false,memory_order_relaxed); atomic_store_explicit(&w->gpu->gi_interleave,w->gi_interleave,memory_order_relaxed); } } }

static void g_aprf_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; uint8_t v=(w&&w->auto_device_profile)?1:0; g_phos.api.from_bool(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; }
static void g_aprf_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(uint8_t*)r=(w&&w->auto_device_profile)?1:0; }
static void s_aprf_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ uint8_t b=0; g_phos.api.to_bool(&b,(GDExtensionVariantPtr)a[0]); w->auto_device_profile=(b!=0); if(w->gpu){ w->gi_interleave=atomic_load_explicit(&w->gpu->gi_interleave,memory_order_relaxed); atomic_store_explicit(&w->gpu->auto_profile,w->auto_device_profile,memory_order_relaxed); } } if(e) e->error=GDEXTENSION_CALL_OK; }
static void s_aprf_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]){ w->auto_device_profile=(*(const uint8_t*)a[0]!=0); if(w->gpu){ w->gi_interleave=atomic_load_explicit(&w->gpu->gi_interleave,memory_order_relaxed); atomic_store_explicit(&w->gpu->auto_profile,w->auto_device_profile,memory_order_relaxed); } } }

static void g_cfm_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; uint8_t v=(w&&w->cursor_follows_mouse)?1:0; g_phos.api.from_bool(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; }
static void g_cfm_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(uint8_t*)r=(w&&w->cursor_follows_mouse)?1:0; }
static void s_cfm_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ uint8_t b=0; g_phos.api.to_bool(&b,(GDExtensionVariantPtr)a[0]); w->cursor_follows_mouse=(b!=0); } if(e) e->error=GDEXTENSION_CALL_OK; }
static void s_cfm_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]) w->cursor_follows_mouse=(*(const uint8_t*)a[0]!=0); }

static void g_zoom_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; double v=w?w->zoom:1.0; g_phos.api.from_float(r,&v); if(e) e->error=GDEXTENSION_CALL_OK; }
static void g_zoom_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; *(double*)r=w?w->zoom:1.0; }
static void s_zoom_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ double z=1.0; g_phos.api.to_float(&z,(GDExtensionVariantPtr)a[0]); if(z<0.25)z=0.25; if(z>4.0)z=4.0; w->zoom=z; w->scene_gen++; } if(e) e->error=GDEXTENSION_CALL_OK; }
static void s_zoom_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]){ double z=*(const double*)a[0]; if(z<0.25)z=0.25; if(z>4.0)z=4.0; w->zoom=z; w->scene_gen++; } }

/* ---- High-level level builder API ---- */
static void m_clr_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w){ phos_slotmap_clear(&w->spark_slots); phos_slotmap_clear(&w->occ_slots); w->hero_count=0; w->static_occ_end=0; w->cursor_follows_mouse=false; w->static_gen++; w->scene_gen++; w->cursor_gen++; } if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_clr_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w){ phos_slotmap_clear(&w->spark_slots); phos_slotmap_clear(&w->occ_slots); w->hero_count=0; w->static_occ_end=0; w->cursor_follows_mouse=false; w->static_gen++; w->scene_gen++; w->cursor_gen++; } }

static void m_rdemo_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ int64_t m=0; g_phos.api.to_int(&m,(GDExtensionVariantPtr)a[0]); w->cursor_follows_mouse=true; phos_build_dungeon(w,(uint32_t)(m==1)); w->view_mode=(m==1)?1:0; } if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_rdemo_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]){ int64_t m=*(const int64_t*)a[0]; w->cursor_follows_mouse=true; phos_build_dungeon(w,(uint32_t)(m==1)); w->view_mode=(m==1)?1:0; } }

static int64_t api_add_hero(PhosWorld2D *w, double x, double y, double cut, double er, double cr, double cg, double cb, double ang, double cone, int64_t anim) {
    if (!w || w->hero_count >= PHOS_MAX_HERO) return -1;
    uint32_t idx = w->hero_count++;
    w->h_px[idx]=(float)x; w->h_py[idx]=(float)y; w->h_cut[idx]=(float)cut; w->h_emit_r[idx]=(float)er;
    w->h_r[idx]=(float)cr; w->h_g[idx]=(float)cg; w->h_b[idx]=(float)cb;
    w->h_ang[idx]=(float)ang; w->h_cone[idx]=(float)cone;
    w->h_anim[idx]=(uint8_t)(anim&0xFF); w->h_seed[idx]=idx*2654435761u+17u;
    w->static_gen++; w->scene_gen++; w->cursor_gen++;
    return (int64_t)idx;
}
static void m_addh_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u; int64_t out=-1; if(i&&n==10){ double d[9]={0}; int64_t an=0; for(int k=0;k<9;++k) g_phos.api.to_float(&d[k],(GDExtensionVariantPtr)a[k]); g_phos.api.to_int(&an,(GDExtensionVariantPtr)a[9]); out=api_add_hero((PhosWorld2D*)i,d[0],d[1],d[2],d[3],d[4],d[5],d[6],d[7],d[8],an); } g_phos.api.from_int(r,&out); if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_addh_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u; int64_t out=-1; if(i&&a){ out=api_add_hero((PhosWorld2D*)i,*(const double*)a[0],*(const double*)a[1],*(const double*)a[2],*(const double*)a[3],*(const double*)a[4],*(const double*)a[5],*(const double*)a[6],*(const double*)a[7],*(const double*)a[8],*(const int64_t*)a[9]); } *(int64_t*)r=out; }

static void api_set_hero(PhosWorld2D *w, int64_t idx, double x, double y, double cut, double er, double cr, double cg, double cb, double ang, double cone, int64_t anim) {
    if (!w || idx < 0 || (uint32_t)idx >= w->hero_count) return;
    uint32_t k = (uint32_t)idx;
    bool moved = (w->h_px[k] != (float)x || w->h_py[k] != (float)y);
    w->h_px[k]=(float)x; w->h_py[k]=(float)y; w->h_cut[k]=(float)cut; w->h_emit_r[k]=(float)er;
    w->h_r[k]=(float)cr; w->h_g[k]=(float)cg; w->h_b[k]=(float)cb;
    w->h_ang[k]=(float)ang; w->h_cone[k]=(float)cone; w->h_anim[k]=(uint8_t)(anim&0xFF);
    if (moved && k > 0u) w->static_gen++;
    w->scene_gen++; w->cursor_gen++;
}
static void m_seth_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; if(i&&n==11){ int64_t idx=0,an=0; double d[9]={0}; g_phos.api.to_int(&idx,(GDExtensionVariantPtr)a[0]); for(int k=0;k<9;++k) g_phos.api.to_float(&d[k],(GDExtensionVariantPtr)a[k+1]); g_phos.api.to_int(&an,(GDExtensionVariantPtr)a[10]); api_set_hero((PhosWorld2D*)i,idx,d[0],d[1],d[2],d[3],d[4],d[5],d[6],d[7],d[8],an); } if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_seth_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; if(i&&a){ api_set_hero((PhosWorld2D*)i,*(const int64_t*)a[0],*(const double*)a[1],*(const double*)a[2],*(const double*)a[3],*(const double*)a[4],*(const double*)a[5],*(const double*)a[6],*(const double*)a[7],*(const double*)a[8],*(const double*)a[9],*(const int64_t*)a[10]); } }

static int64_t api_add_spark(PhosWorld2D *w, double x, double y, double er, double cr, double cg, double cb, double vx, double vy, int64_t anim) {
    if (!w) return -1;
    uint32_t d = 0; PhosHandle h = phos_slotmap_alloc(&w->spark_slots, &d);
    if (h == PHOS_HANDLE_INVALID) return -1;
    w->l_px[d]=(float)x; w->l_py[d]=(float)y; w->l_emit_r[d]=(float)er;
    w->l_r[d]=(float)cr; w->l_g[d]=(float)cg; w->l_b[d]=(float)cb;
    w->l_vx[d]=(float)vx; w->l_vy[d]=(float)vy; w->l_anim[d]=(uint8_t)(anim&0xFF); w->l_seed[d]=d*1664525u+1013904223u;
    w->scene_gen++;
    return (int64_t)d;
}
static void m_adds_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u; int64_t out=-1; if(i&&n==9){ double d[8]={0}; int64_t an=0; for(int k=0;k<8;++k) g_phos.api.to_float(&d[k],(GDExtensionVariantPtr)a[k]); g_phos.api.to_int(&an,(GDExtensionVariantPtr)a[8]); out=api_add_spark((PhosWorld2D*)i,d[0],d[1],d[2],d[3],d[4],d[5],d[6],d[7],an); } g_phos.api.from_int(r,&out); if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_adds_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u; int64_t out=-1; if(i&&a){ out=api_add_spark((PhosWorld2D*)i,*(const double*)a[0],*(const double*)a[1],*(const double*)a[2],*(const double*)a[3],*(const double*)a[4],*(const double*)a[5],*(const double*)a[6],*(const double*)a[7],*(const int64_t*)a[8]); } *(int64_t*)r=out; }

static void occ_copy(PhosWorld2D *w, uint32_t dst, uint32_t src) {
    w->o_px[dst]=w->o_px[src]; w->o_py[dst]=w->o_py[src]; w->o_vx[dst]=w->o_vx[src]; w->o_vy[dst]=w->o_vy[src];
    w->o_ang[dst]=w->o_ang[src]; w->o_spin[dst]=w->o_spin[src]; w->o_cos[dst]=w->o_cos[src]; w->o_sin[dst]=w->o_sin[src];
    w->o_sx[dst]=w->o_sx[src]; w->o_sy[dst]=w->o_sy[src]; w->o_sr[dst]=w->o_sr[src]; w->o_sg[dst]=w->o_sg[src];
    w->o_sb[dst]=w->o_sb[src]; w->o_sa[dst]=w->o_sa[src]; w->o_shape[dst]=w->o_shape[src]; w->o_flags[dst]=w->o_flags[src];
}
static int64_t api_add_occ_ex(PhosWorld2D *w, double x, double y, double sx, double sy, int64_t shape, double ang, double spin, double vx, double vy, bool is_stat, uint8_t flags, float sr, float sg, float sb, float sa) {
    if (!w) return -1;
    uint32_t d = 0;
    if (phos_slotmap_alloc(&w->occ_slots, &d) == PHOS_HANDLE_INVALID) return -1;
    uint32_t dst = d;
    if (is_stat && d > w->static_occ_end) {
        uint32_t s = w->static_occ_end;
        uint32_t id_s = w->occ_slots.dense_to_id[s];
        uint32_t id_d = w->occ_slots.dense_to_id[d];
        occ_copy(w, d, s);
        w->occ_slots.dense_to_id[d] = id_s; w->occ_slots.sparse_dense[id_s] = d;
        w->occ_slots.dense_to_id[s] = id_d; w->occ_slots.sparse_dense[id_d] = s;
        dst = s;
    }
    if (is_stat) w->static_occ_end++;
    w->o_px[dst]=(float)x; w->o_py[dst]=(float)y; w->o_sx[dst]=(float)sx; w->o_sy[dst]=(float)sy;
    w->o_shape[dst]=(uint8_t)(shape%3); w->o_flags[dst]=flags;
    w->o_ang[dst]=(float)ang; w->o_spin[dst]=(float)spin; w->o_cos[dst]=cosf((float)ang); w->o_sin[dst]=sinf((float)ang);
    w->o_vx[dst]=(float)vx; w->o_vy[dst]=(float)vy;
    w->o_sr[dst]=sr; w->o_sg[dst]=sg; w->o_sb[dst]=sb; w->o_sa[dst]=sa;
    if (is_stat) w->static_gen++;
    w->scene_gen++;
    return (int64_t)dst;
}
static void m_addo_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u; int64_t out=-1; if(i&&n==10){ double d[8]={0}; int64_t sh=0; uint8_t st=0; g_phos.api.to_float(&d[0],(GDExtensionVariantPtr)a[0]); g_phos.api.to_float(&d[1],(GDExtensionVariantPtr)a[1]); g_phos.api.to_float(&d[2],(GDExtensionVariantPtr)a[2]); g_phos.api.to_float(&d[3],(GDExtensionVariantPtr)a[3]); g_phos.api.to_int(&sh,(GDExtensionVariantPtr)a[4]); g_phos.api.to_float(&d[4],(GDExtensionVariantPtr)a[5]); g_phos.api.to_float(&d[5],(GDExtensionVariantPtr)a[6]); g_phos.api.to_float(&d[6],(GDExtensionVariantPtr)a[7]); g_phos.api.to_float(&d[7],(GDExtensionVariantPtr)a[8]); g_phos.api.to_bool(&st,(GDExtensionVariantPtr)a[9]); out=api_add_occ_ex((PhosWorld2D*)i,d[0],d[1],d[2],d[3],sh,d[4],d[5],d[6],d[7],st!=0,0u,0,0,0,0); } g_phos.api.from_int(r,&out); if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_addo_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u; int64_t out=-1; if(i&&a){ out=api_add_occ_ex((PhosWorld2D*)i,*(const double*)a[0],*(const double*)a[1],*(const double*)a[2],*(const double*)a[3],*(const int64_t*)a[4],*(const double*)a[5],*(const double*)a[6],*(const double*)a[7],*(const double*)a[8],(*(const uint8_t*)a[9])!=0,0u,0,0,0,0); } *(int64_t*)r=out; }
static void m_addg_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u; int64_t out=-1; if(i&&n==8){ double d[8]={0}; for(int k=0;k<8;++k) g_phos.api.to_float(&d[k],(GDExtensionVariantPtr)a[k]); out=api_add_occ_ex((PhosWorld2D*)i,d[0],d[1],d[2],d[3],PHOS_SHAPE_BOX,0,0,0,0,true,PHOS_OCC_GLASS,(float)d[4],(float)d[5],(float)d[6],(float)d[7]); } g_phos.api.from_int(r,&out); if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_addg_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u; int64_t out=-1; if(i&&a){ out=api_add_occ_ex((PhosWorld2D*)i,*(const double*)a[0],*(const double*)a[1],*(const double*)a[2],*(const double*)a[3],PHOS_SHAPE_BOX,0,0,0,0,true,PHOS_OCC_GLASS,(float)*(const double*)a[4],(float)*(const double*)a[5],(float)*(const double*)a[6],(float)*(const double*)a[7]); } *(int64_t*)r=out; }

static void m_cap_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)a;(void)n; PhosWorld2D *w=(PhosWorld2D*)i; GdString s={0}; g_phos.api.str_new_utf8(&s,(w&&w->gpu&&w->gpu->initialized)?w->gpu->summary:"PENDING"); g_phos.api.from_string(r,&s); g_phos.api.dtor_str(&s); if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_cap_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)a; PhosWorld2D *w=(PhosWorld2D*)i; g_phos.api.str_new_utf8(r,(w&&w->gpu&&w->gpu->initialized)?w->gpu->summary:"PENDING"); }
static void m_mode_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ int64_t m=0; g_phos.api.to_int(&m,(GDExtensionVariantPtr)a[0]); if(m==2) w->mode=2; else phos_build_dungeon(w,(uint32_t)(m==1)); } if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_mode_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]){ int64_t m=*(const int64_t*)a[0]; if(m==2) w->mode=2; else phos_build_dungeon(w,(uint32_t)(m==1)); } }
static void m_dbg_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ int64_t f=0; g_phos.api.to_int(&f,(GDExtensionVariantPtr)a[0]); w->dbg_flags=(uint32_t)f; w->cursor_gen++; } if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_dbg_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]) { w->dbg_flags=(uint32_t)(*(const int64_t*)a[0]); w->cursor_gen++; } }
static void m_pause_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==1){ uint8_t p=0; g_phos.api.to_bool(&p,(GDExtensionVariantPtr)a[0]); w->paused=(p!=0); } if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_pause_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]) w->paused=(*(const uint8_t*)a[0]!=0); }
static void m_cur_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==2){ double x=0,y=0; g_phos.api.to_float(&x,(GDExtensionVariantPtr)a[0]); g_phos.api.to_float(&y,(GDExtensionVariantPtr)a[1]); if(x!=w->cursor_wx||y!=w->cursor_wy){ w->cursor_wx=x; w->cursor_wy=y; w->cursor_gen++; } } if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_cur_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]&&a[1]){ double x=*(const double*)a[0],y=*(const double*)a[1]; if(x!=w->cursor_wx||y!=w->cursor_wy){ w->cursor_wx=x; w->cursor_wy=y; w->cursor_gen++; } } }
static void m_cam_c(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstVariantPtr *a, GDExtensionInt n, GDExtensionVariantPtr r, GDExtensionCallError *e){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&n==3){ double x=0,y=0,z=1; g_phos.api.to_float(&x,(GDExtensionVariantPtr)a[0]); g_phos.api.to_float(&y,(GDExtensionVariantPtr)a[1]); g_phos.api.to_float(&z,(GDExtensionVariantPtr)a[2]); if(z<0.25)z=0.25; if(z>4.0)z=4.0; if(x!=w->cam_x||y!=w->cam_y||z!=w->zoom){ w->cam_x=x; w->cam_y=y; w->zoom=z; w->scene_gen++; } } if(e) e->error=GDEXTENSION_CALL_OK; }
static void m_cam_p(void *u, GDExtensionClassInstancePtr i, const GDExtensionConstTypePtr *a, GDExtensionTypePtr r){ (void)u;(void)r; PhosWorld2D *w=(PhosWorld2D*)i; if(w&&a&&a[0]&&a[1]&&a[2]){ double x=*(const double*)a[0],y=*(const double*)a[1],z=*(const double*)a[2]; if(z<0.25)z=0.25; if(z>4.0)z=4.0; if(x!=w->cam_x||y!=w->cam_y||z!=w->zoom){ w->cam_x=x; w->cam_y=y; w->zoom=z; w->scene_gen++; } } }

static void reg_ret(const GdStringName *cls, const char *name, GDExtensionVariantType rt, const char *rc_s, GDExtensionClassMethodCall cf, GDExtensionClassMethodPtrCall pf) {
    GdStringName mn = phos_sn(name), rc = phos_sn(rc_s ? rc_s : ""), em = phos_sn("");
    GdString hs = {0}; g_phos.api.str_new_utf8(&hs, "");
    GDExtensionPropertyInfo ri = { .type = rt, .name = &em, .class_name = &rc, .hint = 0, .hint_string = &hs, .usage = 6 };
    GDExtensionClassMethodInfo mi = { .name = &mn, .call_func = cf, .ptrcall_func = pf, .method_flags = GDEXTENSION_METHOD_FLAG_NORMAL, .has_return_value = 1, .return_value_info = &ri };
    g_phos.api.reg_method(g_phos.api.library, cls, &mi);
    g_phos.api.dtor_str(&hs); phos_sn_free(&em); phos_sn_free(&rc); phos_sn_free(&mn);
}
static void reg_args(const GdStringName *cls, const char *name, uint32_t cnt, const GDExtensionVariantType *ts, GDExtensionClassMethodCall cf, GDExtensionClassMethodPtrCall pf) {
    GdStringName mn = phos_sn(name), an[4], em = phos_sn("");
    GdString hs = {0}; g_phos.api.str_new_utf8(&hs, "");
    GDExtensionPropertyInfo ai[4]; GDExtensionClassMethodArgumentMetadata md[4] = {0};
    for (uint32_t k = 0; k < cnt; ++k) {
        char buf[8]; snprintf(buf, sizeof(buf), "a%u", k); an[k] = phos_sn(buf);
        ai[k] = (GDExtensionPropertyInfo){ .type = ts[k], .name = &an[k], .class_name = &em, .hint = 0, .hint_string = &hs, .usage = 6 };
    }
    GDExtensionClassMethodInfo mi = { .name = &mn, .call_func = cf, .ptrcall_func = pf, .method_flags = GDEXTENSION_METHOD_FLAG_NORMAL, .argument_count = cnt, .arguments_info = ai, .arguments_metadata = md };
    g_phos.api.reg_method(g_phos.api.library, cls, &mi);
    for (uint32_t k = 0; k < cnt; ++k) phos_sn_free(&an[k]);
    g_phos.api.dtor_str(&hs); phos_sn_free(&em); phos_sn_free(&mn);
}

static void reg_fn(const GdStringName *cls, const char *name, int has_ret, GDExtensionVariantType rt, uint32_t cnt, const GDExtensionVariantType *ts, GDExtensionClassMethodCall cf, GDExtensionClassMethodPtrCall pf) {
    GdStringName mn = phos_sn(name), an[12], em = phos_sn("");
    GdString hs = {0}; g_phos.api.str_new_utf8(&hs, "");
    GDExtensionPropertyInfo ai[12]; GDExtensionClassMethodArgumentMetadata md[12] = {0};
    for (uint32_t k = 0; k < cnt; ++k) {
        char buf[8]; snprintf(buf, sizeof(buf), "a%u", k); an[k] = phos_sn(buf);
        ai[k] = (GDExtensionPropertyInfo){ .type = ts[k], .name = &an[k], .class_name = &em, .hint = 0, .hint_string = &hs, .usage = 6 };
    }
    GDExtensionPropertyInfo ri = { .type = rt, .name = &em, .class_name = &em, .hint = 0, .hint_string = &hs, .usage = 6 };
    GDExtensionClassMethodInfo mi = { .name = &mn, .call_func = cf, .ptrcall_func = pf, .method_flags = GDEXTENSION_METHOD_FLAG_NORMAL,
        .has_return_value = (GDExtensionBool)has_ret, .return_value_info = has_ret ? &ri : NULL,
        .argument_count = cnt, .arguments_info = cnt ? ai : NULL, .arguments_metadata = cnt ? md : NULL };
    g_phos.api.reg_method(g_phos.api.library, cls, &mi);
    for (uint32_t k = 0; k < cnt; ++k) phos_sn_free(&an[k]);
    g_phos.api.dtor_str(&hs); phos_sn_free(&em); phos_sn_free(&mn);
}
static void reg_grp(const GdStringName *cls, const char *grp) {
    GdString gn = {0}, pf = {0}; g_phos.api.str_new_utf8(&gn, grp); g_phos.api.str_new_utf8(&pf, "");
    g_phos.api.reg_prop_group(g_phos.api.library, cls, &gn, &pf);
    g_phos.api.dtor_str(&pf); g_phos.api.dtor_str(&gn);
}
static void reg_prop(const GdStringName *cls, const char *name, GDExtensionVariantType t, uint32_t hint, const char *hstr,
                     GDExtensionClassMethodCall gc, GDExtensionClassMethodPtrCall gp,
                     GDExtensionClassMethodCall sc, GDExtensionClassMethodPtrCall sp) {
    char gn[64], sn[64];
    snprintf(gn, sizeof(gn), "get_%s", name); snprintf(sn, sizeof(sn), "set_%s", name);
    reg_fn(cls, gn, 1, t, 0, NULL, gc, gp);
    GDExtensionVariantType ta[1] = { t };
    reg_fn(cls, sn, 0, GDEXTENSION_VARIANT_TYPE_NIL, 1, ta, sc, sp);
    GdStringName pn = phos_sn(name), em = phos_sn(""), gs = phos_sn(gn), ss = phos_sn(sn);
    GdString hs = {0}; g_phos.api.str_new_utf8(&hs, hstr ? hstr : "");
    GDExtensionPropertyInfo pi = { .type = t, .name = &pn, .class_name = &em, .hint = hint, .hint_string = &hs, .usage = 6 };
    g_phos.api.reg_prop(g_phos.api.library, cls, &pi, &ss, &gs);
    g_phos.api.dtor_str(&hs); phos_sn_free(&ss); phos_sn_free(&gs); phos_sn_free(&em); phos_sn_free(&pn);
}
static void reg_ic(const GdStringName *cls, const char *cname, int64_t val) {
    GdStringName en = phos_sn(""), cn = phos_sn(cname);
    g_phos.api.reg_iconst(g_phos.api.library, cls, &en, &cn, val, 0);
    phos_sn_free(&cn); phos_sn_free(&en);
}

static void phos_initialize(void *ud, GDExtensionInitializationLevel level) {
    (void)ud; if (level != GDEXTENSION_INITIALIZATION_SCENE) return;
    phos_arena_init(&g_phos.perm_arena, PHOS_MIB(64), PHOS_KIB(64));
    phos_arena_init(&g_phos.level_arena, PHOS_MIB(64), PHOS_KIB(64));
    phos_arena_init(&g_phos.frame_arena, PHOS_MIB(32), PHOS_KIB(64));

    PhosGdApi *a = &g_phos.api;
    a->from_object = a->variant_from_type(GDEXTENSION_VARIANT_TYPE_OBJECT);
    a->from_bool   = a->variant_from_type(GDEXTENSION_VARIANT_TYPE_BOOL);
    a->from_int    = a->variant_from_type(GDEXTENSION_VARIANT_TYPE_INT);
    a->from_float  = a->variant_from_type(GDEXTENSION_VARIANT_TYPE_FLOAT);
    a->from_string = a->variant_from_type(GDEXTENSION_VARIANT_TYPE_STRING);
    a->from_color  = a->variant_from_type(GDEXTENSION_VARIANT_TYPE_COLOR);
    a->to_int      = a->variant_to_type(GDEXTENSION_VARIANT_TYPE_INT);
    a->to_bool     = a->variant_to_type(GDEXTENSION_VARIANT_TYPE_BOOL);
    a->to_float    = a->variant_to_type(GDEXTENSION_VARIANT_TYPE_FLOAT);
    a->to_color    = a->variant_to_type(GDEXTENSION_VARIANT_TYPE_COLOR);
    a->ctor_array  = a->var_ctor(GDEXTENSION_VARIANT_TYPE_ARRAY, 0);
    a->ctor_pba    = a->var_ctor(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY, 0);
    a->ctor_pca    = a->var_ctor(GDEXTENSION_VARIANT_TYPE_PACKED_COLOR_ARRAY, 0);
    a->ctor_rid    = a->var_ctor(GDEXTENSION_VARIANT_TYPE_RID, 0);
    a->ctor_str    = a->var_ctor(GDEXTENSION_VARIANT_TYPE_STRING, 0);
    a->dtor_sn     = a->var_dtor(GDEXTENSION_VARIANT_TYPE_STRING_NAME);
    a->dtor_str    = a->var_dtor(GDEXTENSION_VARIANT_TYPE_STRING);
    a->dtor_callable = a->var_dtor(GDEXTENSION_VARIANT_TYPE_CALLABLE);
    a->dtor_array  = a->var_dtor(GDEXTENSION_VARIANT_TYPE_ARRAY);
    a->dtor_pba    = a->var_dtor(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
    a->dtor_pca    = a->var_dtor(GDEXTENSION_VARIANT_TYPE_PACKED_COLOR_ARRAY);

    GdStringName sr = phos_sn("resize"), sp = phos_sn("push_back");
    a->fn_pba_resize      = a->var_builtin_method(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY,  &sr, PHOS_BHASH_PackedByteArray_resize);
    a->fn_pca_resize      = a->var_builtin_method(GDEXTENSION_VARIANT_TYPE_PACKED_COLOR_ARRAY, &sr, PHOS_BHASH_PackedColorArray_resize);
    a->fn_array_push_back = a->var_builtin_method(GDEXTENSION_VARIANT_TYPE_ARRAY,              &sp, PHOS_BHASH_Array_push_back);
    phos_sn_free(&sp); phos_sn_free(&sr);

    a->mb_rs_get_rd           = phos_bind("RenderingServer", "get_rendering_device", PHOS_HASH_RenderingServer_get_rendering_device);
    a->mb_rs_call_on_rt       = phos_bind("RenderingServer", "call_on_render_thread", PHOS_HASH_RenderingServer_call_on_render_thread);
    a->mb_rd_is_fmt_supported = phos_bind("RenderingDevice", "texture_is_format_supported_for_usage", PHOS_HASH_RenderingDevice_texture_is_format_supported_for_usage);
    a->mb_rd_tex_create       = phos_bind("RenderingDevice", "texture_create", PHOS_HASH_RenderingDevice_texture_create);
    a->mb_rd_ssbo_create      = phos_bind("RenderingDevice", "storage_buffer_create", PHOS_HASH_RenderingDevice_storage_buffer_create);
    a->mb_rd_buf_update       = phos_bind("RenderingDevice", "buffer_update", PHOS_HASH_RenderingDevice_buffer_update);
    a->mb_rd_shader_from_spirv= phos_bind("RenderingDevice", "shader_create_from_spirv", PHOS_HASH_RenderingDevice_shader_create_from_spirv);
    a->mb_rd_cpipe_create     = phos_bind("RenderingDevice", "compute_pipeline_create", PHOS_HASH_RenderingDevice_compute_pipeline_create);
    a->mb_rd_rpipe_create     = phos_bind("RenderingDevice", "render_pipeline_create", PHOS_HASH_RenderingDevice_render_pipeline_create);
    a->mb_rd_fbfmt_create     = phos_bind("RenderingDevice", "framebuffer_format_create", PHOS_HASH_RenderingDevice_framebuffer_format_create);
    a->mb_rd_fb_create        = phos_bind("RenderingDevice", "framebuffer_create", PHOS_HASH_RenderingDevice_framebuffer_create);
    a->mb_rd_sampler_create   = phos_bind("RenderingDevice", "sampler_create", PHOS_HASH_RenderingDevice_sampler_create);
    a->mb_rd_uset_create      = phos_bind("RenderingDevice", "uniform_set_create", PHOS_HASH_RenderingDevice_uniform_set_create);
    a->mb_rd_cl_begin         = phos_bind("RenderingDevice", "compute_list_begin", PHOS_HASH_RenderingDevice_compute_list_begin);
    a->mb_rd_cl_bind_pipe     = phos_bind("RenderingDevice", "compute_list_bind_compute_pipeline", PHOS_HASH_RenderingDevice_compute_list_bind_compute_pipeline);
    a->mb_rd_cl_bind_uset     = phos_bind("RenderingDevice", "compute_list_bind_uniform_set", PHOS_HASH_RenderingDevice_compute_list_bind_uniform_set);
    a->mb_rd_cl_push          = phos_bind("RenderingDevice", "compute_list_set_push_constant", PHOS_HASH_RenderingDevice_compute_list_set_push_constant);
    a->mb_rd_cl_dispatch      = phos_bind("RenderingDevice", "compute_list_dispatch", PHOS_HASH_RenderingDevice_compute_list_dispatch);
    a->mb_rd_cl_end           = phos_bind("RenderingDevice", "compute_list_end", PHOS_HASH_RenderingDevice_compute_list_end);
    a->mb_rd_dl_begin         = phos_bind("RenderingDevice", "draw_list_begin", PHOS_HASH_RenderingDevice_draw_list_begin);
    a->mb_rd_dl_bind_pipe     = phos_bind("RenderingDevice", "draw_list_bind_render_pipeline", PHOS_HASH_RenderingDevice_draw_list_bind_render_pipeline);
    a->mb_rd_dl_bind_uset     = phos_bind("RenderingDevice", "draw_list_bind_uniform_set", PHOS_HASH_RenderingDevice_draw_list_bind_uniform_set);
    a->mb_rd_dl_push          = phos_bind("RenderingDevice", "draw_list_set_push_constant", PHOS_HASH_RenderingDevice_draw_list_set_push_constant);
    a->mb_rd_dl_draw          = phos_bind("RenderingDevice", "draw_list_draw", PHOS_HASH_RenderingDevice_draw_list_draw);
    a->mb_rd_dl_end           = phos_bind("RenderingDevice", "draw_list_end", PHOS_HASH_RenderingDevice_draw_list_end);
    a->mb_rd_free_rid         = phos_bind("RenderingDevice", "free_rid", PHOS_HASH_RenderingDevice_free_rid);
    a->mb_rd_cap_ts           = phos_bind("RenderingDevice", "capture_timestamp", PHOS_HASH_RenderingDevice_capture_timestamp);
    a->mb_rd_ts_cnt           = phos_bind("RenderingDevice", "get_captured_timestamps_count", PHOS_HASH_RenderingDevice_get_captured_timestamps_count);
    a->mb_rd_ts_frame         = phos_bind("RenderingDevice", "get_captured_timestamps_frame", PHOS_HASH_RenderingDevice_get_captured_timestamps_frame);
    a->mb_rd_ts_name          = phos_bind("RenderingDevice", "get_captured_timestamp_name", PHOS_HASH_RenderingDevice_get_captured_timestamp_name);
    a->mb_rd_ts_gpu           = phos_bind("RenderingDevice", "get_captured_timestamp_gpu_time", PHOS_HASH_RenderingDevice_get_captured_timestamp_gpu_time);
    a->mb_rs_drv_name         = phos_bind("RenderingServer", "get_current_rendering_driver_name", PHOS_HASH_RenderingServer_get_current_rendering_driver_name);
    a->mb_rs_api_ver          = phos_bind("RenderingServer", "get_video_adapter_api_version", PHOS_HASH_RenderingServer_get_video_adapter_api_version);
    a->mb_rs_dev_type         = phos_bind("RenderingServer", "get_video_adapter_type", PHOS_HASH_RenderingServer_get_video_adapter_type);
    a->mb_rd_dev_name         = phos_bind("RenderingDevice", "get_device_name", PHOS_HASH_RenderingDevice_get_device_name);
    a->mb_rd_limit_get        = phos_bind("RenderingDevice", "limit_get", PHOS_HASH_RenderingDevice_limit_get);
    a->mb_fmt_set_format      = phos_bind("RDTextureFormat", "set_format", PHOS_HASH_RDTextureFormat_set_format);
    a->mb_fmt_set_width       = phos_bind("RDTextureFormat", "set_width", PHOS_HASH_RDTextureFormat_set_width);
    a->mb_fmt_set_height      = phos_bind("RDTextureFormat", "set_height", PHOS_HASH_RDTextureFormat_set_height);
    a->mb_fmt_set_type        = phos_bind("RDTextureFormat", "set_texture_type", PHOS_HASH_RDTextureFormat_set_texture_type);
    a->mb_fmt_set_usage       = phos_bind("RDTextureFormat", "set_usage_bits", PHOS_HASH_RDTextureFormat_set_usage_bits);
    a->mb_att_set_format      = phos_bind("RDAttachmentFormat", "set_format", PHOS_HASH_RDAttachmentFormat_set_format);
    a->mb_att_set_usage       = phos_bind("RDAttachmentFormat", "set_usage_flags", PHOS_HASH_RDAttachmentFormat_set_usage_flags);
    a->mb_rast_set_cull       = phos_bind("RDPipelineRasterizationState", "set_cull_mode", PHOS_HASH_RDPipelineRasterizationState_set_cull_mode);
    a->mb_cbs_set_atts        = phos_bind("RDPipelineColorBlendState", "set_attachments", PHOS_HASH_RDPipelineColorBlendState_set_attachments);
    a->mb_cba_en              = phos_bind("RDPipelineColorBlendStateAttachment", "set_enable_blend", PHOS_HASH_RDPipelineColorBlendStateAttachment_set_enable_blend);
    a->mb_cba_sc              = phos_bind("RDPipelineColorBlendStateAttachment", "set_src_color_blend_factor", PHOS_HASH_RDPipelineColorBlendStateAttachment_set_src_color_blend_factor);
    a->mb_cba_dc              = phos_bind("RDPipelineColorBlendStateAttachment", "set_dst_color_blend_factor", PHOS_HASH_RDPipelineColorBlendStateAttachment_set_dst_color_blend_factor);
    a->mb_cba_cop             = phos_bind("RDPipelineColorBlendStateAttachment", "set_color_blend_op", PHOS_HASH_RDPipelineColorBlendStateAttachment_set_color_blend_op);
    a->mb_cba_sa              = phos_bind("RDPipelineColorBlendStateAttachment", "set_src_alpha_blend_factor", PHOS_HASH_RDPipelineColorBlendStateAttachment_set_src_alpha_blend_factor);
    a->mb_cba_da              = phos_bind("RDPipelineColorBlendStateAttachment", "set_dst_alpha_blend_factor", PHOS_HASH_RDPipelineColorBlendStateAttachment_set_dst_alpha_blend_factor);
    a->mb_cba_aop             = phos_bind("RDPipelineColorBlendStateAttachment", "set_alpha_blend_op", PHOS_HASH_RDPipelineColorBlendStateAttachment_set_alpha_blend_op);
    a->mb_samp_mag            = phos_bind("RDSamplerState", "set_mag_filter", PHOS_HASH_RDSamplerState_set_mag_filter);
    a->mb_samp_min            = phos_bind("RDSamplerState", "set_min_filter", PHOS_HASH_RDSamplerState_set_min_filter);
    a->mb_samp_ru             = phos_bind("RDSamplerState", "set_repeat_u", PHOS_HASH_RDSamplerState_set_repeat_u);
    a->mb_samp_rv             = phos_bind("RDSamplerState", "set_repeat_v", PHOS_HASH_RDSamplerState_set_repeat_v);
    a->mb_spirv_set_bc        = phos_bind("RDShaderSPIRV", "set_stage_bytecode", PHOS_HASH_RDShaderSPIRV_set_stage_bytecode);
    a->mb_uni_set_type        = phos_bind("RDUniform", "set_uniform_type", PHOS_HASH_RDUniform_set_uniform_type);
    a->mb_uni_set_binding     = phos_bind("RDUniform", "set_binding", PHOS_HASH_RDUniform_set_binding);
    a->mb_uni_add_id          = phos_bind("RDUniform", "add_id", PHOS_HASH_RDUniform_add_id);
    a->mb_tex2drd_set_rid     = phos_bind("Texture2DRD", "set_texture_rd_rid", PHOS_HASH_Texture2DRD_set_texture_rd_rid);
    a->mb_node_set_process    = phos_bind("Node", "set_process", PHOS_HASH_Node_set_process);
    a->mb_ref_unref           = phos_bind("RefCounted", "unreference", PHOS_HASH_RefCounted_unreference);

    GdStringName cw = phos_sn("PhosWorld2D"), cp = phos_sn("Node2D");
    GDExtensionClassCreationInfo6 ci = { .is_exposed = 1, .notification_func = phos_world_notification, .create_instance_func = phos_world_create, .free_instance_func = phos_world_free };
    a->reg_class6(a->library, &cw, &cp, &ci);
    reg_ret(&cw, "get_sdf_view_texture",   GDEXTENSION_VARIANT_TYPE_OBJECT, "Texture2DRD", m_tvw_c,  m_tvw_p);
    reg_ret(&cw, "get_sdf_static_texture", GDEXTENSION_VARIANT_TYPE_OBJECT, "Texture2DRD", m_tsta_c, m_tsta_p);
    reg_ret(&cw, "get_sdf_dyn_texture",    GDEXTENSION_VARIANT_TYPE_OBJECT, "Texture2DRD", m_tdyn_c, m_tdyn_p);
    reg_ret(&cw, "get_sdf_glass_texture",  GDEXTENSION_VARIANT_TYPE_OBJECT, "Texture2DRD", m_tsgl_c, m_tsgl_p);
    reg_ret(&cw, "get_glass_texture",      GDEXTENSION_VARIANT_TYPE_OBJECT, "Texture2DRD", m_tgls_c, m_tgls_p);
    reg_ret(&cw, "get_gi_texture",         GDEXTENSION_VARIANT_TYPE_OBJECT, "Texture2DRD", m_tgi_c,  m_tgi_p);
    reg_ret(&cw, "get_emit_texture",       GDEXTENSION_VARIANT_TYPE_OBJECT, "Texture2DRD", m_temt_c, m_temt_p);
    reg_ret(&cw, "get_direct_texture",     GDEXTENSION_VARIANT_TYPE_OBJECT, "Texture2DRD", m_tdir_c, m_tdir_p);
    reg_ret(&cw, "is_gpu_ready",           GDEXTENSION_VARIANT_TYPE_BOOL,   NULL,          m_rdy_c,  m_rdy_p);
    reg_ret(&cw, "get_caps_summary",       GDEXTENSION_VARIANT_TYPE_STRING, NULL,          m_cap_c,  m_cap_p);
    reg_ret(&cw, "get_gpu_prof_str",       GDEXTENSION_VARIANT_TYPE_STRING, NULL,          m_prof_c, m_prof_p);
    reg_ret(&cw, "get_cpu_pack_ms",        GDEXTENSION_VARIANT_TYPE_FLOAT,  NULL,          m_cpu_c,  m_cpu_p);
    reg_ret(&cw, "get_s0",                 GDEXTENSION_VARIANT_TYPE_FLOAT,  NULL,          m_s0_c,   m_s0_p);
    reg_ret(&cw, "get_cam_subtex_x",       GDEXTENSION_VARIANT_TYPE_FLOAT,  NULL,          m_sx_c,   m_sx_p);
    reg_ret(&cw, "get_cam_subtex_y",       GDEXTENSION_VARIANT_TYPE_FLOAT,  NULL,          m_sy_c,   m_sy_p);
    reg_ret(&cw, "get_cam_origin_x",       GDEXTENSION_VARIANT_TYPE_FLOAT,  NULL,          m_ox_c,   m_ox_p);
    reg_ret(&cw, "get_cam_origin_y",       GDEXTENSION_VARIANT_TYPE_FLOAT,  NULL,          m_oy_c,   m_oy_p);
    reg_ret(&cw, "get_mode",               GDEXTENSION_VARIANT_TYPE_INT,    NULL,          m_gmod_c, m_gmod_p);
    reg_ret(&cw, "get_hero_count",         GDEXTENSION_VARIANT_TYPE_INT,    NULL,          m_hcnt_c, m_hcnt_p);
    reg_ret(&cw, "get_spark_count",        GDEXTENSION_VARIANT_TYPE_INT,    NULL,          m_scnt_c, m_scnt_p);
    reg_ret(&cw, "get_occluder_count",     GDEXTENSION_VARIANT_TYPE_INT,    NULL,          m_ocnt_c, m_ocnt_p);
    reg_ret(&cw, "get_rc_skipped",         GDEXTENSION_VARIANT_TYPE_INT,    NULL,          m_rsk_c,  m_rsk_p);
    reg_ret(&cw, "get_polar_skipped",      GDEXTENSION_VARIANT_TYPE_INT,    NULL,          m_psk_c,  m_psk_p);
    GDExtensionVariantType t_i[1] = { GDEXTENSION_VARIANT_TYPE_INT };
    GDExtensionVariantType t_ff[2] = { GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT };
    GDExtensionVariantType t_fff[3] = { GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT };
    reg_args(&cw, "set_mode",         1, t_i,   m_mode_c,  m_mode_p);
    reg_args(&cw, "set_dbg_flags",    1, t_i,   m_dbg_c,   m_dbg_p);
    reg_args(&cw, "set_cursor_world", 2, t_ff,  m_cur_c,   m_cur_p);
    reg_args(&cw, "set_camera",       3, t_fff, m_cam_c,   m_cam_p);

    reg_ret(&cw, "get_device_info",        GDEXTENSION_VARIANT_TYPE_STRING, NULL, m_dinfo_c, m_dinfo_p);
    reg_ret(&cw, "get_device_tier",        GDEXTENSION_VARIANT_TYPE_STRING, NULL, m_dtier_c, m_dtier_p);
    reg_ret(&cw, "get_max_shared_mem_kb",  GDEXTENSION_VARIANT_TYPE_INT,    NULL, m_slmkb_c, m_slmkb_p);

    reg_fn(&cw, "clear_scene", 0, GDEXTENSION_VARIANT_TYPE_NIL, 0, NULL, m_clr_c, m_clr_p);
    reg_fn(&cw, "rebuild_demo", 0, GDEXTENSION_VARIANT_TYPE_NIL, 1, t_i, m_rdemo_c, m_rdemo_p);
    const GDExtensionVariantType t_h10[10] = {
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT,
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT,
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_INT
    };
    const GDExtensionVariantType t_h11[11] = {
        GDEXTENSION_VARIANT_TYPE_INT,
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT,
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT,
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_INT
    };
    const GDExtensionVariantType t_s9[9] = {
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT,
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT,
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_INT
    };
    const GDExtensionVariantType t_o10[10] = {
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT,
        GDEXTENSION_VARIANT_TYPE_INT,
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT,
        GDEXTENSION_VARIANT_TYPE_BOOL
    };
    const GDExtensionVariantType t_g8[8] = {
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT,
        GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT
    };
    reg_fn(&cw, "add_hero_light", 1, GDEXTENSION_VARIANT_TYPE_INT, 10, t_h10, m_addh_c, m_addh_p);
    reg_fn(&cw, "set_hero_light", 0, GDEXTENSION_VARIANT_TYPE_NIL, 11, t_h11, m_seth_c, m_seth_p);
    reg_fn(&cw, "add_spark",      1, GDEXTENSION_VARIANT_TYPE_INT,  9, t_s9,  m_adds_c, m_adds_p);
    reg_fn(&cw, "add_occluder",   1, GDEXTENSION_VARIANT_TYPE_INT, 10, t_o10, m_addo_c, m_addo_p);
    reg_fn(&cw, "add_glass_box",  1, GDEXTENSION_VARIANT_TYPE_INT,  8, t_g8,  m_addg_c, m_addg_p);

    reg_grp(&cw, "Pipeline");
    reg_prop(&cw, "view_mode",            GDEXTENSION_VARIANT_TYPE_INT,  2u, "Final,Sparks 2000,SDF Debug,Direct Only,SDF Static,SDF Dynamic,SDF Glass,Glass Tint,GI Only,Emit Only", g_vmod_c, g_vmod_p, s_vmod_c, s_vmod_p);
    reg_prop(&cw, "paused",               GDEXTENSION_VARIANT_TYPE_BOOL, 0u, "", g_pau_c, g_pau_p, m_pause_c, m_pause_p);
    reg_prop(&cw, "gi_enabled",           GDEXTENSION_VARIANT_TYPE_BOOL, 0u, "", g_gien_c, g_gien_p, s_gien_c, s_gien_p);
    reg_prop(&cw, "polar_enabled",        GDEXTENSION_VARIANT_TYPE_BOOL, 0u, "", g_polen_c, g_polen_p, s_polen_c, s_polen_p);
    reg_prop(&cw, "direct_enabled",       GDEXTENSION_VARIANT_TYPE_BOOL, 0u, "", g_diren_c, g_diren_p, s_diren_c, s_diren_p);
    reg_prop(&cw, "gi_interleave",        GDEXTENSION_VARIANT_TYPE_BOOL, 0u, "", g_gii_il_c, g_gii_il_p, s_gii_il_c, s_gii_il_p);
    reg_prop(&cw, "auto_device_profile",  GDEXTENSION_VARIANT_TYPE_BOOL, 0u, "", g_aprf_c, g_aprf_p, s_aprf_c, s_aprf_p);
    reg_prop(&cw, "cursor_follows_mouse", GDEXTENSION_VARIANT_TYPE_BOOL, 0u, "", g_cfm_c, g_cfm_p, s_cfm_c, s_cfm_p);

    reg_grp(&cw, "Visuals");
    reg_prop(&cw, "tonemap_mode",         GDEXTENSION_VARIANT_TYPE_INT,   2u, "ACES Filmic,AgX Soft,Reinhard,Linear Raw", g_tmm_c, g_tmm_p, s_tmm_c, s_tmm_p);
    reg_prop(&cw, "exposure",             GDEXTENSION_VARIANT_TYPE_FLOAT, 1u, "0.1,4.0,0.05",  g_exp_c, g_exp_p, s_exp_c, s_exp_p);
    reg_prop(&cw, "gi_intensity",         GDEXTENSION_VARIANT_TYPE_FLOAT, 1u, "0.0,2.0,0.02",  g_gii_c, g_gii_p, s_gii_c, s_gii_p);
    reg_prop(&cw, "emit_intensity",       GDEXTENSION_VARIANT_TYPE_FLOAT, 1u, "0.0,2.0,0.02",  g_emi_c, g_emi_p, s_emi_c, s_emi_p);
    reg_prop(&cw, "ao_strength",          GDEXTENSION_VARIANT_TYPE_FLOAT, 1u, "0.0,1.0,0.02",  g_aos_c, g_aos_p, s_aos_c, s_aos_p);
    reg_prop(&cw, "subsurf_strength",     GDEXTENSION_VARIANT_TYPE_FLOAT, 1u, "0.0,2.5,0.05",  g_sss_c, g_sss_p, s_sss_c, s_sss_p);
    reg_prop(&cw, "glass_tint_boost",     GDEXTENSION_VARIANT_TYPE_FLOAT, 1u, "0.5,3.0,0.05",  g_glb_c, g_glb_p, s_glb_c, s_glb_p);
    reg_prop(&cw, "dither_strength",      GDEXTENSION_VARIANT_TYPE_FLOAT, 1u, "0.0,2.0,0.1",   g_dit_c, g_dit_p, s_dit_c, s_dit_p);
    reg_prop(&cw, "tile_size",            GDEXTENSION_VARIANT_TYPE_FLOAT, 1u, "4.0,64.0,1.0",  g_tsz_c, g_tsz_p, s_tsz_c, s_tsz_p);
    reg_prop(&cw, "vignette",             GDEXTENSION_VARIANT_TYPE_FLOAT, 1u, "0.0,1.0,0.02",  g_vig_c, g_vig_p, s_vig_c, s_vig_p);
    reg_prop(&cw, "wall_ambient",         GDEXTENSION_VARIANT_TYPE_COLOR, 0u, "", g_wamb_c, g_wamb_p, s_wamb_c, s_wamb_p);
    reg_prop(&cw, "floor_color_a",        GDEXTENSION_VARIANT_TYPE_COLOR, 0u, "", g_flra_c, g_flra_p, s_flra_c, s_flra_p);
    reg_prop(&cw, "floor_color_b",        GDEXTENSION_VARIANT_TYPE_COLOR, 0u, "", g_flrb_c, g_flrb_p, s_flrb_c, s_flrb_p);

    reg_grp(&cw, "Camera");
    reg_prop(&cw, "zoom_value",           GDEXTENSION_VARIANT_TYPE_FLOAT, 1u, "0.25,4.0,0.05", g_zoom_c, g_zoom_p, s_zoom_c, s_zoom_p);

    reg_ic(&cw, "SHAPE_CIRCLE",     PHOS_SHAPE_CIRCLE);
    reg_ic(&cw, "SHAPE_BOX",        PHOS_SHAPE_BOX);
    reg_ic(&cw, "SHAPE_CAPSULE",    PHOS_SHAPE_CAPSULE);
    reg_ic(&cw, "ANIM_NONE",        PHOS_ANIM_NONE);
    reg_ic(&cw, "ANIM_FLICKER",     PHOS_ANIM_FLICKER);
    reg_ic(&cw, "ANIM_PULSE",       PHOS_ANIM_PULSE);
    reg_ic(&cw, "ANIM_NEON",        PHOS_ANIM_NEON);
    reg_ic(&cw, "ANIM_SWEEP",       PHOS_ANIM_SWEEP);
    reg_ic(&cw, "TONEMAP_ACES",     0);
    reg_ic(&cw, "TONEMAP_AGX",      1);
    reg_ic(&cw, "TONEMAP_REINHARD", 2);
    reg_ic(&cw, "TONEMAP_LINEAR",   3);
    reg_ic(&cw, "MAX_HERO_LIGHTS",  PHOS_MAX_HERO);
    reg_ic(&cw, "MAX_SPARKS",       PHOS_MAX_LIGHTS);
    reg_ic(&cw, "MAX_OCCLUDERS",    PHOS_MAX_OCCLUDERS);
    phos_sn_free(&cp); phos_sn_free(&cw);
}

static void phos_deinitialize(void *ud, GDExtensionInitializationLevel level) {
    (void)ud; if (level != GDEXTENSION_INITIALIZATION_SCENE) return;
    GdStringName cw = phos_sn("PhosWorld2D");
    g_phos.api.unreg_class(g_phos.api.library, &cw); phos_sn_free(&cw);
    phos_arena_destroy(&g_phos.frame_arena); phos_arena_destroy(&g_phos.level_arena); phos_arena_destroy(&g_phos.perm_arena);
}

#define LOAD_PROC(f, s, T) g_phos.api.f = (T)get_proc(s); if (!g_phos.api.f) return 0
PHOS_EXPORT GDExtensionBool phos_gdextension_init(GDExtensionInterfaceGetProcAddress get_proc, GDExtensionClassLibraryPtr library, GDExtensionInitialization *r_init) {
    g_phos = (PhosPluginState){0}; g_phos.api.library = library;
    LOAD_PROC(variant_from_type, "get_variant_from_type_constructor",       GDExtensionInterfaceGetVariantFromTypeConstructor);
    LOAD_PROC(variant_to_type,   "get_variant_to_type_constructor",         GDExtensionInterfaceGetVariantToTypeConstructor);
    LOAD_PROC(var_ctor,          "variant_get_ptr_constructor",             GDExtensionInterfaceVariantGetPtrConstructor);
    LOAD_PROC(var_dtor,          "variant_get_ptr_destructor",              GDExtensionInterfaceVariantGetPtrDestructor);
    LOAD_PROC(var_builtin_method,"variant_get_ptr_builtin_method",          GDExtensionInterfaceVariantGetPtrBuiltinMethod);
    LOAD_PROC(var_destroy,       "variant_destroy",                         GDExtensionInterfaceVariantDestroy);
    LOAD_PROC(sn_new_utf8,       "string_name_new_with_utf8_chars",         GDExtensionInterfaceStringNameNewWithUtf8Chars);
    LOAD_PROC(str_new_utf8,      "string_new_with_utf8_chars",              GDExtensionInterfaceStringNewWithUtf8Chars);
    LOAD_PROC(str_to_utf8,       "string_to_utf8_chars",                    GDExtensionInterfaceStringToUtf8Chars);
    LOAD_PROC(pba_index,         "packed_byte_array_operator_index",        GDExtensionInterfacePackedByteArrayOperatorIndex);
    LOAD_PROC(pca_index,         "packed_color_array_operator_index",       GDExtensionInterfacePackedColorArrayOperatorIndex);
    LOAD_PROC(get_singleton,     "global_get_singleton",                    GDExtensionInterfaceGlobalGetSingleton);
    LOAD_PROC(get_method_bind,   "classdb_get_method_bind",                 GDExtensionInterfaceClassdbGetMethodBind);
    LOAD_PROC(construct_obj3,    "classdb_construct_object3",               GDExtensionInterfaceClassdbConstructObject3);
    LOAD_PROC(reg_class6,        "classdb_register_extension_class6",       GDExtensionInterfaceClassdbRegisterExtensionClass6);
    LOAD_PROC(unreg_class,       "classdb_unregister_extension_class",      GDExtensionInterfaceClassdbUnregisterExtensionClass);
    LOAD_PROC(reg_method,        "classdb_register_extension_class_method", GDExtensionInterfaceClassdbRegisterExtensionClassMethod);
    LOAD_PROC(reg_prop,          "classdb_register_extension_class_property", GDExtensionInterfaceClassdbRegisterExtensionClassProperty);
    LOAD_PROC(reg_prop_group,    "classdb_register_extension_class_property_group", GDExtensionInterfaceClassdbRegisterExtensionClassPropertyGroup);
    LOAD_PROC(reg_iconst,        "classdb_register_extension_class_integer_constant", GDExtensionInterfaceClassdbRegisterExtensionClassIntegerConstant);
    LOAD_PROC(obj_set_instance,  "object_set_instance",                     GDExtensionInterfaceObjectSetInstance);
    LOAD_PROC(ptrcall,           "object_method_bind_ptrcall",              GDExtensionInterfaceObjectMethodBindPtrcall);
    LOAD_PROC(obj_destroy,       "object_destroy",                          GDExtensionInterfaceObjectDestroy);
    LOAD_PROC(callable_create2,  "callable_custom_create2",                 GDExtensionInterfaceCallableCustomCreate2);
    LOAD_PROC(print_err,         "print_error",                             GDExtensionInterfacePrintError);
    r_init->minimum_initialization_level = GDEXTENSION_INITIALIZATION_SCENE;
    r_init->userdata = &g_phos; r_init->initialize = phos_initialize; r_init->deinitialize = phos_deinitialize;
    return 1;
}
