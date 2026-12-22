#ifndef CONFIG_H
#define CONFIG_H

#include "raylib.h"

#define WORLD_MAX_X 58.0f
#define WORLD_MIN_Y 8.0f
#define WORLD_MAX_Y 52.0f

#define SPEED_MIN_KMH 480.0f
#define SPEED_CRUISE_KMH 820.0f
#define SPEED_MAX_KMH 1450.0f
#define SPEED_TO_WORLD 0.085f

#define MAX_OBSTACLES 48
#define MAX_CLOUDS 64
#define MAX_PEAKS 72
#define MAX_PARTICLES 96

#define COLOR_SKY_TOP      (Color){ 12, 52, 118, 255 }
#define COLOR_SKY_MID      (Color){ 56, 128, 198, 255 }
#define COLOR_SKY_HORIZON  (Color){ 246, 162, 82, 255 }
#define COLOR_SUN_CORE     (Color){ 255, 244, 204, 255 }
#define COLOR_PEAK_ROCK    (Color){ 48, 58, 74, 255 }
#define COLOR_PEAK_SNOW    (Color){ 238, 244, 252, 255 }
#define COLOR_HAZARD_RED   (Color){ 239, 68, 68, 255 }
#define COLOR_HAZARD_AMBER (Color){ 245, 158, 11, 255 }

#endif