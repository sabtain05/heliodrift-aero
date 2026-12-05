#include "renderer.h"
#include "raymath.h"
#include <math.h>

static Vector3 TrackSurfacePos(float angle, float z, float heightOffset) {
    float rad = TRACK_RADIUS - heightOffset;
    return (Vector3){ cosf(angle) * rad, sinf(angle) * rad, z };
}

static float SampleGhostAngle(const GameWorld *world, float queryZ, bool *valid) {
    if (world->bestGhostCount < 2) {
        *valid = false;
        return 0.0f;
    }
    if (queryZ < world->bestGhost[0].z || queryZ > world->bestGhost[world->bestGhostCount - 1].z) {
        *valid = false;
        return 0.0f;
    }
    for (int i = 0; i < world->bestGhostCount - 1; i++) {
        float z0 = world->bestGhost[i].z;
        float z1 = world->bestGhost[i + 1].z;
        if (queryZ >= z0 && queryZ <= z1) {
            float t = (z1 > z0) ? (queryZ - z0) / (z1 - z0) : 0.0f;
            *valid = true;
            return Lerp(world->bestGhost[i].angle, world->bestGhost[i + 1].angle, t);
        }
    }
    *valid = false;
    return 0.0f;
}

GameRenderer RendererInit(void) {
    GameRenderer r = { 0 };
    r.solarShader = LoadShader("assets/shaders/solar_aero.vs", "assets/shaders/solar_aero.fs");
    r.bloomShader = LoadShader(0, "assets/shaders/bloom.fs");

    r.locSunDir = GetShaderLocation(r.solarShader, "uSunDir");
    r.locCamPos = GetShaderLocation(r.solarShader, "uCameraPos");
    r.locFogColor = GetShaderLocation(r.solarShader, "uFogColor");
    r.locTime = GetShaderLocation(r.solarShader, "uTime");

    r.locBloomRes = GetShaderLocation(r.bloomShader, "uResolution");
    r.locBloomBoost = GetShaderLocation(r.bloomShader, "uBoost");
    r.locBloomFlash = GetShaderLocation(r.bloomShader, "uFlash");

    Vector3 sunDir = Vector3Normalize((Vector3){ 0.45f, 0.85f, 0.35f });
    SetShaderValue(r.solarShader, r.locSunDir, &sunDir, SHADER_UNIFORM_VEC3);

    Vector3 fogCol = { 0.82f, 0.91f, 0.96f };
    SetShaderValue(r.solarShader, r.locFogColor, &fogCol, SHADER_UNIFORM_VEC3);

    r.cubeModel = LoadModelFromMesh(GenMeshCube(1.0f, 1.0f, 1.0f));
    r.shipBody = LoadModelFromMesh(GenMeshCube(0.62f, 0.24f, 1.75f));
    r.shipWing = LoadModelFromMesh(GenMeshCube(1.65f, 0.09f, 0.62f));

    r.cubeModel.materials[0].shader = r.solarShader;
    r.shipBody.materials[0].shader = r.solarShader;
    r.shipWing.materials[0].shader = r.solarShader;

    r.targetW = GetScreenWidth();
    r.targetH = GetScreenHeight();
    r.sceneTarget = LoadRenderTexture(r.targetW, r.targetH);
    return r;
}

void RendererResizeIfNeeded(GameRenderer *r) {
    int w = GetScreenWidth();
    int h = GetScreenHeight();
    if (w > 0 && h > 0 && (w != r->targetW || h != r->targetH)) {
        UnloadRenderTexture(r->sceneTarget);
        r->targetW = w;
        r->targetH = h;
        r->sceneTarget = LoadRenderTexture(w, h);
    }
}

static void DrawTrack(const GameRenderer *r, const GameWorld *world) {
    float zScroll = fmodf(world->distance, SEGMENT_LENGTH);
    float sideStep = (2.0f * PI) / (float)TRACK_SIDES;
    float panelWidth = 2.0f * TRACK_RADIUS * sinf(sideStep * 0.5f) * 0.96f;

    for (int s = -2; s < TRACK_SEGMENTS; s++) {
        float segZ = -((float)s * SEGMENT_LENGTH) + zScroll;
        int ringIndex = (int)(world->distance / SEGMENT_LENGTH) + s;

        for (int i = 0; i < TRACK_SIDES; i++) {
            float a = (float)i * sideStep;
            Vector3 p = TrackSurfacePos(a, segZ, -0.18f);
            float deg = (a * RAD2DEG) - 90.0f;
            bool alt = ((ringIndex + i) % 2) == 0;
            Color col = alt ? COLOR_TRACK_IVORY : (Color){ 238, 245, 252, 255 };
            if ((ringIndex % 6) == 0) col = COLOR_TRACK_SLATE;

            DrawModelEx(
                r->cubeModel,
                p,
                (Vector3){ 0.0f, 0.0f, 1.0f },
                deg,
                (Vector3){ panelWidth, 0.34f, SEGMENT_LENGTH * 0.94f },
                col
            );
        }
    }
}

static void DrawCraft(const GameRenderer *r, float angle, float z, float bank, Color primary, Color trim) {
    Vector3 pos = TrackSurfacePos(angle, z, 0.85f);
    float rotDeg = (angle * RAD2DEG) - 90.0f + bank * 18.0f;
    Vector3 axis = { 0.0f, 0.0f, 1.0f };

    DrawModelEx(r->shipBody, pos, axis, rotDeg, (Vector3){ 1.0f, 1.0f, 1.0f }, primary);
    DrawModelEx(r->shipWing, pos, axis, rotDeg, (Vector3){ 1.0f, 1.0f, 1.0f }, trim);
}

void RendererDraw(GameRenderer *r, const GameWorld *world) {
    float speedRatio = Clamp((world->speed - PLAYER_BASE_SPEED) / (PLAYER_MAX_SPEED - PLAYER_BASE_SPEED), 0.0f, 1.0f);
    float fov = 66.0f + speedRatio * 20.0f + (world->boostTimer > 0.0f ? 7.5f : 0.0f);

    float shakeX = 0.0f;
    float shakeY = 0.0f;
    if (world->shakeTimer > 0.0f) {
        float mag = world->shakeTimer * 0.55f;
        shakeX = ((float)GetRandomValue(-100, 100) / 100.0f) * mag;
        shakeY = ((float)GetRandomValue(-100, 100) / 100.0f) * mag;
    }

    Vector3 inward = { -cosf(world->playerAngle), -sinf(world->playerAngle), 0.0f };
    Vector3 shipPos = TrackSurfacePos(world->playerAngle, PLAYER_Z, 0.85f);
    Vector3 camPos = Vector3Add(shipPos, Vector3Scale(inward, 2.35f));
    camPos.z += 5.4f;
    camPos.x += shakeX;
    camPos.y += shakeY;

    Vector3 camTarget = Vector3Add(shipPos, Vector3Scale(inward, 0.75f));
    camTarget.z -= 16.0f;

    Camera3D cam = { 0 };
    cam.position = camPos;
    cam.target = camTarget;
    cam.up = Vector3Normalize(inward);
    cam.fovy = fov;
    cam.projection = CAMERA_PERSPECTIVE;

    SetShaderValue(r->solarShader, r->locCamPos, &cam.position, SHADER_UNIFORM_VEC3);
    SetShaderValue(r->solarShader, r->locTime, &world->elapsed, SHADER_UNIFORM_FLOAT);

    BeginTextureMode(r->sceneTarget);
        DrawRectangleGradientV(0, 0, r->targetW, r->targetH, COLOR_SKY_AZURE, COLOR_SKY_PEACH);

        BeginMode3D(cam);
            DrawTrack(r, world);

            for (int i = 0; i < MAX_OBSTACLES; i++) {
                const Obstacle *o = &world->obstacles[i];
                if (!o->active) continue;
                Vector3 pos = TrackSurfacePos(o->angle, o->z, o->height * 0.5f);
                float deg = (o->angle * RAD2DEG) - 90.0f;
                DrawModelEx(
                    r->cubeModel,
                    pos,
                    (Vector3){ 0.0f, 0.0f, 1.0f },
                    deg,
                    (Vector3){ o->width, o->height, 1.45f },
                    COLOR_OBSTACLE_CORAL
                );
            }

            for (int i = 0; i < MAX_BOOSTS; i++) {
                const BoostPad *b = &world->boosts[i];
                if (!b->active) continue;
                Vector3 pos = TrackSurfacePos(b->angle, b->z, 0.25f);
                float deg = (b->angle * RAD2DEG) - 90.0f;
                DrawModelEx(
                    r->cubeModel,
                    pos,
                    (Vector3){ 0.0f, 0.0f, 1.0f },
                    deg,
                    (Vector3){ 2.1f, 0.22f, 3.6f },
                    COLOR_BOOST_GOLD
                );
            }

            bool ghostValid = false;
            float ghostAngle = SampleGhostAngle(world, world->distance + 11.0f, &ghostValid);
            if (ghostValid && world->state == STATE_PLAYING) {
                DrawCraft(r, ghostAngle, -11.0f, 0.0f, COLOR_GHOST_BLUE, (Color){ 248, 250, 252, 120 });
            }

            if (world->state != STATE_CRASHED) {
                DrawCraft(r, world->playerAngle, PLAYER_Z, world->bankAngle, COLOR_SHIP_COBALT, COLOR_TRACK_IVORY);
            }

            for (int i = 0; i < MAX_PARTICLES; i++) {
                const Particle *p = &world->particles[i];
                if (!p->active) continue;
                float alpha = Clamp(p->life / p->maxLife, 0.0f, 1.0f);
                Color c = p->color;
                c.a = (unsigned char)(alpha * 255.0f);
                DrawCube(p->pos, p->size, p->size, p->size, c);
            }

            for (int i = 0; i < MAX_SPEED_LINES; i++) {
                const SpeedLine *sl = &world->speedLines[i];
                Vector3 p1 = TrackSurfacePos(sl->angle, sl->z, 3.4f);
                Vector3 p2 = TrackSurfacePos(sl->angle, sl->z - sl->length, 3.4f);
                DrawLine3D(p1, p2, (Color){ 255, 255, 255, 165 });
            }
        EndMode3D();
    EndTextureMode();

    float res[2] = { (float)r->targetW, (float)r->targetH };
    float boostAmt = world->boostTimer > 0.0f ? 1.0f : speedRatio * 0.4f;
    float flashAmt = Clamp(world->nearMissFlash, 0.0f, 1.0f);
    SetShaderValue(r->bloomShader, r->locBloomRes, res, SHADER_UNIFORM_VEC2);
    SetShaderValue(r->bloomShader, r->locBloomBoost, &boostAmt, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->bloomShader, r->locBloomFlash, &flashAmt, SHADER_UNIFORM_FLOAT);

    BeginDrawing();
        ClearBackground(COLOR_SKY_AZURE);
        BeginShaderMode(r->bloomShader);
            Rectangle src = { 0.0f, 0.0f, (float)r->sceneTarget.texture.width, -(float)r->sceneTarget.texture.height };
            DrawTextureRec(r->sceneTarget.texture, src, (Vector2){ 0.0f, 0.0f }, WHITE);
        EndShaderMode();

#if !defined(PLATFORM_WEB)
        DrawText(TextFormat("SCORE %d", (int)world->score), 28, 22, 28, (Color){ 15, 23, 42, 255 });
        DrawText(TextFormat("x%d  |  %d KM/H", world->multiplier, (int)(world->speed * 4.2f)), 28, 56, 20, (Color){ 15, 23, 42, 255 });
        if (world->state == STATE_TITLE) {
            DrawText("HELIODRIFT - PRESS SPACE", r->targetW / 2 - 210, r->targetH / 2 - 20, 32, (Color){ 15, 23, 42, 255 });
        } else if (world->state == STATE_CRASHED) {
            DrawText("SHATTERED - PRESS SPACE TO INSTANT RESTART", r->targetW / 2 - 290, r->targetH / 2 - 20, 26, (Color){ 15, 23, 42, 255 });
        }
#endif
    EndDrawing();
}

void RendererUnload(GameRenderer *r) {
    UnloadModel(r->cubeModel);
    UnloadModel(r->shipBody);
    UnloadModel(r->shipWing);
    UnloadRenderTexture(r->sceneTarget);
    UnloadShader(r->solarShader);
    UnloadShader(r->bloomShader);
}