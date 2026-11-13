#ifndef DANCE_DANCE_H
#define DANCE_DANCE_H

#include "game/GameTypes.h"

// The dance with the governor's daughter in the ballroom of the city's nation (cityIndex), to music in three or four
// beats to the bar: she shows each step a beat ahead, the player dances it on the keypad. beauty is the daughter's
// (eBeauty). With bNotTrainer FALSE it is the developer's practice: menus ask for the difficulty (also used as the
// beauty) and the ballroom (used as the city index, whose nation it sets). Returns the score, -1 when the practice
// menu was cancelled; below DANCE_PASS_SCORE the dance failed.
int Dance(int beauty, BOOL bNotTrainer, int cityIndex);

#endif
