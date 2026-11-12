#include "dance/DanceSupport.h"

#include <windows.h>

#include <NiMain.h>

#include "audio/AudioControl.h"
#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "render/EffectManager.h"
#include "render/HudDraw.h"
#include "render/Renderer.h"
#include "render/SceneLighting.h"
#include "render/ShipShaders.h"
#include "render/Sky.h"
#include "town/TownScene.h"
#include "ui/Fonts.h"

// The animations from this one on are dance_outro_camera.kfm's, the ones before it dance_intro_camera.kfm's.
static const int DANCE_OUTRO_FIRST = 70;

bool PlayDanceCamera(int animation, SceneModel* player, SceneModel* daughter, SceneModel* ballroom,
                     Reflection* floorReflection)
{
    SceneModelPtr spCamera;
    bool completed = true;
    if (animation < DANCE_OUTRO_FIRST) {
        spCamera = new SceneModel(g_pUnkSceneNode2, "dance_intro_camera.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    } else {
        spCamera = new SceneModel(g_pUnkSceneNode2, "dance_outro_camera.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    }
#ifdef PIRATES_BUGFIX
    // Without the camera model nothing was pushed to pop, and the loop below would read the null model.
    if (spCamera == NULL) {
        return false;
    }
    FUN_004ae5b0(spCamera, "Camera01");
#else
    if (spCamera != NULL) {
        FUN_004ae5b0(spCamera, "Camera01");
    } else {
        PopCamera();
    }
#endif
    SetCameraNearFar(g_pCamera, 1.0f, 50000.0f);
    SceneModelPtr spLetterbox = CreateLetterbox();
    FUN_00488ed0(1.0f);
    switch (animation) {
        case 60:
            FUN_004a2080(142, -1, -1, -1);
            FUN_004a21c0();
            break;
        case 70:
            FUN_004a2080(146, -1, -1, -1);
            FUN_004a21c0();
            break;
        case 71:
            FUN_004a2080(145, -1, -1, -1);
            FUN_004a21c0();
            break;
        case 72:
            FUN_004a2080(144, -1, -1, -1);
            FUN_004a21c0();
            break;
    }
    int last = animation + 1;
    for (int i = animation; i < last; ++i) {
        int timeMs = 0;
        int duration = (int)(spCamera->GetAnimationDuration(i) * 1000.0f);
        int start = (int)(g_currentScaledInputLogTimeSecs * 1000.0f);
        if (duration > 0) {
            do {
                int key = GetRawInput(NULL);
                if (key == VK_ESCAPE || key == VK_SPACE || key == VK_RETURN || MOUSE_MODE != 0 || g_bQuitting) {
                    if (g_bMusicPlaying) {
                        FUN_00489130(&g_musicSound);
                        g_bMusicPlaying = false;
                    }
                    completed = false;
                    i = last;
                    break;
                }
                ballroom->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, i, timeMs);
                if (player->GetAnimation(i) != NULL) {
                    player->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, i, timeMs);
                }
                if (daughter->GetAnimation(i) != NULL) {
                    daughter->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, i, timeMs);
                }
                spCamera->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, -1, 0);
                spCamera->SetAnimationTime(i, timeMs);
                spCamera->Animate();
                spCamera->m_bDrawn = false;
                unsigned int vertexShader;
                unsigned int pixelShader;
                GetSupportedShaderVersions(&vertexShader, &pixelShader);
                if (pixelShader > 10) {
                    floorReflection->m_spScene->AttachChild(g_pUnkSceneNode3, true);
                    floorReflection->m_spScene->Update(0.0f, true);
                    floorReflection->m_spScene->AttachChild(g_pUnkWorldRoot, true);
                    floorReflection->m_spScene->Update(0.0f, true);
                    NiAVObject* floorShader = g_pUnkWorldRoot->GetObjectByName("f_br_floor_shader");
                    floorShader->SetAppCulled(true);
                    floorReflection->Render(ballroom->GetRoot());
                    floorShader->SetAppCulled(false);
                    floorReflection->m_spScene->DetachChild(g_pUnkSceneNode3);
                    floorReflection->m_spScene->Update(0.0f, true);
                    floorReflection->m_spScene->DetachChild(g_pUnkWorldRoot);
                    floorReflection->m_spScene->Update(0.0f, true);
                    g_pUnkWaterArg->AttachChild(g_pUnkSceneNode3, true);
                    g_pUnkWaterArg->AttachChild(g_pUnkWorldRoot, true);
                    g_pUnkWaterArg->UpdateEffects();
                }
                DrawLetterbox(spLetterbox);
                FUN_004d0cd0(0, 0.0f, 0);
                Sleep(5);
                timeMs = -start - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
            } while (timeMs < duration);
        }
    }
    PopCamera();
    return completed;
}
