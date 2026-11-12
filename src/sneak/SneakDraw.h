#ifndef SNEAK_SNEAKDRAW_H
#define SNEAK_SNEAKDRAW_H

#include "sneak/SneakState.h"

// One frame of the town sneaking game: the camera follows (lookX, lookY), then the town, the people, the exit marker
// and the HUD are drawn. mode: SneakAroundTown passes 1.
void DrawSneakTown(int lookX, int lookY, int mode);

#endif
