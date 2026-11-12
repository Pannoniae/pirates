// The game's data structs and enums, seeded from the IDA database (tools/types/mkheader.py, tools/plan/headers.py).
// Shared by every unit and owned by the lead: a worker that needs a field renamed, retyped or added
// says so in its report.
#pragma once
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
struct D3DADAPTER_IDENTIFIER9;
union LARGE_INTEGER;
struct GUID;
struct D3DPSHADERCAPS2_0;
struct D3DVSHADERCAPS2_0;
struct D3DCAPS9;
struct IDirect3D9Vtbl;
struct IID;
struct D3DDISPLAYMODE;
struct D3DPRESENT_PARAMETERS;
struct IDirect3DDevice9Vtbl;
struct D3DDEVICE_CREATION_PARAMETERS;
struct IDirect3DSurface9Vtbl;
struct D3DSURFACE_DESC;
struct D3DLOCKED_RECT;
struct RECT;
struct IDirect3DSwapChain9Vtbl;
struct RGNDATA;
struct RGNDATAHEADER;
struct D3DRASTER_STATUS;
struct D3DGAMMARAMP;
struct IDirect3DTexture9Vtbl;
struct IDirect3DVolumeTexture9Vtbl;
struct D3DVOLUME_DESC;
struct IDirect3DVolume9Vtbl;
struct D3DLOCKED_BOX;
struct D3DBOX;
struct IDirect3DCubeTexture9Vtbl;
struct IDirect3DVertexBuffer9Vtbl;
struct D3DVERTEXBUFFER_DESC;
struct IDirect3DIndexBuffer9Vtbl;
struct D3DINDEXBUFFER_DESC;
struct POINT;
struct IDirect3DBaseTexture9Vtbl;
struct D3DRECT;
struct D3DMATRIX;
struct D3DVIEWPORT9;
struct D3DMATERIAL9;
struct D3DCOLORVALUE;
struct D3DLIGHT9;
struct D3DVECTOR;
struct IDirect3DStateBlock9Vtbl;
struct D3DCLIPSTATUS9;
struct PALETTEENTRY;
struct IDirect3DVertexDeclaration9Vtbl;
struct D3DVERTEXELEMENT9;
struct IDirect3DVertexShader9Vtbl;
struct IDirect3DPixelShader9Vtbl;
struct D3DRECTPATCH_INFO;
struct D3DTRIPATCH_INFO;
struct IDirect3DQuery9Vtbl;
struct LIST_ENTRY;
struct WNDCLASSEXA;
struct HARDWAREINPUT;
struct KEYBDINPUT;
struct MOUSEINPUT;
struct FILETIME;
struct DECIMAL;
union CY;
struct VARIANTARG;
struct VARIANT;
struct IUnknown;
struct IUnknownVtbl;
struct IDispatch;
struct IDispatchVtbl;
struct ITypeInfo;
struct ITypeInfoVtbl;
struct TYPEATTR;
struct TYPEDESC;
struct SAFEARRAYBOUND;
struct IDLDESC;
struct ITypeComp;
struct ITypeCompVtbl;
union BINDPTR;
struct FUNCDESC;
struct ELEMDESC;
struct PARAMDESC;
struct VARDESC;
struct DISPPARAMS;
struct EXCEPINFO;
struct ITypeLib;
struct ITypeLibVtbl;
struct TLIBATTR;
struct SAFEARRAY;
struct IRecordInfo;
struct IRecordInfoVtbl;
struct joyinfoex_tag;
struct CPPEH_RECORD;
struct EXCEPTION_POINTERS;
struct EXCEPTION_RECORD;
struct CONTEXT;
struct FLOATING_SAVE_AREA;
struct FuncInfoV1;
struct UnwindMapEntry;
struct TryBlockMapEntry;
struct HandlerType;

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
    BMT_Invalid = 18446744073709551615,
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
    MS_Dismiss = 18446744073709551615,
};

enum eResetPlayer
{
    RP_PlayerLostEverything = 0,
    RP_KeepAllShips = 1,
    RP_KeepFlagship = 18446744073709551615,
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
    DS_None = 18446744073709551615,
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
    WP_PeaceTreaty = 18446744073709551615,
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
    DO_Lost = 18446744073709551615,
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
    SBO_Undecided = 18446744073709551615,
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
    MFE_Uncharted = 18446744073709551615,  // the player hasn't been here yet and/or doesn't know about it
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

enum D3DFORMAT
{
    D3DFMT_UNKNOWN = 0,
    D3DFMT_R8G8B8 = 20,
    D3DFMT_A8R8G8B8 = 21,
    D3DFMT_X8R8G8B8 = 22,
    D3DFMT_R5G6B5 = 23,
    D3DFMT_X1R5G5B5 = 24,
    D3DFMT_A1R5G5B5 = 25,
    D3DFMT_A4R4G4B4 = 26,
    D3DFMT_R3G3B2 = 27,
    D3DFMT_A8 = 28,
    D3DFMT_A8R3G3B2 = 29,
    D3DFMT_X4R4G4B4 = 30,
    D3DFMT_A2B10G10R10 = 31,
    D3DFMT_A8B8G8R8 = 32,
    D3DFMT_X8B8G8R8 = 33,
    D3DFMT_G16R16 = 34,
    D3DFMT_A2R10G10B10 = 35,
    D3DFMT_A16B16G16R16 = 36,
    D3DFMT_A8P8 = 40,
    D3DFMT_P8 = 41,
    D3DFMT_L8 = 50,
    D3DFMT_A8L8 = 51,
    D3DFMT_A4L4 = 52,
    D3DFMT_V8U8 = 60,
    D3DFMT_L6V5U5 = 61,
    D3DFMT_X8L8V8U8 = 62,
    D3DFMT_Q8W8V8U8 = 63,
    D3DFMT_V16U16 = 64,
    D3DFMT_A2W10V10U10 = 67,
    D3DFMT_UYVY = 1498831189,
    D3DFMT_R8G8_B8G8 = 1195525970,
    D3DFMT_YUY2 = 844715353,
    D3DFMT_G8R8_G8B8 = 1111970375,
    D3DFMT_DXT1 = 827611204,
    D3DFMT_DXT2 = 844388420,
    D3DFMT_DXT3 = 861165636,
    D3DFMT_DXT4 = 877942852,
    D3DFMT_DXT5 = 894720068,
    D3DFMT_D16_LOCKABLE = 70,
    D3DFMT_D32 = 71,
    D3DFMT_D15S1 = 73,
    D3DFMT_D24S8 = 75,
    D3DFMT_D24X8 = 77,
    D3DFMT_D24X4S4 = 79,
    D3DFMT_D16 = 80,
    D3DFMT_D32F_LOCKABLE = 82,
    D3DFMT_D24FS8 = 83,
    D3DFMT_D32_LOCKABLE = 84,
    D3DFMT_S8_LOCKABLE = 85,
    D3DFMT_L16 = 81,
    D3DFMT_VERTEXDATA = 100,
    D3DFMT_INDEX16 = 101,
    D3DFMT_INDEX32 = 102,
    D3DFMT_Q16W16V16U16 = 110,
    D3DFMT_MULTI2_ARGB8 = 827606349,
    D3DFMT_R16F = 111,
    D3DFMT_G16R16F = 112,
    D3DFMT_A16B16G16R16F = 113,
    D3DFMT_R32F = 114,
    D3DFMT_G32R32F = 115,
    D3DFMT_A32B32G32R32F = 116,
    D3DFMT_CxV8U8 = 117,
    D3DFMT_A1 = 118,
    D3DFMT_A2B10G10R10_XR_BIAS = 119,
    D3DFMT_BINARYBUFFER = 199,
    D3DFMT_FORCE_DWORD = 2147483647,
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

union LARGE_INTEGER
{
    unsigned char field_0[8];  // IDA: {"k": "named", "name": "_LARGE_INTEGER::$837407842DC9087486FDFA5FEB63B74E", "size": 8}
    unsigned char u[8];  // IDA: {"k": "named", "name": "_LARGE_INTEGER::$837407842DC9087486FDFA5FEB63B74E", "size": 8}
    unsigned char QuadPart[8];  // IDA: {"k": "named", "name": "LONGLONG", "size": 8}
};
typedef char _check_size_LARGE_INTEGER[sizeof(LARGE_INTEGER) == 8 ? 1 : -1];

struct GUID
{
    unsigned char Data1[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Data2[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char Data3[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char Data4[8];  // IDA: {"k": "arr", "n": 8, "of": {"k": "named", "name": "BYTE", "size": 1}}
};
typedef char _check_size_GUID[sizeof(GUID) == 16 ? 1 : -1];

struct D3DADAPTER_IDENTIFIER9
{
    char Driver[512];
    char Description[512];
    char DeviceName[32];
    LARGE_INTEGER DriverVersion;
    unsigned char VendorId[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char DeviceId[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char SubSysId[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Revision[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    GUID DeviceIdentifier;
    unsigned char WHQLLevel[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_D3DADAPTER_IDENTIFIER9[sizeof(D3DADAPTER_IDENTIFIER9) == 1100 ? 1 : -1];

struct D3DPSHADERCAPS2_0
{
    unsigned char Caps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char DynamicFlowControlDepth[4];  // IDA: {"k": "named", "name": "INT", "size": 4}
    unsigned char NumTemps[4];  // IDA: {"k": "named", "name": "INT", "size": 4}
    unsigned char StaticFlowControlDepth[4];  // IDA: {"k": "named", "name": "INT", "size": 4}
    unsigned char NumInstructionSlots[4];  // IDA: {"k": "named", "name": "INT", "size": 4}
};
typedef char _check_size_D3DPSHADERCAPS2_0[sizeof(D3DPSHADERCAPS2_0) == 20 ? 1 : -1];

struct D3DVSHADERCAPS2_0
{
    unsigned char Caps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char DynamicFlowControlDepth[4];  // IDA: {"k": "named", "name": "INT", "size": 4}
    unsigned char NumTemps[4];  // IDA: {"k": "named", "name": "INT", "size": 4}
    unsigned char StaticFlowControlDepth[4];  // IDA: {"k": "named", "name": "INT", "size": 4}
};
typedef char _check_size_D3DVSHADERCAPS2_0[sizeof(D3DVSHADERCAPS2_0) == 16 ? 1 : -1];

struct D3DCAPS9
{
    unsigned char DeviceType[4];  // IDA: {"k": "named", "name": "D3DDEVTYPE", "size": 4}
    unsigned char AdapterOrdinal[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Caps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Caps2[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Caps3[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char PresentationIntervals[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char CursorCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char DevCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char PrimitiveMiscCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char RasterCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char ZCmpCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char SrcBlendCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char DestBlendCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char AlphaCmpCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char ShadeCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char TextureCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char TextureFilterCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char CubeTextureFilterCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char VolumeTextureFilterCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char TextureAddressCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char VolumeTextureAddressCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char LineCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxTextureWidth[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxTextureHeight[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxVolumeExtent[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxTextureRepeat[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxTextureAspectRatio[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxAnisotropy[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    float MaxVertexW;
    float GuardBandLeft;
    float GuardBandTop;
    float GuardBandRight;
    float GuardBandBottom;
    float ExtentsAdjust;
    unsigned char StencilCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char FVFCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char TextureOpCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxTextureBlendStages[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxSimultaneousTextures[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char VertexProcessingCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxActiveLights[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxUserClipPlanes[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxVertexBlendMatrices[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxVertexBlendMatrixIndex[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    float MaxPointSize;
    unsigned char MaxPrimitiveCount[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxVertexIndex[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxStreams[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxStreamStride[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char VertexShaderVersion[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxVertexShaderConst[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char PixelShaderVersion[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    float PixelShader1xMaxValue;
    unsigned char DevCaps2[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    float MaxNpatchTessellationLevel;
    unsigned char Reserved5[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MasterAdapterOrdinal[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char AdapterOrdinalInGroup[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char NumberOfAdaptersInGroup[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char DeclTypes[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char NumSimultaneousRTs[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char StretchRectFilterCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    D3DVSHADERCAPS2_0 VS20Caps;
    D3DPSHADERCAPS2_0 PS20Caps;
    unsigned char VertexTextureFilterCaps[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxVShaderInstructionsExecuted[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxPShaderInstructionsExecuted[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxVertexShader30InstructionSlots[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char MaxPixelShader30InstructionSlots[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_D3DCAPS9[sizeof(D3DCAPS9) == 304 ? 1 : -1];

struct IDirect3D9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* RegisterSoftwareDevice;
    void* GetAdapterCount;
    void* GetAdapterIdentifier;
    void* GetAdapterModeCount;
    void* EnumAdapterModes;
    void* GetAdapterDisplayMode;
    void* CheckDeviceType;
    void* CheckDeviceFormat;
    void* CheckDeviceMultiSampleType;
    void* CheckDepthStencilMatch;
    void* CheckDeviceFormatConversion;
    void* GetDeviceCaps;
    void* GetAdapterMonitor;
    void* CreateDevice;
    unsigned char Version[4];  // IDA: {"k": "named", "name": "LPCWSTR", "size": 4}
};
typedef char _check_size_IDirect3D9Vtbl[sizeof(IDirect3D9Vtbl) == 72 ? 1 : -1];

struct IID
{
    unsigned char Data1[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Data2[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char Data3[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char Data4[8];  // IDA: {"k": "arr", "n": 8, "of": {"k": "named", "name": "BYTE", "size": 1}}
};
typedef char _check_size_IID[sizeof(IID) == 16 ? 1 : -1];

struct D3DDISPLAYMODE
{
    unsigned char Width[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Height[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char RefreshRate[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    enum D3DFORMAT Format;
};
typedef char _check_size_D3DDISPLAYMODE[sizeof(D3DDISPLAYMODE) == 16 ? 1 : -1];

struct D3DPRESENT_PARAMETERS
{
    unsigned char BackBufferWidth[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char BackBufferHeight[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    enum D3DFORMAT BackBufferFormat;
    unsigned char BackBufferCount[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char MultiSampleType[4];  // IDA: {"k": "named", "name": "D3DMULTISAMPLE_TYPE", "size": 4}
    unsigned char MultiSampleQuality[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char SwapEffect[4];  // IDA: {"k": "named", "name": "D3DSWAPEFFECT", "size": 4}
    unsigned char hDeviceWindow[4];  // IDA: {"k": "named", "name": "HWND", "size": 4}
    unsigned char Windowed[4];  // IDA: {"k": "named", "name": "BOOL", "size": 4}
    unsigned char EnableAutoDepthStencil[4];  // IDA: {"k": "named", "name": "BOOL", "size": 4}
    enum D3DFORMAT AutoDepthStencilFormat;
    unsigned char Flags[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char FullScreen_RefreshRateInHz[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char PresentationInterval[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_D3DPRESENT_PARAMETERS[sizeof(D3DPRESENT_PARAMETERS) == 56 ? 1 : -1];

struct D3DDEVICE_CREATION_PARAMETERS
{
    unsigned char AdapterOrdinal[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char DeviceType[4];  // IDA: {"k": "named", "name": "D3DDEVTYPE", "size": 4}
    unsigned char hFocusWindow[4];  // IDA: {"k": "named", "name": "HWND", "size": 4}
    unsigned char BehaviorFlags[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_D3DDEVICE_CREATION_PARAMETERS[sizeof(D3DDEVICE_CREATION_PARAMETERS) == 16 ? 1 : -1];

struct D3DVIEWPORT9
{
    unsigned char X[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Y[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Width[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Height[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    float MinZ;
    float MaxZ;
};
typedef char _check_size_D3DVIEWPORT9[sizeof(D3DVIEWPORT9) == 24 ? 1 : -1];

struct D3DMATRIX
{
    unsigned char _11[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _12[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _13[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _14[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _21[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _22[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _23[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _24[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _31[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _32[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _33[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _34[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _41[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _42[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _43[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
    unsigned char _44[4];  // IDA: {"k": "named", "name": "D3DVALUE", "size": 4}
};
typedef char _check_size_D3DMATRIX[sizeof(D3DMATRIX) == 64 ? 1 : -1];

struct D3DCOLORVALUE
{
    unsigned char field_0[4];  // IDA: {"k": "named", "name": "_D3DCOLORVALUE::$79F58B462609A8478E0156545A48EE38", "size": 4}
    unsigned char field_4[4];  // IDA: {"k": "named", "name": "_D3DCOLORVALUE::$1870E08CD1297AF1183F2104CF0E68BB", "size": 4}
    unsigned char field_8[4];  // IDA: {"k": "named", "name": "_D3DCOLORVALUE::$89D0C02BD3EDF7E42F4E64602AB90C16", "size": 4}
    unsigned char field_C[4];  // IDA: {"k": "named", "name": "_D3DCOLORVALUE::$5FBE30F4B5EDEA02F5A8FF631684CD5C", "size": 4}
};
typedef char _check_size_D3DCOLORVALUE[sizeof(D3DCOLORVALUE) == 16 ? 1 : -1];

struct D3DMATERIAL9
{
    D3DCOLORVALUE Diffuse;
    D3DCOLORVALUE Ambient;
    D3DCOLORVALUE Specular;
    D3DCOLORVALUE Emissive;
    float Power;
};
typedef char _check_size_D3DMATERIAL9[sizeof(D3DMATERIAL9) == 68 ? 1 : -1];

struct D3DVECTOR
{
    unsigned char field_0[4];  // IDA: {"k": "named", "name": "_D3DVECTOR::$681612F8DC6DDCA79CBEF9228C3A67A0", "size": 4}
    unsigned char field_4[4];  // IDA: {"k": "named", "name": "_D3DVECTOR::$2970DA2ECFB38188FCB670891BDDBDFA", "size": 4}
    unsigned char field_8[4];  // IDA: {"k": "named", "name": "_D3DVECTOR::$3781A3F6A2280FF9BE972B852E87FD21", "size": 4}
};
typedef char _check_size_D3DVECTOR[sizeof(D3DVECTOR) == 12 ? 1 : -1];

struct D3DLIGHT9
{
    unsigned char Type[4];  // IDA: {"k": "named", "name": "D3DLIGHTTYPE", "size": 4}
    D3DCOLORVALUE Diffuse;
    D3DCOLORVALUE Specular;
    D3DCOLORVALUE Ambient;
    D3DVECTOR Position;
    D3DVECTOR Direction;
    float Range;
    float Falloff;
    float Attenuation0;
    float Attenuation1;
    float Attenuation2;
    float Theta;
    float Phi;
};
typedef char _check_size_D3DLIGHT9[sizeof(D3DLIGHT9) == 104 ? 1 : -1];

struct D3DGAMMARAMP
{
    unsigned char red[512];  // IDA: {"k": "arr", "n": 256, "of": {"k": "named", "name": "WORD", "size": 2}}
    unsigned char green[512];  // IDA: {"k": "arr", "n": 256, "of": {"k": "named", "name": "WORD", "size": 2}}
    unsigned char blue[512];  // IDA: {"k": "arr", "n": 256, "of": {"k": "named", "name": "WORD", "size": 2}}
};
typedef char _check_size_D3DGAMMARAMP[sizeof(D3DGAMMARAMP) == 1536 ? 1 : -1];

struct RECT
{
    unsigned char left[4];  // IDA: {"k": "named", "name": "LONG", "size": 4}
    unsigned char top[4];  // IDA: {"k": "named", "name": "LONG", "size": 4}
    unsigned char right[4];  // IDA: {"k": "named", "name": "LONG", "size": 4}
    unsigned char bottom[4];  // IDA: {"k": "named", "name": "LONG", "size": 4}
};
typedef char _check_size_RECT[sizeof(RECT) == 16 ? 1 : -1];

struct IDirect3DDevice9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* TestCooperativeLevel;
    void* GetAvailableTextureMem;
    void* EvictManagedResources;
    void* GetDirect3D;
    void* GetDeviceCaps;
    void* GetDisplayMode;
    void* GetCreationParameters;
    void* SetCursorProperties;
    void* SetCursorPosition;
    void* ShowCursor;
    void* CreateAdditionalSwapChain;
    void* GetSwapChain;
    void* GetNumberOfSwapChains;
    void* Reset;
    void* Present;
    void* GetBackBuffer;
    void* GetRasterStatus;
    void* SetDialogBoxMode;
    void* SetGammaRamp;
    void* GetGammaRamp;
    void* CreateTexture;
    void* CreateVolumeTexture;
    void* CreateCubeTexture;
    void* CreateVertexBuffer;
    void* CreateIndexBuffer;
    void* CreateRenderTarget;
    void* CreateDepthStencilSurface;
    void* UpdateSurface;
    void* UpdateTexture;
    void* GetRenderTargetData;
    void* GetFrontBufferData;
    void* StretchRect;
    void* ColorFill;
    void* CreateOffscreenPlainSurface;
    void* SetRenderTarget;
    void* GetRenderTarget;
    void* SetDepthStencilSurface;
    void* GetDepthStencilSurface;
    void* BeginScene;
    void* EndScene;
    void* Clear;
    void* SetTransform;
    void* GetTransform;
    void* MultiplyTransform;
    void* SetViewport;
    void* GetViewport;
    void* SetMaterial;
    void* GetMaterial;
    void* SetLight;
    void* GetLight;
    void* LightEnable;
    void* GetLightEnable;
    void* SetClipPlane;
    void* GetClipPlane;
    void* SetRenderState;
    void* GetRenderState;
    void* CreateStateBlock;
    void* BeginStateBlock;
    void* EndStateBlock;
    void* SetClipStatus;
    void* GetClipStatus;
    void* GetTexture;
    void* SetTexture;
    void* GetTextureStageState;
    void* SetTextureStageState;
    void* GetSamplerState;
    void* SetSamplerState;
    void* ValidateDevice;
    void* SetPaletteEntries;
    void* GetPaletteEntries;
    void* SetCurrentTexturePalette;
    void* GetCurrentTexturePalette;
    void* SetScissorRect;
    void* GetScissorRect;
    void* SetSoftwareVertexProcessing;
    void* GetSoftwareVertexProcessing;
    void* SetNPatchMode;
    void* GetNPatchMode;
    void* DrawPrimitive;
    void* DrawIndexedPrimitive;
    void* DrawPrimitiveUP;
    void* DrawIndexedPrimitiveUP;
    void* ProcessVertices;
    void* CreateVertexDeclaration;
    void* SetVertexDeclaration;
    void* GetVertexDeclaration;
    void* SetFVF;
    void* GetFVF;
    void* CreateVertexShader;
    void* SetVertexShader;
    void* GetVertexShader;
    void* SetVertexShaderConstantF;
    void* GetVertexShaderConstantF;
    void* SetVertexShaderConstantI;
    void* GetVertexShaderConstantI;
    void* SetVertexShaderConstantB;
    void* GetVertexShaderConstantB;
    void* SetStreamSource;
    void* GetStreamSource;
    void* SetStreamSourceFreq;
    void* GetStreamSourceFreq;
    void* SetIndices;
    void* GetIndices;
    void* CreatePixelShader;
    void* SetPixelShader;
    void* GetPixelShader;
    void* SetPixelShaderConstantF;
    void* GetPixelShaderConstantF;
    void* SetPixelShaderConstantI;
    void* GetPixelShaderConstantI;
    void* SetPixelShaderConstantB;
    void* GetPixelShaderConstantB;
    void* DrawRectPatch;
    void* DrawTriPatch;
    void* DeletePatch;
    void* CreateQuery;
    D3DDEVICE_CREATION_PARAMETERS CreationParameters;
    D3DPRESENT_PARAMETERS PresentParameters;
    D3DDISPLAYMODE DisplayMode;
    D3DCAPS9 Caps;
    unsigned char AvailableTextureMem[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char SwapChains[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Textures[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char VertexBuffers[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char IndexBuffers[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char VertexShaders[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char PixelShaders[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    D3DVIEWPORT9 Viewport;
    D3DMATRIX ProjectionMatrix;
    D3DMATRIX ViewMatrix;
    D3DMATRIX WorldMatrix;
    D3DMATRIX TextureMatrices[8];
    unsigned char FVF[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char VertexSize[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char VertexShaderVersion[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char PixelShaderVersion[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char SoftwareVertexProcessing[4];  // IDA: {"k": "named", "name": "BOOL", "size": 4}
    D3DMATERIAL9 Material;
    D3DLIGHT9 Lights[16];
    unsigned char LightsEnabled[64];  // IDA: {"k": "arr", "n": 16, "of": {"k": "named", "name": "BOOL", "size": 4}}
    D3DGAMMARAMP GammaRamp;
    RECT ScissorRect;
    unsigned char DialogBoxMode[4];  // IDA: {"k": "named", "name": "BOOL", "size": 4}
};
typedef char _check_size_IDirect3DDevice9Vtbl[sizeof(IDirect3DDevice9Vtbl) == 4996 ? 1 : -1];

struct IDirect3DSurface9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* SetPrivateData;
    void* GetPrivateData;
    void* FreePrivateData;
    void* SetPriority;
    void* GetPriority;
    void* PreLoad;
    void* GetType;
    void* GetContainer;
    void* GetDesc;
    void* LockRect;
    void* UnlockRect;
    void* GetDC;
    void* ReleaseDC;
    unsigned char Name[4];  // IDA: {"k": "named", "name": "LPCWSTR", "size": 4}
    unsigned char Width[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Height[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    enum D3DFORMAT Format;
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char MultiSampleType[4];  // IDA: {"k": "named", "name": "D3DMULTISAMPLE_TYPE", "size": 4}
    unsigned char MultiSampleQuality[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Priority[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char LockCount[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char DCCount[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_IDirect3DSurface9Vtbl[sizeof(IDirect3DSurface9Vtbl) == 112 ? 1 : -1];

struct D3DSURFACE_DESC
{
    enum D3DFORMAT Format;
    unsigned char Type[4];  // IDA: {"k": "named", "name": "D3DRESOURCETYPE", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char MultiSampleType[4];  // IDA: {"k": "named", "name": "D3DMULTISAMPLE_TYPE", "size": 4}
    unsigned char MultiSampleQuality[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Width[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Height[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_D3DSURFACE_DESC[sizeof(D3DSURFACE_DESC) == 32 ? 1 : -1];

struct D3DLOCKED_RECT
{
    unsigned char Pitch[4];  // IDA: {"k": "named", "name": "INT", "size": 4}
    void* pBits;
};
typedef char _check_size_D3DLOCKED_RECT[sizeof(D3DLOCKED_RECT) == 8 ? 1 : -1];

struct IDirect3DSwapChain9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* Present;
    void* GetFrontBufferData;
    void* GetBackBuffer;
    void* GetRasterStatus;
    void* GetDisplayMode;
    void* GetDevice;
    void* GetPresentParameters;
    D3DPRESENT_PARAMETERS PresentParameters;
    D3DDISPLAYMODE DisplayMode;
};
typedef char _check_size_IDirect3DSwapChain9Vtbl[sizeof(IDirect3DSwapChain9Vtbl) == 112 ? 1 : -1];

struct RGNDATAHEADER
{
    unsigned char dwSize[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char iType[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char nCount[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char nRgnSize[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    RECT rcBound;
};
typedef char _check_size_RGNDATAHEADER[sizeof(RGNDATAHEADER) == 32 ? 1 : -1];

struct RGNDATA
{
    RGNDATAHEADER rdh;
    char Buffer[1];
    unsigned char _pad_21[3];
};
typedef char _check_size_RGNDATA[sizeof(RGNDATA) == 36 ? 1 : -1];

struct D3DRASTER_STATUS
{
    unsigned char InVBlank[4];  // IDA: {"k": "named", "name": "BOOL", "size": 4}
    unsigned char ScanLine[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_D3DRASTER_STATUS[sizeof(D3DRASTER_STATUS) == 8 ? 1 : -1];

struct IDirect3DTexture9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* SetPrivateData;
    void* GetPrivateData;
    void* FreePrivateData;
    void* SetPriority;
    void* GetPriority;
    void* PreLoad;
    void* GetType;
    void* SetLOD;
    void* GetLOD;
    void* GetLevelCount;
    void* SetAutoGenFilterType;
    void* GetAutoGenFilterType;
    void* GenerateMipSubLevels;
    void* GetLevelDesc;
    void* GetSurfaceLevel;
    void* LockRect;
    void* UnlockRect;
    void* AddDirtyRect;
    unsigned char Name[4];  // IDA: {"k": "named", "name": "LPCWSTR", "size": 4}
    unsigned char Width[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Height[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Levels[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    enum D3DFORMAT Format;
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char Priority[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char LOD[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char FilterType[4];  // IDA: {"k": "named", "name": "D3DTEXTUREFILTERTYPE", "size": 4}
    unsigned char LockCount[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_IDirect3DTexture9Vtbl[sizeof(IDirect3DTexture9Vtbl) == 132 ? 1 : -1];

struct IDirect3DVolumeTexture9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* SetPrivateData;
    void* GetPrivateData;
    void* FreePrivateData;
    void* SetPriority;
    void* GetPriority;
    void* PreLoad;
    void* GetType;
    void* SetLOD;
    void* GetLOD;
    void* GetLevelCount;
    void* SetAutoGenFilterType;
    void* GetAutoGenFilterType;
    void* GenerateMipSubLevels;
    void* GetLevelDesc;
    void* GetVolumeLevel;
    void* LockBox;
    void* UnlockBox;
    void* AddDirtyBox;
    unsigned char Name[4];  // IDA: {"k": "named", "name": "LPCWSTR", "size": 4}
    unsigned char Width[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Height[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Depth[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Levels[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    enum D3DFORMAT Format;
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char Priority[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char LOD[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char FilterType[4];  // IDA: {"k": "named", "name": "D3DTEXTUREFILTERTYPE", "size": 4}
    unsigned char LockCount[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_IDirect3DVolumeTexture9Vtbl[sizeof(IDirect3DVolumeTexture9Vtbl) == 136 ? 1 : -1];

struct D3DVOLUME_DESC
{
    enum D3DFORMAT Format;
    unsigned char Type[4];  // IDA: {"k": "named", "name": "D3DRESOURCETYPE", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char Width[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Height[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Depth[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_D3DVOLUME_DESC[sizeof(D3DVOLUME_DESC) == 28 ? 1 : -1];

struct IDirect3DVolume9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* SetPrivateData;
    void* GetPrivateData;
    void* FreePrivateData;
    void* GetContainer;
    void* GetDesc;
    void* LockBox;
    void* UnlockBox;
    unsigned char Name[4];  // IDA: {"k": "named", "name": "LPCWSTR", "size": 4}
    unsigned char Width[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Height[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Depth[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    enum D3DFORMAT Format;
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char LockCount[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_IDirect3DVolume9Vtbl[sizeof(IDirect3DVolume9Vtbl) == 76 ? 1 : -1];

struct D3DLOCKED_BOX
{
    unsigned char RowPitch[4];  // IDA: {"k": "named", "name": "INT", "size": 4}
    unsigned char SlicePitch[4];  // IDA: {"k": "named", "name": "INT", "size": 4}
    void* pBits;
};
typedef char _check_size_D3DLOCKED_BOX[sizeof(D3DLOCKED_BOX) == 12 ? 1 : -1];

struct D3DBOX
{
    unsigned char Left[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Top[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Right[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Bottom[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Front[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Back[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_D3DBOX[sizeof(D3DBOX) == 24 ? 1 : -1];

struct IDirect3DCubeTexture9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* SetPrivateData;
    void* GetPrivateData;
    void* FreePrivateData;
    void* SetPriority;
    void* GetPriority;
    void* PreLoad;
    void* GetType;
    void* SetLOD;
    void* GetLOD;
    void* GetLevelCount;
    void* SetAutoGenFilterType;
    void* GetAutoGenFilterType;
    void* GenerateMipSubLevels;
    void* GetLevelDesc;
    void* GetCubeMapSurface;
    void* LockRect;
    void* UnlockRect;
    void* AddDirtyRect;
    unsigned char Name[4];  // IDA: {"k": "named", "name": "LPCWSTR", "size": 4}
    unsigned char Width[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Height[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Levels[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    enum D3DFORMAT Format;
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char Priority[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char LOD[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char FilterType[4];  // IDA: {"k": "named", "name": "D3DTEXTUREFILTERTYPE", "size": 4}
    unsigned char LockCount[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_IDirect3DCubeTexture9Vtbl[sizeof(IDirect3DCubeTexture9Vtbl) == 132 ? 1 : -1];

struct IDirect3DVertexBuffer9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* SetPrivateData;
    void* GetPrivateData;
    void* FreePrivateData;
    void* SetPriority;
    void* GetPriority;
    void* PreLoad;
    void* GetType;
    void* Lock;
    void* Unlock;
    void* GetDesc;
    unsigned char Name[4];  // IDA: {"k": "named", "name": "LPCWSTR", "size": 4}
    unsigned char Length[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char FVF[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char Priority[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char LockCount[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_IDirect3DVertexBuffer9Vtbl[sizeof(IDirect3DVertexBuffer9Vtbl) == 84 ? 1 : -1];

struct D3DVERTEXBUFFER_DESC
{
    enum D3DFORMAT Format;
    unsigned char Type[4];  // IDA: {"k": "named", "name": "D3DRESOURCETYPE", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char Size[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char FVF[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_D3DVERTEXBUFFER_DESC[sizeof(D3DVERTEXBUFFER_DESC) == 24 ? 1 : -1];

struct IDirect3DIndexBuffer9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* SetPrivateData;
    void* GetPrivateData;
    void* FreePrivateData;
    void* SetPriority;
    void* GetPriority;
    void* PreLoad;
    void* GetType;
    void* Lock;
    void* Unlock;
    void* GetDesc;
    unsigned char Name[4];  // IDA: {"k": "named", "name": "LPCWSTR", "size": 4}
    unsigned char Length[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    enum D3DFORMAT Format;
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char Priority[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char LockCount[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_IDirect3DIndexBuffer9Vtbl[sizeof(IDirect3DIndexBuffer9Vtbl) == 84 ? 1 : -1];

struct D3DINDEXBUFFER_DESC
{
    enum D3DFORMAT Format;
    unsigned char Type[4];  // IDA: {"k": "named", "name": "D3DRESOURCETYPE", "size": 4}
    unsigned char Usage[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Pool[4];  // IDA: {"k": "named", "name": "D3DPOOL", "size": 4}
    unsigned char Size[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_D3DINDEXBUFFER_DESC[sizeof(D3DINDEXBUFFER_DESC) == 20 ? 1 : -1];

struct POINT
{
    unsigned char x[4];  // IDA: {"k": "named", "name": "LONG", "size": 4}
    unsigned char y[4];  // IDA: {"k": "named", "name": "LONG", "size": 4}
};
typedef char _check_size_POINT[sizeof(POINT) == 8 ? 1 : -1];

struct IDirect3DBaseTexture9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* SetPrivateData;
    void* GetPrivateData;
    void* FreePrivateData;
    void* SetPriority;
    void* GetPriority;
    void* PreLoad;
    void* GetType;
    void* SetLOD;
    void* GetLOD;
    void* GetLevelCount;
    void* SetAutoGenFilterType;
    void* GetAutoGenFilterType;
    void* GenerateMipSubLevels;
};
typedef char _check_size_IDirect3DBaseTexture9Vtbl[sizeof(IDirect3DBaseTexture9Vtbl) == 68 ? 1 : -1];

struct D3DRECT
{
    unsigned char field_0[4];  // IDA: {"k": "named", "name": "_D3DRECT::$AB8E8EA9B71D458E94A6241D094F864D", "size": 4}
    unsigned char field_4[4];  // IDA: {"k": "named", "name": "_D3DRECT::$5FA8995385DC59DE62F772EF39CB3CD0", "size": 4}
    unsigned char field_8[4];  // IDA: {"k": "named", "name": "_D3DRECT::$5C92D98B6486E2D73C75D371A41BD7BA", "size": 4}
    unsigned char field_C[4];  // IDA: {"k": "named", "name": "_D3DRECT::$A06CC334F0A72C7C08028D8694B5ECC1", "size": 4}
};
typedef char _check_size_D3DRECT[sizeof(D3DRECT) == 16 ? 1 : -1];

struct IDirect3DStateBlock9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* Capture;
    void* Apply;
};
typedef char _check_size_IDirect3DStateBlock9Vtbl[sizeof(IDirect3DStateBlock9Vtbl) == 24 ? 1 : -1];

struct D3DCLIPSTATUS9
{
    unsigned char ClipUnion[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char ClipIntersection[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_D3DCLIPSTATUS9[sizeof(D3DCLIPSTATUS9) == 8 ? 1 : -1];

struct PALETTEENTRY
{
    unsigned char peRed[1];  // IDA: {"k": "named", "name": "BYTE", "size": 1}
    unsigned char peGreen[1];  // IDA: {"k": "named", "name": "BYTE", "size": 1}
    unsigned char peBlue[1];  // IDA: {"k": "named", "name": "BYTE", "size": 1}
    unsigned char peFlags[1];  // IDA: {"k": "named", "name": "BYTE", "size": 1}
};
typedef char _check_size_PALETTEENTRY[sizeof(PALETTEENTRY) == 4 ? 1 : -1];

struct IDirect3DVertexDeclaration9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* GetDeclaration;
};
typedef char _check_size_IDirect3DVertexDeclaration9Vtbl[sizeof(IDirect3DVertexDeclaration9Vtbl) == 20 ? 1 : -1];

struct D3DVERTEXELEMENT9
{
    unsigned char Stream[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char Offset[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char Type[1];  // IDA: {"k": "named", "name": "BYTE", "size": 1}
    unsigned char Method[1];  // IDA: {"k": "named", "name": "BYTE", "size": 1}
    unsigned char Usage[1];  // IDA: {"k": "named", "name": "BYTE", "size": 1}
    unsigned char UsageIndex[1];  // IDA: {"k": "named", "name": "BYTE", "size": 1}
};
typedef char _check_size_D3DVERTEXELEMENT9[sizeof(D3DVERTEXELEMENT9) == 8 ? 1 : -1];

struct IDirect3DVertexShader9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* GetFunction;
    unsigned char Version[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_IDirect3DVertexShader9Vtbl[sizeof(IDirect3DVertexShader9Vtbl) == 24 ? 1 : -1];

struct IDirect3DPixelShader9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* GetFunction;
    unsigned char Version[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_IDirect3DPixelShader9Vtbl[sizeof(IDirect3DPixelShader9Vtbl) == 24 ? 1 : -1];

struct D3DRECTPATCH_INFO
{
    unsigned char StartVertexOffsetWidth[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char StartVertexOffsetHeight[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Width[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Height[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Stride[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Basis[4];  // IDA: {"k": "named", "name": "D3DBASISTYPE", "size": 4}
    unsigned char Degree[4];  // IDA: {"k": "named", "name": "D3DDEGREETYPE", "size": 4}
};
typedef char _check_size_D3DRECTPATCH_INFO[sizeof(D3DRECTPATCH_INFO) == 28 ? 1 : -1];

struct D3DTRIPATCH_INFO
{
    unsigned char StartVertexOffset[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char NumVertices[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char Basis[4];  // IDA: {"k": "named", "name": "D3DBASISTYPE", "size": 4}
    unsigned char Degree[4];  // IDA: {"k": "named", "name": "D3DDEGREETYPE", "size": 4}
};
typedef char _check_size_D3DTRIPATCH_INFO[sizeof(D3DTRIPATCH_INFO) == 16 ? 1 : -1];

struct IDirect3DQuery9Vtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetDevice;
    void* GetType;
    void* GetDataSize;
    void* Issue;
    void* GetData;
    unsigned char Type[4];  // IDA: {"k": "named", "name": "D3DQUERYTYPE", "size": 4}
    unsigned char DataSize[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_IDirect3DQuery9Vtbl[sizeof(IDirect3DQuery9Vtbl) == 40 ? 1 : -1];

struct LIST_ENTRY
{
    void* Flink;
    void* Blink;
};
typedef char _check_size_LIST_ENTRY[sizeof(LIST_ENTRY) == 8 ? 1 : -1];

struct WNDCLASSEXA
{
    unsigned char cbSize[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char style[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char lpfnWndProc[4];  // IDA: {"k": "named", "name": "WNDPROC", "size": 4}
    int cbClsExtra;
    int cbWndExtra;
    unsigned char hInstance[4];  // IDA: {"k": "named", "name": "HINSTANCE", "size": 4}
    unsigned char hIcon[4];  // IDA: {"k": "named", "name": "HICON", "size": 4}
    unsigned char hCursor[4];  // IDA: {"k": "named", "name": "HCURSOR", "size": 4}
    unsigned char hbrBackground[4];  // IDA: {"k": "named", "name": "HBRUSH", "size": 4}
    unsigned char lpszMenuName[4];  // IDA: {"k": "named", "name": "LPCSTR", "size": 4}
    unsigned char lpszClassName[4];  // IDA: {"k": "named", "name": "LPCSTR", "size": 4}
    unsigned char hIconSm[4];  // IDA: {"k": "named", "name": "HICON", "size": 4}
};
typedef char _check_size_WNDCLASSEXA[sizeof(WNDCLASSEXA) == 48 ? 1 : -1];

struct HARDWAREINPUT
{
    unsigned char uMsg[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char wParamL[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char wParamH[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
};
typedef char _check_size_HARDWAREINPUT[sizeof(HARDWAREINPUT) == 8 ? 1 : -1];

struct KEYBDINPUT
{
    unsigned char wVk[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char wScan[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char dwFlags[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char time[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwExtraInfo[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_KEYBDINPUT[sizeof(KEYBDINPUT) == 16 ? 1 : -1];

struct MOUSEINPUT
{
    unsigned char dx[4];  // IDA: {"k": "named", "name": "LONG", "size": 4}
    unsigned char dy[4];  // IDA: {"k": "named", "name": "LONG", "size": 4}
    unsigned char mouseData[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwFlags[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char time[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwExtraInfo[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_MOUSEINPUT[sizeof(MOUSEINPUT) == 24 ? 1 : -1];

struct FILETIME
{
    unsigned char dwLowDateTime[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwHighDateTime[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_FILETIME[sizeof(FILETIME) == 8 ? 1 : -1];

struct DECIMAL
{
    unsigned char wReserved[2];  // IDA: {"k": "named", "name": "USHORT", "size": 2}
    unsigned char field_2[2];  // IDA: {"k": "named", "name": "tagDEC::$64EC678C49E7BE49873AFBFB7A849D34", "size": 2}
    unsigned char Hi32[4];  // IDA: {"k": "named", "name": "ULONG", "size": 4}
    unsigned char field_8[8];  // IDA: {"k": "named", "name": "tagDEC::$D28E26DEC3EC762C06C2AA9D0F7AC301", "size": 8}
};
typedef char _check_size_DECIMAL[sizeof(DECIMAL) == 16 ? 1 : -1];

union CY
{
    unsigned char field_0[8];  // IDA: {"k": "named", "name": "tagCY::$983F061E0B702DD8AE0B4B955735A6A3", "size": 8}
    unsigned char int64[8];  // IDA: {"k": "named", "name": "LONGLONG", "size": 8}
};
typedef char _check_size_CY[sizeof(CY) == 8 ? 1 : -1];

struct VARIANTARG
{
    unsigned char field_0[16];  // IDA: {"k": "named", "name": "tagVARIANT::$CFEED276C078973BD7512520F6B5AF6E", "size": 16}
};
typedef char _check_size_VARIANTARG[sizeof(VARIANTARG) == 16 ? 1 : -1];

struct VARIANT
{
    unsigned char field_0[16];  // IDA: {"k": "named", "name": "tagVARIANT::$CFEED276C078973BD7512520F6B5AF6E", "size": 16}
};
typedef char _check_size_VARIANT[sizeof(VARIANT) == 16 ? 1 : -1];

struct IUnknown
{
    struct IUnknownVtbl* lpVtbl;
};
typedef char _check_size_IUnknown[sizeof(IUnknown) == 4 ? 1 : -1];

struct IUnknownVtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
};
typedef char _check_size_IUnknownVtbl[sizeof(IUnknownVtbl) == 12 ? 1 : -1];

struct IDispatch
{
    struct IDispatchVtbl* lpVtbl;
};
typedef char _check_size_IDispatch[sizeof(IDispatch) == 4 ? 1 : -1];

struct IDispatchVtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetTypeInfoCount;
    void* GetTypeInfo;
    void* GetIDsOfNames;
    void* Invoke;
};
typedef char _check_size_IDispatchVtbl[sizeof(IDispatchVtbl) == 28 ? 1 : -1];

struct ITypeInfo
{
    struct ITypeInfoVtbl* lpVtbl;
};
typedef char _check_size_ITypeInfo[sizeof(ITypeInfo) == 4 ? 1 : -1];

struct ITypeInfoVtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetTypeAttr;
    void* GetTypeComp;
    void* GetFuncDesc;
    void* GetVarDesc;
    void* GetNames;
    void* GetRefTypeOfImplType;
    void* GetImplTypeFlags;
    void* GetIDsOfNames;
    void* Invoke;
    void* GetDocumentation;
    void* GetDllEntry;
    void* GetRefTypeInfo;
    void* AddressOfMember;
    void* CreateInstance;
    void* GetMops;
    void* GetContainingTypeLib;
    void* ReleaseTypeAttr;
    void* ReleaseFuncDesc;
    void* ReleaseVarDesc;
};
typedef char _check_size_ITypeInfoVtbl[sizeof(ITypeInfoVtbl) == 88 ? 1 : -1];

struct TYPEDESC
{
    unsigned char field_0[4];  // IDA: {"k": "named", "name": "tagTYPEDESC::$AC700B6542D8071E244CADABF8A32897", "size": 4}
    unsigned char vt[2];  // IDA: {"k": "named", "name": "VARTYPE", "size": 2}
    unsigned char _pad_6[2];
};
typedef char _check_size_TYPEDESC[sizeof(TYPEDESC) == 8 ? 1 : -1];

struct IDLDESC
{
    unsigned char dwReserved[4];  // IDA: {"k": "named", "name": "ULONG", "size": 4}
    unsigned char wIDLFlags[2];  // IDA: {"k": "named", "name": "USHORT", "size": 2}
    unsigned char _pad_6[2];
};
typedef char _check_size_IDLDESC[sizeof(IDLDESC) == 8 ? 1 : -1];

struct TYPEATTR
{
    GUID guid;
    unsigned char lcid[4];  // IDA: {"k": "named", "name": "LCID", "size": 4}
    unsigned char dwReserved[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char memidConstructor[4];  // IDA: {"k": "named", "name": "MEMBERID", "size": 4}
    unsigned char memidDestructor[4];  // IDA: {"k": "named", "name": "MEMBERID", "size": 4}
    unsigned char lpstrSchema[4];  // IDA: {"k": "named", "name": "LPOLESTR", "size": 4}
    unsigned char cbSizeInstance[4];  // IDA: {"k": "named", "name": "ULONG", "size": 4}
    unsigned char typekind[4];  // IDA: {"k": "named", "name": "TYPEKIND", "size": 4}
    unsigned char cFuncs[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char cVars[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char cImplTypes[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char cbSizeVft[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char cbAlignment[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char wTypeFlags[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char wMajorVerNum[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char wMinorVerNum[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    TYPEDESC tdescAlias;
    IDLDESC idldescType;
};
typedef char _check_size_TYPEATTR[sizeof(TYPEATTR) == 76 ? 1 : -1];

struct SAFEARRAYBOUND
{
    unsigned char cElements[4];  // IDA: {"k": "named", "name": "ULONG", "size": 4}
    unsigned char lLbound[4];  // IDA: {"k": "named", "name": "LONG", "size": 4}
};
typedef char _check_size_SAFEARRAYBOUND[sizeof(SAFEARRAYBOUND) == 8 ? 1 : -1];

struct ITypeComp
{
    struct ITypeCompVtbl* lpVtbl;
};
typedef char _check_size_ITypeComp[sizeof(ITypeComp) == 4 ? 1 : -1];

struct ITypeCompVtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* Bind;
    void* BindType;
};
typedef char _check_size_ITypeCompVtbl[sizeof(ITypeCompVtbl) == 20 ? 1 : -1];

union BINDPTR
{
    struct FUNCDESC* lpfuncdesc;
    struct VARDESC* lpvardesc;
    struct ITypeComp* lptcomp;
};
typedef char _check_size_BINDPTR[sizeof(BINDPTR) == 4 ? 1 : -1];

struct ELEMDESC
{
    TYPEDESC tdesc;
    unsigned char field_8[8];  // IDA: {"k": "named", "name": "tagELEMDESC::$7C8F4CED1424251743D09680A1A0B07D", "size": 8}
};
typedef char _check_size_ELEMDESC[sizeof(ELEMDESC) == 16 ? 1 : -1];

struct FUNCDESC
{
    unsigned char memid[4];  // IDA: {"k": "named", "name": "MEMBERID", "size": 4}
    void* lprgscode;
    struct ELEMDESC* lprgelemdescParam;
    unsigned char funckind[4];  // IDA: {"k": "named", "name": "FUNCKIND", "size": 4}
    unsigned char invkind[4];  // IDA: {"k": "named", "name": "INVOKEKIND", "size": 4}
    unsigned char callconv[4];  // IDA: {"k": "named", "name": "CALLCONV", "size": 4}
    unsigned char cParams[2];  // IDA: {"k": "named", "name": "SHORT", "size": 2}
    unsigned char cParamsOpt[2];  // IDA: {"k": "named", "name": "SHORT", "size": 2}
    unsigned char oVft[2];  // IDA: {"k": "named", "name": "SHORT", "size": 2}
    unsigned char cScodes[2];  // IDA: {"k": "named", "name": "SHORT", "size": 2}
    ELEMDESC elemdescFunc;
    unsigned char wFuncFlags[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char _pad_32[2];
};
typedef char _check_size_FUNCDESC[sizeof(FUNCDESC) == 52 ? 1 : -1];

struct PARAMDESC
{
    unsigned char pparamdescex[4];  // IDA: {"k": "named", "name": "LPPARAMDESCEX", "size": 4}
    unsigned char wParamFlags[2];  // IDA: {"k": "named", "name": "USHORT", "size": 2}
    unsigned char _pad_6[2];
};
typedef char _check_size_PARAMDESC[sizeof(PARAMDESC) == 8 ? 1 : -1];

struct VARDESC
{
    unsigned char memid[4];  // IDA: {"k": "named", "name": "MEMBERID", "size": 4}
    unsigned char lpstrSchema[4];  // IDA: {"k": "named", "name": "LPOLESTR", "size": 4}
    unsigned char field_8[4];  // IDA: {"k": "named", "name": "tagVARDESC::$E6274BD6A7149C9CC2413444FF769F0B", "size": 4}
    ELEMDESC elemdescVar;
    unsigned char wVarFlags[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char _pad_1E[2];
    unsigned char varkind[4];  // IDA: {"k": "named", "name": "VARKIND", "size": 4}
};
typedef char _check_size_VARDESC[sizeof(VARDESC) == 36 ? 1 : -1];

struct DISPPARAMS
{
    struct VARIANTARG* rgvarg;
    void* rgdispidNamedArgs;
    unsigned char cArgs[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
    unsigned char cNamedArgs[4];  // IDA: {"k": "named", "name": "UINT", "size": 4}
};
typedef char _check_size_DISPPARAMS[sizeof(DISPPARAMS) == 16 ? 1 : -1];

struct EXCEPINFO
{
    unsigned char wCode[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char wReserved[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char bstrSource[4];  // IDA: {"k": "named", "name": "BSTR", "size": 4}
    unsigned char bstrDescription[4];  // IDA: {"k": "named", "name": "BSTR", "size": 4}
    unsigned char bstrHelpFile[4];  // IDA: {"k": "named", "name": "BSTR", "size": 4}
    unsigned char dwHelpContext[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char pvReserved[4];  // IDA: {"k": "named", "name": "PVOID", "size": 4}
    void* pfnDeferredFillIn;
    unsigned char scode[4];  // IDA: {"k": "named", "name": "SCODE", "size": 4}
};
typedef char _check_size_EXCEPINFO[sizeof(EXCEPINFO) == 32 ? 1 : -1];

struct ITypeLib
{
    struct ITypeLibVtbl* lpVtbl;
};
typedef char _check_size_ITypeLib[sizeof(ITypeLib) == 4 ? 1 : -1];

struct ITypeLibVtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* GetTypeInfoCount;
    void* GetTypeInfo;
    void* GetTypeInfoType;
    void* GetTypeInfoOfGuid;
    void* GetLibAttr;
    void* GetTypeComp;
    void* GetDocumentation;
    void* IsName;
    void* FindName;
    void* ReleaseTLibAttr;
};
typedef char _check_size_ITypeLibVtbl[sizeof(ITypeLibVtbl) == 52 ? 1 : -1];

struct TLIBATTR
{
    GUID guid;
    unsigned char lcid[4];  // IDA: {"k": "named", "name": "LCID", "size": 4}
    unsigned char syskind[4];  // IDA: {"k": "named", "name": "SYSKIND", "size": 4}
    unsigned char wMajorVerNum[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char wMinorVerNum[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char wLibFlags[2];  // IDA: {"k": "named", "name": "WORD", "size": 2}
    unsigned char _pad_1E[2];
};
typedef char _check_size_TLIBATTR[sizeof(TLIBATTR) == 32 ? 1 : -1];

struct SAFEARRAY
{
    unsigned char cDims[2];  // IDA: {"k": "named", "name": "USHORT", "size": 2}
    unsigned char fFeatures[2];  // IDA: {"k": "named", "name": "USHORT", "size": 2}
    unsigned char cbElements[4];  // IDA: {"k": "named", "name": "ULONG", "size": 4}
    unsigned char cLocks[4];  // IDA: {"k": "named", "name": "ULONG", "size": 4}
    unsigned char pvData[4];  // IDA: {"k": "named", "name": "PVOID", "size": 4}
    SAFEARRAYBOUND rgsabound[1];
};
typedef char _check_size_SAFEARRAY[sizeof(SAFEARRAY) == 24 ? 1 : -1];

struct IRecordInfo
{
    struct IRecordInfoVtbl* lpVtbl;
};
typedef char _check_size_IRecordInfo[sizeof(IRecordInfo) == 4 ? 1 : -1];

struct IRecordInfoVtbl
{
    void* QueryInterface;
    void* AddRef;
    void* Release;
    void* RecordInit;
    void* RecordClear;
    void* RecordCopy;
    void* GetGuid;
    void* GetName;
    void* GetSize;
    void* GetTypeInfo;
    void* GetField;
    void* GetFieldNoCopy;
    void* PutField;
    void* PutFieldNoCopy;
    void* GetFieldNames;
    void* IsMatchingType;
    void* RecordCreate;
    void* RecordCreateCopy;
    void* RecordDestroy;
};
typedef char _check_size_IRecordInfoVtbl[sizeof(IRecordInfoVtbl) == 76 ? 1 : -1];

struct joyinfoex_tag
{
    unsigned char dwSize[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwFlags[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwXpos[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwYpos[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwZpos[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwRpos[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwUpos[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwVpos[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwButtons[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwButtonNumber[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwPOV[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwReserved1[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char dwReserved2[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_joyinfoex_tag[sizeof(joyinfoex_tag) == 52 ? 1 : -1];

struct CPPEH_RECORD
{
    unsigned char old_esp[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    struct EXCEPTION_POINTERS* exc_ptr;
    struct EXCEPTION_RECORD* prev_er;
    void* handler;
    void* msEH_ptr;
    unsigned char disabled[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_CPPEH_RECORD[sizeof(CPPEH_RECORD) == 24 ? 1 : -1];

struct EXCEPTION_POINTERS
{
    unsigned char ExceptionRecord[4];  // IDA: {"k": "named", "name": "PEXCEPTION_RECORD", "size": 4}
    unsigned char ContextRecord[4];  // IDA: {"k": "named", "name": "PCONTEXT", "size": 4}
};
typedef char _check_size_EXCEPTION_POINTERS[sizeof(EXCEPTION_POINTERS) == 8 ? 1 : -1];

struct EXCEPTION_RECORD
{
    unsigned char ExceptionCode[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char ExceptionFlags[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    void* ExceptionRecord;
    unsigned char ExceptionAddress[4];  // IDA: {"k": "named", "name": "PVOID", "size": 4}
    unsigned char NumberParameters[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char ExceptionInformation[60];  // IDA: {"k": "arr", "n": 15, "of": {"k": "named", "name": "UINT_PTR", "size": 4}}
};
typedef char _check_size_EXCEPTION_RECORD[sizeof(EXCEPTION_RECORD) == 80 ? 1 : -1];

struct FLOATING_SAVE_AREA
{
    unsigned char ControlWord[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char StatusWord[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char TagWord[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char ErrorOffset[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char ErrorSelector[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char DataOffset[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char DataSelector[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char RegisterArea[80];  // IDA: {"k": "arr", "n": 80, "of": {"k": "named", "name": "BYTE", "size": 1}}
    unsigned char Cr0NpxState[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
};
typedef char _check_size_FLOATING_SAVE_AREA[sizeof(FLOATING_SAVE_AREA) == 112 ? 1 : -1];

struct CONTEXT
{
    unsigned char ContextFlags[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Dr0[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Dr1[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Dr2[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Dr3[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Dr6[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Dr7[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    FLOATING_SAVE_AREA FloatSave;
    unsigned char SegGs[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char SegFs[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char SegEs[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char SegDs[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Edi[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Esi[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Ebx[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Edx[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Ecx[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Eax[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Ebp[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Eip[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char SegCs[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char EFlags[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char Esp[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char SegSs[4];  // IDA: {"k": "named", "name": "DWORD", "size": 4}
    unsigned char ExtendedRegisters[512];  // IDA: {"k": "arr", "n": 512, "of": {"k": "named", "name": "BYTE", "size": 1}}
};
typedef char _check_size_CONTEXT[sizeof(CONTEXT) == 716 ? 1 : -1];

struct FuncInfoV1
{
    int magicNumber;
    int maxState;
    void* pUnwindMap;
    int nTryBlocks;
    void* pTryBlockMap;
    int nIPMapEntries;
    void* pIPtoStateMap;
};
typedef char _check_size_FuncInfoV1[sizeof(FuncInfoV1) == 28 ? 1 : -1];

struct UnwindMapEntry
{
    int toState;
    void* action;
};
typedef char _check_size_UnwindMapEntry[sizeof(UnwindMapEntry) == 8 ? 1 : -1];

struct TryBlockMapEntry
{
    int tryLow;
    int tryHigh;
    int catchHigh;
    int nCatches;
    void* pHandlerArray;
};
typedef char _check_size_TryBlockMapEntry[sizeof(TryBlockMapEntry) == 20 ? 1 : -1];

struct HandlerType
{
    int adjectives;
    void* pType;
    int dispCatchObj;
    void* addressOfHandler;
};
typedef char _check_size_HandlerType[sizeof(HandlerType) == 16 ? 1 : -1];

#pragma pack(pop)
