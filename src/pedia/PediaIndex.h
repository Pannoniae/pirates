#ifndef PEDIA_PEDIAINDEX_H
#define PEDIA_PEDIAINDEX_H

#include "pedia/Pedia.h"

class PauseMenu;

// For game/GameGlobals.h (after consolidation):
extern PauseMenu* g_pPauseMenu;  // 4cabe8

// TODO(handoff): remove when input/Input.cpp is updated (it calls g_pedia.LoadTitles()).
inline void FUN_004c3a50(void* pedia) {
    static_cast<Pedia*>(pedia)->LoadTitles();
}

// In the unit's range before the pedia class, not written yet; game/CityEconomy calls it at start-up.
unsigned int FUN_004c31e0();

#endif
