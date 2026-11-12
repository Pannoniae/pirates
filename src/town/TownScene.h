// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TOWN_TOWNSCENE_H
#define TOWN_TOWNSCENE_H

#include "game/GameTypes.h"

int FUN_00486990(int a1, int a2);  // returns HCURSOR
int FUN_00487200(unsigned int a1);  // __thiscall
unsigned int FUN_004874e0(unsigned int a1);
int FUN_00487850();
int FUN_00487990(void* a1, char a2);  // __thiscall
int WordWrap(int lineLength, int arg1);
char FUN_00487ce0();
int UnkDisplayMessage1(int a1);  // __thiscall
int FUN_00487fd0(int Src, int a2);
unsigned int FUN_004881b0(unsigned int a1, unsigned int a2);
unsigned int kHudPanel(unsigned int a1, unsigned int a2);
int AddOrUpdateOldEventLog(int a1, int locationLo, int flags);
bool OutputSoundRemarksF(char* psFormat, ...);
char FUN_00488880();
char UnkPlaySound1(int a1, int a2, int a3, int a4, int a5, int a6, float a7);
unsigned int FUN_004889c0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7);
void UnkAudio1(int a1, float xPosMed, float yPosMed, int a4, int a5, int a6, int a7, int a8, int a9, float a10, int a11);
double FUN_00488b00(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8, unsigned int a9, unsigned int a10, unsigned int a11);
char FUN_00488b80();
unsigned int FUN_00488c30(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8);
unsigned int FUN_00488ce0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8);
int FUN_00488d90(int a1, char a2, float a3, float a4, float a5, int a6, int a7, int a8, int a9);
int FUN_00488df0(int a1, char a2, float a3, float a4, float a5, int a6, int a7, int a8, int a9);
char FUN_00488e50(int a1, int a2);
unsigned int FUN_00488ed0(unsigned int a1);
bool FUN_00488f40(int a1);
unsigned int FUN_00488fc0(unsigned int a1, unsigned int a2, unsigned int a3);
double FUN_00489040(unsigned int a1, unsigned int a2, unsigned int a3);
unsigned int FUN_004890c0(unsigned int a1);
void FUN_00489130(int a1);
unsigned int FUN_004891a0(unsigned int a1);
bool FUN_00489210(int a1);
int FUN_00489280(char a1, size_t MaxCount);  // __stdcall
void** string_appendS(void** ppssDest, void** ppssSrc);

#endif
