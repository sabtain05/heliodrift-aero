#ifndef AUDIO_GEN_H
#define AUDIO_GEN_H

#include "raylib.h"

typedef struct {
    Sound nearMiss;
    Sound boost;
    Sound crash;
    bool ready;
} AudioBank;

AudioBank AudioGenInit(void);
void AudioGenPlayNearMiss(AudioBank *bank, int multiplier);
void AudioGenPlayBoost(AudioBank *bank);
void AudioGenPlayCrash(AudioBank *bank);
void AudioGenUnload(AudioBank *bank);

#endif