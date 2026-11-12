// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef SCENE_TOWNSCENERY_H
#define SCENE_TOWNSCENERY_H

#include <new>

#include "core/String.h"
#include "core/TextFormat.h"
#include "game/GameTypes.h"

class NiTexture;

char FUN_004cd340();
char FUN_004cd5d0();
char FUN_004cd6d0();
char FUN_004cd860();
char FUN_004cda50();
char FUN_004cdc50();
// The interface texture of that name; *width and *height (given as the size expected) receive its size.
NiTexture* FUN_004cddf0(const char* name, int a2, int a3, int* width, int* height);
// TODO(handoff): remove when game/EventLog.cpp is updated
inline int FUN_004cddf0(char* Str1, int a2, int a3, int a4, int a5) { return reinterpret_cast<int>(FUN_004cddf0(static_cast<const char*>(Str1), a2, a3, reinterpret_cast<int*>(a4), reinterpret_cast<int*>(a5))); }
// ce080 is TextFormatter::GetLanguageFileSuffix (core/TextFormat.h).
// TODO(handoff): remove when input/Input.cpp, pedia/PediaIndex.cpp and platform/MovieAndGamepad.cpp call the member.
inline String GetLanguageFileSuffix(TextFormatter* formatter) {
    return formatter->GetLanguageFileSuffix();
}
// Reads a name line ("text", then gender and plural marks) into a name record (game/NameTables' reading).
void FUN_004ce190(String* line, stringp* name);
char FUN_004ce3d0();
char FUN_004ce5c0();
char FUN_004ce640();
char FUN_004ce670();
int FUN_004ce700(void* a1, char a2);  // __thiscall
int BenchmarkSystem();

#endif
