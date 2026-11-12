// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef SAILING_SHIPWAKEFX_H
#define SAILING_SHIPWAKEFX_H

#include "game/GameTypes.h"
#include "render/EffectManager.h"

int FUN_00429610();  // returns HCURSOR
int FUN_0042b660();
int FUN_0042b6f0();
int FUN_0042b7c0();
char FUN_0042b810();
char FUN_0042c000();

// Models FUN_00429610 loads (the file each is loaded from); read by battle/ShipBattleCore (u055).
extern SceneModel g_cloudModel;                    // 4cc498: cloud00.nif
extern SceneModel g_cannonBallShadowModel;         // 4cc3d8: cannon_ball_shadow.nif
extern SceneModel g_cannonFlashModel;              // 4cc618: flash.nif
extern SceneModel g_smokeExplosionModel;           // 4cc6d8: smoke explosion.nif
extern SceneModel g_sinkingFrothModel;             // 4cc9d8: fx_ship_sinking_froth.nif
extern SceneModel g_shipExplosionModel;            // 4cca98: fx_ship_destruction_explosion.nif
extern SceneModel g_smokeTrailModel;               // 4ccd98: smoketrail.nif
extern SceneModel g_cannonFireModels[3];           // 4cce58: fx_cannon_fire_01..03.nif
extern SceneModel g_cannonHitImpactModels[3];      // 4cd098: fx_cannon_hit_impact01..03.nif
extern SceneModel g_cannonLightModel;              // 4cd458: fx_cannon_light.nif
extern SceneModel g_burningSmokeModels[3];         // 4cd518: fx_burning_smoke_low / medium / high_damage.nif
extern SceneModel g_cannonBallSplashModels[3];     // 4cd8d8: cannon_ball_splash_01..03.nif
extern SceneModel g_shipBattleModels[9];           // 4cee98: tartane-battle.kfm, sloop1-battle.kfm, ... by hull kind
extern SceneModel g_loadBarModel;                  // 4d3998: loadBar.dds

#endif
