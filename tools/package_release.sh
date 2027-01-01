#!/usr/bin/env bash
# Package a drag-and-drop Phos2D release zip:
#   dist/phos2d-<version>-godot4.8.zip   (addons/phos2d/ + examples/quickstart/ + INSTALL.md)
#   dist/SHA256SUMS.txt
#
# Usage: tools/package_release.sh <version>     e.g. tools/package_release.sh 0.1.0
# Builds the portable Linux x86_64 binary (-march=x86-64-v2), plus the Windows
# x86_64 DLL when a MinGW-w64 toolchain is available, plus the Android arm64
# .so when ANDROID_NDK_HOME is set. Missing optional toolchains only skip
# their platform (with a warning) — set PHOS_REQUIRE_ALL=1 to fail instead.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="${1:?Usage: tools/package_release.sh <version> (e.g. 0.1.0)}"
VERSION="${VERSION#v}"
DIST="$ROOT/dist"
mkdir -p "$DIST" "$ROOT/addons/phos2d/bin"

echo "== Phos2D release packaging: v$VERSION =="

# 1. Shaders: compile + validate every active SPIR-V.
python3 "$ROOT/tools/compile_shaders.py"
for f in "$ROOT"/src/generated/*.spv; do
    spirv-val --target-env vulkan1.0 "$f"
done
echo "[OK] spirv-val clean for all shaders"

# 2. Portable Linux binary.
PHOS_MARCH="${PHOS_MARCH:-x86-64-v2}" "$ROOT/build/build_linux.sh"
strip --strip-unneeded "$ROOT/addons/phos2d/bin/libphos2d.linux.x86_64.so" 2>/dev/null || true

# 3. Optional Windows / Android binaries.
if [[ "${PHOS_SKIP_WINDOWS:-0}" != "1" ]]; then
    if "$ROOT/build/build_windows.sh"; then
        x86_64-w64-mingw32-strip --strip-unneeded "$ROOT/addons/phos2d/bin/phos2d.windows.x86_64.dll" 2>/dev/null || true
    else
        echo "[WARN] Windows build failed/skipped (no MinGW-w64?) — zip will be Linux-only." >&2
        [[ "${PHOS_REQUIRE_ALL:-0}" == "1" ]] && exit 1 || true
    fi
fi
if [[ -n "${ANDROID_NDK_HOME:-}" ]]; then
    "$ROOT/build/build_android.sh"
    # Host `strip` may not know aarch64 objects — prefer the NDK's llvm-strip.
    LLVM_STRIP="$(find "$ANDROID_NDK_HOME/toolchains/llvm/prebuilt" -maxdepth 2 -name llvm-strip 2>/dev/null | head -1)"
    if [[ -n "$LLVM_STRIP" ]]; then
        "$LLVM_STRIP" --strip-unneeded "$ROOT/addons/phos2d/bin/libphos2d.android.arm64.so" 2>/dev/null || true
    else
        strip --strip-unneeded "$ROOT/addons/phos2d/bin/libphos2d.android.arm64.so" 2>/dev/null || true
    fi
else
    echo "[NOTE] ANDROID_NDK_HOME not set — Android .so not included (build it with build/build_android.sh)."
fi

# 4. Stage the drag-and-drop tree.
STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT
mkdir -p "$STAGE/addons/phos2d/bin" "$STAGE/examples/quickstart"
cp "$ROOT/addons/phos2d/phos2d.gdextension" "$ROOT/addons/phos2d/phos_view.gd" \
   "$ROOT/addons/phos2d/phos_m6_view.gdshader" "$ROOT/LICENSE" "$STAGE/addons/phos2d/"
[[ -f "$ROOT/addons/phos2d/phos2d.gdextension.uid" ]] && cp "$ROOT/addons/phos2d/phos2d.gdextension.uid" "$STAGE/addons/phos2d/" || true
cp "$ROOT/addons/phos2d/bin/"* "$STAGE/addons/phos2d/bin/"
# Quickstart example = the minimal custom-level example, path-adjusted.
cp "$ROOT/examples/custom_level_api/custom_level_api.tscn" \
   "$ROOT/examples/custom_level_api/custom_level_api.gd" "$STAGE/examples/quickstart/"
sed -i 's|custom_level_api|quickstart|g' \
    "$STAGE/examples/quickstart/custom_level_api.tscn" "$STAGE/examples/quickstart/custom_level_api.gd"
mv "$STAGE/examples/quickstart/custom_level_api.tscn" "$STAGE/examples/quickstart/quickstart.tscn"
mv "$STAGE/examples/quickstart/custom_level_api.gd" "$STAGE/examples/quickstart/quickstart.gd"

cat > "$STAGE/INSTALL.md" <<EOF
# Phos2D v$VERSION — install (Godot 4.8, Forward+)

Real-time 2D lighting for Godot 4.8: 2048-ray exact analytical polar shadows,
Beer-Lambert stained glass, Radiance Cascades GI (4 cascades, up to 2000
emissive sparks), ACES / AgX / Reinhard / Linear tonemapping.
Requires: Godot 4.8 **Forward+** renderer (Vulkan 1.0+, RenderingDevice).

## Install in 10 seconds

1. Extract \`phos2d-$VERSION-godot4.8.zip\`.
2. Copy the \`addons/\` folder (and optionally \`examples/\`) into your Godot
   project root — so \`addons/phos2d/phos2d.gdextension\` sits next to your
   \`project.godot\`. Everything is self-contained in \`addons/phos2d/\`.
   Open the project in the Godot editor once so the import scan registers
   `PhosWorld2D`/`PhosView` (CLI-only: `godot --headless --path . --import` first).
3. In a scene add a \`PhosWorld2D\` node and a \`PhosView\` child
   (\`TextureRect\` + \`addons/phos2d/phos_view.gd\`, its \`world\` property
   auto-finds the sibling \`PhosWorld2D\`). Done — tweak the nodes in the
   Inspector, or build your level from code:

\`\`\`gdscript
var world := \$PhosWorld2D
world.clear_scene()
world.add_occluder(256, 6, 256, 6, PhosWorld2D.SHAPE_BOX, 0, 0, 0, 0, true)  # wall
world.add_glass_box(256, 144, 6, 28, 0.90, 0.45, 0.05, 1.0)                   # stained glass
world.add_hero_light(110, 144, 260, 5.0, 1.8, 0.9, 0.35, 0.0, 0.0, PhosWorld2D.ANIM_FLICKER)
world.add_spark(110, 144, 3.5, 1.0, 0.5, 0.15, 0, 0, PhosWorld2D.ANIM_FLICKER)
world.tonemap_mode = PhosWorld2D.TONEMAP_AGX
\`\`\`

Try \`examples/quickstart/quickstart.tscn\` for a runnable minimal scene.

## Binaries in this release

EOF
for b in "$STAGE/addons/phos2d/bin/"*; do printf -- "- \`addons/phos2d/bin/%s\`\n" "$(basename "$b")" >> "$STAGE/INSTALL.md"; done
cat >> "$STAGE/INSTALL.md" <<'EOF'

Platforms without a prebuilt binary above: build from source
(`build/build_linux.sh`, `build/build_windows.sh`, `build/build_android.sh`).
See the repository README ("Build from Source") and `AI_AGENT_BRIEF.md`
for the full architecture/API reference.

License: MIT-0 (`addons/phos2d/LICENSE`).
EOF

# 5. Zip + checksums.
ZIP_NAME="phos2d-$VERSION-godot4.8.zip"
rm -f "$DIST/$ZIP_NAME"
if command -v zip >/dev/null 2>&1; then
    (cd "$STAGE" && zip -qr "$DIST/$ZIP_NAME" addons examples INSTALL.md)
else
    python3 -c "import shutil,sys; shutil.make_archive(sys.argv[1][:-4],'zip',sys.argv[2])" "$DIST/$ZIP_NAME" "$STAGE"
    # make_archive zips the stage contents; rebuild with top-level entries only:
    rm -f "$DIST/$ZIP_NAME"
    (cd "$STAGE" && python3 -m zipfile -c "$DIST/$ZIP_NAME" addons examples INSTALL.md)
fi
( cd "$DIST" && sha256sum "$ZIP_NAME" > SHA256SUMS.txt )

echo "[OK] $DIST/$ZIP_NAME"
echo "[OK] $DIST/SHA256SUMS.txt"
unzip -l "$DIST/$ZIP_NAME" | head -n 30 || true
