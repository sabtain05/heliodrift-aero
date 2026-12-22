#include "game.h"
#include "renderer.h"
#include "audio_gen.h"
#include "storage.h"

#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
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

static GameWorld world;
static GameRenderer renderer;
static GameAudio audio;
static bool audioUnlocked = false;

static void UpdateDrawFrame(void) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    int tw = js_get_backing_width();
    int th = js_get_backing_height();
    if (tw > 0 && th > 0 && (tw != GetScreenWidth() || th != GetScreenHeight())) {
        SetWindowSize(tw, th);
    }
#endif

    float dt = GetFrameTime();
    GameUpdate(&world, dt);

    if (!audioUnlocked && (GetKeyPressed() != 0 || IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || world.state == STATE_PLAYING)) {
        AudioSystemUnlockAndStart(&audio);
        audioUnlocked = true;
    }

    AudioSystemUpdate(&audio, &world, dt);
    BridgeUpdateHUD(&world);
    RendererDraw(&renderer, &world);
}

int main(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "HELIODRIFT // JF-17 THUNDER");
    SetTargetFPS(60);

    GameInit(&world);
    renderer = RendererInit();
    audio = AudioSystemInit();

#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
    while (!WindowShouldClose()) {
        UpdateDrawFrame();
    }
#endif

    AudioSystemUnload(&audio);
    RendererUnload(&renderer);
    CloseWindow();
    return 0;
}