#include "game.h"
#include "storage.h"
#include "raymath.h"
#include <math.h>

static float RandRange(float minV, float maxV) {
    return minV + ((float)GetRandomValue(0, 10000) / 10000.0f) * (maxV - minV);
}

static void ResetPeak(MountainPeak *p, float z) {
    float side = (GetRandomValue(0, 1) == 0) ? -1.0f : 1.0f;
    float x = side * RandRange(36.0f, 210.0f);
    if (GetRandomValue(0, 4) == 0) x = RandRange(-85.0f, 85.0f);
    p->pos = (Vector3){ x, -26.0f, z };
    p->radius = RandRange(26.0f, 68.0f);
    p->height = RandRange(34.0f, 92.0f);
    p->snowLine = RandRange(0.52f, 0.72f);
}

static void ResetCloud(CloudPuff *c, float z) {
    c->pos = (Vector3){ RandRange(-190.0f, 190.0f), RandRange(6.0f, 78.0f), z };
    c->scale = (Vector3){ RandRange(16.0f, 44.0f), RandRange(4.5f, 11.0f), RandRange(14.0f, 36.0f) };
    c->alpha = RandRange(0.55f, 0.88f);
}

static void SpawnObstacle(Obstacle *o, float z, float difficulty) {
    o->active = true;
    if (GetRandomValue(0, 100) < 62) {
        o->type = OBS_SPIRE;
        float h = RandRange(24.0f, 46.0f + difficulty * 6.0f);
        o->size = (Vector3){ RandRange(6.5f, 10.5f), h, RandRange(6.5f, 10.5f) };
        o->pos = (Vector3){ RandRange(-WORLD_MAX_X * 0.92f, WORLD_MAX_X * 0.92f), h * 0.5f - 6.0f, z };
    } else {
        o->type = OBS_RADAR_BALLOON;
        o->size = (Vector3){ 5.2f, 5.2f, 5.2f };
        o->pos = (Vector3){ RandRange(-WORLD_MAX_X * 0.85f, WORLD_MAX_X * 0.85f), RandRange(WORLD_MIN_Y + 6.0f, WORLD_MAX_Y - 4.0f), z };
    }
}

static void SpawnExplosion(GameWorld *w, Vector3 origin) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &w->particles[i];
        p->active = true;
        p->pos = origin;
        p->vel = (Vector3){ RandRange(-22.0f, 22.0f), RandRange(-16.0f, 22.0f), RandRange(-20.0f, 20.0f) };
        p->maxLife = RandRange(0.45f, 1.15f);
        p->life = p->maxLife;
        p->size = RandRange(0.45f, 1.35f);
        p->color = (i % 2 == 0) ? COLOR_HAZARD_AMBER : COLOR_HAZARD_RED;
    }
}

static void InitEnvironment(GameWorld *w) {
    for (int i = 0; i < MAX_PEAKS; i++) {
        ResetPeak(&w->peaks[i], -RandRange(20.0f, 560.0f));
    }
    for (int i = 0; i < MAX_CLOUDS; i++) {
        ResetCloud(&w->clouds[i], -RandRange(10.0f, 520.0f));
    }
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        w->obstacles[i].active = false;
    }
    for (int i = 0; i < MAX_PARTICLES; i++) {
        w->particles[i].active = false;
    }
}

void GameInit(GameWorld *w) {
    *w = (GameWorld){ 0 };
    w->state = STATE_TITLE;
    w->playerPos = (Vector3){ 0.0f, 24.0f, 0.0f };
    w->speedKmh = SPEED_CRUISE_KMH;
    w->targetSpeedKmh = SPEED_CRUISE_KMH;
    w->displaySpeedKmh = SPEED_CRUISE_KMH;
    w->camPos = (Vector3){ 0.0f, 28.5f, 14.5f };
    w->camTarget = (Vector3){ 0.0f, 24.5f, -35.0f };
    InitEnvironment(w);
}

void GameStartRun(GameWorld *w) {
    w->state = STATE_PLAYING;
    w->playerPos = (Vector3){ 0.0f, 24.0f, 0.0f };
    w->playerVel = (Vector3){ 0.0f, 0.0f, 0.0f };
    w->speedKmh = SPEED_CRUISE_KMH;
    w->targetSpeedKmh = SPEED_CRUISE_KMH;
    w->displaySpeedKmh = SPEED_CRUISE_KMH;
    w->bankAngle = 0.0f;
    w->pitchAngle = 0.0f;
    w->yawAngle = 0.0f;
    w->distance = 0.0f;
    w->difficulty = 0.0f;
    w->shakeTimer = 0.0f;
    w->afterburnerActive = false;

    InitEnvironment(w);
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        SpawnObstacle(&w->obstacles[i], -110.0f - (float)i * 22.0f, 0.0f);
    }
}

void GameUpdate(GameWorld *w, float dt) {
    if (dt > 0.05f) dt = 0.05f;
    w->elapsed += dt;

    int hudAction = BridgePollAction();
    if (hudAction == 1 && (w->state == STATE_TITLE || w->state == STATE_CRASHED)) {
        GameStartRun(w);
        return;
    }
    if (hudAction == 2 || IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
        if (w->state == STATE_PLAYING) w->state = STATE_PAUSED;
        else if (w->state == STATE_PAUSED) w->state = STATE_PLAYING;
    }

    if (w->state == STATE_TITLE || w->state == STATE_CRASHED) {
        if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            GameStartRun(w);
            return;
        }
    }

    if (w->state == STATE_PAUSED) return;

    float moveZ = w->speedKmh * SPEED_TO_WORLD * dt;
    if (w->state == STATE_CRASHED) moveZ *= 0.15f;

    for (int i = 0; i < MAX_PEAKS; i++) {
        w->peaks[i].pos.z += moveZ;
        if (w->peaks[i].pos.z > 90.0f) ResetPeak(&w->peaks[i], -RandRange(480.0f, 560.0f));
    }

    for (int i = 0; i < MAX_CLOUDS; i++) {
        w->clouds[i].pos.z += moveZ * 0.85f;
        if (w->clouds[i].pos.z > 70.0f) ResetCloud(&w->clouds[i], -RandRange(460.0f, 540.0f));
    }

    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &w->particles[i];
        if (!p->active) continue;
        p->life -= dt;
        if (p->life <= 0.0f) {
            p->active = false;
            continue;
        }
        p->pos = Vector3Add(p->pos, Vector3Scale(p->vel, dt));
        p->pos.z += moveZ * 0.4f;
    }

    if (w->state == STATE_TITLE) {
        w->bankAngle = sinf(w->elapsed * 0.9f) * 0.18f;
        w->pitchAngle = cosf(w->elapsed * 0.7f) * 0.05f;
        w->playerPos.x = sinf(w->elapsed * 0.45f) * 8.0f;
        w->playerPos.y = 25.0f + sinf(w->elapsed * 0.8f) * 2.0f;
        w->camPos = (Vector3){ w->playerPos.x * 0.8f, w->playerPos.y + 4.0f, 13.5f };
        w->camTarget = (Vector3){ w->playerPos.x, w->playerPos.y + 0.5f, -45.0f };
        return;
    }

    if (w->state == STATE_CRASHED) {
        if (w->shakeTimer > 0.0f) w->shakeTimer -= dt;
        w->speedKmh = Lerp(w->speedKmh, 0.0f, Clamp(dt * 2.2f, 0.0f, 1.0f));
        w->displaySpeedKmh = Lerp(w->displaySpeedKmh, w->speedKmh, Clamp(dt * 6.0f, 0.0f, 1.0f));
        return;
    }

    // Active flight controls
    float steerX = (float)BridgeGetTouchX();
    float steerY = (float)BridgeGetTouchY();
    int throttle = BridgeGetTouchThrottle();

    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) steerX -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) steerX += 1.0f;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) steerY += 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) steerY -= 1.0f;

    if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) || IsKeyDown(KEY_E)) throttle = 1;
    if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_Q)) throttle = -1;

    steerX = Clamp(steerX, -1.0f, 1.0f);
    steerY = Clamp(steerY, -1.0f, 1.0f);

    w->difficulty = Clamp(w->distance / 8000.0f, 0.0f, 1.0f);
    float baseCruise = SPEED_CRUISE_KMH + w->difficulty * 240.0f;

    if (throttle > 0) {
        w->targetSpeedKmh = SPEED_MAX_KMH;
        w->afterburnerActive = true;
    } else if (throttle < 0) {
        w->targetSpeedKmh = SPEED_MIN_KMH;
        w->afterburnerActive = false;
    } else {
        w->targetSpeedKmh = baseCruise;
        w->afterburnerActive = false;
    }

    float accelRate = (w->targetSpeedKmh > w->speedKmh) ? 2.4f : 1.9f;
    w->speedKmh = Lerp(w->speedKmh, w->targetSpeedKmh, Clamp(dt * accelRate, 0.0f, 1.0f));
    w->displaySpeedKmh = Lerp(w->displaySpeedKmh, w->speedKmh, Clamp(dt * 8.0f, 0.0f, 1.0f));
    w->distance += moveZ;

    float latSpeed = 38.0f + w->difficulty * 10.0f;
    float vertSpeed = 26.0f + w->difficulty * 6.0f;
    w->playerVel.x = Lerp(w->playerVel.x, steerX * latSpeed, Clamp(dt * 7.0f, 0.0f, 1.0f));
    w->playerVel.y = Lerp(w->playerVel.y, steerY * vertSpeed, Clamp(dt * 7.0f, 0.0f, 1.0f));

    w->playerPos.x = Clamp(w->playerPos.x + w->playerVel.x * dt, -WORLD_MAX_X, WORLD_MAX_X);
    w->playerPos.y = Clamp(w->playerPos.y + w->playerVel.y * dt, WORLD_MIN_Y, WORLD_MAX_Y);

    w->bankAngle = Lerp(w->bankAngle, -steerX * 0.62f, Clamp(dt * 6.5f, 0.0f, 1.0f));
    w->pitchAngle = Lerp(w->pitchAngle, steerY * 0.32f, Clamp(dt * 6.5f, 0.0f, 1.0f));
    w->yawAngle = Lerp(w->yawAngle, -steerX * 0.14f, Clamp(dt * 5.0f, 0.0f, 1.0f));

    // Smooth cinematic chase camera
    Vector3 desiredCamPos = {
        w->playerPos.x - w->bankAngle * 3.2f,
        w->playerPos.y + 3.6f - w->pitchAngle * 2.4f,
        12.4f + (w->afterburnerActive ? 1.4f : 0.0f)
    };
    Vector3 desiredTarget = {
        w->playerPos.x + steerX * 4.5f,
        w->playerPos.y + 0.8f + steerY * 3.0f,
        -42.0f
    };
    w->camPos = Vector3Lerp(w->camPos, desiredCamPos, Clamp(dt * 7.5f, 0.0f, 1.0f));
    w->camTarget = Vector3Lerp(w->camTarget, desiredTarget, Clamp(dt * 8.5f, 0.0f, 1.0f));

    // Update obstacles & collision
    float spacing = Lerp(22.0f, 14.0f, w->difficulty);
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        Obstacle *o = &w->obstacles[i];
        if (!o->active) continue;
        o->pos.z += moveZ;

        if (o->pos.z > 30.0f) {
            SpawnObstacle(o, -420.0f - RandRange(0.0f, spacing * 2.0f), w->difficulty);
            continue;
        }

        float dx = fabsf(w->playerPos.x - o->pos.x);
        float dy = fabsf(w->playerPos.y - o->pos.y);
        float dz = fabsf(w->playerPos.z - o->pos.z);

        float hitX = o->size.x * 0.45f + 1.5f;
        float hitY = o->size.y * 0.48f + 0.8f;
        float hitZ = o->size.z * 0.45f + 2.2f;

        if (dx < hitX && dy < hitY && dz < hitZ) {
            w->state = STATE_CRASHED;
            w->shakeTimer = 0.65f;
            SpawnExplosion(w, w->playerPos);
            break;
        }
    }
}