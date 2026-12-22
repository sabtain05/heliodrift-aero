#include "audio_gen.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>

static Sound CreateProceduralJetLoop(bool isWind) {
    const int sampleRate = 22050;
    const int frames = sampleRate * 2;
    short *data = (short *)RL_CALLOC((size_t)frames, sizeof(short));
    float lp = 0.0f;
    float lp2 = 0.0f;
    unsigned int seed = isWind ? 918273u : 135791u;

    for (int i = 0; i < frames; i++) {
        seed = seed * 1664525u + 1013904223u;
        float noise = ((float)(seed & 0xFFFF) / 32768.0f) - 1.0f;
        float t = (float)i / (float)sampleRate;

        if (isWind) {
            lp += (noise - lp) * 0.08f;
            float val = lp * 0.45f;
            data[i] = (short)(Clamp(val, -1.0f, 1.0f) * 28000.0f);
        } else {
            lp += (noise - lp) * 0.14f;
            lp2 += (lp - lp2) * 0.06f;
            float turbine = sinf(2.0f * PI * 145.0f * t) * 0.16f + sinf(2.0f * PI * 290.0f * t) * 0.08f;
            float val = lp2 * 0.72f + turbine;
            data[i] = (short)(Clamp(val, -1.0f, 1.0f) * 30000.0f);
        }
    }

    Wave w = { 0 };
    w.frameCount = (unsigned int)frames;
    w.sampleRate = (unsigned int)sampleRate;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = data;

    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

GameAudio AudioSystemInit(void) {
    GameAudio a = { 0 };
    InitAudioDevice();
    a.initialized = IsAudioDeviceReady();
    a.masterFade = 0.0f;
    if (!a.initialized) return a;

    if (FileExists("assets/audio/engine.ogg")) {
        a.engineLoop = LoadSound("assets/audio/engine.ogg");
        a.usingExternalEngine = true;
    } else {
        a.engineLoop = CreateProceduralJetLoop(false);
    }

    if (FileExists("assets/audio/wind.ogg")) {
        a.windLoop = LoadSound("assets/audio/wind.ogg");
    } else {
        a.windLoop = CreateProceduralJetLoop(true);
    }

    if (FileExists("assets/audio/acceleration.ogg")) {
        a.accelSfx = LoadSound("assets/audio/acceleration.ogg");
        a.hasAccel = true;
    }

    if (FileExists("assets/audio/startup.ogg")) {
        a.startupSfx = LoadSound("assets/audio/startup.ogg");
        a.hasStartup = true;
    }

    return a;
}

void AudioSystemUnlockAndStart(GameAudio *a) {
    if (!a->initialized) return;
    if (a->hasStartup && !IsSoundPlaying(a->startupSfx)) {
        SetSoundVolume(a->startupSfx, 0.55f);
        PlaySound(a->startupSfx);
    }
    if (!IsSoundPlaying(a->engineLoop)) PlaySound(a->engineLoop);
    if (!IsSoundPlaying(a->windLoop)) PlaySound(a->windLoop);
}

void AudioSystemUpdate(GameAudio *a, const GameWorld *world, float dt) {
    if (!a->initialized) return;

    float targetFade = (world->state == STATE_PLAYING) ? 1.0f : (world->state == STATE_PAUSED ? 0.15f : 0.0f);
    a->masterFade = Lerp(a->masterFade, targetFade, Clamp(dt * 3.5f, 0.0f, 1.0f));

    if (world->state == STATE_PLAYING) {
        if (!IsSoundPlaying(a->engineLoop)) PlaySound(a->engineLoop);
        if (!IsSoundPlaying(a->windLoop)) PlaySound(a->windLoop);
    } else if (a->masterFade < 0.01f) {
        if (IsSoundPlaying(a->engineLoop)) StopSound(a->engineLoop);
        if (IsSoundPlaying(a->windLoop)) StopSound(a->windLoop);
        return;
    }

    float speedNorm = Clamp((world->speedKmh - SPEED_MIN_KMH) / (SPEED_MAX_KMH - SPEED_MIN_KMH), 0.0f, 1.0f);

    SetSoundPitch(a->engineLoop, 0.78f + speedNorm * 0.68f);
    SetSoundVolume(a->engineLoop, (0.38f + speedNorm * 0.34f) * a->masterFade);

    SetSoundPitch(a->windLoop, 0.85f + speedNorm * 0.55f);
    SetSoundVolume(a->windLoop, (0.12f + speedNorm * 0.42f) * a->masterFade);

    if (world->afterburnerActive && !a->prevAfterburner && a->hasAccel) {
        SetSoundVolume(a->accelSfx, 0.55f * a->masterFade);
        PlaySound(a->accelSfx);
    }
    a->prevAfterburner = world->afterburnerActive;
}

void AudioSystemUnload(GameAudio *a) {
    if (!a->initialized) return;
    UnloadSound(a->engineLoop);
    UnloadSound(a->windLoop);
    if (a->hasAccel) UnloadSound(a->accelSfx);
    if (a->hasStartup) UnloadSound(a->startupSfx);
    CloseAudioDevice();
}