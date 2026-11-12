// Provisional: the timed scene effects and the screen flash (rva ab0b0..ab9df), found inside u076's range and not
// written yet. Layouts and prototypes are u076's reading of the instructions (checks/lanes/platform.md); nothing here
// has been through the gate.
#ifndef RENDER_TIMEDEFFECTS_H
#define RENDER_TIMEDEFFECTS_H

#include <NiTPointerList.h>

#include "game/GameTypes.h"
#include "render/EffectManager.h"
#include "render/FShadowManager.h"


enum {
    TIMED_EFFECT_STATE_CAPACITY = 3,
};

// A scene model played at a place for a time (0x5c bytes, operator new). The model is placed and animated each
// frame by UpdateTimedEffects; its sound, if any, follows it.
struct TimedEffect {
    SceneModel* model;
    SceneModel* placed;    // what placing the model returned this frame
    int unk08;
    int x;
    int y;
    int z;
    int angleX;
    int angleY;
    int angleZ;
    int unk24;
    float ageMs;
    float rate;            // 1 = real time (given in percent)
    unsigned int flags;    // bit 0: ages with the frame time even when the list's time is overridden
    int sound;             // the sound's handle
    int soundId;           // -1 for none
    bool bSoundStarted;
    int stateCount;
    int states[TIMED_EFFECT_STATE_CAPACITY];              // the animation played, a queue; -1 the model's own
    float stateDurationsMs[TIMED_EFFECT_STATE_CAPACITY];  // -1 for no end
};

// The full-screen transition (ab800 starts it, ab9e0 ends it): a capture of the scene into a texture, shown on two
// interface quads. One object, made by InitEngine (g_pScreenFlash) and deleted by ShutdownEngine.
struct ScreenFlash {
    ScreenFlash() : startMs(0), nowMs(0), unk08(false), capture(NULL), quad0(NULL), quad1(NULL) {
    }
    ~ScreenFlash() {
        if (capture != NULL) {
            delete capture;
            capture = NULL;
        }
        if (quad0 != NULL) {
            delete quad0;
            quad0 = NULL;
        }
        if (quad1 != NULL) {
            delete quad1;
            quad1 = NULL;
        }
    }

    int startMs;
    int nowMs;
    bool unk08;
    RenderTexture* capture;
    SceneModel* quad0;
    SceneModel* quad1;
};
extern ScreenFlash* g_pScreenFlash;  // 4cac3c

// NiTPointerList<TimedEffect*> plus a one-frame time override in ms (-1 for none).
class TimedEffectList : public NiTPointerList<TimedEffect*> {
public:
    int m_overrideMs;
};

// The scene's timed effects. GameGlobals.h has it as g_pUnkInputDevice (void*, u015's guess).
extern TimedEffectList g_timedEffects;  // 3268dc

// The list is in EDI unless noted.
// ab0d0 (effect in ESI): queues an animation state for durationMs (-1: a random start age 0..9990 ms).
void QueueTimedEffectState(TimedEffect* effect, int state, int durationMs);
// ab180 (model in EBX): removes the effects of the model (and of unk08 == key unless key is 0).
void RemoveTimedEffectsOfModel(TimedEffectList* list, SceneModel* model, int key);
// ab1c0: removes the effects whose unk08 is key.
void RemoveTimedEffectsWithKey(TimedEffectList* list, int key);
// ab200 (list in EAX, model in ESI, key in EDX): the first effect of the model (and key), or NULL.
TimedEffect* FindTimedEffect(TimedEffectList* list, SceneModel* model, int key);
// ab230 (list in ESI): removes every effect.
void ClearTimedEffects(TimedEffectList* list);
// ab290: 12 arguments, callee-cleaned.
TimedEffect* AddTimedEffect(TimedEffectList* list, SceneModel* model, int unk08, int x, int y, int z, int angleX,
                            int angleY, int angleZ, int unk24, int durationMs, int ratePercent, int soundId);
// ab3c0: stops the effect's sound, waits for the audio queue to drain, unlinks and deletes the effect.
void RemoveTimedEffect(TimedEffectList* list, TimedEffect* effect);
// ab530: ages the effects by dt (seconds) times their rate and places them; one past its state's duration goes to
// its next state or is removed.
void UpdateTimedEffects(TimedEffectList* list, float dt);

#endif
