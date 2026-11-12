// The game's data globals, seeded from the IDA database (tools/types/mkheader.py, tools/plan/headers.py).
// Shared by every unit and owned by the lead: a worker that needs a field renamed, retyped or added
// says so in its report.
#pragma once
#include "game/GameTypes.h"

class FileStream;
class FpkArchive;
class GameApp;
class Mutex;
class StringTable;
class TextFormatter;
class Thread;
class TlsSlot;
struct AssetIndex;
struct Crc32Table;
template <class T> class NiTArray;
template <class TVAL> class NiTStringMap;
template <class T> class NiPointer;
class NiCamera;
class LandscapeManager;
class NiLight;
class NiNode;
class NiTexture;
class PauseMenu;
class SceneModel;
struct OldPlayerData;
struct UnkSceneTriple;
struct UnkSkyDome;
struct UnkSkyObject;

// g_emptysStr and g_emptyStr, the shared empty string, are declared in core/String.h (its inline code needs them).

extern void* _acmdln;
extern void* _adjust_fdiv;
extern char aEmpty2[1];
extern char aExclamation[3];
extern int g_daysPerMonth[12];
extern char aDoubleNewline[3];
extern char aRightParenNewLine[3];
extern char aSpaceNewline[3];
extern char aEllipsis[4];
extern int g_treasureShipCity;
extern int g_treasureShipCityIndex;
extern int g_treasureShipCities[13];
extern enum eDuelingSkill g_enemySpecialMove;
extern shipType g_shipTypes[27];
extern cityStats g_defaultCityStats[128];
extern int g_dirToXOffset[8];
extern int g_dir16ToXOffset[16];
extern int g_dirToYOffset[8];
extern int g_dir16ToYOffset[16];
extern int g_hintFlags;
extern int g_eraStartYear;
extern int g_windFromHeading;
extern char g_bShowMenuBox;
extern int g_mostRecentTopPirateDefeated;
extern int g_mostRecentTopPirateDefeatedOrdinal;
extern int g_defaultWindFromHeading;
extern int gc_unkDistDivisor;
extern int g_shotRanges[8];
extern int g_unkTargetShipIndex;
extern enum eShipBattleOutcome g_shipBattleOutcome;
extern int g_unkShotSpeed[3];
extern int g_bEscapingPrison;
extern double g_inputLogTimeScale;
extern int g_windowWidth3;
extern int g_windowHeight3;
extern int g_masterVolume;
extern int g_musicVolume;
extern int g_sfxVolume;
extern int g_danceVolume;
extern int g_waterDetail;
extern int g_worldDetail;
extern int g_objectDetail;
extern bool g_bFullscreen;
extern int g_msInMenu;
extern float g_attractAudioLevel;
extern char g_bEnableSound;
extern float g_gamma;
extern char g_bUseTerrainShader;
extern char g_bEnableShadows;
extern char g_bTrilinearFiltering;
extern char g_bKeypadSomething;
extern int g_unkShipIndex;
extern FileStream g_stream;  // 326610: the save game file
extern stringp g_playerName;  // 326638
extern stringp g_sTmpShipName;
extern char g_bInitializeQpCounter;
extern char* g_ageSkins[3];
extern void* g_pD3D;
extern void* g_pfDirect3DCreate9;
extern int g_talkedToInTavern;
extern int g_curSpecialItemOffered;
extern int g_curUpgradeOffered;
extern int g_curRecruitableMen;
extern int g_curCityPrices[7];
extern int g_curCityPrevStock[7];
extern int g_curCityStock[7];
extern int g_bLoadingSave;
extern int g_lastCityVisited;
extern int g_duelLocation;
extern char g_featureMap[135366];
extern unsigned short g_heightMap[135366];
extern ship g_ships[256];
extern int g_unkCityTimes[128];
extern int g_unkWindSpeed;
extern int g_unkZoomLevel;
extern int g_logEventCount;
extern int g_unkDisplayedMessage;
extern int g_unkDistToTargetInShipBattle;
extern int g_elapsedYears;
extern int g_elapsedGameTicks;
extern int g_difficulty;
extern unsigned int g_gameFlags;
extern enum eWarPeace g_warPeace[64];
extern int g_windowHeight2;
extern int g_windowWidth2;
extern mapQuest g_mapQuests[4];
extern landingParty g_landingParty;
extern deliveryMission g_deliveryMissions[16];
extern mission g_missions[64];
extern cityLocation g_cityLocations[128];
extern city g_cities[128];
extern int g_avgMajorCityPopulationLevel;
extern villianQuest g_villainQuests[32];
extern topPirate g_topPirates[10];
extern oldLogEvent g_oldEventLog[256];
extern logEntry g_eventLog[1000];
extern playerData g_player;
extern char g_strBuffer[4096];
extern char g_strBuffer2[4096];
extern bool g_bShow2D3DStreamStats;
extern bool g_bShowBuildVersion;
extern bool g_bShowFPS;
extern bool g_bShowTextureStats;
extern bool g_bShowMemoryStats;
extern NiTStringMap<int>* g_inputMap2;  // 46bb58
extern NiTStringMap<int>* g_inputMap1;  // 46bb5c
extern int g_lastVKeyPressed;
extern int g_lastCharTyped;
extern int g_marriageCityIndex;
extern int g_playersInitialCity;
extern int g_landExpedition_yPosLo;
extern int g_landExpedition_xPosLo;
extern int g_unkCapturedStock[7];
extern int g_unkHeading;
extern int g_unkNVisible;
extern int g_playerYPosLo;
extern int g_playerXPosLo;
extern int g_unkShipIndexes2[29];
extern int g_unkShipIndexes[29];
extern int g_unkShipClasses[20];
extern int g_unkTimeMs;
extern int g_unkSMCalled;
extern int g_unkSMCalls;
extern int g_unkStormYMed[3];
extern int g_unkStormXMed[3];
extern int g_unkShipHeading;
extern int g_unkCityIndex1;
extern int g_unkShipIndex1;
extern int g_unkDistToTargetInShipBattle2;
extern int g_unkPlayerYMed;
extern int g_unkPlayerXMed;
extern cannonBall g_cannonBalls[192];
extern battleShip g_battleShips[8];
extern char g_bOutOfPrison;
extern int g_unkFlagshipDistMedToStorm;
extern int g_unkFlagshipStormDistLevel;
extern int g_elapsedScaledInputLogTimeMs;
extern int g_currentScaledInputLogTimeMs;
extern double g_elapsedScaledInputLogTimeSecs;
extern double g_elapsedInputLogTimeSecs;
extern double g_previousInputLogTimeSecs;
extern double g_currentScaledInputLogTimeSecs;
extern enum eInputLoggingMode g_inputLoggingMode;
extern void* g_pFile;
extern double g_elapsedSeconds;
extern gamepads g_gamepads;
extern unsigned int g_watchdogWarningIndex;
extern int g_nWatchdogChecks;
extern int g_watchdogPriority;
extern char g_bUpdate;
extern LARGE_INTEGER g_qpCounter2;
extern LARGE_INTEGER g_qpFrequency2;
extern char g_bSkipIntro;
extern enum ePlayerSkill g_playerSkill;
extern int g_windOffset;
extern int g_windOffsetChangeRate;
extern int g_mostRecentTopPirateDefeatedCountdown;
extern char g_transientMessageLife;
extern int g_nFoodTenthTonsExtra;
extern int g_bRealShipBattle;
extern int g_sneakHints;
extern int g_unkSneak1;
extern int g_maxDolphins;
extern int g_dolphinFreq;
extern int g_dolphinsStartAt;
extern int g_maxGulls;
extern int g_gullFreq;
extern int g_gullsEndAt;
extern int g_inputLogTimeStampIndex;
extern char g_bSkipMovie;
extern char g_bCanadian;
extern int g_windowWidth;
extern int g_windowHeight;
extern int g_windowWidth4;
extern char g_bSafeMode;
extern char g_bQuitting;
extern char g_bRecreateConfigFile;
extern char g_bIsSlowMachine;
extern char g_bCreateFNT;
extern char g_bAllowScreenshots;
extern char g_bPrintScreenPressed;
extern char g_bDebugShaders;
extern char g_bUseGameSpy;
extern char g_bEnableDebugKeys;
extern char g_bEnableAdvLighting;
extern char g_bDisableShaders;
extern stringp g_topPirateNames[10];
extern stringp g_evilNames[3];
extern stringp g_criminalNames[5];
extern char g_unkCannonBallArr[576];
extern stringp g_shipNames[960];
extern stringp g_playerShipNames[8];
extern stringp g_cityNames[128];
extern TextFormatter g_struct1;  // 4e9f58: the text formatter
extern int g_mouseDown;
extern LARGE_INTEGER g_qpCounter;
extern LARGE_INTEGER g_qpFrequency;
extern int g_lastSystemTicksMs;
extern int g_bLastSystemTicksMsInitialized;
extern int g_lastWatchdogTime;
extern int g_bWatchdogInitialized;

// Added by the lead from the first wave's reports (rva 460b68: the live city table; the database had only its
// first field as a symbol).
extern cityStats g_cityStats[128];

// ---- Core (added by the consolidation pass from the core units' local declarations)

// Remarks (core/Remarks.h).
extern void (*g_remarkWriter)(const char* text, int level);  // 3264d4; OutputRemarkToDebugger by default
extern const char* g_mainRemarkGroup;                        // 3264d8
extern unsigned int g_remarkGroupCount;                      // 3264dc
extern const char* g_remarkGroups[32];                       // 3264e0
extern const char* g_iniParserRemarkGroup;                   // 326564
// Two bits per registered group: the highest level of remark that group still prints.
extern unsigned __int64 g_remarkLevels;  // 4cace8
extern int g_bOutputRemarks;             // 4cacf0

// Threads (core/Thread.h).
extern TlsSlot g_threadSlot;  // 326c24: each game thread's Thread object (NULL on threads the game did not start)
extern Thread* g_firstThread;  // 4cacf4: the first Thread created; the creating thread is not a game thread

// Files and assets (core/FileStream.h, core/AssetIndex.h, core/StringTable.h).
extern String g_emptyString;         // 326c14: the folder name of an asset entry without one
extern Mutex g_assetMutex;           // 326c18: held while the asset indexes or an asset stream's archive are used
extern String g_numberText;          // 326c20
extern Mutex g_fileMutex;            // 326c2c: held while a string table or a file copy job reads or writes
extern Crc32Table g_assetNameCrc;    // 326c38: the table asset names are hashed with
extern NiTArray<AssetIndex*>* g_pAssetIndexes;  // 4cacdc: the mounted indexes, searched last mounted first
extern AssetIndex* g_pBaseAssetIndex;           // 4cace0
extern LONG g_openAssetStreams;                 // 4cace4
// When set, asset entries are named by their path under the virtual root instead of by their file name, and a path
// with a folder in it is looked up in the asset indexes before the disk.
extern bool g_assetsByPath;                         // 4cacf8
extern NiTArray<StringTable*>* g_openStringTables;  // 4cad00
extern StringTable* g_pStringTable;                 // 4cad04: the current string table
extern int g_tempFileCount;                         // 4cad08

// The application (platform/Application.h, platform/Gamepad.h).
extern GameApp* g_pApp;                 // 4cacd4
extern HCURSOR g_hWaitCursor;           // 4cacd8 (the database's g_hInstance)
extern int g_playerGamepadPorts[2];     // 4caba8: each player's pad, port + 1, or 0
extern char g_bGamepadReconnectActive;  // 4cacc1

// ---- Game (added by the consolidation pass from the game units' local declarations; names and types agree with
// the "For game/GameGlobals.h" blocks the wave-3 lanes left in their headers)

// The map: by map cell, x * MAP_HEIGHT + y (game/GameState.h).
extern signed char g_distFromLandMap[135366];  // 32cd80
extern unsigned char g_mapFlags[135366];       // 34de48
extern signed char g_landCountMap[135366];     // 3b10a0

// Screens (PushScreenState / PopScreenState, game/GameState.h).
extern int g_screenId;          // 3263bc
extern int g_screenDepth;       // 326a84
extern int g_screenStack[100];  // 3268f4

extern int kTick;                  // 45a154: a monotonic sailing tick
extern int g_bBattleActive;        // 45a118
extern int g_unkPersistedValue;    // 45a160
extern short kRegionN;             // 46c330
extern int g_inputLogTimerCounter; // 4c84b8
extern OldPlayerData g_oldPlayer;  // 32c6b8
extern char g_noticeText[256];     // 476bf8 (the database's NoticeText; the next global is at 476cf8)

// Ships and cities.
extern int g_traderShipTypes[32];               // 322988: [good - GT_Luxuries][nation][at war], 8 per good
extern char g_cityRanks[2][2][2];               // 323b00
extern signed char g_nationWarshipTypes[6][5];  // 3252d0
extern int g_avgMajorCitySophistication;        // 461b68 (the database's g_avgMajorCityPlayerFavor)
extern int g_avgMajorCityGarrisonLevel;         // 461b6c
extern int g_avgMajorCityWealthLevel;           // 461b70
extern int g_unkCapturedPrices[7];              // 4774fc
extern int g_unkLandingPartyObjects[];          // 477048

// Names (game/NameTables).
extern stringp g_locationNames[7 * 20];            // 4db678: 20 per nation, Spanish .. Jesuit
extern int g_locationNamesUsed[7];                 // 4ca938
extern stringp g_nationalPirateNames[16][4];       // 4cae00: [index][Spanish .. Dutch]
extern String g_unkPendingMessage;                 // 326808

// Battle, messages and the pending-hunter cue (game/CityQueries).
extern int g_bUnkShipBattleStarted;     // 3226f0
extern int g_unkBattleTimeOfDay;        // 3253b8 (not duel's g_timeOfDay at 4cabd4)
extern int g_unkBattleWindReset;        // 3255fc
extern int g_unkBadBattleOutcomeTimer;  // 4b98c4
extern int g_unkSpecialistChanceScale;  // 4b99a0
extern char g_bUnkPirateHunterActive;   // 4c73ba
extern char g_unkHunterGoneCue[];       // 4c8234
extern char g_bUnkHunterGoneCuePending; // 4c827c
extern char g_bUnkHunterGoneCueFlag;    // 4c827d
extern int g_unkPendingMessageKind;     // 4ca9d4
extern int g_framesToSkip;              // 4cac38: set to 1 after a screen closes
extern float g_unkMessageBoxAnchor;     // 4cac44

// Scenes, the camera, the HUD. Declared by the wave-3 lanes' headers, under the names used there, and not repeated
// here until the lead merges them: g_shipWakes (4c99d8) and g_spSceneRoot (4e9fe8) in render/Wake.h, g_pScreenShot
// (4c9de4) in render/ShipShaders.h, g_pWater (32cd74) in render/Water.h, g_pedia (4e8fe8) in pedia/Pedia.h.
extern LandscapeManager* g_pUnkCameraController;  // 32cd78: the landscape (terrain/LandscapeConfig.h)
extern UnkSceneTriple g_unkSceneTriple;          // 326ae8
extern String CustomSailName;                    // 326a88
extern String CustomFlagName;                    // 326a8c
extern void* g_pUnkInputDevice;                  // 3268dc
extern char g_unkSneakDestination;               // 4c6398
extern int g_unkTownSceneArg;                    // 4c8200
extern int g_menuHighlightSound;                 // 4c8278
extern int g_townSceneModelChoice;               // 4beb04
extern SceneModel* g_townSceneModel1;            // 4bec1c
extern SceneModel* g_townSceneModel0;            // 4bec20
extern int g_tavernMenuCursorY;                  // 32c640
extern int g_tavernMenuCursorX;                  // 32c644
extern int g_tavernHighlightMask;                // 32c648
extern NiLight* g_pUnkSceneLight0;               // 4c97c0
extern NiLight* g_pUnkSceneLight1;               // 4c97c4
extern short g_shipWakeAges[256];                // 4c97d8
extern void* WorldLabelManager;                  // 4c9dd8: the default font
extern void* g_pCurrentFont;                     // 4c9de0
extern UnkSkyObject* g_pUnkSkyObject;            // 4c9de8
extern UnkSkyDome* g_pUnkSkyDome;                // 4c9dec
extern char g_bUnkSceneLightsAttached;           // 4c9df4
extern SceneModel* g_fxLanternTemplate;          // 4caab8
extern SceneModel* g_fxCandleTemplate;           // 4caabc
extern int g_unkHudModelVariant;                 // 4cac00
extern PauseMenu* g_pPauseMenu;                  // 4cabe8
extern int g_unkHudModels[];                     // 4cdc98
extern int g_unkHudModelOffsetX;                 // 4cdccc
extern int g_unkHudModelOffsetY;                 // 4cdcd0
extern int MOUSE_MODE;                           // 46c35c
extern int kCursorX;                             // 4dc30c
extern int kCursorY;                             // 4dc310
extern NiPointer<NiTexture> PlayerFlagTex;       // 4e8fb4
extern NiPointer<NiTexture> PlayerSailLrgTex;    // 4e8fb8
extern NiCamera* g_pCamera;                      // 4e9fd8
extern NiPointer<NiNode> g_spUnkTimeOfDay;       // 4e9fe4
extern NiNode* g_pUnkWorldRoot;                  // 4e9fec
extern NiNode* g_pUnkLitNode;                    // 4e9ff4
extern NiNode* g_pUnkSceneNode2;                 // 4e9ffc
extern NiNode* g_pUnkSceneNode3;                 // 4ea000
