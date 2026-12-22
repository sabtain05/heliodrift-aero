#ifndef GAME_H
#define GAME_H

#include "types.h"

void GameInit(GameWorld *w);
void GameStartRun(GameWorld *w);
void GameUpdate(GameWorld *w, float dt);

#endif