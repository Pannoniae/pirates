#include "duel/Duel.h"

#include <NiD3DShaderFactory.h>
#include <stdlib.h>
#include <string.h>

#include "audio/AudioControl.h"
#include "audio/AudioEmitters.h"
#include "battle/BattleSetup.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "duel/DuelSetup.h"
#include "game/CityEconomy.h"
#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "land/RampartScene.h"
#include "menu/IntroScene.h"
#include "render/EffectManager.h"
#include "render/HudDraw.h"
#include "render/Renderer.h"
#include "render/SceneLighting.h"
#include "render/ShipModelParts.h"
#include "render/ShipShaders.h"
#include "render/Sky.h"
#include "render/Water.h"
#include "scene/CrewModels.h"
#include "town/TownScene.h"
#include "ui/MessageBox.h"

int GetDuelViewDeckPos()
{
    int anim = g_duelFighters[0].anim;
    int pos = g_duelFighters[0].deckPos;
    int otherAnim = g_duelFighters[1].anim;
    if (anim == 0x1a || anim == 0x19) {
        pos += 2;
    } else if (anim == 6 || anim == 8 || anim == 2) {
        pos++;
    } else if (anim == 0x12 || anim == 0x15) {
        if (otherAnim == 0x1a || otherAnim == 0x19) {
            pos -= 2;
        } else if (otherAnim == 8 || otherAnim == 2) {
            pos--;
        }
    } else if (anim == 0x14 && otherAnim == 6) {
        pos--;
    }
    if (pos < -7) {
        return -7;
    }
    if (pos > 7) {
        pos = 7;
    }
    return pos;
}

String GetDuelOpponentModel(int nation, int crew, int level, int villain, int pirateCaptain, bool unk)
{
    String name;
    g_duelOpponentCaptain = -1;
    g_bDuelUnkFlag = false;
    g_bDuelBlackbeard = false;
    g_bDuelUberVillain = false;
    if (g_duelLocation == DST_Tavern) {
        if (level >= DUEL_MILITARY_LEVEL) {
            g_duelWeapons[1] = 2;
            if (villain >= V_Chatterly && villain < V_Mendoza) {
                switch (villain) {
                case V_Chatterly:
                    name = "quest_degenerate";
                    break;
                case V_Farthingsworth:
                    name = "quest_embezzler";
                    break;
                case V_Connery:
                    name = "quest_spy";
                    break;
                case V_Shawshank:
                    name = "quest_extortionist";
                    break;
                case V_Faulkes:
                    name = "quest_traitor";
                    break;
                }
                g_duelIntro = 0x82;
                goto extension;
            } else if (villain >= V_Mendoza) {
                switch (villain) {
                case V_Mendoza:
                    name = "evil_foreigner_s04_";
                    break;
                case V_Raymondo:
                    name = "evil_foreigner_s03_";
                    break;
                case V_Montalban:
                    name = "uber_villain_";
                    g_bDuelUberVillain = true;
                    break;
                }
                g_duelIntro = 0x87;
            } else {
                switch (nation) {
                case 0:
                    name = "evil_foreigner_s04_";
                    break;
                case 1:
                    name = "evil_foreigner_s02_";
                    break;
                case 2:
                    name = "evil_foreigner_s03_";
                    break;
                default:
                    name = "evil_foreigner_s01_";
                    break;
                }
                g_duelIntro = 0x87;
            }
        } else {
            g_duelSwordModel = nation + DUEL_GUARD_SWORD_MODEL;
            g_duelWeapons[1] = g_swordWeapons[g_duelSwordModel];
            switch (nation) {
            case 1:
                name = "cpt_grd_e_";
                break;
            case 2:
                name = "cpt_grd_f_";
                break;
            case 3:
                name = "cpt_grd_d_";
                break;
            default:
                name = "cpt_grd_s_";
                break;
            }
        }
    } else if (g_duelLocation == DST_GardenFountain) {
        g_duelSwordModel = rand() % 5 + DUEL_GUARD_SWORD_MODEL;
        g_duelWeapons[1] = g_swordWeapons[g_duelSwordModel];
        switch (nation) {
        case 0:
            name = "cpt_grd_s_";
            break;
        case 1:
            name = "cpt_grd_e_";
            break;
        case 2:
            name = "cpt_grd_f_";
            break;
        default:
            name = "cpt_grd_d_";
            break;
        }
    } else if (g_duelLocation == DST_GardenPool) {
        g_bDuelUnkFlag = true;
        name = "fencing_instructor";
        if (g_bUnkFencingSword) {
            g_duelSwordModel = DUEL_INSTRUCTOR_SWORD_MODEL;
        }
        g_duelWeapons[1] = 0;
        goto extension;
    } else if (g_duelLocation == DST_Ramparts) {
        g_duelSwordModel = rand() % 5 + DUEL_GUARD_SWORD_MODEL;
        g_duelWeapons[1] = g_swordWeapons[g_duelSwordModel];
        switch (nation) {
        case 0:
            name = "cpt_grd_s_";
            break;
        case 1:
            name = "cpt_grd_e_";
            break;
        case 2:
            name = "cpt_grd_f_";
            break;
        default:
            name = "cpt_grd_d_";
            break;
        }
        if (level >= DUEL_VILLAIN_LEVEL) {
            switch (villain) {
            case V_Mendoza:
                name = "evil_foreigner_s04_";
                break;
            case V_Raymondo:
                name = "evil_foreigner_s03_";
                break;
            case V_Montalban:
                name = "uber_villain_";
                g_bDuelUberVillain = true;
                break;
            }
            g_duelSwordModel = -1;
            g_duelWeapons[1] = 2;
            g_duelIntro = 0x259;
        }
    } else if (nation == DUEL_NATION_PIRATE) {
        if (level >= DUEL_VILLAIN_LEVEL && villain != -1) {
            switch (villain) {
            case V_Blackbeard:
                name = "blackbeard_";
                g_bDuelBlackbeard = true;
                break;
            case V_CaptainKidd:
                name = "william_kidd_";
                break;
            case V_JeanLafitte:
                name = "jean_lafitte_";
                break;
            case V_StedeBonnet:
                name = "stede_bonnet_";
                break;
            case V_LOlonnais:
                name = "lolonnais_";
                break;
            case V_RocBrasiliano:
                name = "roc_brasiliano_";
                break;
            case V_BartRoberts:
                name = "bart_roberts_";
                break;
            case V_JackRackham:
                name = "jack_rackham_";
                break;
            default:
                name = "henry_morgan_";
                break;
            }
            g_duelIntro = 300;
            g_duelLocation = DST_ShipDeck1;
            g_duelWeapons[1] = 2;
        } else {
            g_duelSwordModel = rand() % 5;
            g_duelWeapons[1] = g_swordWeapons[g_duelSwordModel];
            if (pirateCaptain == -1) {
                name = "firstmate_";
            } else {
                int captain = pirateCaptain % DUEL_PIRATE_CAPTAIN_COUNT;
                if (captain < 0) {
                    captain = 0;
                } else if (captain > DUEL_PIRATE_CAPTAIN_COUNT - 1) {
                    captain = DUEL_PIRATE_CAPTAIN_COUNT - 1;
                }
                g_duelOpponentCaptain = captain;
                switch (captain) {
                case 1:
                    name = "blackbeard_";
                    break;
                case 2:
                    name = "william_kidd_";
                    break;
                case 3:
                    name = "stede_bonnet_";
                    break;
                case 4:
                    name = "lolonnais_";
                    break;
                case 5:
                    name = "bart_roberts_";
                    break;
                case 6:
                    name = "jack_rackham_";
                    break;
                case 7:
                    name = "uber_villain_";
                    break;
                default:
                    name = "henry_morgan_";
                    break;
                }
            }
        }
    } else if (level >= DUEL_VILLAIN_LEVEL && villain >= V_Mendoza) {
        switch (villain) {
        case V_Mendoza:
            name = "evil_foreigner_s04_";
            break;
        case V_Raymondo:
            name = "evil_foreigner_s03_";
            break;
        case V_Montalban:
            name = "uber_villain_";
            g_bDuelUberVillain = true;
            break;
        }
        g_duelSwordModel = -1;
        g_duelIntro = 300;
        g_bDuelUnkFlag = true;
        if (villain == V_Montalban && unk) {
            g_bDuelUnkFlag = false;
        }
        g_duelWeapons[1] = 2;
    } else if (level >= DUEL_MILITARY_LEVEL) {
        g_duelSwordModel = rand() % 5 + DUEL_GUARD_SWORD_MODEL;
        g_duelWeapons[1] = g_swordWeapons[g_duelSwordModel];
        switch (nation) {
        case 1:
            string_format(&name, "milit_cpt_e0%1d_", (crew & 3) + 1);
            break;
        case 2:
            string_format(&name, "milit_cpt_f0%1d_", (crew & 3) + 1);
            break;
        case 3:
            string_format(&name, "milit_cpt_d0%1d_", (crew & 3) + 1);
            break;
        default:
            string_format(&name, "milit_cpt_s0%1d_", (crew & 3) + 1);
            break;
        }
    } else {
        g_duelSwordModel = rand() % 5 + DUEL_GUARD_SWORD_MODEL;
        g_duelWeapons[1] = g_swordWeapons[g_duelSwordModel];
        switch (nation) {
        case 1:
            string_format(&name, "merch_cap_e%1d_", (crew & 3) + 1);
            break;
        case 2:
            string_format(&name, "merch_cap_f%1d_", (crew & 3) + 1);
            break;
        case 3:
            string_format(&name, "merch_cap_d%1d_", (crew & 3) + 1);
            break;
        default:
            string_format(&name, "merch_cap_s%1d_", (crew & 3) + 1);
            break;
        }
    }

    switch (g_duelLocation) {
    case DST_ShipDeck1:
        name += "deck01";
        if (g_duelIntro == 0) {
            name += "_no_intro";
        }
        break;
    case DST_ShipDeck2:
        name += "deck02";
        if (g_duelIntro == 0) {
            name += "_no_intro";
        }
        break;
    case DST_ShipDeck3:
        name += "deck03";
        if (g_duelIntro == 0) {
            name += "_no_intro";
        }
        break;
    case DST_GardenFountain:
    case DST_GardenPool:
        name += "fountain";
        break;
    case DST_Tavern:
        name += "tavern";
        break;
    case DST_Ramparts:
        name += "ramparts";
        break;
    }
extension:
    if (g_bDuelUberVillain) {
        g_duelWeapons[1] = 1;
    }
    name += ".kfm";
    return name;
}

void LoadDuelStage(int nation, SceneModelPtr* props, char* winCamera, char* loseCamera)
{
    switch (g_player.specialItems[IT_Armor]) {
    case 0:
        if (g_player.specialItems[IT_FencingShirt]) {
            strcpy(g_strBuffer, "pc_puffyshirt_duel_");
        } else {
            strcpy(g_strBuffer, "pc_duel_");
        }
        break;
    case 1:
        strcpy(g_strBuffer, "pc_leather_duel_");
        break;
    case 2:
        strcpy(g_strBuffer, "pc_armor_duel_");
        break;
    }
    switch (g_duelLocation) {
    case DST_ShipDeck2:
        strcat(g_strBuffer, "deck02.kfm");
        strcpy(winCamera, "pc_win_d2_cam.kfm");
        strcpy(loseCamera, "pc_lose_d2_cam.kfm");
        props[0] = new SceneModel(g_pUnkSceneNode3, "pc_win_d2_cutlass.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        break;
    case DST_ShipDeck3:
        strcat(g_strBuffer, "deck03.kfm");
        strcpy(winCamera, "pc_win_d3_cam.kfm");
        strcpy(loseCamera, "pc_lose_d3_cam.kfm");
        props[2] = new SceneModel(g_pUnkSceneNode3, "pc_win_d3.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        break;
    case DST_GardenFountain:
    case DST_GardenPool:
        strcat(g_strBuffer, "fountain01.kfm");
        strcpy(winCamera, "fountain_cam.kfm");
        strcpy(loseCamera, "fountain_cam.kfm");
        props[0] = new SceneModel(g_pUnkSceneNode3, "fountain_sword.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        props[1] = new SceneModel(g_pUnkSceneNode3, "fountain_vase.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        break;
    case DST_Tavern:
        strcat(g_strBuffer, "tavern01.kfm");
        strcpy(winCamera, "Tavern_camera.kfm");
        strcpy(loseCamera, "Tavern_camera.kfm");
        break;
    case DST_Ramparts:
        if (g_duelOpponentLevel < DUEL_VILLAIN_LEVEL) {
            strcat(g_strBuffer, "ramparts.kfm");
            strcpy(winCamera, "ramparts_camera.kfm");
        } else {
            strcat(g_strBuffer, "ramparts_uber_villain.kfm");
            strcpy(winCamera, "cam_uber_pc_win.kfm");
        }
        strcpy(loseCamera, "ramparts_camera.kfm");
        props[0] = new SceneModel(g_pUnkSceneNode3, "ramparts_ladder.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        props[1] = new SceneModel(g_pUnkSceneNode3, "ramparts_torch.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        break;
    default:
        if (nation == DUEL_NATION_PIRATE && g_duelOpponentLevel >= DUEL_VILLAIN_LEVEL) {
            strcat(g_strBuffer, "top10_crate.kfm");
            strcpy(winCamera, "top10_cam.kfm");
            strcpy(loseCamera, "pc_lose_cam.kfm");
            props[0] = new SceneModel(g_pUnkSceneNode3, "top10_props.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        } else {
            strcat(g_strBuffer, "deck01.kfm");
            strcpy(winCamera, "pc_win_cam.kfm");
            strcpy(loseCamera, "pc_lose_cam.kfm");
        }
        break;
    }
}

duelOutcome* Duel(int stage, duelOutcome* pOutcome, int playerCrew, int playerLevel, int opponentCrew,
                  int opponentLevel, int nation, eVillain villain, int pirateCaptain, SceneModel* tavernInterface,
                  DuelOptions* options)
{
    WaitCursor waitCursor;
    Reflection waterReflection;
    int savedObjectDetail = g_objectDetail;
    char savedText[64];
    strcpy(savedText, g_strBuffer);
    int timeOfDay = g_timeOfDay;
    NiColor savedBackground = g_backgroundColor;
    if (stage == DST_Tavern) {
        SetBackgroundColor(g_tavernBackgroundColor);
    }
    PushScreenState(g_screenId | DUEL_SCREEN_ID);
    bool unk1C = false;
    bool unk1D = false;
    g_duelLocation = stage;
    g_duelOpponentNation = nation;
    g_duelWeapons[1] = 0;
    g_duelWeapons[0] = 0;
    g_duelWeapons[1] = rand() % 3;
    int light = DL_Noon;
    g_duelUnkC0 = 0;
    UnkHideWorldScene();
    if (g_duelLocation <= DST_ShipDeck3) {
        light = SetDuelTimeOfDay(timeOfDay, true);
        if (light == DL_Sunset) {
            FUN_004d96a0(g_pUnkSkyDome, "skydome_lateday.nif", 0.65f);
        } else if (light == DL_Night) {
            FUN_004d96a0(g_pUnkSkyDome, "skydome_night.nif", 0.65f);
        }
    }
    memset(g_duelUnkCells, 0, sizeof(g_duelUnkCells));
    g_duelUnk70 = -1;
    g_duelOpponentLevel = opponentLevel;
    int level = opponentLevel + g_difficulty;
    if (g_duelLocation == DST_Tavern && opponentLevel == 2 && nation != -1) {
        int rank = (g_player.promotions[nation] - 1) / 2;
        if (rank < 0) {
            rank = 0;
        } else if (rank > 2) {
            rank = 2;
        }
        level += rank;
    }
    if (level != 0 && g_playerSkill == PS_Fencing) {
        level--;
    }
    g_duelIntro = 0;
    if (g_duelLocation != DST_GardenFountain && g_duelLocation != DST_GardenPool) {
        g_duelIntro = g_player.specialItems[IT_Pistols] ? DUEL_INTRO_PISTOL : 0;
    }
    UnkSceneTriple duelScene = {0, 0x4504d2c9, (int)0xc4dc853f};
    UnkSceneTriple savedScene = SwapUnkSceneTriple(duelScene);
    bool waterWasHidden = false;
    if (!g_pWater->m_bShown) {
        waterWasHidden = true;
        g_pWater->Show();
    }
    g_pWater->SetUnk68(true);
    int savedWaterHeight = (int)g_pWater->m_height;
    float savedWaterTexScale = GetWaterTexScale();
    g_pWater->SetDetail(g_bIsSlowMachine ? 0 : 1);
    g_pWater->SetHeight(g_duelWaterLevel - 150);
    float waterTexScale = 2.5f;
    NiD3DShaderFactory::UpdateGlobalShaderConstant("fWaterTexScale", sizeof(waterTexScale), &waterTexScale);

    SceneModelPtr fighters[3];
    SceneModelPtr duelProps[2];
    SceneModelPtr props[3];
    SceneModelPtr unkModel17C;
    SceneModelPtr explosion;
    SceneModelPtr unkModel168;
    SceneModelPtr crewExtra;
    SceneModelPtr groundProps[3];
    SceneModelPtr crew[3];
    SceneModelPtr enemyCrew[3];
    SceneModelPtr blackbeardFire;
    SceneModelPtr blackbeardSmoke;
    SceneModelPtr stageModel;
    SceneModelPtr railing;
    SceneModelPtr swordHit;
    // The crew counters: [0..9] the player's, [10..19] the opponent's, one model per digit.
    SceneModelPtr crewCounts[20];
    SceneModelPtr dizzy;
    SceneModelPtr smoke;
    SceneModelPtr stageEffects[DUEL_STAGE_EFFECT_COUNT];
    SceneModelPtr energyBar;
    g_pUnkSkyDome->m_pEntity->SetPosition(0.0f, 0.0f, (float)-g_duelWaterLevel);
    g_pUnkSkyDome->m_pEntity->Update(0.0f);

    String opponentModel;
    g_duelSwordModel = -1;
    opponentModel = GetDuelOpponentModel(nation, opponentCrew, g_duelOpponentLevel, villain, pirateCaptain,
                                         options != NULL ? options->unk1C : false);
    fighters[1] = new SceneModel(g_pUnkSceneNode2, opponentModel.m_chars, 0, 0, 0, 0, -1, 0, 0, 0, 0);
    FUN_004a6710(g_duelIntro, g_duelLocation, nation, g_bDuelUberVillain);
    char winCamera[128];
    char loseCamera[128];
    LoadDuelStage(nation, props, winCamera, loseCamera);
    fighters[0] = FUN_004af680(g_pUnkSceneNode2, g_strBuffer, 0, 0, 0, 0, -1, 1, 0, 0, 0, 0);
    crewCounts[0] = new SceneModel(g_pUnkOverlayNode, "Crewcount_01.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    crewCounts[1] = new SceneModel(g_pUnkOverlayNode, "Crewcount_02.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    crewCounts[2] = new SceneModel(g_pUnkOverlayNode, "Crewcount_03.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    crewCounts[3] = new SceneModel(g_pUnkOverlayNode, "Crewcount_04.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    crewCounts[4] = new SceneModel(g_pUnkOverlayNode, "Crewcount_05.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    crewCounts[5] = new SceneModel(g_pUnkOverlayNode, "Crewcount_06.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    crewCounts[6] = new SceneModel(g_pUnkOverlayNode, "Crewcount_07.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    crewCounts[7] = new SceneModel(g_pUnkOverlayNode, "Crewcount_08.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    crewCounts[8] = new SceneModel(g_pUnkOverlayNode, "Crewcount_09.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    crewCounts[9] = new SceneModel(g_pUnkOverlayNode, "Crewcount_10.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    crewCounts[10] = crewCounts[0]->Clone(0);
    crewCounts[11] = crewCounts[1]->Clone(0);
    crewCounts[12] = crewCounts[2]->Clone(0);
    crewCounts[13] = crewCounts[3]->Clone(0);
    crewCounts[14] = crewCounts[4]->Clone(0);
    crewCounts[15] = crewCounts[5]->Clone(0);
    crewCounts[16] = crewCounts[6]->Clone(0);
    crewCounts[17] = crewCounts[7]->Clone(0);
    crewCounts[18] = crewCounts[8]->Clone(0);
    crewCounts[19] = crewCounts[9]->Clone(0);
    SceneModelPtr loseCameraModel = new SceneModel(g_pUnkWorldRoot, loseCamera, 0, 0, 0, 0, -1, 0, 0, 0, 0);
    SceneModelPtr winCameraModel = new SceneModel(g_pUnkWorldRoot, winCamera, 0, 0, 0, 0, -1, 0, 0, 0, 0);
    SceneModelPtr cameraModel;
    SceneModelPtr player = fighters[0];
    SceneModelPtr opponent = fighters[1];
    switch (g_duelLocation) {
    case DST_ShipDeck1:
        cameraModel = new SceneModel(g_pUnkWorldRoot, "cam_deck_01.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        break;
    case DST_ShipDeck2:
        cameraModel = new SceneModel(g_pUnkWorldRoot, "cam_deck_02.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        break;
    case DST_ShipDeck3:
        cameraModel = new SceneModel(g_pUnkWorldRoot, "cam_deck_03.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        break;
    case DST_GardenPool:
        cameraModel = new SceneModel(g_pUnkWorldRoot, "cam_dueling_garden_v2.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        break;
    case DST_Tavern:
        cameraModel = new SceneModel(g_pUnkWorldRoot, "Tavern_camera.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        break;
    }
    g_duelUnkD4 = 250;
    g_duelUnkC8 = 0x55;
    g_duelUnkD0 = -3;
    g_duelStagePlacement = 0;
    if (g_duelLocation >= DST_ShipDeck1 && g_duelLocation <= DST_ShipDeck3) {
        switch (light) {
        case DL_Noon:
            smoke = new SceneModel(g_pUnkWorldRoot, "fx_drifting_smoke_noon.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case DL_Sunset:
            smoke = new SceneModel(g_pUnkWorldRoot, "fx_drifting_smoke_sunset.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case DL_Night:
            smoke = new SceneModel(g_pUnkWorldRoot, "fx_drifting_smoke_night.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        }
    }
    switch (g_duelLocation) {
    case DST_ShipDeck1:
        switch (light) {
        case DL_Noon:
            stageModel = new SceneModel(g_pUnkWorldRoot, "Ship_Deck_01.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case DL_Sunset:
            stageModel = new SceneModel(g_pUnkWorldRoot, "Ship_Deck_01s.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case DL_Night:
            stageModel = new SceneModel(g_pUnkWorldRoot, "Ship_Deck_01n.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        }
        FUN_004bed70(stageModel, 1);
        break;
    case DST_ShipDeck2:
        switch (light) {
        case DL_Noon:
            stageModel = new SceneModel(g_pUnkWorldRoot, "Ship_Deck_02.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case DL_Sunset:
            stageModel = new SceneModel(g_pUnkWorldRoot, "Ship_Deck_02s.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case DL_Night:
            stageModel = new SceneModel(g_pUnkWorldRoot, "Ship_Deck_02n.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        }
        g_duelUnkD0 = -16;
        FUN_004bed70(stageModel, 1);
        break;
    case DST_ShipDeck3:
        switch (light) {
        case DL_Noon:
            stageModel = new SceneModel(g_pUnkWorldRoot, "Ship_Deck_03.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case DL_Sunset:
            stageModel = new SceneModel(g_pUnkWorldRoot, "Ship_Deck_03s.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case DL_Night:
            stageModel = new SceneModel(g_pUnkWorldRoot, "Ship_Deck_03.n.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        }
        g_duelUnkD4 = -g_duelUnkD4;
        g_duelUnkD0 = -2;
        FUN_004bed70(stageModel, 1);
        break;
    case DST_GardenFountain:
        g_pWater->Hide();
        stageModel = new SceneModel(g_pUnkWorldRoot, "dueling_garden_001.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        g_duelUnkD0 = -16;
        break;
    case DST_GardenPool:
        g_pWater->Hide();
        stageModel = new SceneModel(g_pUnkWorldRoot, "dueling_garden_002.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        g_duelWaterLevel = 0;
        g_duelUnkD0 = -16;
        break;
    case DST_Tavern:
        g_pWater->Hide();
        switch (g_duelOpponentNation) {
        case 0:
            stageModel = new SceneModel(g_pUnkWorldRoot, "tav_s_duel.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case 1:
            stageModel = new SceneModel(g_pUnkWorldRoot, "tav_e_duel.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case 2:
            stageModel = new SceneModel(g_pUnkWorldRoot, "tav_f_duel.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        default:
            stageModel = new SceneModel(g_pUnkWorldRoot, "tav_d_duel.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        }
        railing = new SceneModel(g_pUnkWorldRoot, "tavern_railing.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        g_spDuelTavernWindow = new SceneModel(g_pUnkSceneNode2, "tavern_window.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        g_spDuelTavernCrew = CreateCrewModel(g_duelOpponentNation, 2, options != NULL ? options->unk18 : 0);
        g_spDuelBrokenGlass =
            new SceneModel(g_pUnkSceneNode2, "broken_glass_pieces.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        g_spRenderer->SetBackgroundColor(g_tavernBackgroundColor);
        g_screenId &= ~1;
        g_duelUnkD4 = 0;
        g_duelUnkD0 = 2;
        g_duelStagePlacement = 1;
        break;
    case DST_Ramparts:
        stageModel = new SceneModel(g_pUnkWorldRoot, "ramparts_01.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
        g_pWater->SetHeight(g_duelWaterLevel - 250);
        g_duelUnkD0 = -16;
        break;
    }

    g_strBuffer[0] = '\0';
    if (g_duelLocation <= DST_ShipDeck3 && playerCrew > 1) {
        g_struct1.SetText("The ships collide with a mighty crash! ");
        g_struct1.AppendText("As your crew rushes to attack, the enemy captain approaches with his sword drawn!\n");
    }
    if (g_difficulty != 0) {
        WordWrap(40, 0);
        g_struct1.AppendText(
            "Select your weapon...\n Longsword (Versatile)\n Rapier (Quick attack)\n Cutlass (Solid defense)\n");
        if (g_strBuffer[0] != '\0') {
            g_dialogFrameTexture = "TBB_HigherAlpha.dds";
            g_unkMessageBoxAnchor = -1001.0f;
            int weapon = UnkShowMsgOrAskPlayer(g_windowWidth2 / 4, g_windowHeight2 / 5 | 1, "ChooseWeapon.dds", 0,
                                               (unsigned long)-1, NULL, NULL, -1, 0, 1);
            g_dialogFrameTexture = "TBB.dds";
            if (weapon < 0) {
                g_duelWeapons[0] = 0;
            } else {
                g_duelWeapons[0] = weapon > 2 ? 2 : weapon;
            }
        }
    } else {
        g_duelWeapons[0] = 0;
    }

    // The texture variants FUN_00481560 gave each crewman: [i][0] the player's crew[i], [i][1] enemyCrew[i],
    // [i][2] crewExtra (row 0 only).
    int crew2aVariants[3][3];
    int crew6aVariants[3][3];
    int crew6bVariants[3][3];
    if (playerCrew != -1) {
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                crew6bVariants[i][j] = 0;
                crew2aVariants[i][j] = 0;
                crew6aVariants[i][j] = 0;
            }
        }
        if (savedObjectDetail != 0) {
            crew[0] = FUN_00481560(0, 0, (unsigned int)-1, &crew2aVariants[0][0], &crew6aVariants[0][0],
                                   &crew6bVariants[0][0], -1, g_pUnkSceneNode3);
            crew[1] = FUN_00481560(0, 0, (unsigned int)-1, &crew2aVariants[1][0], &crew6aVariants[1][0],
                                   &crew6bVariants[1][0], -1, g_pUnkSceneNode3);
            crew[2] = FUN_00481560(0, 0, (unsigned int)-1, &crew2aVariants[2][0], &crew6aVariants[2][0],
                                   &crew6bVariants[2][0], -1, g_pUnkSceneNode3);
            enemyCrew[0] = FUN_00481560(0, 1, (unsigned int)-1, &crew2aVariants[0][1], &crew6aVariants[0][1],
                                        &crew6bVariants[0][1], g_duelOpponentNation, g_pUnkSceneNode3);
            enemyCrew[1] = FUN_00481560(0, 1, (unsigned int)-1, &crew2aVariants[1][1], &crew6aVariants[1][1],
                                        &crew6bVariants[1][1], g_duelOpponentNation, g_pUnkSceneNode3);
            enemyCrew[2] = FUN_00481560(0, 1, (unsigned int)-1, &crew2aVariants[2][1], &crew6aVariants[2][1],
                                        &crew6bVariants[2][1], g_duelOpponentNation, g_pUnkSceneNode3);
#ifdef PIRATES_BUGFIX
            // The extra crewman's "crew_6b" variant goes to his own slot, not over crew[1]'s.
            crewExtra = FUN_00481560(0, 0, (unsigned int)-1, &crew2aVariants[0][2], &crew6aVariants[0][2],
                                     &crew6bVariants[0][2], -1, g_pUnkSceneNode3);
#else
            crewExtra = FUN_00481560(0, 0, (unsigned int)-1, &crew2aVariants[0][2], &crew6aVariants[0][2],
                                     &crew6bVariants[1][0], -1, g_pUnkSceneNode3);
#endif
        }
    }
    energyBar = new SceneModel(g_pUnkOverlayNode, "energyBar.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    swordHit = new SceneModel(g_pUnkSceneNode3, "fx_sword_hit_thrust.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    dizzy = new SceneModel(g_pUnkSceneNode3, "dizzy_fx_only.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    for (int i = 0; i < DUEL_STAGE_EFFECT_COUNT; i++) {
        if (g_duelStageEffects[g_duelLocation][i].path != NULL) {
            stageEffects[i] = new SceneModel(g_pUnkSceneNode3, g_duelStageEffects[g_duelLocation][i].path, 0, 0, 0, 0,
                                             -1, 0, 0, 0, 0);
            stageEffects[i]->m_duration = -1.0f;
        } else {
            stageEffects[i] = NULL;
        }
    }
    duelProps[0] = new SceneModel(g_pUnkSceneNode3, "duel_props.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    duelProps[1] = new SceneModel(g_pUnkSceneNode3, "duel_props.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    groundProps[1] = new SceneModel(g_pUnkSceneNode3, "bucket_ground.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    groundProps[2] = new SceneModel(g_pUnkSceneNode3, "gaff_ground.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    explosion = new SceneModel(g_pUnkSceneNode3, "fx_explosion_on_deck.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
    explosion->GetRoot();

    if (g_duelOpponentCaptain != -1) {
        String variant;
        String texture;
        switch (g_duelOpponentCaptain) {
        case 1:
            variant = "blackbeard_var.dds";
            texture = "blackbeard_512.dds";
            break;
        case 2:
            variant = "kidd_var.dds";
            texture = "Kidd_512.dds";
            break;
        case 3:
            variant = "bonnet_var.dds";
            texture = "Bonnet_512.dds";
            break;
        case 4:
            variant = "lollonais_var.dds";
            texture = "lolonnais_512.dds";
            break;
        case 5:
            variant = "roberts_var.dds";
            texture = "Roberts.dds";
            break;
        case 6:
            variant = "rackam_var.dds";
            texture = "rackam.dds";
            break;
        case 7:
            variant = "uber_villian_var.dds";
            texture = "uber_villian.dds";
            break;
        default:
            variant = "morgan_var.dds";
            texture = "Henry_Morgan512.dds";
            break;
        }
        FUN_004bf760(fighters[1]->GetRoot(), 0, texture.m_chars, variant.m_chars);
    }
    if (g_bDuelBlackbeard) {
        blackbeardFire =
            new SceneModel(g_pUnkSceneNode3, "fx_blackbeard_fire.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
        blackbeardFire->SetUnk4000();
        blackbeardSmoke =
            new SceneModel(g_pUnkSceneNode3, "fx_blackbeard_smoke.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
        FUN_004c1080(fighters[1], "fx_blackbeard_fire", blackbeardFire, 100, -1);
        FUN_004c1080(fighters[1], "fx_blackbeard_fire", blackbeardSmoke, 100, -1);
    }
    AttachDuelSword(fighters[1]);
    AttachDuelSword(duelProps[1]);
    AttachDuelSword(props[2]);
    if (g_bIsSlowMachine) {
        for (unsigned int i = 0; i < 2; i++) {
            FUN_00501e50(fighters[i]->GetRoot());
            FUN_00501f40(fighters[i]->GetRoot(), 3);
            FUN_004afb90(fighters[i]->GetRoot());
            fighters[i]->GetRoot()->Update(0.0f, true);
            fighters[i]->GetRoot()->UpdateEffects();
        }
    }
    if (playerCrew != -1 && savedObjectDetail != 0) {
        for (int i = 0; i < 3; i++) {
            AttachNifAtNode(crew[i], "bolt_on_right_hand", "crew_cutlass.nif", 1);
            AttachNifAtNode(enemyCrew[i], "bolt_on_right_hand", "crew_cutlass.nif", 1);
            if (g_bIsSlowMachine) {
                FUN_00501e50(crew[i]->GetRoot());
                FUN_00501f40(crew[i]->GetRoot(), 3);
                crew[i]->GetRoot()->Update(0.0f, true);
                crew[i]->GetRoot()->UpdateEffects();
                FUN_00501e50(enemyCrew[i]->GetRoot());
                FUN_00501f40(enemyCrew[i]->GetRoot(), 3);
                enemyCrew[i]->GetRoot()->Update(0.0f, true);
                enemyCrew[i]->GetRoot()->UpdateEffects();
            }
        }
        AttachNifAtNode(crewExtra, "bolt_on_right_hand", "crew_cutlass.nif", 1);
        for (int i = 0; i < 3; i++) {
            SceneModel* models[3] = {crew[i], enemyCrew[i], crewExtra};
            for (int j = 0; j < 3; j++) {
                if (crew2aVariants[i][j] != 0) {
                    FUN_004bf760(models[j]->GetRoot(), 0, "crew_2a.dds",
                                 crew2aVariants[i][j] == 1 ? "crew_2a_var1.dds" : "crew_2a_var2.dds");
                } else if (crew6aVariants[i][j] != 0) {
                    FUN_004bf760(models[j]->GetRoot(), 0, "crew_6a.dds", "crew_6a_var1.dds");
                } else if (crew6bVariants[i][j] != 0) {
                    FUN_004bf760(models[j]->GetRoot(), 0, "crew_6b.dds", "crew_6b_var1.dds");
                }
            }
        }
    }

    g_duelUnkCC = g_duelUnkD0;
    if (g_duelLocation == DST_Tavern) {
        if (tavernInterface == NULL) {
            tavernInterface = LoadTavernInterface(g_duelOpponentNation);
        }
        FUN_004bed70(tavernInterface, 99);
        g_duelUnkCC = -2;
        FUN_004bed70(stageModel, 6);
    }
    String oldTexture;
    String newTexture;
    if (g_duelOpponentNation != 3) {
        for (int i = 1; i <= 10; i++) {
            string_format(&oldTexture, "Crewcount_%02d.dds", i);
            string_format(&newTexture, "Crewcount_%c_%02d.dds", "sefdp"[g_duelOpponentNation], i);
            FUN_004bf760(crewCounts[10 + i - 1]->GetRoot(), 0, oldTexture.m_chars, newTexture.m_chars);
        }
    }
    for (int i = 1; i <= 10; i++) {
        string_format(&oldTexture, "Crewcount_%02d.dds", i);
        string_format(&newTexture, "Crewcount_p_%02d.dds", i);
        FUN_004bf760(crewCounts[i - 1]->GetRoot(), 0, oldTexture.m_chars, newTexture.m_chars);
    }
    PushWorldLightsOff();
    g_bUnkSceneLightsAttached = 1;
    explosion->GetRoot();
    UnkAttachSceneLights(stageModel);
    if (g_duelLocation >= DST_GardenFountain && g_duelLocation <= DST_GardenPool) {
        const DuelStagePlacement& place = g_duelStagePlacements[g_duelStagePlacement];
        PlaceSceneModel(stageModel, place.heading, place.x, place.y, place.z);
    }
    for (int i = 0; i < DUEL_STAGE_EFFECT_COUNT; i++) {
        SceneModel* effect = stageEffects[i];
        if (effect != NULL) {
            if (g_duelStageEffects[g_duelLocation][i].anim != -1) {
                FUN_004c1080(stageModel, g_duelStageEffects[g_duelLocation][i].dummy, effect, 100,
                             g_duelStageEffects[g_duelLocation][i].anim);
                if (g_bTavernInterfaceLoaded) {
                    FUN_004c1080(tavernInterface, g_duelStageEffects[g_duelLocation][i].dummy, stageEffects[i], 100,
                                 g_duelStageEffects[g_duelLocation][i].anim);
                }
            } else {
                FUN_004c1080(stageModel, g_duelStageEffects[g_duelLocation][i].dummy, effect, 100, -1);
                if (g_bTavernInterfaceLoaded) {
                    FUN_004c1080(tavernInterface, g_duelStageEffects[g_duelLocation][i].dummy, stageEffects[i], 100,
                                 -1);
                }
            }
        }
    }
    if (g_duelLocation == DST_ShipDeck1 || g_duelLocation == DST_ShipDeck2 || g_duelLocation == DST_ShipDeck3) {
        const DuelStagePlacement& place = g_duelStagePlacements[g_duelStagePlacement];
        FUN_004a6fc0(stageModel, place.heading, place.x, place.y, place.z);
    } else if (g_duelLocation == DST_Tavern) {
        FUN_004c12a0(stageModel, "fx_lantern", stageEffects[0], 0);
        if (g_bTavernInterfaceLoaded) {
            FUN_004c12a0(tavernInterface, "fx_lantern", stageEffects[0], 0);
        }
    }
    if (g_duelLocation == DST_Tavern) {
        NiPoint3 floor;
        FUN_004c1000(stageModel, "cl_floor01", &floor);
        floor.z += g_duelWaterLevel;
        for (int i = 0; i < 2; i++) {
            fighters[i]->m_shadowPoint = floor;
        }
        stageModel->SetLitNode(railing->GetRoot());
    }

    if (g_duelIntro == 0) {
        FUN_004a69b0(0, 1, -1, -1);
        FUN_004a21c0();
    }
    g_crewSwordSet = g_duelWeapons[0];
    g_crewSwordIndex = g_player.specialItems[IT_Swords];
    AttachCrewSwords(fighters[0]);
    AttachCrewSwords(duelProps[0]);
    AttachCrewSwords(props[0]);
    AttachCrewSwords(props[1]);
    if (g_duelIntro != 0) {
        if (g_duelIntro == DUEL_INTRO_PIRATE || g_duelIntro == DUEL_INTRO_PISTOL) {
            SceneModelPtr introCamera;
            if (g_duelLocation == DST_Tavern) {
                introCamera =
                    new SceneModel(g_pUnkWorldRoot, "intro_cam_tavern.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
            } else if (g_duelLocation == DST_ShipDeck3) {
                introCamera =
                    new SceneModel(g_pUnkWorldRoot, "intro_cam_deck03.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
            } else {
                introCamera = new SceneModel(g_pUnkWorldRoot, "intro_cam.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
            }
            SceneModelPtr rope = new SceneModel(g_pUnkSceneNode2, "rope_swing.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
            SceneModelPtr ship;
            switch (light) {
            case DL_Noon:
                ship = new SceneModel(g_pUnkWorldRoot, "ship_intro.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
                break;
            case DL_Sunset:
                ship = new SceneModel(g_pUnkWorldRoot, "ship_intro_s.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
                break;
            case DL_Night:
                ship = new SceneModel(g_pUnkWorldRoot, "ship_intro_n.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
                break;
            }
            bool played = true;
            if (g_duelIntro == DUEL_INTRO_PIRATE) {
                // The opponent swings over from his ship on the rope: the fighters and the rope are lit by the
                // ship's lights until he lands.
                stageModel->ClearLitNode(fighters[0]->GetRoot());
                ship->SetLitNode(fighters[0]->GetRoot());
                stageModel->ClearLitNode(rope->GetRoot());
                ship->SetLitNode(rope->GetRoot());
                g_bUnkSceneLightsAttached = 1;
                PreloadDuelIntro(DUEL_INTRO_PIRATE, 0xf, introCamera, fighters);
                if (g_player.specialItems[IT_Pistols]) {
                    PreloadDuelIntro(DUEL_INTRO_PIRATE, 0xf0, introCamera, fighters);
                } else {
                    PreloadDuelIntro(DUEL_INTRO_PIRATE, 0x80, introCamera, fighters);
                }
                WaitForBackgroundLoads();
                SetDuelShadowPoints(1, fighters, ship, crew, enemyCrew);
                FUN_004bed70(ship, 1);
                played = PlayDuelIntro(DUEL_INTRO_PIRATE, 1, introCamera, ship, rope, fighters, g_duelIntro,
                                       options != NULL ? options->text0.m_chars : String().m_chars);
                if (played) {
                    SetDuelShadowPoints(1, fighters, stageModel, crew, enemyCrew);
                    FUN_004bed70(ship, 2);
                    played = PlayDuelIntro(DUEL_INTRO_PIRATE, 2, introCamera, stageModel, NULL, fighters, -1,
                                           options != NULL ? options->text0.m_chars : String().m_chars);
                    if (played) {
                        SetDuelShadowPoints(1, fighters, ship, crew, enemyCrew);
                        FUN_004bed70(ship, 1);
                        played = PlayDuelIntro(DUEL_INTRO_PIRATE, 4, introCamera, ship, rope, fighters, -1,
                                               options != NULL ? options->text0.m_chars : String().m_chars);
                    }
                }
                SetDuelShadowPoints(1, fighters, stageModel, crew, enemyCrew);
                FUN_004bed70(ship, 2);
                ship->ClearLitNode(fighters[0]->GetRoot());
                stageModel->SetLitNode(fighters[0]->GetRoot());
                ship->ClearLitNode(rope->GetRoot());
                stageModel->SetLitNode(rope->GetRoot());
                if (played) {
                    played = PlayDuelIntro(DUEL_INTRO_PIRATE, 8, introCamera, stageModel, NULL, fighters, -1,
                                           options != NULL ? options->text0.m_chars : String().m_chars);
                }
            }
            if (played) {
                if (g_player.specialItems[IT_Pistols]) {
                    PreloadDuelIntro(DUEL_INTRO_PIRATE, 0xf0, introCamera, fighters);
                    WaitForBackgroundLoads();
                    PlayDuelIntro(DUEL_INTRO_PIRATE, 0xf0, introCamera, stageModel, NULL, fighters,
                                  g_duelIntro == DUEL_INTRO_PIRATE ? -1 : g_duelIntro,
                                  options != NULL ? options->text0.m_chars : String().m_chars);
                } else {
                    PreloadDuelIntro(DUEL_INTRO_PIRATE, 0x80, introCamera, fighters);
                    WaitForBackgroundLoads();
                    PlayDuelIntro(DUEL_INTRO_PIRATE, 0x80, introCamera, stageModel, NULL, fighters, -1,
                                  options != NULL ? options->text0.m_chars : String().m_chars);
                }
            }
        }
        if (g_duelIntro == DUEL_INTRO_CRIMINAL) {
            SceneModelPtr introCamera =
                new SceneModel(g_pUnkWorldRoot, "Tavern_camera.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
            PreloadDuelIntro(DUEL_INTRO_CRIMINAL, 7, introCamera, fighters);
            WaitForBackgroundLoads();
            PlayDuelIntro(DUEL_INTRO_CRIMINAL, 7, introCamera, stageModel, tavernInterface, fighters, g_duelIntro,
                          options != NULL ? options->text0.m_chars : String().m_chars);
        }
        if (g_duelIntro == DUEL_INTRO_FOREIGNER) {
            SceneModelPtr introCamera =
                new SceneModel(g_pUnkWorldRoot, "Tavern_camera.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
            PreloadDuelIntro(DUEL_INTRO_FOREIGNER, 7, introCamera, fighters);
            WaitForBackgroundLoads();
            PlayDuelIntro(DUEL_INTRO_FOREIGNER, 7, introCamera, stageModel, tavernInterface, fighters, g_duelIntro,
                          options != NULL ? options->text0.m_chars : String().m_chars);
        }
        if (g_duelIntro == DUEL_INTRO_RAMPARTS) {
            SceneModelPtr introCamera =
                new SceneModel(g_pUnkWorldRoot, "cam_uber_intro.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
            SceneModelPtr locket =
                new SceneModel(g_pUnkSceneNode2, "locket_uber_intro.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
            SceneModelPtr thrownLocket =
                new SceneModel(g_pUnkSceneNode2, "locket_thrown.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
            PreloadDuelIntro(DUEL_INTRO_RAMPARTS, 0x7ff, introCamera, fighters);
            WaitForBackgroundLoads();
            if (PlayDuelIntro(DUEL_INTRO_RAMPARTS, 0x1ff, introCamera, stageModel, locket, fighters, g_duelIntro,
                              options != NULL ? options->text0.m_chars : String().m_chars)) {
                PlayDuelIntro(DUEL_INTRO_RAMPARTS, 0x600, introCamera, stageModel, thrownLocket, fighters, -1,
                              options != NULL ? options->text0.m_chars : String().m_chars);
            }
        }
    }

    g_bUnkSceneLightsAttached = 1;
    SetCameraNearFar(g_pCamera, 0.01f, 58000.0f);
    FUN_004a6f00();
    g_unkCameraDistance = 100;
    g_unkDistToTargetInShipBattle = 100;
    int unk198 = 0;
    int unkD4 = 0;
    g_cameraTargetY = 0;
    g_unkCameraTargetY2 = 0;
    g_cameraTargetX = 0;
    g_unkCameraTargetX2 = 0;
    if (g_duelLocation == DST_ShipDeck3) {
        g_cameraTargetX = -g_duelUnkD4;
        g_unkCameraTargetX2 = -g_duelUnkD4;
    }
    FUN_004ad0c0(g_unkCameraTargetX2 + 256, -256, g_duelWaterLevel + 161, -0x20000000, 0x0b60b60b, 0, 0x20000000);
    if (g_duelLocation == DST_GardenPool) {
        InitDuelWaterReflection(stageModel->GetRoot(), &waterReflection);
    }
    int unk14C = -1;
    int unk148 = -1;
    // The deck's 16 positions (1..15 used): 1 or 2 where something stands that the fighters run into; none on the
    // garden and tavern stages.
    int deckObstacles[17];
    memset(deckObstacles, 0, sizeof(deckObstacles));
    for (int i = 0; i < 4; i++) {
        deckObstacles[1 + rand() % 15] = (i & 1) ? 1 : 2;
    }
    if (g_duelLocation == DST_GardenFountain || g_duelLocation == DST_GardenPool || g_duelLocation == DST_Tavern) {
        memset(deckObstacles, 0, sizeof(deckObstacles));
    }

    memset(g_duelFighters, 0, sizeof(g_duelFighters));
    g_duelFighters[1].queuedMove = -1;
    g_duelFighters[0].queuedMove = -1;
    g_duelFighters[1].queuedMove2 = -1;
    g_duelFighters[0].queuedMove2 = -1;
    g_duelFighters[1].unk34 = -1;
    g_duelFighters[0].unk34 = -1;
    g_duelFighters[0].level = playerLevel;
    g_duelFighters[0].crew = playerCrew;
    g_duelFighters[1].level = level;
    g_duelFighters[1].crew = opponentCrew;
    unsigned int allowedMoves = g_duelMoveMask;
    if (allowedMoves == 0) {
        allowedMoves = 0x0fffffff;
    }
    g_duelFighters[0].allowedMoves = allowedMoves;
    g_duelFighters[1].allowedMoves = allowedMoves;
    g_duelFighters[0].x = 30;
    g_duelFighters[1].x = -70;
    g_duelFighters[0].y = 0;
    g_duelFighters[1].y = 0;
    if (g_duelLocation == DST_ShipDeck3 || g_duelLocation == DST_Tavern) {
        g_duelFighters[0].flags |= 0x20;
        g_duelFighters[1].flags |= 0x20;
    }
    int pistols = g_player.specialItems[IT_Pistols];
    int unk40 = 0;
    int unk144 = 0;
    int unk44 = 0;
    int unk30 = 0;
    int unk20 = 0;
    int unk64 = (pistols + 4) * 10;
    if (g_player.specialItems[IT_Pistols]) {
        g_duelFighters[0].deckPos -= pistols;
        g_duelFighters[1].deckPos -= pistols;
        g_duelFighters[0].x = 30 - g_duelUnk74 * pistols;
        g_duelFighters[1].x = -70 - g_duelUnk74 * pistols;
    }
    int unk154 = 0;
    FlushInput();
    // TODO(u011): not transcribed from 1e7a5 to 24c4c: SetCursor of waitCursor's saved cursor (WaitCursor, off limits
    // in game/ShipSpawn.h this wave, has no public way to it), an empty SceneModelPtr, a local set to 1, then the
    // frame loop (its head at 1e7d3, to 24358), the switch at 209f2 and the clean-up. The locals above with Unk names
    // are the loop's, as the initialisation sets them.
    return pOutcome;
}
