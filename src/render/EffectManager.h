// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_EFFECTMANAGER_H
#define RENDER_EFFECTMANAGER_H

#include <NiNode.h>
#include <NiPoint3.h>
#include <NiRefObject.h>
#include <NiSmartPointer.h>

#include "game/GameTypes.h"

// One of a scene model's animations (sequences of its .kfm), as SceneModel::GetAnimation finds it.
class SceneModelAnimation : public NiRefObject {
public:
    unsigned char m_unk08[0x0c - 0x08];
    float m_duration;  // seconds
};

// A model loaded from a .nif / .kfm file, drawn as a HUD model (kHudModel) or placed in the scene
// (FUN_004bbc10). Read so far by battle/BattleShipMotion (u053); game/ShipSpawn.cpp's local HudModel is this class.
// Also a textured quad (a .dds / .tga / .pcx path, or none for a plain one) at (x, y, width, height) in screen
// units (menu/IntroScene, u049). Reference counted (NiRefObject); vtable 6fd14c.
class SceneModel : public NiRefObject {
public:
    // Constructor at baa30: the inline constructor's arguments (parent, path, x, y, width, height, colour, u0, v0,
    // u1, v1) with its flags last (in EBX in the original; 1 at most calls, 0 for Duel's intro cameras and props).
    SceneModel(void* parent, const char* fileName, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10,
               int a11, unsigned int flags = 1);
    // The inline constructor (u049); .kfm / .nif files load in the background.
    SceneModel(const char* path, unsigned int flags, NiNode* parent, int x, int y, int width, int height,
               unsigned int colour, int u0, int v0, int u1, int v1)
        : m_pRoot(NULL), m_unk64(0), m_pLowDetail(NULL) {
        Load(path, flags, parent, x, y, width, height, colour, u0, v0, u1, v1);
    }
    virtual ~SceneModel();

    void Load(const char* path, unsigned int flags, NiNode* parent, int x, int y, int width, int height,
              unsigned int colour, int u0, int v0, int u1, int v1);
    // The root node, once the background load has finished; the low-detail model's on low object detail.
    NiNode* GetRoot();
    void SetUnk8000(bool on);
    // Sets flag 0x4000 on the model and its low-detail models (and passes the root to c08b0).
    void SetUnk4000();
    // Lets the model's lights affect the node.
    void SetLitNode(NiNode* node);
    // Takes the model's lights off the node again.
    void ClearLitNode(NiNode* node);
    // The animation with that id, loaded from the model's .kfm the first time; NULL when it has none.
    SceneModelAnimation* GetAnimation(int animation);
    // How long the animation runs in seconds; animation -1 is the model's own.
    float GetAnimationDuration(int animation)
    {
        if (animation == -1) {
            return m_duration;
        }
        SceneModelAnimation* found = GetAnimation(animation);
        return found != NULL ? found->m_duration : 0.0f;
    }
    // GetAnimationDuration in ms.
    int GetAnimationDurationMs(int animation);
    // In ms: the time of the animation's text key of that name, or with no name its length (animation -1: the
    // model's own length). Mostly inlined, where it reads as GetAnimationDuration * 1000.
    int GetAnimationKeyTimeMs(int animation, const char* textKey);
    // Places and draws the model for this frame at (x, y, z), turned by the rotation; size in percent; the
    // animation (-1: the model's own) at timeMs into it.
    void Draw(int x, int y, int z, const NiMatrix3& rotation, int size, int animation, int timeMs);
    // Sets the animation's time (and the low-detail model's) without drawing.
    SceneModel* SetAnimationTime(int animation, int timeMs);
    // Blends another animation in at a weight in percent, at timeMs into it (wrapped to its length). Returns this.
    SceneModel* BlendAnimation(int animation, int timeMs, int weightPercent);
    // Applies the animation time to the nodes and updates them.
    void Animate();
    // A new model sharing this one's loaded data (u032: the ship models of g_shipTypeModels).
    SceneModel* Clone(int a1);
    // The ship model's damage shown, in percent (u032's reading: called with the ship's hull / sail damage).
    void SetHullDamage(int damage);
    void SetSailDamage(int damage);
    // Copper plating on the hull (bit 0 of m_shipOptions), for this model and the low-detail one.
    void SetCopperPlating(unsigned char on);
    // Cotton sails (bit 1 of m_shipOptions), for this model and the low-detail one.
    void SetCottonSails(unsigned char on);
    // Called with the captain's model name ("henrymorgan", "ubervillain") on a villain's ship (u032).
    void FUN_004bc950(const char* name, int a2);
    // The ship's pennant (the "Dummy_pennant" node) at a size in percent; 100 is 80 on a sloop and 70 on a tartane.
    void SetPennant(int size);
    // How far the sails are spread in percent (100 on a ship under sail, 33 on a captured or sinking one).
    void SetSailSpread(int percent);
    // Turns the model about its Z axis (2^32 to a full turn), and the low-detail model with it.
    void SetZRotation(int angle);
    // When the sail spread (+0x48) is not 100: works on the main sail's dummy ("Dummy MainSail" on sloop1.nif, else
    // "Bone_CNTR_sail_main*"). Not read further (u055).
    void FUN_004bcc10();
    // The model's opacity in percent (0..100); the low-detail model is given a2 = 0.
    void SetOpacity(int percent, int a2);
    void SetUnk4c(bool on)
    {
        if (m_pLowDetail != NULL) {
            m_pLowDetail->SetUnk4c(on);
        }
        m_bUnk4c = on;
    }

    unsigned int m_magic;            // 'SIXA' once loaded
    unsigned char m_unk0c[0x18 - 0x0c];
    NiNode* m_pParent;               // the node the model is loaded under
    NiNode* m_pRoot;
    unsigned int m_flags;
    bool m_bDrawn;                   // drawn this frame
    bool m_bUnk25;                   // the battle sets it before placing the cannon light and hit impacts
    unsigned char m_unk26[0x2c - 0x26];
    float m_duration;  // seconds, of the model's own animation; -1 for one that does not end
    unsigned char m_unk30[0x34 - 0x30];
    int m_width;
    int m_height;
    unsigned int m_shipOptions;      // bit 0: copper plating
    unsigned char m_unk40[0x4c - 0x40];
    bool m_bUnk4c;
    unsigned char m_unk4d[0x50 - 0x4d];
    void* m_pLoading;                // non-null while the background load runs (GetRoot waits for it)
    unsigned char m_unk54[0x64 - 0x54];
    int m_unk64;
    unsigned char m_unk68[0x78 - 0x68];
    NiPoint3 m_shadowPoint;
    unsigned char m_unk84[0xbc - 0x84];
    SceneModel* m_pLowDetail;
};
typedef char _check_size_SceneModel[sizeof(SceneModel) == 0xc0 ? 1 : -1];
typedef NiPointer<SceneModel> SceneModelPtr;

bool OutputObject3DRemarksF(char* psFormat, ...);
char FUN_004b9800();
char FUN_004b9840();
char FUN_004b9a90();
char FUN_004b9c20();
char FUN_004b9f20();
unsigned int FUN_004ba190(unsigned int a1);  // __stdcall
char FUN_004ba2c0();
char FUN_004ba350();
int FUN_004ba450(unsigned int a1);  // __stdcall
char FUN_004ba4f0();
int FUN_004ba580(int a1, float a2);  // __stdcall
char FUN_004ba750();
double FUN_004ba7c0();
int FUN_004ba8c0(void* a1, char a2);  // __thiscall
char FUN_004ba8e0();
// TODO(handoff): remove when town/TownGossip.cpp and battle/BattleShipMotion.cpp call SceneModel::GetRoot
inline NiAVObject* FUN_004baaa0(SceneModel* model) { return model->GetRoot(); }
// TODO(handoff): remove when game/CityEconomy.cpp is updated
inline int FUN_004baaa0(int model) { return (int)FUN_004baaa0((SceneModel*)model); }
unsigned int FUN_004baae0(unsigned int a1);  // __stdcall
int FUN_004baca0(int a1);
char FUN_004badc0();
char FUN_004baef0();
int FUN_004baf50(int a1, int a2);
int FUN_004bb2d0();
int FUN_004bb3e0();
int instance_pool(void* this_, int a2);  // __thiscall
char FUN_004bb840(int a1, int pValue);  // __stdcall
int FUN_004bb980();
double FUN_004bba20();
// scale in percent, rotation in degrees.
int kHudModel(SceneModel* model, int x, int y, float scale, float rotation);
// TODO(handoff): remove when game/ShipSpawn.cpp and game/GameState.cpp are updated
inline int kHudModel(int model, int x, int y, float scale, float rotation) { return kHudModel((SceneModel*)model, x, y, scale, rotation); }

// (left, top) is the corner of the scaled model. The same helper is in game/ShipSpawn.cpp as DrawHudModelScaled.
__forceinline int DrawSceneModelScaled(SceneModel* model, int left, int top, float scale)
{
    if (model == NULL) {
        return 0;
    }
    int y = (int)(model->m_height * scale * 0.005f + top);
    int x = (int)(model->m_width * scale * 0.005f + left);
    return kHudModel(model, x, y, scale, 0.0f);
}
// Draws the model on the HUD at (x, y) in screen units (z, negative, towards the viewer), turned by three angles
// (2^32 to a full turn); size in percent; the animation (-1: the model's own) at timeMs into it. Returns the model.
SceneModel* FUN_004bbb80(int z, int x, int y, SceneModel* model, int angleX, int angleY, int angleZ, int size,
                         int animation, int timeMs);
// Places the model at (x, y, z), turned by three angles; size in percent; the animation (-1: the model's own) at
// timeMs into it. Returns the model.
SceneModel* FUN_004bbc10(SceneModel* model, int x, int y, int z, int angleX, int angleY, int angleZ, int animation,
                         int timeMs, int size);
// bbea0 is SceneModel::BlendAnimation.
char FUN_004bbf10();
// TODO(handoff): remove when game/CityEconomy.cpp is updated
inline int FUN_004bc0d0(char animation, int model) { return (int)reinterpret_cast<SceneModel*>(model)->GetAnimation(animation); }
unsigned int FUN_004bc1b0(unsigned int a1, unsigned int a2);  // __stdcall
unsigned int FUN_004bc210(unsigned int a1, unsigned int a2);  // __stdcall
// bc250 is SceneModel::SetPennant.

#endif
