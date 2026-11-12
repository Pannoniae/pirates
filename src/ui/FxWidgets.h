// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef UI_FXWIDGETS_H
#define UI_FXWIDGETS_H

#include "game/GameTypes.h"
#include "ui/FxDragAndDrop.h"
#include "ui/FxWidgetBase.h"

// A push button (the image names the class "FxButton"); nothing beyond FxWidget's layout.
class FxButton : public FxWidget {
};

// A scrollbar (the image names the class "FxScrollbar"): a track, a thumb to drag and a button at each end. The
// position is a step of the thumb along the bar's axis.
class FxScrollbar : public FxWidget {
public:
    // The four files are the track's texture and the thumb's and the two buttons' models. length and thickness are
    // the bar's size along and across its axis; unk11 is not read yet, unk12 goes to FxWidget.
    FxScrollbar(const char* name, const char* trackTexture, const char* thumbModel, const char* upModel,
                const char* downModel, float x, float y, float z, float length, float thickness, float unk11,
                int unk12, bool vertical);

    // count + 1 positions, 0 .. count; the other axis has one step.
    __forceinline void SetStepCount(int count) {
        if (m_vertical) {
            m_thumb->m_stepCountY = count;
            m_thumb->m_stepCountX = 1;
        } else {
            m_thumb->m_stepCountX = count;
            m_thumb->m_stepCountY = 0;
        }
        if (m_thumb->m_stepCountX == 0) {
            m_thumb->m_stepCountX = 1;
        }
        if (m_thumb->m_stepCountY == 0) {
            m_thumb->m_stepCountY = 1;
        }
    }
    int GetStep() const {
        return m_vertical ? m_thumb->GetStepY() : m_thumb->GetStepX();
    }
    void SetStep(int step) {
        if (m_vertical) {
            m_thumb->SetStepY(step);
        } else {
            m_thumb->SetStepX(step);
        }
    }

    // Children of the bar's node, which holds their references.
    FxButton* m_upButton;
    FxButton* m_downButton;
    FxDragWidget* m_thumb;
    bool m_vertical;
};

// Keeps the widgets of a screen by name; a widget is added once built, attached under m_root by the caller, and
// removed before it is detached. Adding and removing take the widget's child widgets along.
class FxWidgetManager {
public:
    void AddWidget(FxWidget* widget);
    void RemoveWidget(FxWidget* widget);
    // RemoveWidget, then detaches the widget from its parent.
    void DetachWidget(FxWidget* widget);

    int m_unk0;
    NiNode* m_root;
};

int FUN_005022c0(void* Src);  // __stdcall
char FUN_00502320();
char FUN_005023e0();
// Constructing it registers the Fx widget classes' loaders with NiStream. One instance, g_pFxWidgetLibrary;
// the pedia makes it when it is missing and gives it the pause menu's widget manager.
class FxWidgetLibrary {
public:
    FxWidgetLibrary();

    FxWidgetManager* m_widgets;
};

extern FxWidgetLibrary* g_pFxWidgetLibrary;  // 4cac40
unsigned int FUN_00502510(unsigned int a1, unsigned int a2);  // __stdcall
// A mouse message (lParam the client position; for the wheel the screen position) to the library's widgets.
bool FUN_005025d0(FxWidgetLibrary* library, UINT msg, WPARAM wParam, LPARAM lParam);
int FUN_00502660(int a1, float a2);  // __stdcall
char FUN_00502720();
int FUN_00502760(void* a1, char a2);  // __thiscall
char FUN_00502790();
char FUN_005027a0();
int FUN_005027e0(void* a1, char a2);  // __thiscall
char FUN_00502810();
char FUN_00502820();
char FUN_00502840();
int FUN_005028e0(void* a1, char a2);  // __thiscall
char FUN_00502930();
int FUN_00502940(void* a1, char a2);  // __thiscall
char FUN_00502970();
char FUN_00502990();
char FUN_005029b0();
int FUN_00502a00(void* a1, char a2);  // __thiscall
char FUN_00502a40();
int FUN_00502a50(void* a1, char a2);  // __thiscall
char FUN_00502a70();
char FUN_00502a90();
char FUN_00502ad0();
char FUN_00502b10();
char FUN_00502b50();
int FUN_00502b90(void* a1, char a2);  // __thiscall
char FUN_00502bc0();
char FUN_00502bd0();
char FUN_00502c00();
int FUN_00502c50(void* a1, char a2);  // __thiscall
char FUN_00502c70();
// Not a widget: an A* search over a grid, in u114's range (Free .. its last helper); the map's routes (ui/MapScreen)
// and u023 use it. It wants a file of its own when u114 is written.
class PathFinder;

// One cell of the grid.
struct PathNode {
    int x;
    int y;
    int total;     // cost + estimate
    int cost;      // from the start
    int estimate;  // to the goal
    int unk14;
    int unk18;
    int state;  // -1 not reached, 0 open, 1 closed
    PathNode* parent;  // toward the start
    PathNode* next;    // in the open or the closed list
};

// The callbacks get the finder's user data and the finder itself.
typedef int (*PathCellFn)(int x, int y, void* userData, PathFinder* finder);
typedef int (*PathEstimateFn)(int x0, int y0, int x1, int y1);
typedef int (*PathStepFn)(PathNode* from, PathNode* to, int unk, void* userData, PathFinder* finder);

class PathFinder {
public:
    PathFinder()
        : m_isCellValid(NULL), m_estimate(NULL), m_stepCost(NULL), m_canStep(NULL), m_onStep(NULL), m_onListed(NULL),
          m_userData(NULL), m_open(NULL), m_closed(NULL), m_found(NULL), m_columns(NULL) {
    }
    ~PathFinder() {
        Free();
    }

    void Free();
    void Init(int width, int height, bool wrapX, bool wrapY, PathCellFn isCellValid, PathEstimateFn estimate,
              PathStepFn stepCost, PathStepFn canStep, PathStepFn onStep, PathStepFn onListed, void* userData);
    // Searches from the start to the goal; the found goal node's parents lead back to the start. fourWay: no
    // diagonal steps.
    bool FindPath(int startX, int startY, int goalX, int goalY, bool fourWay, int unk34, bool reuse);

    PathCellFn m_isCellValid;
    PathEstimateFn m_estimate;
    PathStepFn m_stepCost;
    PathStepFn m_canStep;
    PathStepFn m_onStep;
    PathStepFn m_onListed;
    void* m_userData;
    int m_width;
    int m_height;
    int m_startX;
    int m_startY;
    int m_goalX;
    int m_goalY;
    int m_unk34;
    bool m_wrapX;
    bool m_wrapY;
    bool m_fourWay;
    bool m_unk3b;
    PathNode* m_open;
    PathNode* m_closed;
    PathNode* m_found;  // the goal, once found
    PathNode** m_columns;  // [width][height]
};
typedef char _check_size_PathFinder[sizeof(PathFinder) == 0x4c ? 1 : -1];

char FUN_00503040();
char FUN_00503120();
char FUN_005031e0();
char FUN_00503560();
char FUN_005036e0();
char FUN_00503730();
int FUN_00503780();
int FUN_005037e0();
char FUN_00503840();
int FUN_00503890(float a1, int a2);  // __stdcall
int FUN_005039e0(int a1, int a2, float a3);  // __stdcall
char FUN_00503bc0();
char FUN_00503c00();
char FUN_00503c60();
int FUN_00503ca0(int a1);
int FUN_00503ef0(int a1);
char FUN_005041a0();
int FUN_005042a0(float a1);  // __stdcall
char FUN_00504310();
unsigned int FUN_005044d0(unsigned int pValue);  // __stdcall
char FUN_00504530();
unsigned int FUN_005045a0(unsigned int a1, unsigned int a2, unsigned int a3);  // __stdcall
char FUN_00504770();
int FUN_005047f0(void* a1, char a2);  // __thiscall
int FUN_00504830(void* a1, char a2);  // __thiscall
int FUN_00504870(void* a1, char a2);  // __thiscall
int FUN_00504890(void* a1, char a2);  // __thiscall
int FUN_005048b0(void* a1, char a2);  // __thiscall
int FUN_005048d0(void* a1, char a2);  // __thiscall
int FUN_005048f0(void* a1, char a2);  // __thiscall
int FUN_00504910(unsigned int a1);  // __thiscall
int FUN_00504950(unsigned int a1);  // __thiscall

#endif
