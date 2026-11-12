// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef UI_FXDRAGANDDROP_H
#define UI_FXDRAGANDDROP_H

#include "game/GameTypes.h"
#include "ui/FxWidgetBase.h"

// A widget the player can drag (the image names the class "FxDragWidget"), within a range from where it was laid
// out. The range can be divided into steps on each axis: a scrollbar's thumb is one, with one step per position.
class FxDragWidget : public FxWidget {
public:
    // Moves to the step along the axis (0 .. the axis's step count); ignored without a range or out of range.
    void SetStepX(int step);
    void SetStepY(int step);

    // The step nearest to where the widget is.
    int GetStepX() const { return (int)(m_dragX / m_dragRangeX * m_stepCountX + 0.5f); }
    int GetStepY() const { return (int)(m_dragY / m_dragRangeY * m_stepCountY + 0.5f); }

    int m_stepCountX;
    int m_stepCountY;
    int m_unk298;
    int m_unk29C;
    // The offset from the laid-out position and the length of the range, in screen units.
    float m_dragX;
    float m_dragY;
    float m_dragRangeX;
    float m_dragRangeY;
    bool m_hasDragRange;
};

char FUN_0050c7b0();
char FUN_0050ca90();
char FUN_0050cbf0();
char FUN_0050ccb0();
char FUN_0050cd70();
char FUN_0050cde0();
char FUN_0050ce20();
char FUN_0050cf60();
char FUN_0050cf80();
char FUN_0050cfe0();
char FUN_0050d020();
char FUN_0050d070();
int FUN_0050d2f0();
char FUN_0050d3e0();
char FUN_0050d520();
char FUN_0050d630();
char FUN_0050d880();
char FUN_0050d9c0();
char FUN_0050dec0();
char FUN_0050df50();
char FUN_0050e4d0();

#endif
