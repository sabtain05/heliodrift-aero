#include "raylib.h"
#include "config.h"
#include "types.h"
#include "game.h"
#include "renderer.h"
#include "audio_gen.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>

EM_JS(int, js_get_backing_width, (void), {
    var dpr = Math.min(window.devicePixelRatio || 1, 2);
    return Math.floor(window.innerWidth * dpr);
});

EM_JS(int, js_get_backing_height, (void), {
    var dpr = Math.min(window.devicePixelRatio || 1, 2);
    return Math.floor(window.innerHeight * dpr);
});
#endif

static GameWorld gWorld;
static GameRenderer gRenderer;
static AudioBank gAudio;

static void UpdateDrawFrame(void) {
#if defined(PLATFORM_WEB)
    int targetW = js_get_backing_width();
    int targetH = js_get_backing_height();
    if (targetW > 0 && targetH > 0 && (targetW != GetScreenWidth() || targetH != GetScreenHeight())) {
        SetWindowSize(targetW, targetH);
    }
#endif

    RendererResizeIfNeeded(&gRenderer);
    GameUpdate(&gWorld, &gAudio, GetFrameTime());
    RendererDraw(&gRenderer, &gWorld);
}

int main(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "HELIODRIFT");
    SetTargetFPS(TARGET_FPS);

    gAudio = AudioGenInit();
    gRenderer = RendererInit();
    GameInit(&gWorld);

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
    while (!WindowShouldClose()) {
        UpdateDrawFrame();
    }
#endif

    RendererUnload(&gRenderer);
    AudioGenUnload(&gAudio);
    CloseWindow();
    return 0;
}