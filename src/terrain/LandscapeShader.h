// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TERRAIN_LANDSCAPESHADER_H
#define TERRAIN_LANDSCAPESHADER_H

#include <NiExtraData.h>

#include "game/GameTypes.h"
#include "terrain/LandscapeTypes.h"
#include "terrain/Terrain.h"

// Members declared in terrain/Terrain.h: Terrain::IsSurfaceType and the virtual overrides (slots 1, 4, 5,
// 8, 9).

// Reads the terrain node's "LM_SHADER" extra data and sets the shader's texture transform.
void FUN_004ea9a0(Terrain* terrain);
char FUN_004eaae0();
char FUN_004eaf80();
char FUN_004eb1d0();
void FUN_004eb5b0(Terrain* terrain);
// Loads the caustic textures: format with one %d, count of them (g_causticTextures).
void LoadCausticImages(const char* format, int count);
void FUN_004ebf70();
void FUN_004ec000(Terrain* terrain);
void FUN_004ec0a0(Terrain* terrain);
void FUN_004ec270(Terrain* terrain);
void FUN_004ec790(Terrain* terrain);
void FUN_004ece40(Terrain* terrain);
int FUN_004ed110(void* a1, char a2);  // __thiscall
// With the canopy cell's "CXD" extra data, or NULL.
void FUN_004ed130(NiExtraData* extraData);
unsigned int FUN_004ed1a0(unsigned int a1);  // __stdcall
int FUN_004ed240();
char FUN_004ed370();
class LandscapeManager;
char FUN_004ed490(LandscapeManager* landscape, bool unk);
char FUN_004ed7b0();
char FUN_004ed860();

#endif
