// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef SAILING_SEALIFE_H
#define SAILING_SEALIFE_H

#include "game/GameTypes.h"

class AudioManager;

void FUN_00496370();
char FUN_004963a0();
unsigned int FUN_00496410(unsigned int a1);  // __stdcall
char FUN_00496650();
void* FUN_00496720(void* this_, char a2);  // __thiscall
char FUN_00496770();
char FUN_00496820();
char FUN_00497420();
char FUN_00497430();
int FUN_004974c0(void* a1, char a2);  // __thiscall
char FUN_00497510();
char FUN_004975a0();
char FUN_00497d30();
char FUN_00497e60();
char FUN_00497f10();
// AudioManager members (u067's range), not written: start the audio thread and the audio system (false when it
// cannot start), and stop them. The manager is passed on the stack.
bool FUN_00497fd0(AudioManager* manager);
void FUN_00498260(AudioManager* manager);

#endif
