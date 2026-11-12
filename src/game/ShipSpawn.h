#ifndef GAME_SHIPSPAWN_H
#define GAME_SHIPSPAWN_H

#include "core/FileStream.h"
#include "core/String.h"
#include "game/GameTypes.h"

class NiCamera;
struct HudModel;

enum {
    SHIP_COUNT = 256,                // g_ships; slots below FLEET_SIZE are the player's fleet
    CAREER_SHIP_SLOTS = 120,         // career ships take a slot from FLEET_SIZE up to FLEET_SIZE + CAREER_SHIP_SLOTS
    PIRATE_HUNTER_FIRST_SHIP = 108,  // pirate hunters take one of four fixed slots from here
    PIRATE_HUNTER_SLOTS = 4,
};

// The eight compass directions, clockwise; a heading is direction << 29.
enum eDirection {
    DIR_N = 0,
    DIR_NE = 1,
    DIR_E = 2,
    DIR_SE = 3,
    DIR_S = 4,
    DIR_SW = 5,
    DIR_W = 6,
    DIR_NW = 7,
};

// A file found in one of the game's archives.
struct ArchiveEntry {
    unsigned char unk0[24];
    int length;
};

// A file stream that also opens files packed in the game's archives. Open, Close and GetLength are core/TextFormat's.
class AssetStream : public FileStream {
public:
    virtual ~AssetStream();

    virtual int OpenWide(const wchar_t* path, eFileMode mode, eFileFlags flags, int bufferSize);
    virtual int Open(const char* path, eFileMode mode, eFileFlags flags, int bufferSize);
    virtual int Close();
    virtual DWORD GetLength();

    void* m_pArchive;
    ArchiveEntry* m_pEntry;  // NULL for a loose file
};

// An asset stream that holds a whole text file in memory, as narrow or as wide characters. IsOpen, Seek, Read and
// Write are core/TextFormat's and core/Remarks'.
class TextFileStream : public AssetStream {
public:
    virtual ~TextFileStream();

    virtual int Close();
    virtual DWORD GetLength();
    virtual bool IsOpen();
    virtual DWORD Seek(LONG distance, DWORD method);
    virtual DWORD Read(void* dest, DWORD count);
    virtual DWORD Write(const void* data, DWORD count);

    int m_bWide;
    String m_text;
    WideString m_wideText;
    int m_unk3C;
    int m_textStart;
};

// Shows the wait cursor for as long as it lives.
class WaitCursor {
public:
    WaitCursor();
    ~WaitCursor();

private:
    HCURSOR m_previous;
    HCURSOR m_wait;
};

void DrawHudTextLeft(const char* text, int x, int y, int colour, void* font);
int GetRoughDistanceFromComponents(int xDist, int yDist);
void SetCameraNearFar(NiCamera* camera, float nearPlane, float farPlane);
int DrawHudModelSized(HudModel* model, int left, int top, int size, int fullSize);
int DrawHudModelAt(HudModel* model, int left, int top, int scale);
int rand1(int max);
int Sign(int value);

// Out-of-line operations of core/String's String (copy, assign, append, concatenate, clear, free); they belong
// with it.
String* string_init(String* s);
String* string_initC(String* s, const char* value);
String* string_setS2(String* dest, const String* src);
String* string_set(String* s, const char* value);
String* string_setS(String* dest, const String* src);
String* string_append(String* s, const char* text);
String* string_concatCS(const char* lhs, String* result, const String* rhs);
String* string_concatSC(const String* lhs, String* result, const char* rhs);
void string_clear(String* s);
void string_delete(String* s);
void string_delete2(String* s);

void GetShipName(int shipIndex);
int GetShipLaunchDirection(int cityIndex);
void ZeroTradeGoods(int shipIndex);
void InitShipGoodsFromCities(int shipIndex);
int CreateEmptyShip(int cityIndex);
int SpawnCareerShip(int startCity, eCareer career, int destinationCity);
void EndShipGroupMission(int shipIndex, int missionStatus);
int SpawnTradeShip(int homeCity);
int SpawnShip(int cityIndex, eShipType shipType);
int CreateVillainShip(int startingCity, int shipType);
int CreateTreasureFleetShip(int shipType, int xPosLo, int yPosLo);
void SpawnTreasureFleet();
void SelectNewTreasureShipCity();

#endif
