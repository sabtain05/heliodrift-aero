#ifndef RENDERER_H
#define RENDERER_H

#include "types.h"

#define SKY_PRESET_COUNT 3

typedef struct {
    Shader solarShader;
    bool useSolarShader;
    bool hasExternalJet;
    Model jetModel;
    Model coneModel;
    Model cubeModel;
    Model sphereModel;

    Texture2D skyTextures[SKY_PRESET_COUNT];
    bool skyLoaded[SKY_PRESET_COUNT];
    int activeSky;

    int locSunDir;
    int locCamPos;
    int locFogColor;
    int locTime;
} GameRenderer;

GameRenderer RendererInit(void);
void RendererDraw(GameRenderer *r, const GameWorld *world);
void RendererUnload(GameRenderer *r);

#endif