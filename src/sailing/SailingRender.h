#ifndef SAILING_SAILINGRENDER_H
#define SAILING_SAILINGRENDER_H

#include "game/GameTypes.h"

// The overworld's frame (the sailing screen and the landing party ashore). x, y: where the camera looks (medium
// units); placeCamera, when set, places the camera instead (the one caller passes NULL); updateSounds: the
// flagship's sounds follow its model.
void SailingRender(int x, int y, void (*placeCamera)(), bool updateSounds);

#endif
