#!/usr/bin/env python3
"""Compile Phos2D GLSL shaders to SPIR-V + C23 .inc fallbacks."""
import os, pathlib, shutil, subprocess, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SHADERS_DIR = ROOT / "src" / "shaders"
OUT = ROOT / "src" / "generated"

SHADERS = [
    ("sdf/sdf_dyn_min.vert",          "sdf_dyn_min_vert"),
    ("sdf/sdf_dyn_min.frag",          "sdf_dyn_min_frag"),
    ("sdf/t_glass_sdf.vert",          "t_glass_sdf_vert"),
    ("optics/t_glass.vert",           "t_glass_vert"),
    ("optics/t_glass.frag",           "t_glass_frag"),
    ("sdf/sdf_emit_min.vert",         "sdf_emit_min_vert"),
    ("sdf/sdf_emit_min.frag",         "sdf_emit_min_frag"),
    ("optics/e_field_quads.vert",     "e_field_quads_vert"),
    ("optics/e_field_quads.frag",     "e_field_quads_frag"),
    ("sdf/sdf_gi_pack.comp",          "sdf_gi_pack"),
    ("sdf/sdf_view_pack.comp",        "sdf_view_pack"),
    ("solve/rc_trace_merge.comp",     "rc_trace_merge"),
    ("solve/gi_resolve_smooth.comp",  "gi_resolve_smooth"),
    ("solve/polar_stat_bake.comp",    "polar_stat_bake"),
    ("solve/polar_atlas_analytic.comp", "polar_atlas_analytic"),
    ("optics/polar_half_classify.comp", "polar_half_classify"),
    ("optics/polar_resolve_edge.comp",  "polar_resolve_edge"),
]

def main():
    target = os.environ.get("PHOS_VULKAN", "vulkan1.0")
    use_opt = os.environ.get("PHOS_SPV_OPT", "0") == "1"
    prefer_glslc = os.environ.get("PHOS_PREFER_GLSLC", "0") == "1"

    glslang = shutil.which("glslangValidator")
    glslc = shutil.which("glslc")
    spirv_opt = shutil.which("spirv-opt")

    if prefer_glslc and glslc:
        compiler = "glslc"
    elif glslang:
        compiler = "glslangValidator"
    elif glslc:
        compiler = "glslc"
    else:
        sys.exit("ERROR: Install glslangValidator (glslang) or glslc (shaderc).")

    OUT.mkdir(parents=True, exist_ok=True)
    print(f"[compile_shaders] compiler={compiler} target={target} opt={use_opt}")
    for rel, name in SHADERS:
        src = SHADERS_DIR / rel
        spv = OUT / f"{name}.spv"
        if compiler == "glslangValidator":
            cmd = [compiler, "-V", "--target-env", target, f"-I{SHADERS_DIR}", str(src), "-o", str(spv)]
            subprocess.run(cmd, check=True)
            if use_opt and spirv_opt:
                tmp = OUT / f"{name}.opt.spv"
                subprocess.run([spirv_opt, "-O", str(spv), "-o", str(tmp)], check=True)
                tmp.replace(spv)
        else:
            cmd = [compiler, f"--target-env={target}", f"-I{SHADERS_DIR}", str(src), "-o", str(spv)]
            if use_opt:
                cmd.insert(1, "-O")
            subprocess.run(cmd, check=True)
        raw = spv.read_bytes()
        (OUT / f"{name}_spv.inc").write_text(
            f"/* {len(raw)} B from {rel} */\n" + ", ".join(str(b) for b in raw) + "\n", encoding="utf-8"
        )
        print(f"[compile_shaders] {rel} -> {spv.name} ({len(raw)} B)")
    # Prune outputs of shaders removed from SHADERS (stale .spv/.inc must not linger).
    keep = {name for _, name in SHADERS}
    for f in OUT.glob("*_spv.inc"):
        if f.name[: -len("_spv.inc")] not in keep:
            f.unlink()
    for f in OUT.glob("*.spv"):
        if f.stem not in keep:
            f.unlink()

if __name__ == "__main__":
    main()
