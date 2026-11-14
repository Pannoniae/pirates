#ifndef SAILING_SAILINGRENDER_H
#define SAILING_SAILINGRENDER_H

#include "game/GameTypes.h"

// The overworld's frame (the sailing screen and the landing party ashore). x, y: where the camera looks (medium
// units); placeCamera, when set, places the camera instead (the one caller passes NULL); updateSounds: the
// flagship's sounds follow its model.
void SailingRender(int x, int y, void (*placeCamera)(), bool updateSounds);

#ifdef PIRATES_MODERN
// How long each line of a ship's hail is shown, in percent of the original's time ([Modern] ShipHailTime; the
// options page's "Ship Hails" row steps through 100, 150, 200 and 300).
enum {
    SHIP_HAIL_PERCENT_DEFAULT = 100,
    SHIP_HAIL_PERCENT_MAX = 400,
};
extern int g_shipHailPercent;
#endif

#endif
