#ifndef AUDIO_AUDIODEFINES_H
#define AUDIO_AUDIODEFINES_H

#include <stdlib.h>

#include "core/CsvTable.h"

// The definition tables the audio system is set up from (AudioDefines.csv, Audio2DScripts.csv), read into
// g_audioSystem's tables and name lists.

// The contexts a sound can be loaded in: AudioDefines.csv's "In ..." columns, in order. A context's bit is
// 1 << context (AudioSystem::m_contextMasks).
enum eSoundContext {
    SC_Generic = 0,
    SC_Town = 1,
    SC_ShipBattle = 2,
    SC_Sailing = 3,
    SC_DuelDeck0 = 4,
    SC_DuelDeck1 = 5,
    SC_DuelDeck2 = 6,
    SC_DuelPool0 = 7,
    SC_DuelPool1 = 8,
    SC_DuelTavern = 9,
    SC_DuelRampart = 10,
    SC_Dance = 11,
    SC_Carib = 12,
    SC_LandBattle = 13,
    SC_DuelCapt1 = 14,
    SC_DuelCapt2 = 15,
    SC_DuelCapt3 = 16,
    SC_DuelCapt4 = 17,
    SC_DuelPir1 = 18,
    SC_DuelPir2 = 19,
    SC_DuelUber = 20,
    SC_MansionGeneric = 21,
    SC_MansionDau = 22,
    SC_MansionGov = 23,
    SC_Tavern = 24,
    SC_TavernSpeech = 25,
    SC_TavernStrange = 26,
    SC_Opening = 27,
    SC_COUNT = 28,
};

enum {
    AUDIO_NAME_SIZE = 32,  // each name in the name lists
    SOUND_DEFINE_COUNT = 485,
    SCRIPT2D_COUNT = 310,
    // AudioDefines.csv after the sounds: an empty row, the type lists' header, and the lists by column
    SOUND_LOAD_TYPE_COUNT = 3,
    CONTEXT_TYPE_COUNT = SC_COUNT,
    SOUND_TYPE_COUNT = 5,
    POSITION_TYPE_COUNT = 12,
    SCRIPT_TYPE_COUNT = 4,
};

// One row of AudioDefines.csv; the index is the sound id.
struct SoundDefine {
    char filename[64];
    int loadType;  // index into m_loadTypeNames, -1 for none
    int contexts;  // the bits of the contexts it is loaded in
    bool compressed;
};

// One row of Audio2DScripts.csv; the index is the script id.
struct Script2D {
    int id;
    int soundId;
    int soundType;
    int minVolume;
    int maxVolume;
    int pitchChangeDown;
    int pitchChangeUp;
    int minLeftPan;
    int maxLeftPan;
    int minRightPan;
    int maxRightPan;
    bool looping;
    int minTimeDelay;
    int maxTimeDelay;
    bool taperForSoundtracks;
    int lengthOfSound;
};

bool LoadAudioDefines();
bool LoadAudio2DScripts();

// For core/CsvTable.h (after consolidation): a CsvTable member that every caller inlines. With m_unk4 set a missing
// cell reads as 0; without it, the missing cell goes to atoi as NULL.
// TODO(handoff): remove when the audio files call CsvTable::GetInt.
inline int CsvTable_GetInt(const CsvTable& table, int row, int column) {
    return table.GetInt(row, column);
}

#endif
