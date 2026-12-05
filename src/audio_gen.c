#include "audio_gen.h"
#include <math.h>
#include <stdlib.h>

static Sound BuildToneSound(float freqStart, float freqEnd, float duration, float gain, bool noise) {
    const int sampleRate = 44100;
    int frames = (int)(duration * (float)sampleRate);
    short *data = (short *)MemAlloc((unsigned int)frames * sizeof(short));
    float phase = 0.0f;

    for (int i = 0; i < frames; i++) {
        float t = (float)i / (float)frames;
        float env = (1.0f - t) * (1.0f - t);
        if (t < 0.03f) env *= (t / 0.03f);
        float freq = freqStart + (freqEnd - freqStart) * t;
        phase += 2.0f * PI * freq / (float)sampleRate;
        float s = sinf(phase) * 0.7f + sinf(phase * 2.0f) * 0.3f;
        if (noise) {
            float n = ((float)GetRandomValue(-1000, 1000) / 1000.0f);
            s = s * 0.35f + n * 0.65f;
        }
        float val = s * env * gain * 32767.0f;
        if (val > 32767.0f) val = 32767.0f;
        if (val < -32767.0f) val = -32767.0f;
        data[i] = (short)val;
    }

    Wave wave = { 0 };
    wave.frameCount = (unsigned int)frames;
    wave.sampleRate = (unsigned int)sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = data;

    Sound snd = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return snd;
}

AudioBank AudioGenInit(void) {
    AudioBank bank = { 0 };
    InitAudioDevice();
    if (IsAudioDeviceReady()) {
        bank.nearMiss = BuildToneSound(660.0f, 1320.0f, 0.22f, 0.45f, false);
        bank.boost = BuildToneSound(320.0f, 960.0f, 0.35f, 0.42f, false);
        bank.crash = BuildToneSound(190.0f, 45.0f, 0.42f, 0.55f, true);
        bank.ready = true;
    }
    return bank;
}

void AudioGenPlayNearMiss(AudioBank *bank, int multiplier) {
    if (!bank->ready) return;
    float pitch = 1.0f + (float)(multiplier - 1) * 0.08f;
    if (pitch > 1.75f) pitch = 1.75f;
    SetSoundPitch(bank->nearMiss, pitch);
    PlaySound(bank->nearMiss);
}

void AudioGenPlayBoost(AudioBank *bank) {
    if (!bank->ready) return;
    SetSoundPitch(bank->boost, 1.0f);
    PlaySound(bank->boost);
}

void AudioGenPlayCrash(AudioBank *bank) {
    if (!bank->ready) return;
    SetSoundPitch(bank->crash, 1.0f);
    PlaySound(bank->crash);
}

void AudioGenUnload(AudioBank *bank) {
    if (!bank->ready) return;
    UnloadSound(bank->nearMiss);
    UnloadSound(bank->boost);
    UnloadSound(bank->crash);
    CloseAudioDevice();
    bank->ready = false;
}