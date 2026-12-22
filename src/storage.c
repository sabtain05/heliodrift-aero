#include "storage.h"

#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
#include <emscripten/emscripten.h>

EM_JS(void, js_update_hud, (int kmh, int altMeters, int state, int afterburner), {
    if (window.HelioHUD && window.HelioHUD.update) {
        window.HelioHUD.update(kmh, altMeters, state, afterburner);
    }
});

EM_JS(int, js_poll_action, (void), {
    if (window.HelioHUD && window.HelioHUD.pollAction) {
        return window.HelioHUD.pollAction();
    }
    return 0;
});

EM_JS(int, js_get_touch_x, (void), {
    if (window.HelioHUD && window.HelioHUD.getTouchX) return window.HelioHUD.getTouchX();
    return 0;
});

EM_JS(int, js_get_touch_y, (void), {
    if (window.HelioHUD && window.HelioHUD.getTouchY) return window.HelioHUD.getTouchY();
    return 0;
});

EM_JS(int, js_get_touch_throttle, (void), {
    if (window.HelioHUD && window.HelioHUD.getTouchThrottle) return window.HelioHUD.getTouchThrottle();
    return 0;
});
#endif

void BridgeUpdateHUD(const GameWorld *world) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    int kmh = (int)(world->displaySpeedKmh + 0.5f);
    int alt = 3200 + (int)(world->playerPos.y * 65.0f);
    js_update_hud(kmh, alt, (int)world->state, world->afterburnerActive ? 1 : 0);
#else
    (void)world;
#endif
}

int BridgePollAction(void) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    return js_poll_action();
#else
    return 0;
#endif
}

int BridgeGetTouchX(void) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    return js_get_touch_x();
#else
    return 0;
#endif
}

int BridgeGetTouchY(void) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    return js_get_touch_y();
#else
    return 0;
#endif
}

int BridgeGetTouchThrottle(void) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    return js_get_touch_throttle();
#else
    return 0;
#endif
}