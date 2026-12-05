#include "storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>

EM_JS(int, js_load_best, (void), {
    try {
        var v = localStorage.getItem("heliodrift_best_score");
        return v ? parseInt(v, 10) || 0 : 0;
    } catch (e) {
        return 0;
    }
});

EM_JS(void, js_save_best, (int score), {
    try {
        localStorage.setItem("heliodrift_best_score", String(score));
    } catch (e) {}
});

EM_JS(int, js_load_ghost_str, (char *buf, int maxLen), {
    try {
        var s = localStorage.getItem("heliodrift_ghost_v1");
        if (!s) return 0;
        stringToUTF8(s, buf, maxLen);
        return s.length;
    } catch (e) {
        return 0;
    }
});

EM_JS(void, js_save_ghost_str, (const char *str), {
    try {
        localStorage.setItem("heliodrift_ghost_v1", UTF8ToString(str));
    } catch (e) {}
});

EM_JS(void, js_update_hud, (int score, int best, int mult, int kmh, int state, int flash, int hasGhost), {
    if (window.HelioHUD && window.HelioHUD.update) {
        window.HelioHUD.update(score, best, mult, kmh, state, flash, hasGhost);
    }
});

EM_JS(int, js_poll_action, (void), {
    if (window.HelioHUD && window.HelioHUD.pollAction) {
        return window.HelioHUD.pollAction();
    }
    return 0;
});

EM_JS(int, js_get_touch_steer, (void), {
    if (window.HelioHUD && window.HelioHUD.getSteer) {
        return window.HelioHUD.getSteer();
    }
    return 0;
});

#endif

#if !defined(PLATFORM_WEB)
static int localBestScore = 0;
#endif

int StorageLoadBestScore(void) {
#if defined(PLATFORM_WEB)
    return js_load_best();
#else
    return localBestScore;
#endif
}

void StorageSaveBestScore(int score) {
#if defined(PLATFORM_WEB)
    js_save_best(score);
#else
    localBestScore = score;
#endif
}

int StorageLoadGhost(GhostFrame *frames, int maxFrames) {
#if defined(PLATFORM_WEB)
    static char buf[32768];
    int len = js_load_ghost_str(buf, (int)sizeof(buf));
    if (len <= 0) return 0;
    int count = 0;
    char *p = buf;
    while (*p && count < maxFrames) {
        float z = 0.0f;
        float a = 0.0f;
        if (sscanf(p, "%f,%f", &z, &a) == 2) {
            frames[count].z = z;
            frames[count].angle = a;
            count++;
        }
        char *semi = strchr(p, ';');
        if (!semi) break;
        p = semi + 1;
    }
    return count;
#else
    (void)frames;
    (void)maxFrames;
    return 0;
#endif
}

void StorageSaveGhost(const GhostFrame *frames, int count) {
#if defined(PLATFORM_WEB)
    static char buf[32768];
    int offset = 0;
    for (int i = 0; i < count; i++) {
        int written = snprintf(buf + offset, sizeof(buf) - (size_t)offset, "%.1f,%.3f;", frames[i].z, frames[i].angle);
        if (written <= 0 || offset + written >= (int)sizeof(buf) - 1) break;
        offset += written;
    }
    buf[offset] = '\0';
    js_save_ghost_str(buf);
#else
    (void)frames;
    (void)count;
#endif
}

void BridgeUpdateHUD(const GameWorld *world) {
#if defined(PLATFORM_WEB)
    int kmh = (int)(world->speed * 4.2f);
    int flash = world->nearMissFlash > 0.05f ? 1 : 0;
    int hasGhost = world->bestGhostCount > 2 ? 1 : 0;
    js_update_hud((int)world->score, world->bestScore, world->multiplier, kmh, (int)world->state, flash, hasGhost);
#else
    (void)world;
#endif
}

int BridgePollAction(void) {
#if defined(PLATFORM_WEB)
    return js_poll_action();
#else
    return 0;
#endif
}

int BridgeGetTouchSteer(void) {
#if defined(PLATFORM_WEB)
    return js_get_touch_steer();
#else
    return 0;
#endif
}