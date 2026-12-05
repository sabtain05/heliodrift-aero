#ifndef GAME_H
#define GAME_H

#include "types.h"
#include "audio_gen.h"

void GameInit(GameWorld *world);
void GameStartRun(GameWorld *world);
void GameUpdate(GameWorld *world, AudioBank *audio, float dt);

#endif