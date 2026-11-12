#ifndef SNEAK_SNEAKAROUNDTOWN_H
#define SNEAK_SNEAKAROUNDTOWN_H

#include "game/GameTypes.h"

// The town sneaking game in the city (-1: a test town, the nation and prosperity asked for): loads the town, runs
// it until the player leaves town, reaches the tavern or the Governor's mansion, or is caught, and unloads it.
// Escaping from prison starts at the jail's door and ends only at an exit. unkVariant goes to g_unkSneak1 (every
// caller passes 0). Returns 0 when the guards caught the player, 1 otherwise; -1 when the test town was cancelled.
// g_unkSneakDestination says where the player went.
int SneakAroundTown(int cityIndex, eNation nation, int unkVariant, int bEscapingPrison);

#endif
