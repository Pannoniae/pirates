// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TOWN_TOWNSCENE_H
#define TOWN_TOWNSCENE_H

#include <NiPoint3.h>

#include "game/GameTypes.h"

int FUN_00486990(int a1, int a2);  // returns HCURSOR
int FUN_00487200(unsigned int a1);  // __thiscall
unsigned int FUN_004874e0(unsigned int a1);
int FUN_00487850();
int FUN_00487990(void* a1, char a2);  // __thiscall
int WordWrap(int lineLength, int arg1);
char FUN_00487ce0();
int UnkDisplayMessage1(int a1);  // __thiscall
// Shortens the text in g_strBuffer from the end, with an ellipsis, until it is at most maxWidth wide in the font
// (0: the default font).
void TruncateTextToWidth(int maxWidth, void* font);
// The nine-piece dialog frame; width and height are rounded up to 16 and at least 32.
void DrawDialogFrame(int width, int height, int x, int y);
// A HUD panel at (x, y) in screen units (width and height in EDX and ECX in the original, at least 32 / divisor);
// the corners are 16 / divisor (EAX).
void kHudPanel(int x, int y, int width, int height, int divisor);
int AddOrUpdateOldEventLog(int a1, int locationLo, int flags);
// A remark in the sound group at the level (eRemarkLevel, core/Remarks.h).
bool OutputSoundRemarksF(int level, const char* format, ...);
char FUN_00488880();
// Posts audio command 9 for sound soundId; sound is a sound handle's address or NULL.
char UnkPlaySound1(int* sound, int a2, int a3, int soundId, int a5, int a6, float a7);
// TODO(handoff): remove when game/CityQueries.cpp passes the handle as a pointer (the other int calls are all 0, NULL)
inline char UnkPlaySound1(int sound, int a2, int a3, int soundId, int a5, int a6, float a7)
{
    return UnkPlaySound1((int*)sound, a2, a3, soundId, a5, a6, a7);
}
unsigned int FUN_004889c0(int* sound, int a2, int a3, int a4, int a5, float a6, int a7);
// Plays sound soundId at a position in the scene (map units); -1 for the unused ints, gain -1.0f for the default.
void UnkAudio1(int soundId, NiPoint3 position, int a3, int a4, int a5, int a6, int a7, float gain, int a9);
// Plays sound soundId at a position in the scene; the handle goes to *sound.
double FUN_00488b00(int* sound, int soundId, NiPoint3 position, int a4, int a5, int a6, int a7, float a8, int a9);
char FUN_00488b80();
unsigned int FUN_00488c30(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8);
unsigned int FUN_00488ce0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8);
int FUN_00488d90(int a1, char a2, float a3, int a4, int a5, int a6, int a7, int a8, int a9);
int FUN_00488df0(int a1, char a2, float a3, float a4, float a5, int a6, int a7, int a8, int a9);
// Posts audio command 0x14 for the sound id (the maroon and prison scenes post it for the sound they posted command
// 0x13 for each frame).
void FUN_00488e50(int soundId, float a2);
void FUN_00488ed0(float value);
bool FUN_00488f40(int a1);
unsigned int FUN_00488fc0(unsigned int a1, unsigned int a2, unsigned int a3);
// Posts audio command 0x19 for the sound handle of the record (the battle calls it with -1.0f as a cannonball
// lands or hits, then sets the handle to -1).
void FUN_00489040(void* soundRecord, int handle, float a3);
// Posts audio command 0x1e for the sound handle (FUN_00489130 posts 0x1f, the stop).
void FUN_004890c0(int* sound);
// Stops the sound playing on the handle.
void FUN_00489130(int* sound);
unsigned int FUN_004891a0(unsigned int a1);
bool FUN_00489210(int a1);
int FUN_00489280(char a1, size_t MaxCount);  // __stdcall
void** string_appendS(void** ppssDest, void** ppssSrc);

#endif
