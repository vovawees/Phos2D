# Build the Phos2D GDExtension for Windows x86_64 on native Windows.
# Requires LLVM-MinGW (clang targeting x86_64-w64-mingw32) on PATH:
#   https://github.com/mstorsjo/llvm-mingw/releases
# Output: addons\phos2d\bin\phos2d.windows.x86_64.dll
$ErrorActionPreference = "Stop"
$Root = Resolve-Path (Join-Path $PSScriptRoot "..")
$OutDir = Join-Path $Root "addons\phos2d\bin"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
python "$Root\tools\compile_shaders.py"

clang -std=c23 -O3 -flto=thin -target x86_64-w64-mingw32 -fPIC -shared -fvisibility=hidden `
    -Wall -Wextra -Wpedantic -Wno-unused-parameter `
    -I"$Root\src" -I"$Root\third_party" `
    "$Root\src\phos_unity.c" `
    -o "$OutDir\phos2d.windows.x86_64.dll"

Write-Host "[OK] Built $OutDir\phos2d.windows.x86_64.dll"
