#ifndef STORAGE_H
#define STORAGE_H

#include "types.h"

void BridgeUpdateHUD(const GameWorld *world);
int BridgePollAction(void);
int BridgeGetTouchX(void);
int BridgeGetTouchY(void);
int BridgeGetTouchThrottle(void);

#endif