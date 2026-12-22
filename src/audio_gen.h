#ifndef AUDIO_GEN_H
#define AUDIO_GEN_H

#include "types.h"

typedef struct {
    bool initialized;
    bool usingExternalEngine;
    Sound engineLoop;
    Sound windLoop;
    Sound accelSfx;
    Sound startupSfx;
    bool hasAccel;
    bool hasStartup;
    float masterFade;
    bool prevAfterburner;
} GameAudio;

GameAudio AudioSystemInit(void);
void AudioSystemUnlockAndStart(GameAudio *a);
void AudioSystemUpdate(GameAudio *a, const GameWorld *world, float dt);
void AudioSystemUnload(GameAudio *a);

#endif