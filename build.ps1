param(
    [string]$RaylibWebDir = "C:\raylib-web\src",
    [string]$EmsdkDir = "C:\emsdk"
)

$ErrorActionPreference = "Stop"

if (-not (Get-Command emcc -ErrorAction SilentlyContinue)) {
    & "$EmsdkDir\emsdk_env.ps1"
}

New-Item -ItemType Directory -Force -Path "dist" | Out-Null
Copy-Item -Force "web\styles.css" "dist\styles.css"

emcc `
    src/main.c `
    src/game.c `
    src/renderer.c `
    src/audio_gen.c `
    src/storage.c `
    -o dist/index.html `
    -O3 `
    -Wall `
    -I"$RaylibWebDir" `
    "$RaylibWebDir\libraylib.a" `
    -DPLATFORM_WEB `
    -s USE_GLFW=3 `
    -s ASYNCIFY `
    -s TOTAL_MEMORY=67108864 `
    -s ALLOW_MEMORY_GROWTH=1 `
    --shell-file web/shell.html `
    --preload-file assets