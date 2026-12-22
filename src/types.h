#ifndef TYPES_H
#define TYPES_H

#include "config.h"
#include <stdbool.h>

typedef enum {
    STATE_TITLE = 0,
    STATE_PLAYING = 1,
    STATE_PAUSED = 2,
    STATE_CRASHED = 3
} GameState;

typedef enum {
    OBS_SPIRE = 0,
    OBS_RADAR_BALLOON = 1
} ObstacleType;

typedef struct {
    Vector3 pos;
    Vector3 size;
    ObstacleType type;
    bool active;
} Obstacle;

typedef struct {
    Vector3 pos;
    Vector3 scale;
    float alpha;
} CloudPuff;

typedef struct {
    Vector3 pos;
    float radius;
    float height;
    float snowLine;
} MountainPeak;

typedef struct {
    Vector3 pos;
    Vector3 vel;
    float life;
    float maxLife;
    float size;
    Color color;
    bool active;
} Particle;

typedef struct {
    GameState state;
    Vector3 playerPos;
    Vector3 playerVel;
    float speedKmh;
    float targetSpeedKmh;
    float displaySpeedKmh;
    float bankAngle;
    float pitchAngle;
    float yawAngle;
    float throttleInput;
    float distance;
    float elapsed;
    float shakeTimer;
    float difficulty;
    bool afterburnerActive;

    Vector3 camPos;
    Vector3 camTarget;

    Obstacle obstacles[MAX_OBSTACLES];
    CloudPuff clouds[MAX_CLOUDS];
    MountainPeak peaks[MAX_PEAKS];
    Particle particles[MAX_PARTICLES];
} GameWorld;

#endif