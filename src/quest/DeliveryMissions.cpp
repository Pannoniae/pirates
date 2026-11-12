#include "quest/DeliveryMissions.h"

#include <stdlib.h>

#include "game/CityQueries.h"
#include "game/CrewAllocation.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "quest/Missions.h"
#include "render/Sky.h"

// The colonial nations are the first four; the pirates come after them.
static const int s_deliveryColonialNations = NAT_Pirate;
static const int s_deliveryPirateDraws = 10;
// A map cell counting this much land or more is no place for a ship.
static const int s_deliveryLandCount = 5;
static const int s_deliveryHiPerLo = 1000000;
static const int s_deliveryThinkDelayRange = 50;
static const int s_deliveryPirateGoldRange = 1000;
static const int s_deliverySearchDistance = 9999;
static const int s_deliveryCanoeDelay = 60;
static const int s_deliveryCanoeSpacing = 30;
static const int s_deliveryCanoeCannon = 4;
static const int s_deliveryHunterManeuverability = 3;
static const int s_deliveryHunterGold = 100;
static const int s_deliveryUpgradeKinds = 8;
static const int s_deliveryShipTiers = 9;
// War canoes carry none of the shot, powder or cannon upgrades.
static const int s_deliveryCanoeUpgrades = ~(SU_ChainShot | SU_GrapeShot | SU_FinePowder | SU_BronzeCannon);

eNation PickNationAtWarWith(int nation)
{
    int draws = 0;
    int enemy;
    do {
        ++draws;
        enemy = rand1(draws >= s_deliveryPirateDraws ? s_deliveryColonialNations + 1 : s_deliveryColonialNations);
    } while (g_warPeace[nation * 8 + enemy] != WP_War);
    return (eNation)enemy;
}

void PlaceShipAtSea(int shipIndex, int xPosLo, int yPosLo)
{
    while (g_landCountMap[xPosLo * MAP_HEIGHT + yPosLo] >= s_deliveryLandCount) {
        xPosLo += rand() % 3 - 1;
        yPosLo += rand() % 3 - 1;
    }
    g_ships[shipIndex].yPosHi = yPosLo * s_deliveryHiPerLo;
    g_ships[shipIndex].xPosHi = xPosLo * s_deliveryHiPerLo;
}

int SpawnDeliveryMission(int startTown, int targetTown, eShipType shipType, eNation hunterNation,
                         eMissionType missionType)
{
    int shipIndex = CreateEmptyShip(startTown);
    if (shipIndex == -1) {
        return -1;
    }
    short missionIndex = (short)AddMission(shipIndex, BMT_Delivery, startTown, missionType);
    ship& carrier = g_ships[shipIndex];
    carrier.missionIndex = missionIndex;
    carrier.destinationCity = (short)targetTown;
    carrier.nation = g_cityStats[startTown].nation;
    carrier.type = (short)shipType;
    carrier.unkMsUntilThink = (short)(rand() % s_deliveryThinkDelayRange + 1);
    carrier.maneuverability = g_shipTypes[carrier.type].type != 0 ? 3 : 2;
    carrier.crewCount =
        (short)(g_shipTypes[carrier.type].maxCrew / 3 + rand1(g_shipTypes[carrier.type].maxCrew / 2));
    int moreCannon = rand1(g_shipTypes[carrier.type].maxCannons / 3);
    const struct shipType& carrierType = g_shipTypes[carrier.type];
    carrier.cannon = (short)((carrierType.maxCannons / 3 + moreCannon + 1) & 0xfe);
    carrier.stock.normal.food = (short)((carrierType.maxCargo - carrier.cannon) / 2);
    carrier.stock.normal.gold = (short)(carrierType.size * g_cityStats[startTown].wealthLevel / 5 * 5);
    if (g_cityStats[startTown].nation == NAT_Pirate) {
        carrier.stock.normal.gold += (short)(rand() % s_deliveryPirateGoldRange);
    }
    carrier.nameIndex = -1;
    GetShipName(shipIndex);
    for (int i = 0; i < carrier.maneuverability; ++i) {
        carrier.upgrades += (short)(1 << rand() % s_deliveryUpgradeKinds);
    }
    const cityStats& start = g_cityStats[startTown];
    const cityStats& target = g_cityStats[targetTown];
    int direction = GetDirectionFromVector(target.xPosLo - start.xPosLo, target.yPosLo - start.yPosLo);

    if (missionType == MT_IndiansAttackTown) {
        carrier.upgrades &= s_deliveryCanoeUpgrades;
        carrier.unkMsUntilThink += s_deliveryCanoeDelay;
        carrier.crewCount = (short)g_shipTypes[carrier.type].maxCrew;
        carrier.cannon = s_deliveryCanoeCannon;
        // Two more canoes like the first, setting out one after another.
        for (int i = 0; i < 2; ++i) {
            int canoeIndex = CreateEmptyShip(startTown);
            if (canoeIndex != -1) {
                ship& canoe = g_ships[canoeIndex];
                canoe = carrier;
                canoe.unkMsUntilThink += (short)(-s_deliveryCanoeSpacing - i * s_deliveryCanoeSpacing);
                canoe.flags = (eShipFlags)(canoe.flags | SF_UnkShipDescribedHasDeliveryMission);
                canoe.missionIndex = 0;
            }
        }
    } else if (missionType == MT_PiratesAttackTown) {
        carrier.crewCount = (short)g_shipTypes[carrier.type].maxCrew;
        carrier.maneuverability = 3;
    } else if (missionType == MT_NationAttacksTown) {
        carrier.crewCount = (short)g_shipTypes[carrier.type].maxCrew;
        carrier.maneuverability = 3;
    } else if (missionType == MT_DeliverTroops) {
        carrier.crewCount = (short)g_shipTypes[carrier.type].maxCrew;
    }

    if (hunterNation != -1 && missionType != MT_DeliverPeaceProposal) {
        int nationMask = 1 << hunterNation;
        for (int i = 0; i <= g_difficulty / 2; ++i) {
            int xPosLo = g_cityStats[targetTown].xPosLo;
            int yPosLo = g_cityStats[targetTown].yPosLo;
            int hunterDestination = GetClosestCityEx(xPosLo, yPosLo, nationMask, s_deliverySearchDistance, -1,
                                                     CF_Invisible | CF_UnkWithoutPort);
            if (hunterDestination == -1) {
                continue;
            }
            int hunterIndex = CreateEmptyShip(-1);
            if (hunterIndex == -1) {
                continue;
            }
            ship& hunter = g_ships[hunterIndex];
            hunter.startingCity = (short)GetClosestCity(xPosLo, yPosLo, nationMask, s_deliverySearchDistance,
                                                        CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort);
            hunter.targetShip = (short)shipIndex;
            hunter.createdTime = g_elapsedGameTicks;
            hunter.destinationCity = (short)hunterDestination;
            hunter.nation = (short)hunterNation;
            hunter.career = CAR_Privateer;
            // The hunter is of the delivery ship's tier.
            switch (shipType % s_deliveryShipTiers) {
                case ST_WarCanoe:
                    hunter.type = ST_SloopOfWar;
                    break;
                case ST_Brigantine:
                case ST_TradeGalleon:
                    hunter.type = hunterNation != NAT_Spanish ? ST_Frigate : ST_FastGalleon;
                    break;
                case ST_Frigate:
                case ST_FastGalleon:
                    hunter.type = hunterNation != NAT_Spanish ? ST_ShipOfTheLine : ST_WarGalleon;
                    break;
                default:
                    hunter.type = ST_Brig;
                    break;
            }
            hunter.maneuverability = s_deliveryHunterManeuverability;
            hunter.crewCount =
                (short)(g_shipTypes[hunter.type].maxCrew / 3 + rand1(g_shipTypes[hunter.type].maxCrew / 2));
            int moreHunterCannon = rand1(g_shipTypes[hunter.type].maxCannons / 2);
            const struct shipType& hunterType = g_shipTypes[hunter.type];
            hunter.cannon = (short)((hunterType.maxCannons / 3 + moreHunterCannon + 1) & 0xfe);
            hunter.stock.normal.food = (short)((hunterType.maxCargo - hunter.cannon) / 2);
            hunter.stock.normal.gold =
                (short)(rand1(g_cityStats[hunter.startingCity].wealthLevel * 10) + s_deliveryHunterGold);
            for (int j = 0; j < hunter.maneuverability; ++j) {
                hunter.upgrades += (short)(1 << rand() % s_deliveryUpgradeKinds);
            }
            PlaceShipAtSea(hunterIndex, xPosLo, yPosLo);
            // Facing back along the delivery ship's course.
            int heading = (direction ^ DIR_S) << 29;
            hunter.targetHeading = heading;
            hunter.heading = heading;
            hunter.startingCity = (short)GetCityNearShip(hunterIndex);
            hunter.nameIndex = -1;
            GetShipName(hunterIndex);
        }
    }
    return missionIndex;
}
