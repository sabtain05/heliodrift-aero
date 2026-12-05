#ifndef TYPES_H
#define TYPES_H

#include "raylib.h"
#include "config.h"
#include <stdbool.h>

typedef enum {
    STATE_TITLE = 0,
    STATE_PLAYING,
    STATE_CRASHED
} GameState;

typedef struct {
    float angle;
    float z;
    float width;
    float height;
    bool active;
    bool passed;
} Obstacle;

typedef struct {
    float angle;
    float z;
    bool active;
} BoostPad;

typedef struct {
    Vector3 pos;
    Vector3 vel;
    Vector3 rot;
    Color color;
    float size;
    float life;
    float maxLife;
    bool active;
} Particle;

typedef struct {
    float angle;
    float z;
    float length;
    float speedMul;
} SpeedLine;

typedef struct {
    float z;
    float angle;
} GhostFrame;

typedef struct {
    GameState state;
    float playerAngle;
    float playerAngVel;
    float bankAngle;
    float speed;
    float boostTimer;
    float distance;
    float score;
    int bestScore;
    int multiplier;
    float multiplierTimer;
    float nearMissFlash;
    float shakeTimer;
    float crashTimer;
    float elapsed;
    int touchSteer;
    Obstacle obstacles[MAX_OBSTACLES];
    BoostPad boosts[MAX_BOOSTS];
    Particle particles[MAX_PARTICLES];
    SpeedLine speedLines[MAX_SPEED_LINES];
    GhostFrame recordFrames[MAX_GHOST_FRAMES];
    int recordCount;
    float recordSampleTimer;
    GhostFrame bestGhost[MAX_GHOST_FRAMES];
    int bestGhostCount;
    float nextSpawnZ;
} GameWorld;

#endif