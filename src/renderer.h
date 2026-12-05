#ifndef RENDERER_H
#define RENDERER_H

#include "types.h"

typedef struct {
    Shader solarShader;
    Shader bloomShader;
    RenderTexture2D sceneTarget;
    Model cubeModel;
    Model shipBody;
    Model shipWing;
    int locSunDir;
    int locCamPos;
    int locFogColor;
    int locTime;
    int locBloomRes;
    int locBloomBoost;
    int locBloomFlash;
    int targetW;
    int targetH;
} GameRenderer;

GameRenderer RendererInit(void);
void RendererResizeIfNeeded(GameRenderer *r);
void RendererDraw(GameRenderer *r, const GameWorld *world);
void RendererUnload(GameRenderer *r);

#endif