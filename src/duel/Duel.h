#ifndef DUEL_DUEL_H
#define DUEL_DUEL_H

#include <NiColor.h>

#include "core/String.h"
#include "game/GameTypes.h"

class SceneModel;
template <class T> class NiPointer;

enum {
    DUEL_FIGHTER_COUNT = 2,
    // Duel's level arguments at or above these pick a military captain (rather than a merchant) and a villain.
    DUEL_MILITARY_LEVEL = 3,
    DUEL_VILLAIN_LEVEL = 5,
    // The nation argument for a pirate opponent.
    DUEL_NATION_PIRATE = 4,
    DUEL_SWORD_MODEL_COUNT = 11,
    // The duel's first sword model of a nation's guard: nation + this; any guard or captain: this + rand() % 5.
    DUEL_GUARD_SWORD_MODEL = 5,
    DUEL_INSTRUCTOR_SWORD_MODEL = 10,
    DUEL_PIRATE_CAPTAIN_COUNT = 8,
};

// Fighter 0 is the player (or the host in a two-player duel), fighter 1 the opponent.
struct DuelFighter {
    int move;
    int anim;
    int animTime;
    int x;                      // world position; the third coordinate is computed
    int y;
    int unk14;
    int deckPos;
    int unk1C;
    int queuedMove;             // -1: none
    int queuedMove2;            // -1: none
    int animLength;
    int unk2C;
    int unk30;
    int unk34;                  // -1 at the start
    int unk38;
    int level;                  // kept >= 0; higher is quicker
    int crew;
    unsigned int flags;
    unsigned int allowedMoves;  // bit per move
};
typedef char _check_size_DuelFighter[sizeof(DuelFighter) == 0x4C ? 1 : -1];

extern int g_duelWeapons[DUEL_FIGHTER_COUNT];
extern DuelFighter g_duelFighters[DUEL_FIGHTER_COUNT];
extern unsigned int g_duelMoveMask;     // both fighters' allowedMoves; 0: all moves
extern bool g_duelTwoPlayers;           // debug: fighter 1 is driven by input like fighter 0

// Written by u010's worker: the stage numbers are the duel-test menu's ("Select Stage...").
enum eDuelStage {
    DST_ShipDeck1 = 0,
    DST_ShipDeck2 = 1,
    DST_ShipDeck3 = 2,
    DST_GardenFountain = 3,
    DST_GardenPool = 4,
    DST_Tavern = 5,
    DST_Ramparts = 6,
};

// What a caller hands Duel besides its arguments. The three strings are destroyed by the out-of-line destructor at
// a610 (u005); HandleMissionOutcome sets text1, villain and unk1C.
struct DuelOptions {
    DuelOptions() : villain(0), unk18(0), unk1C(false) {}

    String text0;
    String text1;
    String text2;
    int villain;     // eVillain
    int unk10;
    int unk14;
    int unk18;
    bool unk1C;
    int unk20;       // the duel-test menu: 0 noon, 2 sunset, 3 night
};
typedef char _check_size_DuelOptions[sizeof(DuelOptions) == 0x24 ? 1 : -1];

extern int g_duelUnkCells[90];          // Duel's; RandomlyClearDuelCells zeroes about half of them
// The opponent's introduction (an animation of his .kfm); 0 for none, when the deck stages load the "_no_intro"
// model. 1 from the duel-test menu's "Select Character".
extern int g_duelIntro;
extern int g_duelOpponentLevel;         // Duel's opponent level argument, before the difficulty is added
extern int g_duelOpponentNation;        // Duel's nation argument; DUEL_NATION_PIRATE for a pirate
extern bool g_bDuelUberVillain;         // the opponent is Montalban's model ("uber_villain_")
extern bool g_bDuelBlackbeard;
extern int g_duelOpponentCaptain;       // the pirate captain's model (0 Henry Morgan .. 7), -1 for none
extern bool g_bDuelUnkFlag;
extern short g_swordWeapons[DUEL_SWORD_MODEL_COUNT];  // the weapon (g_duelWeapons) of each of g_swordModels

enum {
    // Or'ed into g_screenId while the duel runs.
    DUEL_SCREEN_ID = 0x80000027,
    // g_duelIntro when the player owns pistols (and the stage is not the garden).
    DUEL_INTRO_PISTOL = 0x130,
};

enum {
    // g_duelIntro's introductions: the pirate's swing aboard (DUEL_INTRO_PIRATE) and the pistol shots before a duel
    // (DUEL_INTRO_PISTOL) share their animations; the quest criminal's and the evil foreigner's in the tavern; the
    // ramparts villain's locket.
    DUEL_INTRO_PIRATE = 300,
    DUEL_INTRO_CRIMINAL = 0x82,
    DUEL_INTRO_FOREIGNER = 0x87,
    DUEL_INTRO_RAMPARTS = 0x259,
};

extern int g_duelUnkC0;                 // 0 at the start of a duel
extern int g_duelUnk70;                 // -1 at the start of a duel
extern int g_duelWaterLevel;            // the duel sets the water 150 below it
extern int g_duelUnk74;                 // fighters stand this much further back per pistol owned
extern int g_duelUnkC8;                 // 0x55 at the start of a duel
extern int g_duelUnkCC;                 // g_duelUnkD0, or -2 in the tavern
extern int g_duelUnkD0;                 // by stage: -3, -16, -2 on deck, 2 in the tavern, -16 elsewhere
extern int g_duelUnkD4;                 // 250, -250 on the third deck, 0 in the tavern
extern int g_duelStagePlacement;        // index into g_duelStagePlacements: 1 in the tavern, else 0

// Where a stage model is put (PlaceSceneModel): heading in degrees.
struct DuelStagePlacement {
    int x;
    int y;
    int z;
    int heading;
};
extern DuelStagePlacement g_duelStagePlacements[2];

// The fires, torches and lanterns of each stage: a model hung at each of the stage's "<dummy>_NN" nodes, played as
// anim (-1: its own).
struct DuelStageEffect {
    const char* path;   // NULL: none
    const char* dummy;
    int anim;
};
enum { DUEL_STAGE_COUNT = 7, DUEL_STAGE_EFFECT_COUNT = 5 };
extern DuelStageEffect g_duelStageEffects[DUEL_STAGE_COUNT][DUEL_STAGE_EFFECT_COUNT];

// The tavern stage's window, crowd and the glass of the broken window.
extern NiPointer<SceneModel> g_spDuelTavernWindow;
extern NiPointer<SceneModel> g_spDuelTavernCrew;
extern NiPointer<SceneModel> g_spDuelBrokenGlass;

// For game/GameGlobals.h (after consolidation):
extern bool g_bUnkFencingSword;         // 4cac15: the fencing instructor fights with the last sword model
extern int g_timeOfDay;                 // 4cabd4: hhmm, as SetDuelTimeOfDay reads it
extern NiColor g_tavernBackgroundColor; // 327424: the tavern duel's background colour
extern String g_dialogFrameTexture;     // 4e66f0: the message box frame ("TBB.dds")
extern int g_unkCameraDistance;         // 45a120
extern int g_cameraTargetY;             // 45a124 (land/LandBattle.h's name)
extern int g_cameraTargetX;             // 45a128 (land/LandBattle.h's name)
extern int g_unkDistToTargetInShipBattle;  // 45a12c
extern int g_unkCameraTargetY2;         // 45a134
extern int g_unkCameraTargetX2;         // 45a138

// For game/CityEconomy.h (after consolidation): the scene is the stage model.
void UnkAttachSceneLights(SceneModel* stage);

// How far along the deck the view stands: fighter 0's deckPos, moved by up to two by either fighter's lunge,
// within -7..7.
int GetDuelViewDeckPos();
// The opponent's model file ("<character>_<stage>.kfm"); also picks his sword (g_duelSwordModel), his weapon and his
// introduction (g_duelIntro). The stage is g_duelLocation, which a top pirate's duel resets to the first deck.
String GetDuelOpponentModel(int nation, int crew, int level, int villain, int pirateCaptain, bool unk);
// Appends the stage to the player's duel model name in g_strBuffer and writes the win and lose camera files; loads
// the stage's animated props into props[0..2].
void LoadDuelStage(int nation, NiPointer<SceneModel>* props, char* winCamera, char* loseCamera);
// The sword fight. A crew of -1 is a duel without crews fighting around it; tavernInterface is the tavern stage's
// interior when the caller has it loaded (Duel loads one when it is NULL).
duelOutcome* Duel(int stage, duelOutcome* pOutcome, int playerCrew, int playerLevel, int opponentCrew,
                  int opponentLevel, int nation, eVillain villain, int pirateCaptain, SceneModel* tavernInterface,
                  DuelOptions* options);

#endif
