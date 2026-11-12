#ifndef DANCE_DANCE_H
#define DANCE_DANCE_H

#include <NiColor.h>

#include "audio/AudioManager.h"
#include "game/GameTypes.h"

class NiNode;

// The dance with the governor's daughter in the ballroom of the city's nation (cityIndex), to music in three or four
// beats to the bar: she shows each step a beat ahead, the player dances it on the keypad. beauty is the daughter's
// (eBeauty). With bNotTrainer FALSE it is the developer's practice: menus ask for the difficulty (also used as the
// beauty) and the ballroom (used as the city index, whose nation it sets). Returns the score, -1 when the practice
// menu was cancelled; below DS_PassThreshold the dance failed.
int Dance(int beauty, BOOL bNotTrainer, int cityIndex);

// For audio/AudioManager.h (after consolidation): the time of a cue of the music LoadDanceCues loaded, -1 past the
// last one. Inline in the original.
inline int GetMusicCueTimeMs(unsigned int cue)
{
    if (cue < g_audioManager.m_cues.count) {
        return g_audioManager.m_cues.points[cue].position;
    }
    return -1;
}

// For game/GameGlobals.h (after consolidation):
extern int g_musicPositionMs;            // 4ed510: how far the music playing is, in ms
extern int g_musicStartMs;               // 4ca90c: never written that the code shows; read as the music's start
extern int g_danceMusicSound;            // 4c7348: the dance music's sound handle
extern NiNode* g_pUnkOverlayNode;        // 4ea008: where 2D quads in the scene go
extern NiColor g_tavernBackgroundColor;  // 327424: probably the engine's NiColor::BLACK (all zero, among its statics)

#endif
