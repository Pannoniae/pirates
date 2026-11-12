#ifndef GAME_EVENTLOG_H
#define GAME_EVENTLOG_H

#include "game/GameTypes.h"

// g_eventLog keeps the last EVENT_LOG_CAPACITY entries; once it is full the oldest is dropped.
static const int EVENT_LOG_CAPACITY = 1000;

// What FormatLogbookEntry reports about the entry it formatted.
enum eLogbookImportance
{
    LI_News = 0,
    LI_PlayerDeed = 1,
    LI_Montalban = 2,
};

void DrawHudTextRight(const char* text, int x, int y, int colour, void* font);
int AddLogEvent(char eventType, int arg1, int arg2, int arg3);
void DescribeLogEvent(int eventIndex);
void FormatLogbookEntry(int arg1, int eventIndex, int arg2, int arg3, int* pImportance);
void ShowLogbookPage(int backdrop, char* backgroundImage, int showTypes, int unhideTypes, int x);

#endif
