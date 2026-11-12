#include "duel/DuelSetup.h"

#include <stdlib.h>

#include <NiMain.h>

#include "core/String.h"
#include "core/TextFormat.h"
#include "duel/Duel.h"
#include "game/GameGlobals.h"
#include "game/NameTables.h"
#include "render/EffectManager.h"
#include "render/Renderer.h"
#include "render/SceneLighting.h"
#include "render/ShipModelParts.h"
#include "render/ShipShaders.h"
#include "sailing/SailingLoop.h"
#include "ui/MessageBox.h"

// The stage and difficulty menus are asked again after a cancel.
#define DUEL_TEST_STAGE_MENU \
    "Select Stage...\n Ship Deck 1\n Ship Deck 2\n Ship Deck 3\n Garden/Fountain\n Garden/Pool\n Tavern\n Ramparts\n"
#define DUEL_TEST_DIFFICULTY_MENU \
    "Select Difficulty...\n Easy (Tutorial)\n Moderate\n Difficult\n Very Difficult\n Impossible\n"

eDuelingSkill GetRandomDuelingSkill(bool firstThree)
{
    int count = firstThree ? 3 : 6;
    switch (count > 0 ? rand() % count : 0) {
        case 0:
            return DS_Unknown8;
        case 1:
            return DS_Unknown1;
        case 2:
            return DS_Unknown7;
        case 3:
            return DS_Unknown2;
        case 4:
            return DS_Unknown4;
        case 5:
            return DS_Unknown6;
    }
    return DS_None;
}

static int AskDuelTest(int y)
{
    return UnkShowMsgOrAskPlayer(g_windowWidth2 / 8, y, "mutiny.pcx", 0, (unsigned long)-1, NULL, NULL, -1, 0, 0);
}

void DuelTestMenu()
{
    int stage;
    int enemyCrew;
    int nation;
    int villain;
    int captain;
    int playerCrew;
    int choice;
    duelOutcome outcome;

    if (g_bQuitting) {
        return;
    }
    LoadPirateNames();
    DuelOptions options;
    g_bNotInDuelTest = false;
    g_duelMoveMask = 0;
    g_struct1.SetText(DUEL_TEST_STAGE_MENU);
    stage = AskDuelTest(g_windowHeight2 / 2);
    if (stage == -1) {
        return;
    }
    do {
        g_struct1.SetText(DUEL_TEST_DIFFICULTY_MENU);
        g_difficulty = AskDuelTest(g_windowHeight2 * 2 / 3);
        if (g_difficulty != -1) {
            goto pickTime;
        }
    askStage:
        g_struct1.SetText(DUEL_TEST_STAGE_MENU);
        stage = AskDuelTest(g_windowHeight2 / 2);
    } while (stage != -1);
    return;

pickTime:
    FUN_004add70(DUEL_NOON_TIME);
    enemyCrew = rand() % 4 + 48;
    if (stage <= DST_ShipDeck3) {
        g_struct1.SetText("Select Stage Time...\n Noon\n Sunset (1 pistol)\n Night (2 pistols)\n");
        switch (AskDuelTest(g_windowHeight2 * 2 / 3)) {
            case -1:
                goto cancelled;
            case 0:
                FUN_004add70(DUEL_NOON_TIME);
                g_player.specialItems[IT_Pistols] = 0;
                g_player.specialItems[IT_Swords] = 0;
                options.unk20 = 0;
                break;
            case 1:
                FUN_004add70(DUEL_SUNSET_TIME);
                g_player.specialItems[IT_Pistols] = 1;
                g_player.specialItems[IT_Swords] = 1;
                options.unk20 = 2;
                break;
            case 2:
                FUN_004add70(DUEL_NIGHT_TIME);
                g_player.specialItems[IT_Pistols] = 2;
                g_player.specialItems[IT_Swords] = 2;
                options.unk20 = 3;
                break;
            case 3:
                g_duelIntro = 1;
                g_struct1.SetText("Select Character...\n 01\n 02\n 03\n 04\n");
                enemyCrew = AskDuelTest(g_windowHeight2 * 2 / 3) + 48;
                break;
        }
    }

pickNation:
    if (g_difficulty == 0) {
        g_gameFlags |= GF_Unknown16;
    }
    g_struct1.SetText("Select Nationality...\n Spanish\n English\n French\n Dutch\n Pirate\n");
    nation = AskDuelTest(g_windowHeight2 * 2 / 3);
    if (nation == -1) {
        goto cancelled;
    }
    captain = -1;
    playerCrew = stage <= DST_ShipDeck3 ? 50 : -1;
    villain = rand() % 10;
    if (stage == DST_Tavern) {
        if (nation == NAT_Pirate) {
            g_struct1.SetText("Select Bad Guy...\n Chatterly\n Farthingsworth\n Connery\n Shawshank\n Faulkes\n"
                              " Evil Foreigner\n Mendoza\n Raymondo\n Montalban\n");
            choice = AskDuelTest(g_windowHeight2 / 2);
            if (choice == -1) {
                goto pickNation;
            }
            if (choice < 5) {
                villain = choice + V_Chatterly;
                g_difficulty = 2;
            }
            if (choice == 5) {
                villain = 0;
                g_difficulty = 2;
            } else if (choice == 6) {
                villain = V_Mendoza;
                g_difficulty = 2;
            } else if (choice == 7) {
                villain = V_Raymondo;
                g_difficulty = 2;
            } else if (choice == 8) {
                villain = V_Montalban;
                g_difficulty = 4;
            }
        }
    } else if (stage == DST_Ramparts) {
        if (nation == NAT_Pirate) {
            g_difficulty = 4;
            villain = V_Montalban;
        }
    } else if (stage <= DST_ShipDeck3 && nation == NAT_Pirate) {
        g_struct1.SetText("Select Bad Guy...\n First Mate\n Mendoza\n Raymondo\n Montalban\n");
        g_struct1.AppendText(" Pirate Captain 1 (Morgan variant)\n Pirate Captain 2 (Blackbeard variant)\n"
                             " Pirate Captain 3 (Kidd variant)\n");
        g_struct1.AppendText(" Pirate Captain 4 (Bonnet variant)\n Pirate Captain 5 (L'Olonnais variant)\n"
                             " Pirate Captain 6 (Roberts variant)\n");
        g_struct1.AppendText(" Pirate Captain 7 (Rackham variant)\n Pirate Captain 8 (Uber Villain variant)\n");
        for (int i = 1; i < 10; ++i) {
            g_struct1.AppendText(" @TOP10\n", g_topPirateNames[i]);
        }
        choice = AskDuelTest(0);
        if (choice == -1) {
            goto pickNation;
        }
        if (choice == 1) {
            nation = NAT_English;
            villain = V_Mendoza;
            g_difficulty = 4;
        } else if (choice == 2) {
            nation = NAT_English;
            villain = V_Raymondo;
            g_difficulty = 4;
        } else if (choice == 3) {
            nation = NAT_English;
            villain = V_Montalban;
            g_difficulty = 4;
        } else {
            if (choice >= 4 && choice <= 11) {
                captain = choice - 4;
            }
            if (choice > 11) {
                villain = choice - 11;
                g_difficulty = 4;
            }
        }
    }
    g_struct1.SetText("Bad Guy");
    Duel(stage, &outcome, playerCrew, 4, enemyCrew, g_difficulty + 1, nation, (eVillain)villain, captain, NULL,
         &options);
    g_gameFlags &= ~GF_Unknown16;
    g_bNotInDuelTest = true;
    return;

cancelled:
    g_struct1.SetText(DUEL_TEST_DIFFICULTY_MENU);
    g_difficulty = AskDuelTest(g_windowHeight2 * 2 / 3);
    if (g_difficulty != -1) {
        goto pickTime;
    }
    goto askStage;
}

void RandomlyClearDuelCells()
{
    for (int i = 0; i < 90; ++i) {
        if (rand() % 2 != 0) {
            g_duelUnkCells[i] = 0;
        }
    }
}

bool IsSpecialDuelAnim(int anim)
{
    return (anim >= 80 && anim <= 83) || (anim >= 66 && anim <= 69) || (anim >= 1100 && anim <= 1103) ||
           (anim >= 1130 && anim <= 1131) || (anim >= 40 && anim <= 47);
}

int DuelFightersFree()
{
    if (!(g_gameFlags & GF_UnkPaused) && !IsSpecialDuelAnim(g_duelFighters[0].anim) &&
        !IsSpecialDuelAnim(g_duelFighters[1].anim)) {
        return 1;
    }
    return 0;
}

void AttachCrewSwords(SceneModel* model)
{
    if (model != NULL) {
        model->GetRoot();
        bool attached =
            AttachNifAtNode(model, "Cutlass_01_belt", g_crewSwordModels[g_crewSwordSet][g_crewSwordIndex], 1);
        attached |= AttachNifAtNode(model, "Cutlass_02", g_crewSwordModels[g_crewSwordSet][g_crewSwordIndex], 1);
        attached |= AttachNifAtNode(model, "Cutlass_03", g_crewSwordModels[g_crewSwordSet][g_crewSwordIndex], 1);
        attached |= AttachNifAtNode(model, "sword_dummy", g_crewSwordModels[g_crewSwordSet][g_crewSwordIndex], 1);
        if (attached) {
            g_bSwordsAttached = true;
        }
    }
}

void AttachDuelSword(SceneModel* model)
{
    if (model != NULL && g_duelSwordModel != -1) {
        model->GetRoot();
        bool attached = AttachNifAtNode(model, "Cutlass_01_belt", g_swordModels[g_duelSwordModel], 1);
        attached |= AttachNifAtNode(model, "Cutlass_02", g_swordModels[g_duelSwordModel], 1);
        attached |= AttachNifAtNode(model, "Cutlass_03", g_swordModels[g_duelSwordModel], 1);
        attached |= AttachNifAtNode(model, "sword_dummy", g_swordModels[g_duelSwordModel], 1);
        if (attached) {
            g_bSwordsAttached = true;
        }
    }
}

SceneModel* LoadTavernInterface(int nation)
{
    g_bTavernInterfaceLoaded = true;
    switch (nation) {
        case NAT_Spanish:
            return new SceneModel(g_pUnkWorldRoot, "tav_s_iface.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        case NAT_English:
            return new SceneModel(g_pUnkWorldRoot, "tav_e_iface.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        case NAT_French:
            return new SceneModel(g_pUnkWorldRoot, "tav_f_iface.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        default:
            return new SceneModel(g_pUnkWorldRoot, "tav_d_iface.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    }
}

void FreeTavernInterface(SceneModel* model)
{
    if (g_bTavernInterfaceLoaded) {
        g_bTavernInterfaceLoaded = false;
        delete model;
    }
}

void InitDuelWaterReflection(NiNode* stage, Reflection* reflection)
{
    unsigned int vertexShader;
    unsigned int pixelShader;
    GetSupportedShaderVersions(&vertexShader, &pixelShader);
    if (pixelShader > 10) {
        NiNode* shaderWater = static_cast<NiNode*>(stage->GetObjectByName("dg2_water_shader"));
        NiNode* plainWater = static_cast<NiNode*>(stage->GetObjectByName("dg2_water"));
        plainWater->GetAt(0)->SetAppCulled(true);
        shaderWater->SetAppCulled(false);
        shaderWater->GetAt(0)->SetAppCulled(false);
        stage->UpdateEffects();
        stage->UpdateProperties();
        reflection->Init(shaderWater->GetAt(0), g_pCamera);
    }
}

void ReleaseDuelWaterReflection(Reflection* reflection)
{
    unsigned int vertexShader;
    unsigned int pixelShader;
    GetSupportedShaderVersions(&vertexShader, &pixelShader);
    if (pixelShader > 10) {
        reflection->Release();
    }
}

void RenderDuelWaterReflection(Reflection* reflection, NiAVObject* reflected)
{
    unsigned int vertexShader;
    unsigned int pixelShader;
    GetSupportedShaderVersions(&vertexShader, &pixelShader);
    if (pixelShader > 10) {
        g_pUnkWaterArg->UpdateEffects();
        reflection->m_spScene->AttachChild(g_pUnkSceneNode2, true);
        reflection->m_spScene->Update(0.0f, true);
        reflection->m_spScene->AttachChild(g_pUnkWorldRoot, true);
        reflection->m_spScene->Update(0.0f, true);
        NiAVObject* waterShader = g_pUnkWorldRoot->GetObjectByName("dg2_water_shader");
        waterShader->SetAppCulled(true);
        reflection->Render(reflected);
        waterShader->SetAppCulled(false);
        reflection->m_spScene->DetachChild(g_pUnkSceneNode2);
        reflection->m_spScene->Update(0.0f, true);
        reflection->m_spScene->DetachChild(g_pUnkWorldRoot);
        reflection->m_spScene->Update(0.0f, true);
        g_pUnkWaterArg->AttachChild(g_pUnkSceneNode2, true);
        g_pUnkWaterArg->AttachChild(g_pUnkWorldRoot, true);
        g_pUnkWaterArg->UpdateEffects();
    }
}

void SetDuelShadowPoints(int shadow, SceneModelPtr* fighters, SceneModel* stage, SceneModelPtr* extras1,
                         SceneModelPtr* extras2)
{
    String nodeName;
    string_format(&nodeName, "shadow_%02d", shadow);
    NiPoint3 point;
    FUN_004c1000(stage, nodeName.m_chars, &point);
    fighters[0]->m_shadowPoint = point;
    fighters[1]->m_shadowPoint = point;
    for (int i = 0; i < 3; ++i) {
        if (extras1 != NULL && extras1[i] != NULL) {
            extras1[i]->m_shadowPoint = point;
        }
        if (extras2 != NULL && extras2[i] != NULL) {
            extras2[i]->m_shadowPoint = point;
        }
    }
}

unsigned int DrawDuelKeypad(unsigned int flags, int a2)
{
    int move = g_duelFighters[0].move;
    if (move == 1) {
        return kKeypad(flags | KPH_1, a2, 3);
    }
    if (move == 8) {
        return kKeypad(flags | KPH_8, a2, 3);
    }
    if (move == 7) {
        return kKeypad(flags | KPH_7, a2, 3);
    }
    if (move == 2) {
        return kKeypad(flags | KPH_2, a2, 3);
    }
    if (move == 6) {
        return kKeypad(flags | KPH_6, a2, 3);
    }
    if (move == 4) {
        return kKeypad(flags | KPH_4, a2, 3);
    }
    if (move == 9) {
        flags |= KPH_9;
    }
    return kKeypad(flags, a2, 3);
}

int SetDuelTimeOfDay(int time, bool apply)
{
    if (time >= 1000 && time < 1500) {
        if (apply) {
            FUN_004add70(DUEL_NOON_TIME);
        }
        return DL_Noon;
    }
    if (time >= 1500 && time < 2030) {
        if (apply) {
            FUN_004add70(DUEL_SUNSET_TIME);
            SetFogColor(NiColor(237.0f, 117.0f, 83.0f));
        }
        return DL_Sunset;
    }
    if (apply) {
        FUN_004add70(DUEL_NIGHT_TIME);
    }
    return DL_Night;
}
