#include "render/TimedEffects.h"

#include <stdlib.h>
#include <string.h>

#include "audio/AudioManager.h"
#include "audio/GameAudio.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "render/EngineExtras.h"
#include "render/FrameRender.h"
#include "render/Renderer.h"
#include "render/SceneModelSetup.h"
#include "render/Widescreen.h"

TimedEffectList g_timedEffects;
ScreenFlash* g_pScreenFlash;

// A start age for a state without an end, so that effects of the same model do not play in step.
static inline float RandomTimedEffectAgeMs() {
    return (rand() % 1000) * 10.0f;
}

// Drops the first state; the next starts from age 0.
static inline void PopTimedEffectState(TimedEffect* effect) {
    memmove(&effect->states[0], &effect->states[1], (TIMED_EFFECT_STATE_CAPACITY - 1) * sizeof(int));
    memmove(&effect->stateDurationsMs[0], &effect->stateDurationsMs[1], (TIMED_EFFECT_STATE_CAPACITY - 1) * sizeof(float));
    effect->ageMs = 0.0f;
    effect->stateCount--;
}

// ---- The timed effects

void QueueTimedEffectState(TimedEffect* effect, int state, int durationMs) {
    int slot = effect->stateCount;
#ifdef PIRATES_BUGFIX
    // With no state queued the original reads stateDurationsMs[-1] (states[2] as a float).
    if (slot > 0 && effect->stateDurationsMs[slot - 1] == -1.0f) {
#else
    if (effect->stateDurationsMs[slot - 1] == -1.0f) {
#endif
        slot--;
    }
    if (slot == TIMED_EFFECT_STATE_CAPACITY) {
        if (effect->stateCount != 0) {
            PopTimedEffectState(effect);
        }
        slot = effect->stateCount - 1;
    }
    if (slot < TIMED_EFFECT_STATE_CAPACITY) {
        effect->stateDurationsMs[slot] = (float)durationMs;
        effect->states[slot] = state;
        effect->stateCount = slot + 1;
        if (slot == 0) {
            if (durationMs == -1) {
                effect->ageMs = RandomTimedEffectAgeMs();
            } else {
                effect->ageMs = 0.0f;
            }
        }
    }
}

void RemoveTimedEffectsOfModel(TimedEffectList* list, SceneModel* model, NiAVObject* attachedTo) {
    if (!list->effects.IsEmpty()) {
        NiTListIterator pos = list->effects.GetHeadPos();
        while (pos != NULL) {
            TimedEffect* effect = list->effects.GetNext(pos);
            if (effect->model == model && (attachedTo == NULL || attachedTo == effect->attachedTo)) {
                RemoveTimedEffect(list, effect);
                g_bUpdateEffects = 1;
            }
        }
    }
}

void RemoveTimedEffectsAttachedTo(TimedEffectList* list, NiAVObject* attachedTo) {
    if (attachedTo != NULL && !list->effects.IsEmpty()) {
        NiTListIterator pos = list->effects.GetHeadPos();
        while (pos != NULL) {
            TimedEffect* effect = list->effects.GetNext(pos);
            if (attachedTo == effect->attachedTo) {
                RemoveTimedEffect(list, effect);
                g_bUpdateEffects = 1;
            }
        }
    }
}

TimedEffect* FindTimedEffect(TimedEffectList* list, SceneModel* model, NiAVObject* attachedTo) {
    if (!list->effects.IsEmpty()) {
        NiTListIterator pos = list->effects.GetHeadPos();
        while (pos != NULL) {
            TimedEffect* effect = list->effects.GetNext(pos);
            if (effect->model == model && (attachedTo == NULL || attachedTo == effect->attachedTo)) {
                return effect;
            }
        }
    }
    return NULL;
}

void ClearTimedEffects(TimedEffectList* list) {
    while (!list->effects.IsEmpty()) {
        RemoveTimedEffect(list, list->effects.GetHead());
    }
    list->effects.RemoveAll();
    g_bUpdateEffects = 1;
}

TimedEffect* AddTimedEffect(TimedEffectList* list, SceneModel* model, NiAVObject* attachedTo, int x, int y, int z,
                            int angleX, int angleY, int angleZ, int size, int durationMs, int ratePercent,
                            int soundId) {
    TimedEffect* effect = new TimedEffect;
    if (effect != NULL) {
        effect->model = model;
        effect->placed = NULL;
        effect->attachedTo = attachedTo;
        effect->x = x;
        effect->y = y;
        effect->z = z;
        effect->angleX = angleX;
        effect->angleY = angleY;
        effect->angleZ = angleZ;
        effect->size = size;
        effect->ageMs = 0.0f;
        effect->rate = ratePercent * 0.01f;
        effect->flags = 0;
        effect->sound = NULL;
        effect->soundId = soundId;
        effect->bSoundStarted = false;
        effect->stateCount = 1;
        effect->states[0] = -1;
        effect->stateDurationsMs[0] = (float)durationMs;
        if (durationMs == -1) {
            effect->ageMs = RandomTimedEffectAgeMs();
        }
        list->effects.AddTail(effect);
    }
    return effect;
}

TimedEffect* AddTimedEffect(TimedEffectList* list, SceneModel* model, int x, int y, int z, int angleX, int angleY,
                            int angleZ, int size, int durationMs, int ratePercent, int soundId) {
    return AddTimedEffect(list, model, NULL, x, y, z, angleX, angleY, angleZ, size, durationMs, ratePercent, soundId);
}

void RemoveTimedEffect(TimedEffectList* list, TimedEffect* effect) {
    if (effect == NULL) {
        return;
    }
    if (effect->bSoundStarted && effect->soundId != -1) {
        if (effect->sound != NULL) {
            ReleaseSound3D(&effect->sound);
        }
        effect->soundId = -1;
        effect->bSoundStarted = false;
        // The release is queued with the handle's address, which dies with the effect.
        while (g_audioManager.m_queue.Pending() != 0) {
            Sleep(1);
        }
    }
    list->effects.Remove(effect);
    effect->model->m_pLitNode = NULL;
    delete effect;
}

void AnimateTimedEffects(TimedEffectList* list) {
    if (list->effects.IsEmpty()) {
        return;
    }
    NiTListIterator pos = list->effects.GetHeadPos();
    while (pos != NULL) {
        TimedEffect* effect = list->effects.GetNext(pos);
        if (effect->attachedTo != NULL) {
            NiAVObject* root = effect->placed->GetRoot();
            NiAVObject* parent = effect->attachedTo;
            root->SetTranslate(root->GetTranslate() * parent->GetWorldRotate() + parent->GetWorldTranslate());
            root->SetRotate(root->GetRotate() * parent->GetWorldRotate());
            UpdateDownwardPassVisible(root, effect->ageMs * 0.001f, true);
        } else {
            UpdateDownwardPassVisible(effect->placed->GetRoot(), effect->ageMs * 0.001f, true);
        }
    }
}

void UpdateTimedEffects(TimedEffectList* list, float dt) {
    float listDt = dt;
    int overrideMs = list->overrideMs;
    if (overrideMs != -1) {
        list->overrideMs = -1;
        listDt = overrideMs * 0.001f;
    }
    if (list->effects.IsEmpty()) {
        return;
    }
    NiTListIterator pos = list->effects.GetHeadPos();
    while (pos != NULL) {
        TimedEffect* effect = list->effects.GetNext(pos);
        effect->ageMs += ((effect->flags & TEF_FrameTime) ? dt : listDt) * effect->rate * 1000.0f;
        if (effect->stateDurationsMs[0] != -1.0f && effect->ageMs > effect->stateDurationsMs[0]) {
            if (effect->stateCount == 0) {
                RemoveTimedEffect(list, effect);
                continue;
            }
            PopTimedEffectState(effect);
        }
        int timeMs = (int)effect->ageMs;
        SceneModel* placed;
        if (effect->model == NULL) {
            placed = NULL;
        } else {
            effect->model->m_bLightsScene = true;
            placed = DrawModelAt(effect->model, effect->x, effect->y, effect->z, effect->angleX, effect->angleY,
                                  effect->angleZ, effect->states[0], timeMs, effect->size);
        }
        effect->placed = placed;
        placed->m_flags &= ~SMF_NEEDS_UPDATE;
        if (!effect->bSoundStarted) {
            if (effect->soundId != -1) {
                QueuePlaySound3D(effect->soundId, effect->model->GetRoot()->GetWorldTranslate(), -1, -1, -1, -1,
                          &effect->sound, -1.0f, -1);
                effect->bSoundStarted = true;
            }
        } else {
            g_audioManager.SetSound3DPosition(true, effect->soundId, &effect->sound,
                                              effect->model->GetRoot()->GetWorldTranslate());
        }
    }
}

// ---- The screen flash

#ifdef PIRATES_MODERN
// StartScreenFlash's capture and quads, made when no flash runs (StartSceneFade's too).
static void MakeScreenFlashCapture(ScreenFlash* flash) {
    flash->capture = new RenderTexture;
    // Modern resolutions: captured at the back buffer's size (vanilla: 1024 x 1024), so the frame fades out as sharp
    // as it was shown; at vanilla's size if that target cannot be made (a capture without a texture would fade from
    // white).
    unsigned int captureWidth;
    unsigned int captureHeight;
    GetFrameCaptureSize(&captureWidth, &captureHeight);
    // Widescreen: with the frame's black bars, as it was presented.
    flash->capture->Create(DrawSceneWithAspectBars, captureWidth, captureHeight);
    if (flash->capture->GetTexture() == NULL) {
        flash->capture->Create(DrawSceneWithAspectBars, SCREEN_FLASH_CAPTURE_SIZE, SCREEN_FLASH_CAPTURE_SIZE);
    }
    // Widescreen: the captured frame is the whole screen, so the quads cover the whole screen (UpdateScreenFlash
    // draws them from its top left corner); vanilla's cover the 640 x 480 HUD.
    int screenX;
    int screenY;
    int screenWidth;
    int screenHeight;
    GetHudScreenRect(&screenX, &screenY, &screenWidth, &screenHeight);
    flash->quad0 = new SceneModel(NULL, SMF_NONE, g_spInterfaceRoot, 0, 0, screenWidth, screenHeight, 0x80ffffff, 0, 0,
                                  0, 0);
    SetQuadTexture(flash->quad0, flash->capture->GetTexture());
    // Sampled bilinear: the original's POINT (its default map filter) shows a capture smaller than the screen as
    // blocks, and the HUD text in it with them; at the back buffer's size the quad is 1:1 and either is exact.
    NiTexturingProperty* texturing =
        static_cast<NiTexturingProperty*>(flash->quad0->m_pRoot->GetAt(0)->GetProperty(NiProperty::TEXTURING));
    if (texturing != NULL && texturing->GetBaseMap() != NULL) {
        texturing->GetBaseMap()->SetFilterMode(NiTexturingProperty::FILTER_BILERP);
    }
    flash->quad1 = new SceneModel(NULL, SMF_NONE, g_spInterfaceRoot, 0, 0, screenWidth, screenHeight, 0x80ffffff, 0, 0,
                                  0, 0);
}
#endif

void StartScreenFlash(ScreenFlash* flash, float duration) {
    flash->duration = duration;
    flash->elapsed = 0.0f;
    if (flash->capture == NULL) {
#ifdef PIRATES_MODERN
        MakeScreenFlashCapture(flash);
#else
        flash->capture = new RenderTexture;
        flash->capture->Create(DrawScene, SCREEN_FLASH_CAPTURE_SIZE, SCREEN_FLASH_CAPTURE_SIZE);
        flash->quad0 = new SceneModel(NULL, SMF_NONE, g_spInterfaceRoot, 0, 0, g_interfaceWidth, g_interfaceHeight, 0x80ffffff,
                                      0, 0, 0, 0);
        SetQuadTexture(flash->quad0, flash->capture->GetTexture());
        flash->quad1 = new SceneModel(NULL, SMF_NONE, g_spInterfaceRoot, 0, 0, g_interfaceWidth, g_interfaceHeight, 0x80ffffff,
                                      0, 0, 0, 0);
#endif
    }
    PushScreenState(g_screenId | SCREEN_DRAW_BACKDROP);
    flash->capture->Render(0.0f);
    PopScreenState();
}

void UpdateScreenFlash(ScreenFlash* flash, float dt) {
    if (flash->capture == NULL || flash->paused) {
        return;
    }
    flash->elapsed += dt;
    if (flash->elapsed < flash->duration) {
        // The capture's quad is white (its texture unchanged), the plain one black: both at the fading alpha.
        unsigned int alpha = (int)((1.0f - flash->elapsed / flash->duration) * 255.0f) << 24;
        SetQuadColour(flash->quad0, alpha | 0xffffff);
        SetQuadColour(flash->quad1, alpha);
#ifdef PIRATES_MODERN
        // Widescreen: from the screen's top left corner (StartScreenFlash); vanilla draws from the HUD's.
        int screenX;
        int screenY;
        int screenWidth;
        int screenHeight;
        GetHudScreenRect(&screenX, &screenY, &screenWidth, &screenHeight);
        DrawHudModelAt(flash->quad1, screenX, screenY, 100);
        DrawHudModelAt(flash->quad0, screenX, screenY, 100);
#else
        DrawHudModelAt(flash->quad1, 0, 0, 100);
        DrawHudModelAt(flash->quad0, 0, 0, 100);
#endif
        return;
    }
    delete flash->capture;
    flash->capture = NULL;
    if (flash->quad0 != NULL) {
        delete flash->quad0;
        flash->quad0 = NULL;
    }
#ifdef PIRATES_BUGFIX
    // The black quad was never freed; the next StartScreenFlash made another over it.
    if (flash->quad1 != NULL) {
        delete flash->quad1;
        flash->quad1 = NULL;
    }
#endif
}

#ifdef PIRATES_MODERN
// ---- Scene fades (user, 2026-11-13: "Add them anyway yes")

bool g_bSceneFades = true;
unsigned int g_sceneFadeCaptures;

bool CanStartSceneFade() {
    // Never over the original's own fades: one running, one the next frame starts, or a leader scene's.
    return g_bSceneFades && g_pScreenFlash != NULL && g_pScreenFlash->capture == NULL && g_pendingScreenFlash <= 0.0f &&
           g_leaderSceneFlash == 0.0f;
}

void CaptureSceneFade() {
    if (!CanStartSceneFade()) {
        return;
    }
    ScreenFlash* flash = g_pScreenFlash;
    MakeScreenFlashCapture(flash);
    flash->duration = SCENE_FADE_SECONDS;
    flash->elapsed = 0.0f;
    if (flash->capture->GetTexture() == NULL) {
        // No target to draw into: the cut, as the original.
        flash->elapsed = flash->duration;
        UpdateScreenFlash(flash, 0.0f);
        return;
    }
    // The last frame drawn once more into the capture, as StartScreenFlash draws the frame just presented.
    flash->capture->m_draw = DrawLastFrame;
    PushScreenState(g_screenId | SCREEN_DRAW_BACKDROP);
    flash->capture->Render(0.0f);
    PopScreenState();
    flash->capture->m_draw = DrawSceneWithAspectBars;
    g_sceneFadeCaptures++;
}
#endif