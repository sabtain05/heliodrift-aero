#ifndef STORAGE_H
#define STORAGE_H

#include "types.h"

int StorageLoadBestScore(void);
void StorageSaveBestScore(int score);
int StorageLoadGhost(GhostFrame *frames, int maxFrames);
void StorageSaveGhost(const GhostFrame *frames, int count);
void BridgeUpdateHUD(const GameWorld *world);
int BridgePollAction(void);
int BridgeGetTouchSteer(void);

#endif