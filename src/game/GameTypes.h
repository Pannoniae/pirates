// The game's data structs and enums, seeded from the IDA database (tools/types/mkheader.py, tools/plan/headers.py).
// Shared by every unit and owned by the lead: a worker that needs a field renamed, retyped or added
// says so in its report.
#pragma once
#include <windows.h>

#pragma pack(push, 1)

struct shipType;
struct shopData;
struct string;
struct struct1;
struct struct1_vtbl;
struct variable;
struct varValue;
struct struct2;
struct topPirate;
struct ship;
struct stream;
struct virtualStream;
struct virtualStream_vtbl;
struct stream_vtbl;
struct battleShip;
struct stringint_map;
struct stringint_map_vtbl;
struct stringint_map_bucket;
struct gamepadState;
struct gamepadChannel;
struct gamepads;
struct cityStats;
struct city;
struct playerData;
struct stringp;
struct logEntry;
struct mission;
struct deliveryMission;
struct villianQuest;
struct cityLocation;
struct mapQuest;
struct oldLogEvent;
struct landingParty;
struct duelOutcome;
struct normalShipStock;
struct topPirateShipStock;
union shipStock;
struct cannonBall;
struct shipwright;

enum eGoodType
{
    GT_Gold = 0,
    GT_Food = 1,
    GT_Luxuries = 2,
    GT_Goods = 3,
    GT_Spice = 4,
    GT_Sugar = 5,
    GT_Cannons = 6,
};

enum eVarType
{
    VT_Number = 0,
    VT_String = 1,
    VT_Char = 2,
    VT_StringIndex = 3,
};

enum ePlayerSkill
{
    PS_Fencing = 0,
    PS_Gunnery = 1,
    PS_Navigation = 2,
    PS_Medicine = 3,
    PS_Romance = 4,
};

enum eItemLevel
{
    IL_None = 0,
    IL_Basic = 1,
    IL_Advanced = 2,
};

enum eItemType
{
    IT_Swords = 0,
    IT_Pistols = 1,
    IT_Armor = 2,
    IT_FencingShirt = 3,
    IT_Telescope = 4,
    IT_Rutter = 5,
    IT_Barometer = 6,
    IT_Instrument = 7,
    IT_Disguise = 8,
    IT_Medicine = 9,
    IT_IndianArtifact = 10,
    IT_JesuitArtifact = 11,
    IT_Jewelry = 12,
    IT_DancingShoes = 13,
    IT_StylishHat = 14,
    IT_Lockpicks = 15,
    IT_ShipSignal = 16,
};

enum eSpecialists
{
    SP_Carpenter = 1,
    SP_Sailmaker = 2,
    SP_Cooper = 4,
    SP_Gunner = 8,
    SP_Surgeon = 16,
    SP_Navigator = 32,
    SP_Quartermaster = 64,
    SP_Cook = 128,
};

enum eTopPirateFlags
{
    TPF_PlayerGotTreasure = 1,
    TPF_HasVillainQuest = 2,
};

enum eShipUpgrades
{
    SU_CopperPlating = 1,
    SU_CottonSails = 2,
    SU_TripleHammocks = 4,
    SU_IronScantlings = 8,
    SU_ChainShot = 16,
    SU_GrapeShot = 32,
    SU_FinePowder = 64,
    SU_BronzeCannon = 128,
};

enum eFileMode
{
    MM_3h_eFileMode = 3,
    FM_Read = 1,
    FM_Write = 2,
    FM_ReadWrite = 3,
};

enum eFileFlags
{
    FF_RandomAccess = 2,
};

enum eInputLoggingMode
{
    ILM_Uninitialized = 0,
    ILM_NoLogging = 1,
    ILM_SaveInput = 2,
    ILM_LoadInput = 3,
};

enum eShipType
{
    ST_WarCanoe = 0,  // low-tier ships
    ST_Sloop = 1,
    ST_Brigantine = 2,
    ST_CoastalBarque = 3,
    ST_Fluyt = 4,
    ST_Merchantman = 5,
    ST_Frigate = 6,
    ST_FastGalleon = 7,
    ST_TradeGalleon = 8,
    ST_Pinnace = 9,  // middle-tier ships
    ST_SloopOfWar = 10,
    ST_Brig = 11,
    ST_Barque = 12,
    ST_LargeFluyt = 13,
    ST_LargeMerchantman = 14,
    ST_LargeFrigate = 15,
    ST_WarGalleon = 16,
    ST_RoyalGalleon = 17,
    ST_MailRunner = 18,  // top-tier ships
    ST_RoyalSloop = 19,
    ST_BrigOfWar = 20,
    ST_OceanBarque = 21,
    ST_WestIndiaman = 22,
    ST_EastIndiaman = 23,
    ST_ShipOfTheLine = 24,
    ST_FlagGalleon = 25,
    ST_TreasureGalleon = 26,
};

enum eGameFlags
{
    GF_Unknown0 = 1,
    GF_Unknown1 = 2,
    GF_UnkPaused = 4,
    GF_Unknown4 = 16,
    GF_Unknown5 = 32,  // if set, a time in ms is displayed? among other effects?
    GF_Unknown6 = 64,
    GF_InLandingParty = 128,
    GF_Unknown9 = 512,
    GF_UnkTimePassingRapidly = 1024,  // used, for instance, after dividing plunder or while the character is in prison
    GF_Unknown11 = 2048,
    GF_Unknown12 = 4096,
    GF_UnkLostMostRecentShipBattle = 8192,
    GF_Unknown14 = 16384,
    GF_Unknown15 = 32768,
    GF_Unknown16 = 65536,
    GF_UnkLostDuel = 131072,
    GF_UnkFailedDance = 262144,
    GF_DefeatedMontalban = 524288,
    GF_Unknown24 = 1048576,
    GF_Married = 2097152,
    GF_Unknown28 = 268435456,
    GF_Unknown31 = (-2147483647 - 1),
};

enum eNation
{
    NAT_Spanish = 0,
    NAT_English = 1,
    NAT_French = 2,
    NAT_Dutch = 3,
    NAT_Pirate = 4,
    NAT_Indian = 5,
    NAT_Jesuit = 6,
};

enum eCityFlags
{
    CF_DetailsKnown = 1,
    CF_HasPort = 2,
    CF_Unknown2 = 4,
    CF_UnkDaughterDanceSomething = 8,
    CF_Unknown5 = 32,
    CF_Unknown7 = 128,  // set upon getting a buried treasure quest from traveler (?)
    CF_Unknown8 = 256,
    CF_UnkGavePromotion = 512,
    CF_UnkIndianOrJesuitSavedOrAttackedSmth = 1024,
    CF_UnkHoldsGrudgeSpawedPirateHunter = 2048,
    CF_UnkRecentNews = 4096,
    CF_HasAnnoyingCaptainInTavern = 8192,
    CF_UnkWithoutPort = 32768,
    CF_VisitedRecently = 65536,
    CF_UnkGratefulCapturedHideFlavor = 131072,  // set when the player changes the government
    CF_UnkDaughterAvailable = 262144,
    CF_Unknown19 = 524288,  // set when the player changes the government
    CF_Unknown29 = 536870912,
    CF_UnkIgnored = 1073741824,  // possibly related to minor (>44) cities?
    CF_Invisible = (-2147483647 - 1),
};

enum eCityType
{
    CT_SpanishCity = 0,
    CT_EnglishCity = 1,
    CT_FrenchCity = 2,
    CT_DutchCity = 3,
    CT_PirateHaven = 4,
    CT_IndianVillage = 5,
    CT_JesuitMission = 6,
    CT_Settlement = 7,
};

enum eLogEntryType
{
    LE_ImmigrantsFlockingToCity = 3,
    LE_MalariaStruckCity = 4,
    LE_NewGovernorOutcome = 5,
    LE_PiratesAttackedCity = 6,
    LE_NationCapturedCity = 7,
    LE_HealthySugarCrop = 8,
    LE_IndiansAttackedCity = 9,
    LE_ReinforcementsArrive = 10,
    LE_GoldDiscoveredInCity = 12,
    LE_BountyOnPlayerInCity = 14,
    LE_PirateHunterFromCity = 15,
    LE_WarDeclared = 16,
    LE_TruceDeclared = 17,
    LE_PeaceTreatySigned = 18,
    LE_PeaceTreatyCanceled = 19,
    LE_NationOfferingPirateAmnesty = 20,
    LE_NationCapturedSettlement = 21,
    LE_PlayerAttackedShip = 32,
    LE_PlayerCapturedShip = 33,
    LE_PlayerSunkShip = 34,
    LE_PlayerVisitedCity = 35,
    LE_PlayerGotPromoted = 36,
    LE_PlayerGotItem = 37,
    LE_PlayerGotSpecialist = 38,
    LE_PlayerCapturedVillain = 39,
    LE_PlayerMetDaughter = 40,
    LE_PlayerDueledSuitor = 41,
    LE_PlayerRescuedDaughter = 42,
    LE_PlayerMarried = 43,
    LE_PlayerFoundTreasure = 44,
    LE_PlayerRescuedRelative = 45,
    LE_PlayerFoundLostCity = 46,
    LE_PlayerCapturedTown = 47,
    LE_PlayerDefeatedTopPirate = 48,
    LE_PlayerMaroonedOrImprisoned = 49,
    LE_PlayerDefeatedEvilCaptain = 50,
    LE_PlayerDefeatedMontalban = 51,
    LE_SpanishTreasureFleetGoingToCity = 64,
    LE_SilverTrainInCity = 65,
    LE_SmugglerGoingToCity = 66,
    LE_TopPirateBasedInCity = 67,
    LE_VillainSeenInCity = 68,
    LE_BountyOfferedForCharacter = 69,
};

enum eBasicMissionType
{
    BMT_Delivery = 10,
    BMT_DeliverTreasure = 12,
    BMT_DeliverMilitaryPayroll = 13,
    BMT_DeliverGrain = 14,
    BMT_DeliverWarship = 15,
    BMT_HuntPerson = 30,
    BMT_VillainRoaming = 40,
    BMT_Invalid = -1,
};

enum eMissionType
{
    MT_DeliverUltimatum = 1,
    MT_DeliverPeaceProposal = 2,
    MT_DeliverImmigrants = 3,
    MT_DeliverMedicineMan = 4,
    MT_DeliverNewGovernor = 5,
    MT_PiratesAttackTown = 6,  // pirate raiders
    MT_NationAttacksTown = 7,  // invasion force
    MT_DeliverSeedlings = 8,
    MT_IndiansAttackTown = 9,  // war canoe
    MT_DeliverTroops = 10,
    MT_DeliverAmnestyProposal = 11,
    MT_DeliverTreasure = 12,
    MT_DeliverMilitaryPayroll = 13,
    MT_DeliverGrain = 14,
    MT_DeliverWarship = 15,
    MT_Unknown3 = 16,
    MT_DeliverHolyRelic = 20,
    MT_NationAttacksIndians = 21,  // bombard indian village
    MT_ApprehendCriminal = 30,
    MT_DefeatRaymondo = 40,
    MT_DefeatMendoza = 41,
    MT_DefeatMontalban = 42,
};

enum eMissionStatus
{
    MS_ShipDestroyed = 0,
    MS_ShipArrived = 1,
    MS_ShipCaptured = 3,
    MS_Canceled = 99,
    MS_Dismiss = -1,
};

enum eResetPlayer
{
    RP_PlayerLostEverything = 0,
    RP_KeepAllShips = 1,
    RP_KeepFlagship = -1,
};

enum eVillainQuestType
{
    VQ_None = 0,
    VQ_HuntPirate = 6,
    VQ_ApprehendCriminal = 30,
    VQ_HuntRaymondo = 40,
    VQ_HuntMendoza = 41,
    VQ_HuntMontalban = 42,
};

enum eVillain
{
    V_HenryMorgan = 1,
    V_Blackbeard = 2,
    V_CaptainKidd = 3,
    V_JeanLafitte = 4,
    V_StedeBonnet = 5,
    V_LOlonnais = 6,
    V_RocBrasiliano = 7,
    V_BartRoberts = 8,
    V_JackRackham = 9,
    V_Chatterly = 30,
    V_Farthingsworth = 31,
    V_Connery = 32,
    V_Shawshank = 33,
    V_Faulkes = 34,
    V_Mendoza = 40,
    V_Raymondo = 41,
    V_Montalban = 42,
};

enum eDuelingSkill
{
    DS_Unknown1 = 1,
    DS_Unknown2 = 2,
    DS_Unknown3 = 3,
    DS_Unknown4 = 4,
    DS_Unknown5 = 5,
    DS_Unknown6 = 6,
    DS_Unknown7 = 7,
    DS_Unknown8 = 8,
    DS_None = -1,
};

enum eShipFlags
{
    SF_UnkIsEscort = 1,  // also set for ships following the player?
    SF_InPort = 2,
    SF_Unknown2 = 4,
    SF_UnkMission2 = 8,  // set on captured ships...
    SF_Unknown4 = 16,
    SF_Unknown5 = 32,
    SF_Unkown6 = 64,
    SF_UnkReturningToStartCity = 128,
    SF_Unknown8 = 256,  // something to do with movement, wind, and/or maneuverability?
    SF_Unknown9 = 512,  // indicates that a top pirate is out of his home port?
    SF_UnkMission1 = 1024,  // set on captured ships...
    SF_Unknown11 = 2048,
    SF_UnkTreasureFleet = 4096,
    SF_UnkHasVillain = 8192,  // evil villains only??
    SF_HasTopPirate = 16384,
    SF_UnkToldPlayerAboutGold = 32768,
    SF_Unknown16 = 65536,
    SF_UnkMissionDescribed = 131072,  // if set, the ship carries less gold (population of starting city is not factored in)
    SF_Unknown18 = 262144,
    SF_UnkHasSpecialist = 524288,
    SF_UnkNoValuables = 1048576,
    SF_UnkFollowPlayer = 4194304,
    SF_UnkShipDescribedHasDeliveryMission = 8388608,
    SF_Unknown24 = 16777216,
    SF_Unknown25 = 33554432,
};

enum eVillainQuestFlags
{
    VQF_Active = 1,
    VQF_ShipNameKnown = 2,
    VQF_ShipUpgradeKnown = 4,
    VQF_BaseCityKnown = 8,
    VQF_SpecialMoveKnown = 16,
    VQF_HideoutLocationKnown = 32,
    VQF_LastLocationKnown = 64,
};

enum eMissionPleased
{
    MP_GreatlyAffected = 128,
};

enum eTimeConst
{
    TC_OneTenthMonth = 600,
    TC_OneThirdMonth = 2000,
    TC_HalfMonth = 3000,
    TC_TicksPerMonth = 6000,
    TC_TicksPerTwoMonths = 12000,
    TC_TicksPerYear = 72000,
};

enum eNationMask
{
    NM_Spanish = 1,
    NM_English = 2,
    NM_French = 4,
    NM_Dutch = 8,
    NM_Pirate = 16,
    NM_Indian = 32,
    NM_Jesuit = 64,
};

enum eShipClass
{
    SC_VerySmall = 0,
    SC_Sloop = 1,
    SC_Brig = 2,
    SC_Barque = 3,
    SC_Fluyt = 4,
    SC_Merchantman = 5,
    SC_Frigate = 6,
    SC_WarGalleon = 7,
    SC_TradeGalleon = 8,
};

enum eRank
{
    R_None = 0,
    R_LetterOfMarque = 1,
    R_Captain = 2,
    R_Major = 3,
    R_Colonel = 4,
    R_Admiral = 5,
    R_Baron = 6,
    R_Count = 7,
    R_Marquis = 8,
    R_Duke = 9,
};

enum eCity
{
    C_Antigua = 0,
    C_Barbados = 1,
    C_Campeche = 2,
    C_Caracas = 3,
    C_Cartagen = 4,
    C_Coro = 5,
    C_Cumana = 6,
    C_Curacao = 7,
    C_Eleuthera = 8,
    C_FloridaKeys = 9,
    C_Gibraltar = 10,
    C_GranGranada = 11,
    C_GrandBahama = 12,
    C_Guadeloupe = 13,
    C_Havana = 14,
    C_Leogane = 15,
    C_Maracaibo = 16,
    C_Margarita = 17,
    C_Martinique = 18,
    C_Montserrat = 19,
    C_Nevis = 20,
    C_Nassau = 21,
    C_NombreDeDios = 22,
    C_Panama = 23,
    C_PetitGoave = 24,
    C_PortDePaix = 25,
    C_PortRoyale = 26,
    C_PuertoBello = 27,
    C_PuertoCabello = 28,
    C_PuertoPrincipe = 29,
    C_RioDeLaHacha = 30,
    C_SanJuan = 31,
    C_SantaCatalina = 32,
    C_SantoDomingo = 33,
    C_Santiago = 34,
    C_SantaMarta = 35,
    C_StAugustine = 36,
    C_StEustatius = 37,
    C_StKitts = 38,
    C_StMartin = 39,
    C_Tortuga = 40,
    C_Trinidad = 41,
    C_VeraCruz = 42,
    C_VillaHermosa = 43,
    C_FloridaChannel = 44,
    C_Europe1 = 45,
    C_Europe2 = 46,
};

enum eDifficulty
{
    DIF_Apprentice = 0,
    DIF_Journeyman = 1,
    DIF_Adventurer = 2,
    DIF_Rogue = 3,
    DIF_Swashbuckler = 4,
};

enum eHintFlags
{
    HF_UnkGaveAttackHint = 1,
    HF_Unknown1 = 2,
    HF_GaveSpanishPromotionHint = 4096,
    HF_GaveEnglishPromotionHint = 8192,
    HF_GaveFrenchPromotionHint = 16384,
    HF_GaveDutchPromotionHint = 32768,
    HF_GaveKeypadHint = 65536,
    HF_GaveFameHint = 131072,
};

enum eMapQuestFlag
{
    MQF_Unknown0 = 1,
    MQF_Unknown1 = 2,
    MQF_UnkDontShowCity = 4,
    MQF_UnkNotExtraEasy = 8,
    MQF_Unknown4 = 16,
    MQF_MissingNWCorner = 256,
    MQF_MissingNECorner = 512,
    MQF_MissingSECorner = 1024,
    MQF_MissingSWCorner = 2048,
    MQF_Found = (-2147483647 - 1),
};

enum eMapQuestType
{
    MQ_BuriedTreasure = 0,
    MQ_LostRelative = 1,
    MQ_LostCity = 2,
    MQ_MontalbansHideout = 3,
};

enum eMonth
{
    MON_January = 0,
    MON_February = 1,
    MON_March = 2,
    MON_April = 3,
    MON_May = 4,
    MON_June = 5,
    MON_July = 6,
    MON_August = 7,
    MON_September = 8,
    MON_October = 9,
    MON_November = 10,
    MON_December = 11,
};

enum eRomanceProgress
{
    RP_None = 0,
    RP_DancedWell = 1,
    RP_GaveJewelry = 2,
    RP_WonDuel = 3,
    RP_DancedWellAgain = 4,
    RP_Kidnapped = 5,
    RP_Rescued = 6,
    RP_GotRescueReward = 7,
    RP_Married = 8,
};

enum eWarPeace
{
    WP_Neutral = 0,
    WP_War = 1,
    WP_PeaceTreaty = -1,
};

enum eDanceScore
{
    DS_PassThreshold = 50,
};

enum eBeauty
{
    DB_Plain = 0,
    DB_Attractive = 1,
    DB_Beautiful = 2,
};

enum eTavernPeople
{
    TP_Bartender = 1,
    TP_Barmaid = 2,
    TP_MysteriousTraveler = 8,
};

enum eDuelOutcome
{
    DO_Won = 1,
    DO_Lost = -1,
};

enum eGameFlags2
{
    PGF_FullSails = 1,
    PGF_PlayerHasDancedBefore = 2,
};

enum eCareer
{
    CAR_NothingSpecial = 0,  // used by traders and other ships that just go to a destination
    CAR_PirateHunter = 1,
    CAR_Privateer = 2,
    CAR_Raider = 3,
    CAR_Smuggler = 4,
    CAR_Escort = 6,
};

enum eCityRank
{
    CL_Capital = 0,
    CL_Town = 1,
    CL_Port = 2,
    CL_Colony = 3,
    CL_TradingPost = 4,
    CL_Stronghold = 5,
    CL_Village = 6,
    CL_Outpost = 7,
};

enum eConst
{
    C_TurnRateToHeading = 119304647,  // multiply by turn rate (-2 to 2) to get heading change. or divide
};

enum eShipBattleOutcome
{
    SBO_PlayerShipSunk = 0,
    SBO_MaroonedOrImprisoned = 1,
    SBO_SunkShip = 2,
    SBO_PlayerCapturedShip = 3,
    SBO_PlayerCapturedShip2 = 4,  // only seems to be used in training battles (?)
    SBO_Draw = 5,
    SBO_UnkBadOutcome = 6,  // seems unused (?)
    SBO_Undecided = -1,
};

enum eMapFeature
{
    MFE_None = 0,
    MFE_UnkCity2 = 1,
    MFE_Shipwreck = 2,
    MFE_City = 12,
    MFE_NamedLandmark = 16,
    MFE_TreasureX = 17,
    MFE_TreasureTemple = 18,
    MFE_IncaTemple = 19,
    MFE_DesertedCabin1 = 20,
    MFE_DesertedCabin2 = 21,
    MFE_Geyser = 22,
    MFE_DeadTrees = 23,  // numTrees = y%3 + 1
    MFE_ArchRock = 24,
    MFE_PalmTrees = 25,  // numTrees = y%3 + 1
    MFE_StoneHead = 26,
    MFE_TotemPole = 27,
    MFE_Uncharted = -1,  // the player hasn't been here yet and/or doesn't know about it
};

enum eMapFlags
{
    MF_HasCity = 1,
    MF_UnkKnownShipwreck = 2,  // only seen for shipwrecks so far
};

enum eBattleShipFlags
{
    BSF_FullSails = 1,
};

struct shipType
{
    int size;  // price is n*75, upgrade cost is (n+1)*100, and min. crew is n*2
    int handling;  // divides the turn rate (up to 1/6) and so acts as a turn radius. also affects acceleration. and speed in some ways
    int type;
    int maxCrew;
    int maxCannons;
    int maxCargo;
    char field_18;
    unsigned char _pad_19[3];
    int field_1C;
    int field_20;
    int field_24;
    int field_28;
    int field_2C;
    int field_30;
    int field_34;  // always 64
    int field_38;  // always 64
    int field_3C;  // always 64
    int field_40;  // always 64
};
typedef char _check_size_shipType[sizeof(shipType) == 68 ? 1 : -1];

struct shopData
{
    int field_0;
    int field_4;
    int field_8;
    char field_C;
    unsigned char _pad_D[3];
    int stock[7];
    int prices[7];
    int field_48;
    int field_4C;
    int field_50;
    int field_54;
    char field_58;
    char field_59;
    unsigned char _pad_5A[2];
    char field_5C;
    unsigned char _pad_5D[3];
    void* field_60;
    int field_64;
    int field_68;
    int field_6C;
    int field_70;
    int field_74;
    int field_78;
    int field_7C;
    int field_80;
    int field_84;
    int field_88;
    int field_8C;
    int field_90;
    int field_94;
    int field_98;
    int field_9C;
    int field_A0;
    int field_A4;
    int field_A8;
    int field_AC;
    int field_B0;
    int field_B4;
    int field_B8;
    int field_BC;
    int field_C0;
    unsigned char gapC4[8];
    int field_CC;
    int field_D0;
    unsigned char gapD4[12];
    int field_E0;
    int field_E4;
};
typedef char _check_size_shopData[sizeof(shopData) == 232 ? 1 : -1];

struct string
{
    int capacity;
    int length;
};
typedef char _check_size_string[sizeof(string) == 8 ? 1 : -1];

struct struct2
{
    int field_0;
    void** array;
    int capacity;
    int count;
    int count2;
    int field_14;
};
typedef char _check_size_struct2[sizeof(struct2) == 24 ? 1 : -1];

struct struct1
{
    struct struct1_vtbl* vtbl;
    int field_4;
    struct2 array1;
    unsigned char gap20[4];
    int* intarr2;
    unsigned char gap28[4];
    int nintarr2;
    int field_30;
    unsigned char gap34[8];
    struct variable** pVariables;
    unsigned char gap40[4];
    int nVariables;
    unsigned char gap48[8];
    struct2 array2;
    void* pssStr1;
    int field_6C;
    unsigned char gap70[4];
    int field_74;
    char* field_78;
    char varPrefixChar;
};
typedef char _check_size_struct1[sizeof(struct1) == 125 ? 1 : -1];

struct struct1_vtbl
{
    unsigned char gap0[4];
    void* func2;
    void* func3;
};
typedef char _check_size_struct1_vtbl[sizeof(struct1_vtbl) == 12 ? 1 : -1];

struct variable
{
    enum eVarType type;
    void* pssName;
    struct varValue* value;
};
typedef char _check_size_variable[sizeof(variable) == 12 ? 1 : -1];

struct varValue
{
    unsigned char gap0[4];
    void** field_4;
    int field_8;
    int field_C;
};
typedef char _check_size_varValue[sizeof(varValue) == 16 ? 1 : -1];

struct topPirate
{
    int goldPlundered;
    enum eTopPirateFlags flags;
    short villainQuestIndex;
    short baseCity;
    short shipType;
    short shipIndex;
    short ordinal;
    short shipsCaptured;
    short citiesRansacked;
    short promotionsEarned;
    short treasuresFound;
    short uniqueItems;
};
typedef char _check_size_topPirate[sizeof(topPirate) == 28 ? 1 : -1];

struct normalShipStock
{
    short gold;
    short food;
    short goods;
    short luxuries;
    short spice;
    short sugar;
};
typedef char _check_size_normalShipStock[sizeof(normalShipStock) == 12 ? 1 : -1];

struct topPirateShipStock
{
    short gold;
    short food;
    short goods;
    short luxuries;
    short topPirateOwner;  // it seems that top pirates use the sugar and spice fields to store other stuff
    short field_A;
};
typedef char _check_size_topPirateShipStock[sizeof(topPirateShipStock) == 12 ? 1 : -1];

union shipStock
{
    normalShipStock normal;
    topPirateShipStock topPirate;
};
typedef char _check_size_shipStock[sizeof(shipStock) == 12 ? 1 : -1];

struct ship
{
    short type;
    short career;  // enum eCareer
    short nation;
    short missionIndex;  // the mission the ship is carrying out (if positive?)
    short targetShip;
    unsigned char _pad_A[2];
    int xPosHi;
    int yPosHi;
    int heading;
    int speed;
    int unkTurnRate;  // large number. zero (or nearly zero) when not turning. negative when turning to port and positive to starboard. used to alter heading?
    short sailDamage;  // normally 0-100
    short hullDamage;  // normally 0-100, but sometimes set to ~1000 (probably to ensure destruction or prevent destruction animation)
    short unkRudderPosition;  // -2 to 2? something to do with ship turning/movement? set based on the input device (joystick/gamepad only?) or auto-turning (targetHeading)
    short crewCount;
    short cannon;
    short maneuverability;  // 0-4. affects turn rate. 0 is none, 1 is about half, and 4 is full. used to handicap traders, representing inexperience
    short upgrades;  // enum eShipUpgrades
    short nameIndex;  // for non-player ships. player ship names are in g_playerShipNames
    shipStock stock;
    unsigned char gap3C[2];
    short startingCity;
    short destinationCity;
    unsigned char _pad_42[2];
    int targetHeading;  // the ship will automatically turn towards this heading if substantially different from current heading
    int createdTime;  // the time (in game ticks) when the ship was created. reset in some circumstances, though... (when a villain heads back out to sea after stopping at a port?)
    short unkDescriptionTime;  // determines which description to show (e.g. "we're bound for <city>" or "stay away!")
    short field_4E;
    short field_50;  // -100 to 100??
    short field_52;
    short field_54;
    unsigned char _pad_56[2];
    enum eShipFlags flags;
    short unkMsUntilThink;  // changes very rapidly. often counts downwards. initialized to a semi-random number. if zero, the ship won't "think"
    short field_5E;
    short unkBattlingShip;
    short escortEscorting;  // index of escort if positive, index of escorted ship if negative
    short field_64;  // x or y coord of a distance or heading
    short field_66;  // x or y coord of a distance or heading
    char unkPadding[1012];  // unknown. padding to keep the structure size
};
typedef char _check_size_ship[sizeof(ship) == 1116 ? 1 : -1];

struct stream
{
    struct stream_vtbl* vtbl;
    void* handle;
    unsigned char handle2[4];  // IDA: {"k": "named", "name": "HANDLE", "size": 4}
    void* pMemoryMap;
    int field_10;
    void* pMemory;
    struct virtualStream* _virtual;
    void* pssFilePath;
    enum eFileMode mode;
    int length;
};
typedef char _check_size_stream[sizeof(stream) == 40 ? 1 : -1];

struct virtualStream
{
    struct virtualStream_vtbl* vtbl;
    int bufferSize;
    int field_8;
    int field_C;
    int field_10;
    int bufferIndex;
    struct stream* pStream;
    void* pBuffer;
};
typedef char _check_size_virtualStream[sizeof(virtualStream) == 32 ? 1 : -1];

struct virtualStream_vtbl
{
    void* dtor;
    void* flush;
    void* read;
    void* seek;
    void* write;
    void* func4;
};
typedef char _check_size_virtualStream_vtbl[sizeof(virtualStream_vtbl) == 24 ? 1 : -1];

struct stream_vtbl
{
    int func1;
    int func2;
    int func3;
    int func4;
    void* func5;
    int func6;
    int func7;
};
typedef char _check_size_stream_vtbl[sizeof(stream_vtbl) == 28 ? 1 : -1];

struct battleShip
{
    int type;
    int xPos;
    int yPos;
    int heading;
    int speed;  // knots * 100
    int tilt;  // how much the ship is listing. positive values are to port and negative are to starboard. the scale is quite large (millions)
    int cannons;
    int crewCount;
    int maneuverability;
    int shipIndex;
    int hullDamage;  // 0-100 (%)
    int sailDamage;  // 0-100 (%)
    int field_30;
    int field_34;
    int field_38;
    int reloadTimeLeft;  // starts equal to 'reloadTime' and counts down. at zero, all cannons are loaded
    int reloadTime;  // the time needed to reload all guns
    int cannonsLoaded;
    int selectedShotType;
    int shotsRemainingInSalvo;
    int field_50;
    short field_54;
    short field_56;
    short field_58;
    short field_5A;
    short field_5C;
    unsigned char _pad_5E[2];
    enum eNation nation;
    enum eBattleShipFlags flags;
    enum eShipUpgrades upgrades;
    int field_6C;
    int field_70[90];
    int field_1D8[90];
    int field_340[90];
};
typedef char _check_size_battleShip[sizeof(battleShip) == 1192 ? 1 : -1];

struct stringint_map
{
    struct stringint_map_vtbl* vtbl;
    int nBuckets;
    struct stringint_map_bucket** pBuckets;
    int count;
    char bCopyKeys;
};
typedef char _check_size_stringint_map[sizeof(stringint_map) == 17 ? 1 : -1];

struct stringint_map_vtbl
{
    void* dtor;
    void* hashToBucket;
    void* areKeysEqual;
    void* fillBucket;
    void* clearBucket;
    void* allocBucket;
    void* deleteBucket;
};
typedef char _check_size_stringint_map_vtbl[sizeof(stringint_map_vtbl) == 28 ? 1 : -1];

struct stringint_map_bucket
{
    struct stringint_map_bucket* pNext;
    char* psKey;
    int value;
};
typedef char _check_size_stringint_map_bucket[sizeof(stringint_map_bucket) == 12 ? 1 : -1];

struct gamepadChannel
{
    float value;
    int field_4;
    int field_8;
    int field_C;
};
typedef char _check_size_gamepadChannel[sizeof(gamepadChannel) == 16 ? 1 : -1];

struct gamepadState
{
    gamepadChannel channels[20];
};
typedef char _check_size_gamepadState[sizeof(gamepadState) == 320 ? 1 : -1];

struct gamepads
{
    gamepadState pads[5];
};
typedef char _check_size_gamepads[sizeof(gamepads) == 1600 ? 1 : -1];

struct cityStats
{
    int xPosLo;
    int yPosLo;
    enum eCityFlags flags;
    char nation;
    char populationLevel;  // each level represents 200 people
    char garrisonLevel;  // each level represents 20 soldiers
    char field_F;
    int field_10;  // quartered when the city is sacked (except for french cities)
    int wealthLevel;  // 0-199. < 60 economy "stinks", < 50 "times are tough", < 100 "jobs are scarce", < 150 "mostly content", >= 150 "booming economy"
    enum eCityType type;
    int unkEras;
};
typedef char _check_size_cityStats[sizeof(cityStats) == 32 ? 1 : -1];

struct city
{
    char field_0;
    unsigned char _pad_1[3];
    int daughterBeauty;  // 0=plain, 1=attractive, 2=beautiful
    short romanceProgress;  // enum eRomanceProgress
    short totalDanceScore;
    short playerFavor;  // how much the city likes the player. more stable than anger
    short angerAtPlayer;  // increased by aggressive actions against the city (or its ships). decreased monthly. fairly high range (can probably be thousands)
    short sophistication;  // 0-199? low sophistication means farmers or landowners. medium means colonists or citizens. high means craftsmen and merchants
    short unkShipIndex;  // index of the most recent ship with a mission from the city. used for pirate hunters (exclusively???)
    int escortOrAttackMission;  // index of escort mission from the city, or pirate/indian attack mission from the city
    int unkMissionIndex;  // not sure if this is used...
    int criminalMission;  // mission index (not quest index) for a villain quest relating to a criminal hiding in the city
    int playerEstate;  // acres = estate * 50
    int baseShopGold;  // only 1/3rd is available for trade with the player on a given visit
    int shopGoods[7];  // there's an element for gold but it's unused
    short goodPrices[7];  // the element for gold is set to 1
    short baseRecruitableMen;  // the number of men available to recruit. may be modified by player rank and whatnot
    short field_54;  // only used by settlements, apparently. not sure what for
    unsigned char gap56[48];
    short shipLaunchDirection;  // eDirection (0-7)
    int unkXPosMed;
    int unkYPosMed;
    int field_90;
};
typedef char _check_size_city[sizeof(city) == 148 ? 1 : -1];

struct playerData
{
    unsigned char gap0[3];
    char aging;  // used to select player head skin
    short morale;  // morale of the crew
    short weariness;  // increases gradually (usually 1 per month at sea) in most cases. the square is used to divide happiness, causing dissatisfaction to overtake income
    short favorWithNations[8];  // indexed by nation. can be negative to indicate disfavor. one positive point will get you 50 acres of land (and progress towards promotion). one negative point gets a 1000 gold bounty
    short promotions[8];  // enum eRank. indexed by nation
    short promotionCities[8];  // the most recent cities to give promotions. indexed by nation
    short startingNation;  // enum eNation. the nation the user selected at the start of the game
    unsigned char _pad_3A[2];
    enum eGameFlags2 gameFlags;
    int crew;  // current crew count
    int stock[7];
    short nShips;  // number of ships in the player's fleet
    unsigned char gap62[66];
    int bankedGold;  // gold "banked" (i.e. stashed away after dividing loot)
    short topPirateOrdinalNoticed;  // the highest top pirate ordinal noticed by a barmaid (when the current ordinal is greater, she remarks)
    short monthsAtSea;  // how long the player has been at sea on the current voyage
    short nRelativesFound;
    short nLostCitiesFound;
    char specialItems[17];  // which special items the player owns
    unsigned char _pad_C1[3];
    int specialists;  // a bit mask of the specialists the player has recruited
    char field_C8[16];  // unknown. padding to keep the structure size.
};
typedef char _check_size_playerData[sizeof(playerData) == 216 ? 1 : -1];

struct stringp
{
    int field_0;
    int field_4;
    struct string* pssStr;
};
typedef char _check_size_stringp[sizeof(stringp) == 12 ? 1 : -1];

struct logEntry
{
    char type;
    char pleased;  // bit field of nations. high bit means "very pleased"
    char offended;  // bit field of nations. high bit means "very offended"
    unsigned char _pad_3[1];
    int arg1;
    int arg2;
    int arg3;
    int unkId;  // may be the time in ticks when the entry was logged?
    int xPosHi;
    int yPosHi;
};
typedef char _check_size_logEntry[sizeof(logEntry) == 28 ? 1 : -1];

struct mission
{
    int basicType;
    int city;
    int unkCity;
    int ship;
    int field_10;
    int detailedType;
    int unkReward;
    int villainQuestIndex;
};
typedef char _check_size_mission[sizeof(mission) == 32 ? 1 : -1];

struct deliveryMission
{
    short type;  // enum eMissionType
    short targetCity;
    short ship;
    unsigned char gap6[5];
    char field_B;
};
typedef char _check_size_deliveryMission[sizeof(deliveryMission) == 12 ? 1 : -1];

struct villianQuest
{
    short type;
    short targetShip;
    short baseCity;
    short missionIndex;
    short flags;
    short specialMove;
    short hideoutXPosLo;
    short hideoutYPosLo;
    int villain;
    int lastSeenTime;
    int xPosHi;
    int yPosHi;
    short startingCity;
    short destinationCity;
};
typedef char _check_size_villianQuest[sizeof(villianQuest) == 36 ? 1 : -1];

struct cityLocation
{
    int unkXPosMed;  // 1000 units per grid square, unlike lo (1) and hi (1000000)
    int unkYPosMed;
    unsigned char pierDirection16[4];  // IDA: {"k": "named", "name": "eDirection16", "size": 4}
    unsigned char fortDirection16[4];  // IDA: {"k": "named", "name": "eDirection16", "size": 4}
};
typedef char _check_size_cityLocation[sizeof(cityLocation) == 16 ? 1 : -1];

struct mapQuest
{
    int xPosLo;  // 0 if the quest is inactive
    int landmarkXPosLo;  // the location of the landmark for the quest. (there may be others on the map, but only one is THE landmark)
    char field_8[56];  // initialized to FF. could be ints initialized to -1
    int yPosLo;
    int landmarkYPosLo;
    char field_48[56];  // initialized to FF. could be ints initialized to -1
    int mapFeaturesXLo[16];  // the X coordinates of up to 16 features displayed on the map (incl. the X and landmark)
    int mapFeaturesYLo[16];  // the Y coordinates of up to 16 features displayed on the map (incl. the X and landmark)
    int field_100;  // initialized to 1?
    int field_104;
    int field_108;  // initialized to 1?
    int field_10C;
    int flags;
    int topPirate;  // nonzero if the quest is about finding pirate treasure
    char field_118[48];
};
typedef char _check_size_mapQuest[sizeof(mapQuest) == 328 ? 1 : -1];

struct oldLogEvent
{
    int field_0;  // initialized to 0 when locData is created. may or may not get changed
    int locationLo;  // stored as y*462 + x, unlike most other locations, which are 293*x + y. together with field_0, forms a unique key
    int flags;  // updated for existing items with the same unique key (field_0+locationLo)
};
typedef char _check_size_oldLogEvent[sizeof(oldLogEvent) == 12 ? 1 : -1];

struct landingParty
{
    int field_0[8];
    int unkXPosHi[8];  // the first element seems to contain the current position
    int unkYPosHi[8];  // the first element seems to contain the current position
    int field_60[8];
    int field_80[8];
    int field_A0[8];
    int field_C0[8];
    int field_E0[8];
    int field_100[8];
};
typedef char _check_size_landingParty[sizeof(landingParty) == 288 ? 1 : -1];

struct duelOutcome
{
    enum eDuelOutcome wonLost;
    int playerCrew;
    int enemyCrew;
};
typedef char _check_size_duelOutcome[sizeof(duelOutcome) == 12 ? 1 : -1];

struct cannonBall
{
    int xPos;  // if non-zero, the cannonball slot is in use
    int yPos;
    int heading;
    int altitude;  // normally the square of the distance of the progress from an edge, but chain shot has a higher arc
    int progress;  // starts equal to 'maxProgress' and counts down. when equal to maxProgress/2, the cannonball is at maximum altitude. when equal to 0, the cannonball hits the water. at some negative value, it disappears. from 0 to 19, it can hit a ship
    int maxProgress;  // determines the maximum height and distance of the shot (they are related since distance is increased by elevating the guns)
    int unkOrigX;  // initialized to xPos. seems to be the position where the cannonball was fired ?
    int unkOrigY;  // initialized to yPos
    int hitState;  // initialized to -1. changes upon scoring a hit
    int shotType;
};
typedef char _check_size_cannonBall[sizeof(cannonBall) == 40 ? 1 : -1];

struct shipwright
{
    int field_0;
    int field_4;
    int cityIndex;
    int field_C;
    int upgrade;
    int field_14;
    int field_18;
    int field_1C;
    int field_20;
    int field_24;
    void* field_28;
    void* field_2C;
    int field_30;
    int field_34;
    int field_38;
    int field_3C;
    int field_40;
    int field_44;
    int field_48;
    int field_4C;
    int field_50;
    int field_54;
    int field_58;
    int field_5C;
    int field_60;
};
typedef char _check_size_shipwright[sizeof(shipwright) == 100 ? 1 : -1];

#pragma pack(pop)
