#include "raylib.h"
#include "config.h"
#include "types.h"
#include "game.h"
#include "renderer.h"
#include "audio_gen.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

static GameWorld gWorld;
static GameRenderer gRenderer;
static AudioBank gAudio;

static void UpdateDrawFrame(void) {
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