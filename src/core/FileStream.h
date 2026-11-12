// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef CORE_FILESTREAM_H
#define CORE_FILESTREAM_H

#include "game/GameTypes.h"

bool OutputGamepadRemarksF2(char* psFormat, ...);
int FUN_004f02c0(unsigned int a1, unsigned int a2);  // __fastcall
int FUN_004f0320(unsigned int a1, unsigned int a2);  // __fastcall
int FUN_004f0420();
int FUN_004f0560(int a1);
int FUN_004f0af0(float a1, float a2);
int FUN_004f0ba0();
char OutputRemarksF(int a1, char* psFormat, ...);
int stream_close(stream* this_);  // __thiscall
int stream_openFile(stream* pStream, char* psFilePath, eFileMode mode, eFileFlags flags, int bufferSize);  // __thiscall
char FUN_004f0f80();
char FUN_004f0fd0();
char FUN_004f10a0();
unsigned long stream_read(stream* this_, void* pDest, unsigned long byteCount);  // __thiscall
unsigned long virtualStream_readFromFile(void* pBuffer, unsigned long byteCount, stream* pStream);
unsigned long stream_write(stream* this_, void* pData, unsigned long byteCount);  // __thiscall
int FUN_004f1220(int lDistanceToMove, unsigned long dwMoveMethod);  // lDistanceToMove is LONG; __stdcall
char FUN_004f1280();
char FUN_004f12d0();
bool DoesPathExist(char* psPath);
int FUN_004f1370(const char* lpNewFileName, const char* lpExistingFileName);  // __fastcall
void* ReadAllBytes(char* psFilePath, eFileFlags fileFlags);
void** GetUserGameDirectory(void** pssDest);
virtualStream* virtualStream1_ctor(virtualStream* this_, stream* pStream, int bufferSize);
void virtualStream1_dtor(virtualStream* this_, int a2);  // __thiscall
void virtualStream1_flush(virtualStream* this_);  // __thiscall
void stream_setFilePath(stream* this_, char* psFilePath);

#endif
