#include "renderer.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>

static void ApplySkyFog(GameRenderer *r) {
    if (!r->useSolarShader) return;
    Vector3 fogCol = { 0.94f, 0.68f, 0.42f };
    if (r->activeSky == 1) {
        fogCol = (Vector3){ 0.68f, 0.80f, 0.92f };
    } else if (r->activeSky == 2) {
        fogCol = (Vector3){ 0.78f, 0.86f, 0.96f };
    }
    SetShaderValue(r->solarShader, r->locFogColor, &fogCol, SHADER_UNIFORM_VEC3);
}

static void DrawTextureCover(Texture2D tex, float screenW, float screenH, float shiftX, float shiftY, Color tint) {
    if (tex.id == 0 || tex.width <= 0 || tex.height <= 0) return;
    float texAspect = (float)tex.width / (float)tex.height;
    float scrAspect = screenW / screenH;
    Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };

    if (scrAspect > texAspect) {
        float newH = (float)tex.width / scrAspect;
        src.y = ((float)tex.height - newH) * 0.5f;
        src.height = newH;
    } else {
        float newW = (float)tex.height * scrAspect;
        src.x = ((float)tex.width - newW) * 0.5f;
        src.width = newW;
    }

    float padX = screenW * 0.04f;
    float padY = screenH * 0.04f;
    Rectangle dst = {
        -padX + Clamp(shiftX, -padX, padX),
        -padY + Clamp(shiftY, -padY, padY),
        screenW + padX * 2.0f,
        screenH + padY * 2.0f
    };
    DrawTexturePro(tex, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, tint);
}

GameRenderer RendererInit(void) {
    GameRenderer r = { 0 };
    r.solarShader = LoadShader("assets/shaders/solar_aero.vs", "assets/shaders/solar_aero.fs");
    r.useSolarShader = (r.solarShader.id > 0);

    r.coneModel = LoadModelFromMesh(GenMeshCone(1.0f, 1.0f, 8));
    r.cubeModel = LoadModelFromMesh(GenMeshCube(1.0f, 1.0f, 1.0f));
    r.sphereModel = LoadModelFromMesh(GenMeshSphere(1.0f, 10, 10));

    const char *skyPaths[SKY_PRESET_COUNT] = {
        "assets/textures/bg_sunset.jpg",
        "assets/textures/bg_himalaya.jpg",
        "assets/textures/bg_clouds.jpg"
    };
    int firstLoaded = -1;
    for (int i = 0; i < SKY_PRESET_COUNT; i++) {
        if (FileExists(skyPaths[i])) {
            Texture2D tex = LoadTexture(skyPaths[i]);
            if (tex.id > 0) {
                SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
                r.skyTextures[i] = tex;
                r.skyLoaded[i] = true;
                if (firstLoaded < 0) firstLoaded = i;
            }
        }
    }
    r.activeSky = (firstLoaded >= 0) ? firstLoaded : 0;

    if (FileExists("assets/models/jf17.glb")) {
        r.jetModel = LoadModel("assets/models/jf17.glb");
        r.hasExternalJet = (r.jetModel.meshCount > 0);
    }

    if (r.useSolarShader) {
        r.locSunDir = GetShaderLocation(r.solarShader, "uSunDir");
        r.locCamPos = GetShaderLocation(r.solarShader, "uCameraPos");
        r.locFogColor = GetShaderLocation(r.solarShader, "uFogColor");
        r.locTime = GetShaderLocation(r.solarShader, "uTime");

        Vector3 sunDir = Vector3Normalize((Vector3){ 0.15f, 0.28f, -0.95f });
        SetShaderValue(r.solarShader, r.locSunDir, &sunDir, SHADER_UNIFORM_VEC3);
        ApplySkyFog(&r);

        r.coneModel.materials[0].shader = r.solarShader;
        r.cubeModel.materials[0].shader = r.solarShader;
        r.sphereModel.materials[0].shader = r.solarShader;
    }

    return r;
}

static void DrawProceduralJF17(GameRenderer *r, Vector3 pos, float roll, float pitch, float yaw, bool afterburner, float t) {
    Matrix rot = MatrixRotateXYZ((Vector3){ pitch, yaw, roll });
    Matrix base = MatrixMultiply(rot, MatrixTranslate(pos.x, pos.y, pos.z));

    Color hullLight = (Color){ 174, 182, 192, 255 };
    Color hullMid   = (Color){ 126, 134, 145, 255 };
    Color darkGrey  = (Color){ 68, 76, 88, 255 };
    Color canopyCol = (Color){ 24, 42, 68, 255 };

    // Main fuselage
    r->cubeModel.transform = MatrixMultiply(MatrixScale(0.78f, 0.46f, 4.6f), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullLight);

    // Dorsal avionics spine
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.36f, 0.20f, 2.5f), MatrixTranslate(0.0f, 0.28f, 0.25f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);

    // Pointed radome nose cone
    Matrix noseRot = MatrixMultiply(MatrixRotateX(-PI * 0.5f), MatrixTranslate(0.0f, 0.0f, -2.28f));
    r->coneModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.40f, 1.60f, 0.40f), noseRot), base);
    DrawModel(r->coneModel, (Vector3){ 0 }, 1.0f, darkGrey);

    // Tinted bubble canopy
    r->sphereModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.30f, 0.24f, 0.92f), MatrixTranslate(0.0f, 0.30f, -1.08f)), base);
    DrawModel(r->sphereModel, (Vector3){ 0 }, 1.0f, canopyCol);

    // Left & right side air intakes (DSI style)
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.28f, 0.34f, 1.6f), MatrixTranslate(-0.48f, -0.02f, -0.55f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.28f, 0.34f, 1.6f), MatrixTranslate(0.48f, -0.02f, -0.55f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);

    // Stepped delta wings (inner + outer sections)
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(2.9f, 0.08f, 1.85f), MatrixTranslate(0.0f, -0.04f, 0.35f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullLight);
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(4.8f, 0.07f, 0.95f), MatrixTranslate(0.0f, -0.04f, 0.85f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullLight);

    // Wingtip missile rails
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.10f, 0.10f, 1.55f), MatrixTranslate(-2.42f, -0.03f, 0.72f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.10f, 0.10f, 1.55f), MatrixTranslate(2.42f, -0.03f, 0.72f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);

    // Horizontal stabilizers
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(2.6f, 0.06f, 0.78f), MatrixTranslate(0.0f, -0.02f, 2.02f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);

    // Vertical tail fin
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.09f, 1.28f, 1.22f), MatrixTranslate(0.0f, 0.76f, 1.72f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, darkGrey);

    // Exhaust nozzle ring
    Matrix nozzleRot = MatrixMultiply(MatrixRotateX(PI * 0.5f), MatrixTranslate(0.0f, 0.0f, 2.15f));
    r->coneModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.32f, 0.35f, 0.32f), nozzleRot), base);
    DrawModel(r->coneModel, (Vector3){ 0 }, 1.0f, (Color){ 42, 46, 54, 255 });

    // Afterburner plume (flush against nozzle at z = 2.30)
    float pulse = 0.88f + sinf(t * 50.0f) * 0.12f;
    float flameLen = afterburner ? (2.25f * pulse) : (0.85f * pulse);
    Color flameOuter = afterburner ? (Color){ 255, 148, 32, 225 } : (Color){ 90, 185, 255, 185 };
    Matrix flameRot = MatrixMultiply(MatrixRotateX(PI * 0.5f), MatrixTranslate(0.0f, 0.0f, 2.30f));

    rlDisableDepthMask();
    r->coneModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.26f, flameLen, 0.26f), flameRot), base);
    DrawModel(r->coneModel, (Vector3){ 0 }, 1.0f, flameOuter);
    if (afterburner) {
        r->coneModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.14f, flameLen * 0.65f, 0.14f), flameRot), base);
        DrawModel(r->coneModel, (Vector3){ 0 }, 1.0f, (Color){ 255, 244, 200, 245 });
    }
    rlEnableDepthMask();

    r->cubeModel.transform = MatrixIdentity();
    r->coneModel.transform = MatrixIdentity();
    r->sphereModel.transform = MatrixIdentity();
}

void RendererDraw(GameRenderer *r, const GameWorld *world) {
    int w = GetScreenWidth();
    int h = GetScreenHeight();

    // Press B to cycle between uploaded sky backdrops
    if (IsKeyPressed(KEY_B)) {
        for (int step = 1; step <= SKY_PRESET_COUNT; step++) {
            int next = (r->activeSky + step) % SKY_PRESET_COUNT;
            if (r->skyLoaded[next]) {
                r->activeSky = next;
                ApplySkyFog(r);
                break;
            }
        }
    }

    float speedNorm = Clamp((world->speedKmh - SPEED_MIN_KMH) / (SPEED_MAX_KMH - SPEED_MIN_KMH), 0.0f, 1.0f);
    float fov = 62.0f + speedNorm * 16.0f + (world->afterburnerActive ? 5.0f : 0.0f);

    Vector3 camPos = world->camPos;
    if (world->shakeTimer > 0.0f) {
        float mag = world->shakeTimer * 0.7f;
        camPos.x += ((float)GetRandomValue(-100, 100) / 100.0f) * mag;
        camPos.y += ((float)GetRandomValue(-100, 100) / 100.0f) * mag;
    }

    Camera3D cam = { 0 };
    cam.position = camPos;
    cam.target = world->camTarget;
    cam.up = (Vector3){ sinf(world->bankAngle * 0.18f), cosf(world->bankAngle * 0.18f), 0.0f };
    cam.fovy = fov;
    cam.projection = CAMERA_PERSPECTIVE;

    if (r->useSolarShader) {
        SetShaderValue(r->solarShader, r->locCamPos, &cam.position, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->solarShader, r->locTime, &world->elapsed, SHADER_UNIFORM_FLOAT);
    }

    BeginDrawing();
        ClearBackground(COLOR_SKY_TOP);

        if (r->skyLoaded[r->activeSky]) {
            float shiftX = -world->playerPos.x * 0.35f;
            float shiftY = (world->playerPos.y - 24.0f) * 0.45f;
            DrawTextureCover(r->skyTextures[r->activeSky], (float)w, (float)h, shiftX, shiftY, WHITE);
            // Subtle upper deep-blue atmospheric wash to match high-altitude sky
            if (r->activeSky == 0) {
                DrawRectangleGradientV(0, 0, w, (int)(h * 0.42f), (Color){ 12, 48, 112, 130 }, (Color){ 12, 48, 112, 0 });
            }
        } else {
            DrawRectangleGradientV(0, 0, w, (int)(h * 0.58f), COLOR_SKY_TOP, COLOR_SKY_MID);
            DrawRectangleGradientV(0, (int)(h * 0.58f), w, h - (int)(h * 0.58f), COLOR_SKY_MID, COLOR_SKY_HORIZON);
            int sunX = (int)(w * 0.55f);
            int sunY = (int)(h * 0.56f);
            DrawCircleGradient(sunX, sunY, (float)(h * 0.24f), (Color){ 255, 214, 130, 110 }, (Color){ 246, 162, 82, 0 });
            DrawCircle(sunX, sunY, (float)(h * 0.042f), COLOR_SUN_CORE);
        }

        BeginMode3D(cam);
            // Himalayan mountain range
            for (int i = 0; i < MAX_PEAKS; i++) {
                const MountainPeak *p = &world->peaks[i];
                DrawModelEx(r->coneModel, p->pos, (Vector3){ 0, 1, 0 }, 0.0f, (Vector3){ p->radius, p->height, p->radius }, COLOR_PEAK_ROCK);
                Vector3 snowPos = { p->pos.x, p->pos.y + p->height * p->snowLine, p->pos.z };
                float snowScale = 1.0f - p->snowLine;
                DrawModelEx(r->coneModel, snowPos, (Vector3){ 0, 1, 0 }, 0.0f, (Vector3){ p->radius * snowScale * 1.02f, p->height * snowScale * 1.02f, p->radius * snowScale * 1.02f }, COLOR_PEAK_SNOW);
            }

            // Open-world aviation obstacles
            for (int i = 0; i < MAX_OBSTACLES; i++) {
                const Obstacle *o = &world->obstacles[i];
                if (!o->active) continue;
                if (o->type == OBS_SPIRE) {
                    DrawModelEx(r->coneModel, (Vector3){ o->pos.x, o->pos.y - o->size.y * 0.5f, o->pos.z }, (Vector3){ 0, 1, 0 }, 0.0f, (Vector3){ o->size.x * 0.7f, o->size.y, o->size.z * 0.7f }, (Color){ 58, 66, 82, 255 });
                    DrawSphere((Vector3){ o->pos.x, o->pos.y + o->size.y * 0.5f, o->pos.z }, 0.95f, COLOR_HAZARD_RED);
                } else {
                    DrawModelEx(r->sphereModel, o->pos, (Vector3){ 0, 1, 0 }, 0.0f, (Vector3){ 2.6f, 2.6f, 2.6f }, COLOR_HAZARD_AMBER);
                    DrawLine3D(o->pos, (Vector3){ o->pos.x, -25.0f, o->pos.z }, (Color){ 200, 210, 225, 160 });
                }
            }

            // Atmospheric clouds (depth-write off so they never clip geometry)
            rlDisableDepthMask();
            Color cloudTint = (r->activeSky == 0) ? (Color){ 252, 232, 212, 200 } : (Color){ 246, 250, 255, 200 };
            for (int i = 0; i < MAX_CLOUDS; i++) {
                const CloudPuff *c = &world->clouds[i];
                Color col = cloudTint;
                col.a = (unsigned char)(c->alpha * 165.0f);
                DrawModelEx(r->sphereModel, c->pos, (Vector3){ 0, 1, 0 }, 0.0f, c->scale, col);
            }
            rlEnableDepthMask();

            // JF-17 Thunder aircraft
            if (world->state != STATE_CRASHED) {
                float vib = (world->afterburnerActive ? 0.055f : 0.018f) * sinf(world->elapsed * 55.0f);
                Vector3 jetPos = { world->playerPos.x, world->playerPos.y + vib, world->playerPos.z };

                if (r->hasExternalJet) {
                    r->jetModel.transform = MatrixRotateXYZ((Vector3){ world->pitchAngle, world->yawAngle + PI, world->bankAngle });
                    DrawModel(r->jetModel, jetPos, 0.35f, WHITE);
                } else {
                    DrawProceduralJF17(r, jetPos, world->bankAngle, world->pitchAngle, world->yawAngle, world->afterburnerActive, world->elapsed);
                }
            }

            // Explosion particles
            for (int i = 0; i < MAX_PARTICLES; i++) {
                const Particle *p = &world->particles[i];
                if (!p->active) continue;
                Color c = p->color;
                c.a = (unsigned char)(Clamp(p->life / p->maxLife, 0.0f, 1.0f) * 255.0f);
                DrawCube(p->pos, p->size, p->size, p->size, c);
            }
        EndMode3D();

#if !defined(PLATFORM_WEB)
        DrawText(TextFormat("%d KM/H", (int)(world->displaySpeedKmh + 0.5f)), w - 190, h - 54, 28, (Color){ 34, 211, 238, 255 });
#endif
    EndDrawing();
}

void RendererUnload(GameRenderer *r) {
    for (int i = 0; i < SKY_PRESET_COUNT; i++) {
        if (r->skyLoaded[i]) UnloadTexture(r->skyTextures[i]);
    }
    if (r->hasExternalJet) UnloadModel(r->jetModel);
    UnloadModel(r->coneModel);
    UnloadModel(r->cubeModel);
    UnloadModel(r->sphereModel);
    if (r->useSolarShader) UnloadShader(r->solarShader);
}