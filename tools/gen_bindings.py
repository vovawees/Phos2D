#!/usr/bin/env python3
"""Generate exact Godot 4.7/4.8 method hashes, enum constants, and builtin sizes for Phos2D."""
import json
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
API_PATH = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "third_party" / "extension_api.json"
OUT_PATH = ROOT / "src" / "generated" / "phos_gd_gen.h"

NEEDED_CLASS_METHODS = {
    "RenderingServer": ["get_rendering_device", "call_on_render_thread", "get_current_rendering_driver_name", "get_video_adapter_api_version", "get_video_adapter_type"],
    "RenderingDevice": [
        "texture_is_format_supported_for_usage",
        "texture_create",
        "storage_buffer_create",
        "buffer_update",
        "shader_create_from_spirv",
        "compute_pipeline_create",
        "render_pipeline_create",
        "framebuffer_format_create",
        "framebuffer_create",
        "sampler_create",
        "uniform_set_create",
        "compute_list_begin",
        "compute_list_bind_compute_pipeline",
        "compute_list_bind_uniform_set",
        "compute_list_set_push_constant",
        "compute_list_dispatch",
        "compute_list_end",
        "draw_list_begin",
        "draw_list_bind_render_pipeline",
        "draw_list_bind_uniform_set",
        "draw_list_set_push_constant",
        "draw_list_draw",
        "draw_list_end",
        "free_rid",
        "capture_timestamp",
        "get_captured_timestamps_count",
        "get_captured_timestamps_frame",
        "get_captured_timestamp_name",
        "get_captured_timestamp_gpu_time",
        "get_device_name",
        "limit_get",
    ],
    "RDTextureFormat": ["set_format", "set_width", "set_height", "set_texture_type", "set_usage_bits"],
    "RDAttachmentFormat": ["set_format", "set_usage_flags"],
    "RDPipelineRasterizationState": ["set_cull_mode"],
    "RDPipelineColorBlendState": ["set_attachments"],
    "RDPipelineColorBlendStateAttachment": [
        "set_enable_blend",
        "set_src_color_blend_factor",
        "set_dst_color_blend_factor",
        "set_color_blend_op",
        "set_src_alpha_blend_factor",
        "set_dst_alpha_blend_factor",
        "set_alpha_blend_op",
    ],
    "RDSamplerState": ["set_mag_filter", "set_min_filter", "set_repeat_u", "set_repeat_v"],
    "RDShaderSPIRV": ["set_stage_bytecode"],
    "RDUniform": ["set_uniform_type", "set_binding", "add_id"],
    "Texture2DRD": ["set_texture_rd_rid"],
    "Node": ["set_process"],
    "RefCounted": ["unreference"],
}

NEEDED_BUILTIN_METHODS = {
    "PackedByteArray": ["resize"],
    "PackedColorArray": ["resize"],
    "Array": ["push_back"],
}

NEEDED_ENUMS = {
    "RenderingDevice": {
        "DataFormat": [
            "DATA_FORMAT_R32G32B32A32_SFLOAT",
            "DATA_FORMAT_R16G16B16A16_SFLOAT",
            "DATA_FORMAT_B10G11R11_UFLOAT_PACK32",
            "DATA_FORMAT_R16_UNORM",
            "DATA_FORMAT_R16_SFLOAT",
            "DATA_FORMAT_R16G16_SFLOAT",
            "DATA_FORMAT_R32_UINT",
            "DATA_FORMAT_R32G32_UINT",
            "DATA_FORMAT_R8_UNORM",
            "DATA_FORMAT_R8G8_UNORM",
            "DATA_FORMAT_R16G16_UNORM",
            "DATA_FORMAT_R16G16B16A16_UNORM",
            "DATA_FORMAT_R8G8B8A8_UNORM",
        ],
        "TextureType": ["TEXTURE_TYPE_2D"],
        "TextureUsageBits": [
            "TEXTURE_USAGE_SAMPLING_BIT",
            "TEXTURE_USAGE_STORAGE_BIT",
            "TEXTURE_USAGE_COLOR_ATTACHMENT_BIT",
            "TEXTURE_USAGE_CAN_COPY_TO_BIT",
            "TEXTURE_USAGE_CAN_COPY_FROM_BIT",
        ],
        "ShaderStage": ["SHADER_STAGE_VERTEX", "SHADER_STAGE_FRAGMENT", "SHADER_STAGE_COMPUTE"],
        "UniformType": ["UNIFORM_TYPE_SAMPLER_WITH_TEXTURE", "UNIFORM_TYPE_IMAGE", "UNIFORM_TYPE_STORAGE_BUFFER"],
        "BlendOperation": ["BLEND_OP_ADD", "BLEND_OP_MINIMUM", "BLEND_OP_REVERSE_SUBTRACT"],
        "BlendFactor": ["BLEND_FACTOR_ONE", "BLEND_FACTOR_ZERO"],
        "RenderPrimitive": ["RENDER_PRIMITIVE_TRIANGLES"],
        "PolygonCullMode": ["POLYGON_CULL_DISABLED"],
        "SamplerFilter": ["SAMPLER_FILTER_LINEAR", "SAMPLER_FILTER_NEAREST"],
        "SamplerRepeatMode": ["SAMPLER_REPEAT_MODE_CLAMP_TO_EDGE", "SAMPLER_REPEAT_MODE_REPEAT"],
        "DrawFlags": ["DRAW_CLEAR_ALL", "DRAW_CLEAR_COLOR_0"],
        "Limit": ["LIMIT_MAX_COMPUTE_SHARED_MEMORY_SIZE"],
        "DeviceType": [
            "DEVICE_TYPE_OTHER",
            "DEVICE_TYPE_INTEGRATED_GPU",
            "DEVICE_TYPE_DISCRETE_GPU",
            "DEVICE_TYPE_VIRTUAL_GPU",
            "DEVICE_TYPE_CPU",
        ],
    }
}

NEEDED_NOTIFICATIONS = {
    "Node": ["NOTIFICATION_ENTER_TREE", "NOTIFICATION_EXIT_TREE", "NOTIFICATION_PROCESS", "NOTIFICATION_READY"],
}

def main():
    api = json.loads(API_PATH.read_text(encoding="utf-8"))
    classes = {c["name"]: c for c in api["classes"]}
    builtins = {b["name"]: b for b in api["builtin_classes"]}

    sizes_64 = {}
    for cfg in api["builtin_class_sizes"]:
        if cfg["build_configuration"] == "float_64":
            sizes_64 = {entry["name"]: entry["size"] for entry in cfg["sizes"]}
            break

    lines = [
        "/* AUTO-GENERATED BY tools/gen_bindings.py — DO NOT EDIT */",
        "#pragma once",
        "#include <stdint.h>",
        "",
        f'#define PHOS_GODOT_API_VERSION "{api["header"]["version_full_name"]}"',
        "",
        "/* Builtin sizes (float_64) */",
    ]
    for name in ["String", "StringName", "RID", "Callable", "Array", "PackedByteArray", "PackedColorArray", "Color", "Rect2", "Variant"]:
        sz = sizes_64.get(name, 24 if name == "Variant" else 8)
        lines.append(f"#define PHOS_SIZE_{name.upper()} {sz}")

    lines += ["", "/* Method hashes */"]
    for cname, mnames in NEEDED_CLASS_METHODS.items():
        cmap = {m["name"]: m for m in classes[cname]["methods"]}
        for mname in mnames:
            m = cmap[mname]
            nargs = len(m.get("arguments", []))
            lines.append(f"#define PHOS_HASH_{cname}_{mname} INT64_C({m['hash']}) /* {nargs} args */")

    lines += ["", "/* Builtin method hashes */"]
    for bname, mnames in NEEDED_BUILTIN_METHODS.items():
        bmap = {m["name"]: m for m in builtins[bname]["methods"]}
        for mname in mnames:
            m = bmap[mname]
            lines.append(f"#define PHOS_BHASH_{bname}_{mname} INT64_C({m['hash']})")

    lines += ["", "/* RenderingDevice enums */"]
    for cname, emap in NEEDED_ENUMS.items():
        cenums = {e["name"]: {v["name"]: v["value"] for v in e["values"]} for e in classes[cname]["enums"]}
        for ename, vnames in emap.items():
            for vname in vnames:
                val = cenums[ename][vname]
                lines.append(f"#define PHOS_{vname} INT64_C({val})")

    lines += ["", "/* Node notifications */"]
    for cname, cnames in NEEDED_NOTIFICATIONS.items():
        consts = {c["name"]: c["value"] for c in classes[cname].get("constants", [])}
        for k in cnames:
            lines.append(f"#define PHOS_{cname}_{k} {consts[k]}")

    OUT_PATH.parent.mkdir(parents=True, exist_ok=True)
    OUT_PATH.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"[gen_bindings] Wrote {OUT_PATH} for {api['header']['version_full_name']}")

if __name__ == "__main__":
    main()
