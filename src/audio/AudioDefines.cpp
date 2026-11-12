#include "audio/AudioDefines.h"

#include <string.h>

#include "audio/AudioSystem.h"

// AudioDefines.csv's columns, found by their headers in row 0.
enum eAudioDefinesColumn {
    ADC_SoundId = 0,
    ADC_Filename = 1,
    ADC_LoadType = 2,
    ADC_Compressed = 3,
    ADC_FirstContext = 4,  // one column per eSoundContext
    ADC_COUNT = ADC_FirstContext + SC_COUNT,
};

// The type lists after the sounds: each list is a column, the header row names them.
enum eAudioTypeListColumn {
    ATC_ContextTypes = 0,
    ATC_SoundTypes = 1,
    ATC_PositionTypes = 2,
    ATC_ScriptTypes = 3,
    ATC_SoundLoadTypes = 4,
};

enum {
    // the sounds from row 1, an empty row, the type lists' header row, the lists
    AUDIO_DEFINES_ROW_COUNT = 1 + SOUND_DEFINE_COUNT + 2 + CONTEXT_TYPE_COUNT,
    AUDIO_TYPE_LIST_FIRST_ROW = 1 + SOUND_DEFINE_COUNT + 2,
};

// Audio2DScripts.csv's columns, found by their headers in row 0.
enum eAudio2DScriptsColumn {
    A2C_ScriptId = 0,
    A2C_SoundId = 1,
    A2C_SoundType = 2,
    A2C_MinVolume = 3,
    A2C_MaxVolume = 4,
    A2C_PitchChangeDown = 5,
    A2C_PitchChangeUp = 6,
    A2C_MinLeftPan = 7,
    A2C_MaxLeftPan = 8,
    A2C_MinRightPan = 9,
    A2C_MaxRightPan = 10,
    A2C_Looping = 11,
    A2C_MinTimeDelay = 12,
    A2C_MaxTimeDelay = 13,
    A2C_TaperForSoundtracks = 14,
    A2C_LengthOfSound = 15,
    A2C_COUNT = 16,
};

// A list of names from one column, count rows from firstRow, NULL-terminated.
static void ReadAudioNameList(const CsvTable& table, char** names, int firstRow, int count, int column) {
    int row;
    for (row = firstRow; row < firstRow + count; row++) {
        strcpy(names[row - firstRow], table.Get(row, column));
    }
    names[row - firstRow] = NULL;
}

static char** NewAudioNameList(int count) {
    char** names = new char*[count + 1];
    for (int i = 0; i < count; i++) {
        names[i] = new char[AUDIO_NAME_SIZE];
    }
    return names;
}

bool LoadAudioDefines() {
    CsvTable table(AUDIO_DEFINES_ROW_COUNT, ADC_COUNT, true);
    if (!table.Load("AudioDefines.csv")) {
        return false;
    }

    int columns[ADC_COUNT];
    int i;
    for (i = 0; i < ADC_COUNT; i++) {
        columns[i] = -1;
    }
    for (int column = 0; column < table.m_columnCount; column++) {
        if (_stricmp(table.Get(0, column), "Global Sound ID") == 0) {
            columns[ADC_SoundId] = column;
        } else if (_stricmp(table.Get(0, column), "Filename") == 0) {
            columns[ADC_Filename] = column;
        } else if (_stricmp(table.Get(0, column), "Load Type") == 0) {
            columns[ADC_LoadType] = column;
        } else if (_stricmp(table.Get(0, column), "Is Compressed") == 0) {
            columns[ADC_Compressed] = column;
        } else if (_stricmp(table.Get(0, column), "In Generic") == 0) {
            columns[ADC_FirstContext + SC_Generic] = column;
        } else if (_stricmp(table.Get(0, column), "In Town") == 0) {
            columns[ADC_FirstContext + SC_Town] = column;
        } else if (_stricmp(table.Get(0, column), "In ShipBattle") == 0) {
            columns[ADC_FirstContext + SC_ShipBattle] = column;
        } else if (_stricmp(table.Get(0, column), "In Sailing") == 0) {
            columns[ADC_FirstContext + SC_Sailing] = column;
        } else if (_stricmp(table.Get(0, column), "In Duel Deck0") == 0) {
            columns[ADC_FirstContext + SC_DuelDeck0] = column;
        } else if (_stricmp(table.Get(0, column), "In Duel Deck1") == 0) {
            columns[ADC_FirstContext + SC_DuelDeck1] = column;
        } else if (_stricmp(table.Get(0, column), "In Duel Deck2") == 0) {
            columns[ADC_FirstContext + SC_DuelDeck2] = column;
        } else if (_stricmp(table.Get(0, column), "In Duel Pool0") == 0) {
            columns[ADC_FirstContext + SC_DuelPool0] = column;
        } else if (_stricmp(table.Get(0, column), "In Duel Pool1") == 0) {
            columns[ADC_FirstContext + SC_DuelPool1] = column;
        } else if (_stricmp(table.Get(0, column), "In Duel Tavern") == 0) {
            columns[ADC_FirstContext + SC_DuelTavern] = column;
        } else if (_stricmp(table.Get(0, column), "In Duel Rampart") == 0) {
            columns[ADC_FirstContext + SC_DuelRampart] = column;
        } else if (_stricmp(table.Get(0, column), "In Dance") == 0) {
            columns[ADC_FirstContext + SC_Dance] = column;
        } else if (_stricmp(table.Get(0, column), "In Carib") == 0) {
            columns[ADC_FirstContext + SC_Carib] = column;
        } else if (_stricmp(table.Get(0, column), "In LandBattle") == 0) {
            columns[ADC_FirstContext + SC_LandBattle] = column;
        } else if (_stricmp(table.Get(0, column), "In DuelCapt1") == 0) {
            columns[ADC_FirstContext + SC_DuelCapt1] = column;
        } else if (_stricmp(table.Get(0, column), "In DuelCapt2") == 0) {
            columns[ADC_FirstContext + SC_DuelCapt2] = column;
        } else if (_stricmp(table.Get(0, column), "In DuelCapt3") == 0) {
            columns[ADC_FirstContext + SC_DuelCapt3] = column;
        } else if (_stricmp(table.Get(0, column), "In DuelCapt4") == 0) {
            columns[ADC_FirstContext + SC_DuelCapt4] = column;
        } else if (_stricmp(table.Get(0, column), "In DuelPir1") == 0) {
            columns[ADC_FirstContext + SC_DuelPir1] = column;
        } else if (_stricmp(table.Get(0, column), "In DuelPir2") == 0) {
            columns[ADC_FirstContext + SC_DuelPir2] = column;
        } else if (_stricmp(table.Get(0, column), "In DuelUber") == 0) {
            columns[ADC_FirstContext + SC_DuelUber] = column;
        } else if (_stricmp(table.Get(0, column), "In Mansion Generic") == 0) {
            columns[ADC_FirstContext + SC_MansionGeneric] = column;
        } else if (_stricmp(table.Get(0, column), "In Mansion Dau") == 0) {
            columns[ADC_FirstContext + SC_MansionDau] = column;
        } else if (_stricmp(table.Get(0, column), "In Mansion Gov") == 0) {
            columns[ADC_FirstContext + SC_MansionGov] = column;
        } else if (_stricmp(table.Get(0, column), "In Tavern") == 0) {
            columns[ADC_FirstContext + SC_Tavern] = column;
        } else if (_stricmp(table.Get(0, column), "In Tavern Speech") == 0) {
            columns[ADC_FirstContext + SC_TavernSpeech] = column;
        } else if (_stricmp(table.Get(0, column), "In Tavern Strange") == 0) {
            columns[ADC_FirstContext + SC_TavernStrange] = column;
        } else if (_stricmp(table.Get(0, column), "In Opening") == 0) {
            columns[ADC_FirstContext + SC_Opening] = column;
        }
    }
    for (i = 0; i < ADC_COUNT; i++) {
        if (columns[i] == -1) {
            return false;
        }
    }

    g_audioSystem.m_soundIdNames = new char*[SOUND_DEFINE_COUNT + 1];
    SoundDefine* defines = new SoundDefine[SOUND_DEFINE_COUNT];
    for (i = 0; i < SOUND_DEFINE_COUNT; i++) {
        g_audioSystem.m_soundIdNames[i] = new char[AUDIO_NAME_SIZE];
    }
    g_audioSystem.m_contextNames = new char*[CONTEXT_TYPE_COUNT + 1];
    int* contextMasks = new int[SC_COUNT];
    for (i = 0; i < SC_COUNT; i++) {
        g_audioSystem.m_contextNames[i] = new char[AUDIO_NAME_SIZE];
        contextMasks[i] = 1 << i;
    }
    VolumeChannel* channels = new VolumeChannel[VC_COUNT];
    g_audioSystem.m_soundTypeNames = NewAudioNameList(SOUND_TYPE_COUNT);
    // Every channel but the master is scaled by the master.
    for (i = 0; i < VC_COUNT; i++) {
        channels[i].m_volume = 1.0f;
        channels[i].m_parent = NULL;
        if (i != VC_Master) {
            channels[i].Chain(channels);
            channels[i].m_volume = 1.0f;
        }
    }
    g_audioSystem.m_channels = channels;
    g_audioSystem.m_channelCount = VC_COUNT;
    g_audioSystem.m_positionTypeNames = NewAudioNameList(POSITION_TYPE_COUNT);
    g_audioSystem.m_scriptTypeNames = NewAudioNameList(SCRIPT_TYPE_COUNT);
    g_audioSystem.m_loadTypeNames = NewAudioNameList(SOUND_LOAD_TYPE_COUNT);
    // The load types first: the sounds look theirs up by name.
    ReadAudioNameList(table, g_audioSystem.m_loadTypeNames, AUDIO_TYPE_LIST_FIRST_ROW, SOUND_LOAD_TYPE_COUNT,
                      ATC_SoundLoadTypes);

    int row;
    for (row = 1; row < 1 + SOUND_DEFINE_COUNT; row++) {
        SoundDefine& define = defines[row - 1];
        strcpy(g_audioSystem.m_soundIdNames[row - 1], table.Get(row, columns[ADC_SoundId]));
        strcpy(define.filename, table.Get(row, columns[ADC_Filename]));
        define.loadType = g_audioSystem.FindLoadType(table.Get(row, columns[ADC_LoadType]));
        define.compressed = CsvTable_GetInt(table, row, columns[ADC_Compressed]) != 0;
        define.contexts = 0;
        for (int context = 0; context < SC_COUNT; context++) {
            if (CsvTable_GetInt(table, row, columns[ADC_FirstContext + context]) != 0) {
                define.contexts += contextMasks[context];
            }
        }
    }
    g_audioSystem.m_soundIdNames[row - 1] = NULL;

    int headerRow = row + 1;
    if (_stricmp(table.Get(headerRow, ATC_ContextTypes), "Context Types") != 0 ||
        _stricmp(table.Get(headerRow, ATC_SoundTypes), "Sound Types") != 0 ||
        _stricmp(table.Get(headerRow, ATC_PositionTypes), "Position Types") != 0 ||
        _stricmp(table.Get(headerRow, ATC_ScriptTypes), "Script Types") != 0 ||
        _stricmp(table.Get(headerRow, ATC_SoundLoadTypes), "Sound Load Types") != 0) {
        return false;
    }
    ReadAudioNameList(table, g_audioSystem.m_contextNames, headerRow + 1, CONTEXT_TYPE_COUNT, ATC_ContextTypes);
    ReadAudioNameList(table, g_audioSystem.m_soundTypeNames, headerRow + 1, SOUND_TYPE_COUNT, ATC_SoundTypes);
    ReadAudioNameList(table, g_audioSystem.m_positionTypeNames, headerRow + 1, POSITION_TYPE_COUNT,
                      ATC_PositionTypes);
    ReadAudioNameList(table, g_audioSystem.m_scriptTypeNames, headerRow + 1, SCRIPT_TYPE_COUNT, ATC_ScriptTypes);

    if (defines == NULL) {
        return false;
    }
    g_audioSystem.m_soundDefines = defines;
    g_audioSystem.m_soundDefineCount = SOUND_DEFINE_COUNT;
    if (contextMasks == NULL) {
        return false;
    }
    g_audioSystem.m_contextMasks = contextMasks;
    g_audioSystem.m_contextCount = SC_COUNT;
    return true;
}

bool LoadAudio2DScripts() {
    CsvTable table(1 + SCRIPT2D_COUNT, A2C_COUNT, true);
    if (!table.Load("Audio2DScripts.csv")) {
        return false;
    }

    int columns[A2C_COUNT];
    int i;
    for (i = 0; i < A2C_COUNT; i++) {
        columns[i] = -1;
    }
    for (int column = 0; column < table.m_columnCount; column++) {
        if (_stricmp(table.Get(0, column), "Script ID") == 0) {
            columns[A2C_ScriptId] = column;
        } else if (_stricmp(table.Get(0, column), "Sound ID") == 0) {
            columns[A2C_SoundId] = column;
        } else if (_stricmp(table.Get(0, column), "Sound Type") == 0) {
            columns[A2C_SoundType] = column;
        } else if (_stricmp(table.Get(0, column), "Min Volume") == 0) {
            columns[A2C_MinVolume] = column;
        } else if (_stricmp(table.Get(0, column), "Max Volume") == 0) {
            columns[A2C_MaxVolume] = column;
        } else if (_stricmp(table.Get(0, column), "Pitch Change Down") == 0) {
            columns[A2C_PitchChangeDown] = column;
        } else if (_stricmp(table.Get(0, column), "Pitch Change Up") == 0) {
            columns[A2C_PitchChangeUp] = column;
        } else if (_stricmp(table.Get(0, column), "Min Left Pan") == 0) {
            columns[A2C_MinLeftPan] = column;
        } else if (_stricmp(table.Get(0, column), "Max Left Pan") == 0) {
            columns[A2C_MaxLeftPan] = column;
        } else if (_stricmp(table.Get(0, column), "Min Right Pan") == 0) {
            columns[A2C_MinRightPan] = column;
        } else if (_stricmp(table.Get(0, column), "Max Right Pan") == 0) {
            columns[A2C_MaxRightPan] = column;
        } else if (_stricmp(table.Get(0, column), "Looping") == 0) {
            columns[A2C_Looping] = column;
        } else if (_stricmp(table.Get(0, column), "Min Time Delay") == 0) {
            columns[A2C_MinTimeDelay] = column;
        } else if (_stricmp(table.Get(0, column), "Max Time Delay") == 0) {
            columns[A2C_MaxTimeDelay] = column;
        } else if (_stricmp(table.Get(0, column), "Taper For Soundtracks") == 0) {
            columns[A2C_TaperForSoundtracks] = column;
        } else if (_stricmp(table.Get(0, column), "Length Of Sound") == 0) {
            columns[A2C_LengthOfSound] = column;
        }
    }
    for (i = 0; i < A2C_COUNT; i++) {
        if (columns[i] == -1) {
            return false;
        }
    }

    Script2D* scripts = new Script2D[SCRIPT2D_COUNT];
    g_audioSystem.m_script2DNames = NewAudioNameList(SCRIPT2D_COUNT);
    int row;
    for (row = 1; row < table.m_rowCount; row++) {
        strcpy(g_audioSystem.m_script2DNames[row - 1], table.Get(row, columns[A2C_ScriptId]));
        Script2D& script = scripts[row - 1];
        script.id = row - 1;
        script.soundType = g_audioSystem.FindSoundType(table.Get(row, columns[A2C_SoundType]));
        script.soundId = g_audioSystem.FindSoundId(table.Get(row, columns[A2C_SoundId]));
        script.minVolume = CsvTable_GetInt(table, row, columns[A2C_MinVolume]);
        script.maxVolume = CsvTable_GetInt(table, row, columns[A2C_MaxVolume]);
        script.pitchChangeDown = CsvTable_GetInt(table, row, columns[A2C_PitchChangeDown]);
        script.pitchChangeUp = CsvTable_GetInt(table, row, columns[A2C_PitchChangeUp]);
        script.minLeftPan = CsvTable_GetInt(table, row, columns[A2C_MinLeftPan]);
        script.maxLeftPan = CsvTable_GetInt(table, row, columns[A2C_MaxLeftPan]);
        script.minRightPan = CsvTable_GetInt(table, row, columns[A2C_MinRightPan]);
        script.maxRightPan = CsvTable_GetInt(table, row, columns[A2C_MaxRightPan]);
        script.looping = CsvTable_GetInt(table, row, columns[A2C_Looping]) != 0;
        script.minTimeDelay = CsvTable_GetInt(table, row, columns[A2C_MinTimeDelay]);
        script.maxTimeDelay = CsvTable_GetInt(table, row, columns[A2C_MaxTimeDelay]);
        script.taperForSoundtracks = CsvTable_GetInt(table, row, columns[A2C_TaperForSoundtracks]) != 0;
        script.lengthOfSound = CsvTable_GetInt(table, row, columns[A2C_LengthOfSound]);
    }
    g_audioSystem.m_script2DNames[row - 1] = NULL;
    g_audioSystem.m_script2DCount = SCRIPT2D_COUNT;
    g_audioSystem.m_scripts2D = scripts;
    return true;
}
