#include "game.h"
#include "storage.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

static float AngleDiff(float a, float b) {
    float d = fmodf(a - b + PI, 2.0f * PI);
    if (d < 0.0f) d += 2.0f * PI;
    return fabsf(d - PI);
}

static Vector3 SurfacePoint(float angle, float z, float lift) {
    float rad = TRACK_RADIUS - lift;
    return (Vector3){ cosf(angle) * rad, sinf(angle) * rad, z };
}

static void SpawnParticle(GameWorld *w, Vector3 pos, Vector3 vel, Color col, float size, float life) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!w->particles[i].active) {
            w->particles[i].pos = pos;
            w->particles[i].vel = vel;
            w->particles[i].color = col;
            w->particles[i].size = size;
            w->particles[i].life = life;
            w->particles[i].maxLife = life;
            w->particles[i].active = true;
            return;
        }
    }
}

static void SpawnCrashShards(GameWorld *w) {
    Vector3 origin = SurfacePoint(w->playerAngle, PLAYER_Z, 0.85f);
    for (int i = 0; i < 64; i++) {
        Vector3 vel = {
            (float)GetRandomValue(-180, 180) / 12.0f,
            (float)GetRandomValue(-180, 180) / 12.0f,
            (float)GetRandomValue(-240, 80) / 12.0f
        };
        Color col = (i % 2 == 0) ? COLOR_SHIP_COBALT : COLOR_TRACK_IVORY;
        float sz = (float)GetRandomValue(18, 48) / 100.0f;
        SpawnParticle(w, origin, vel, col, sz, 0.85f);
    }
}

static void SpawnWave(GameWorld *w, float zPos) {
    int count = 2 + (int)(w->speed / 35.0f);
    if (count > 5) count = 5;

    for (int k = 0; k < count; k++) {
        for (int i = 0; i < MAX_OBSTACLES; i++) {
            if (!w->obstacles[i].active) {
                w->obstacles[i].active = true;
                w->obstacles[i].passed = false;
                w->obstacles[i].z = zPos - (float)GetRandomValue(0, 6);
                w->obstacles[i].angle = ((float)GetRandomValue(0, 359)) * DEG2RAD;
                w->obstacles[i].width = 2.05f + ((float)GetRandomValue(0, 80) / 100.0f);
                w->obstacles[i].height = 1.95f + ((float)GetRandomValue(0, 110) / 100.0f);
                break;
            }
        }
    }

    if (GetRandomValue(0, 100) < 42) {
        for (int i = 0; i < MAX_BOOSTS; i++) {
            if (!w->boosts[i].active) {
                w->boosts[i].active = true;
                w->boosts[i].z = zPos - 4.0f;
                w->boosts[i].angle = ((float)GetRandomValue(0, 359)) * DEG2RAD;
                break;
            }
        }
    }
}

void GameInit(GameWorld *w) {
    memset(w, 0, sizeof(GameWorld));
    w->state = STATE_TITLE;
    w->playerAngle = -PI * 0.5f;
    w->speed = PLAYER_BASE_SPEED;
    w->multiplier = 1;
    w->bestScore = StorageLoadBestScore();
    w->bestGhostCount = StorageLoadGhost(w->bestGhost, MAX_GHOST_FRAMES);

    for (int i = 0; i < MAX_SPEED_LINES; i++) {
        w->speedLines[i].angle = ((float)GetRandomValue(0, 359)) * DEG2RAD;
        w->speedLines[i].z = -(float)GetRandomValue(5, 190);
        w->speedLines[i].length = 3.2f + (float)GetRandomValue(0, 30) / 10.0f;
        w->speedLines[i].speedMul = 1.25f + (float)GetRandomValue(0, 60) / 100.0f;
    }
}

void GameStartRun(GameWorld *w) {
    w->state = STATE_PLAYING;
    w->playerAngle = -PI * 0.5f;
    w->playerAngVel = 0.0f;
    w->bankAngle = 0.0f;
    w->speed = PLAYER_BASE_SPEED;
    w->boostTimer = 0.0f;
    w->distance = 0.0f;
    w->score = 0.0f;
    w->multiplier = 1;
    w->multiplierTimer = 0.0f;
    w->nearMissFlash = 0.0f;
    w->shakeTimer = 0.0f;
    w->crashTimer = 0.0f;
    w->recordCount = 0;
    w->recordSampleTimer = 0.0f;
    w->nextSpawnZ = -65.0f;

    memset(w->obstacles, 0, sizeof(w->obstacles));
    memset(w->boosts, 0, sizeof(w->boosts));
    memset(w->particles, 0, sizeof(w->particles));

    for (int i = 0; i < 8; i++) {
        SpawnWave(w, -70.0f - (float)i * 22.0f);
    }
}

static void CommitHighScore(GameWorld *w) {
    int finalScore = (int)w->score;
    if (finalScore > w->bestScore) {
        w->bestScore = finalScore;
        StorageSaveBestScore(w->bestScore);
        if (w->recordCount > 4) {
            memcpy(w->bestGhost, w->recordFrames, (size_t)w->recordCount * sizeof(GhostFrame));
            w->bestGhostCount = w->recordCount;
            StorageSaveGhost(w->bestGhost, w->bestGhostCount);
        }
    }
}

void GameUpdate(GameWorld *w, AudioBank *audio, float dt) {
    if (dt > 0.05f) dt = 0.05f;
    w->elapsed += dt;

    int webAction = BridgePollAction();
    bool startPressed = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R) || webAction == 1;

    if (w->shakeTimer > 0.0f) w->shakeTimer -= dt;
    if (w->nearMissFlash > 0.0f) w->nearMissFlash -= dt * 2.8f;

    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &w->particles[i];
        if (!p->active) continue;
        p->pos = Vector3Add(p->pos, Vector3Scale(p->vel, dt));
        p->life -= dt;
        if (p->life <= 0.0f) p->active = false;
    }

    float lineSpeed = (w->state == STATE_CRASHED) ? 12.0f : w->speed;
    for (int i = 0; i < MAX_SPEED_LINES; i++) {
        w->speedLines[i].z += lineSpeed * w->speedLines[i].speedMul * dt;
        if (w->speedLines[i].z > 10.0f) {
            w->speedLines[i].z = -180.0f - (float)GetRandomValue(0, 40);
            w->speedLines[i].angle = ((float)GetRandomValue(0, 359)) * DEG2RAD;
        }
    }

    if (w->state == STATE_TITLE) {
        w->distance += PLAYER_BASE_SPEED * 0.55f * dt;
        w->playerAngle += 0.25f * dt;
        if (startPressed) GameStartRun(w);
        BridgeUpdateHUD(w);
        return;
    }

    if (w->state == STATE_CRASHED) {
        w->crashTimer += dt;
        if (w->crashTimer >= 0.18f && (startPressed || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
            GameStartRun(w);
        }
        BridgeUpdateHUD(w);
        return;
    }

    float steerInput = 0.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) steerInput -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) steerInput += 1.0f;
    int touch = BridgeGetTouchSteer();
    if (touch != 0) steerInput = (float)touch;

    float targetVel = steerInput * PLAYER_STEER_SPEED;
    w->playerAngVel = Lerp(w->playerAngVel, targetVel, 14.0f * dt);
    w->playerAngle += w->playerAngVel * dt;
    w->bankAngle = Lerp(w->bankAngle, -steerInput, 12.0f * dt);

    if (w->boostTimer > 0.0f) w->boostTimer -= dt;
    float targetMax = PLAYER_MAX_SPEED + (w->boostTimer > 0.0f ? 24.0f : 0.0f);
    w->speed += PLAYER_ACCEL * dt;
    if (w->boostTimer > 0.0f) w->speed = Lerp(w->speed, targetMax, 5.0f * dt);
    if (w->speed > targetMax) w->speed = Lerp(w->speed, targetMax, 4.0f * dt);

    float moveZ = w->speed * dt;
    w->distance += moveZ;
    w->score += moveZ * 0.55f * (float)w->multiplier;

    if (w->multiplier > 1) {
        w->multiplierTimer -= dt;
        if (w->multiplierTimer <= 0.0f) w->multiplier = 1;
    }

    w->recordSampleTimer += dt;
    if (w->recordSampleTimer >= 0.14f && w->recordCount < MAX_GHOST_FRAMES) {
        w->recordSampleTimer = 0.0f;
        w->recordFrames[w->recordCount].z = w->distance;
        w->recordFrames[w->recordCount].angle = w->playerAngle;
        w->recordCount++;
    }

    Vector3 trailOrigin = SurfacePoint(w->playerAngle, PLAYER_Z + 0.9f, 0.85f);
    SpawnParticle(
        w,
        trailOrigin,
        (Vector3){ (float)GetRandomValue(-20, 20) / 30.0f, (float)GetRandomValue(-20, 20) / 30.0f, w->speed * 0.35f },
        w->boostTimer > 0.0f ? COLOR_BOOST_GOLD : COLOR_SKY_AZURE,
        0.24f,
        0.26f
    );

    for (int i = 0; i < MAX_OBSTACLES; i++) {
        Obstacle *o = &w->obstacles[i];
        if (!o->active) continue;
        o->z += moveZ;

        if (fabsf(o->z - PLAYER_Z) < 1.15f) {
            float adiff = AngleDiff(w->playerAngle, o->angle);
            if (adiff < COLLISION_ANGLE) {
                w->state = STATE_CRASHED;
                w->shakeTimer = 0.45f;
                SpawnCrashShards(w);
                AudioGenPlayCrash(audio);
                CommitHighScore(w);
                BridgeUpdateHUD(w);
                return;
            }
        }

        if (!o->passed && o->z > PLAYER_Z + 1.15f) {
            o->passed = true;
            float adiff = AngleDiff(w->playerAngle, o->angle);
            if (adiff < NEAR_MISS_ANGLE) {
                if (w->multiplier < 8) w->multiplier *= 2;
                w->multiplierTimer = 5.5f;
                w->nearMissFlash = 1.0f;
                w->shakeTimer = 0.18f;
                w->score += 150.0f * (float)w->multiplier;
                AudioGenPlayNearMiss(audio, w->multiplier);
            }
        }

        if (o->z > 14.0f) o->active = false;
    }

    float furthestZ = 0.0f;
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (w->obstacles[i].active && w->obstacles[i].z < furthestZ) {
            furthestZ = w->obstacles[i].z;
        }
    }
    if (furthestZ > -220.0f) {
        SpawnWave(w, furthestZ - 21.0f);
    }

    for (int i = 0; i < MAX_BOOSTS; i++) {
        BoostPad *b = &w->boosts[i];
        if (!b->active) continue;
        b->z += moveZ;
        if (fabsf(b->z - PLAYER_Z) < 2.0f && AngleDiff(w->playerAngle, b->angle) < BOOST_ANGLE) {
            b->active = false;
            w->boostTimer = 1.65f;
            w->score += 200.0f * (float)w->multiplier;
            w->nearMissFlash = 0.65f;
            AudioGenPlayBoost(audio);
        }
        if (b->z > 14.0f) b->active = false;
    }

    BridgeUpdateHUD(w);
}