#ifndef TERRAIN_LANDSCAPETYPES_H
#define TERRAIN_LANDSCAPETYPES_H

// The terrain lane's shared types: a landscape (FLandscape, the image's own name; the game's Terrain on it is in
// terrain/Terrain.h), how landscapes are drawn, the thread that streams their maps and cells in, and the texture
// table they share.

#include <NiCamera.h>
#include <NiColor.h>
#include <NiGeometry.h>
#include <NiNode.h>
#include <NiPoint3.h>
#include <NiRefObject.h>
#include <NiSmartPointer.h>
#include <NiTArray.h>
#include <NiTMap.h>
#include <NiTexture.h>

#include "core/Thread.h"

// ---- For core/BackgroundLoader.h (after consolidation):

// What the loader knows of a loaded image file.
struct UnkBackgroundImageInfo {
    int m_unk0;
    int m_width;
    int m_height;
};

// One file of a context.
struct BackgroundFile {
    int m_unk0;
    char* m_path;
    unsigned char m_unk8[0x44];
    UnkBackgroundImageInfo* m_pImageInfo;
};

// A thread that loads files in the background for "contexts" (any object used as a key, here a landscape): a
// context is created for an object, given files by index, started, and polled until its files are in.
class BackgroundLoader : public Thread {
public:
    // False when the object has no context (that is reported) or its files are not loaded yet.
    bool IsContextLoaded(void* context);    // 119880
    // Starts loading the context's files unless that has already begun; false when the object has no context.
    bool StartLoadingContext(void* context);  // 119780
    // True when the context's files are loaded and none of its jobs is still pending.
    bool IsContextFinished(void* context);  // 1196c0
    // Adds a file to the context (made on first use) at index; false when the index already has one.
    bool AddFile(void* context, unsigned int index, const char* path);  // 119610
    // NULL (reported) when the object has no context or the index none.
    BackgroundFile* GetFile(void* context, unsigned int index);  // 119580
    // Waits for the file at index and hands its loaded contents to *buffer; false when there are none. A buffer
    // handed out is given back with DestroyBuffer.
    bool CopyBuffer(void* context, unsigned int index, void** buffer);  // 1198f0
    void DestroyBuffer(void* buffer);                                   // 119a90

    unsigned char m_unk34[0x3c];
};

extern BackgroundLoader* g_pBackgroundLoader;  // 4cad2c

// The name of the index'th of a set of files: path with a suffix before its extension.
void MakeIndexedFilePath(const char* path, char* indexedPath, int index);  // 11a700

// ---- Shared by the landscapes and their streaming

// Held while the stream controller's landscapes and paging radii are read or changed.
extern Mutex g_landscapeMutex;  // 327058

// ---- How a landscape is drawn

enum eLandscapeRenderMode {
    LRM_FixedFunction = 0,
    LRM_Unk1 = 1,
    LRM_Shader = 2,  // vertex and pixel shaders, when the card has both and the terrain shader is not switched off
    LRM_Unk3 = 3,
};

// A stateless object with one virtual function. The usual ones are shared instances; with fading enabled
// (Landscape.ini, Global FadingEnabled) the landscape manager makes its own and deletes them.
class LandscapeRenderMode {
public:
    virtual void UnkVirtual0();
};

class UnkFadingFixedFunctionRenderMode : public LandscapeRenderMode {
public:
    virtual void UnkVirtual0();
};

class UnkFadingShaderRenderMode : public LandscapeRenderMode {
public:
    virtual void UnkVirtual0();
};

LandscapeRenderMode* GetFixedFunctionRenderMode();  // shared instance, made on first use
LandscapeRenderMode* GetShaderRenderMode();         // shared instance, made on first use

// ---- The texture table: Landscape.ini's [Texture%d] TextureMap files, by TextureID

enum {
    LANDSCAPE_TEXTURE_COUNT = 256,
    LANDSCAPE_TEXTURE_SAND = 48,      // its Color is the sand colour
    LANDSCAPE_TEXTURE_WET_SAND = 49,  // its Color is the wet sand colour
};

class LandscapeTexture : public NiRefObject {
};

typedef NiPointer<LandscapeTexture> LandscapeTexturePtr;

extern LandscapeTexturePtr g_landscapeTextures[LANDSCAPE_TEXTURE_COUNT];  // 4ea110
extern NiColor g_sandColor;     // 326bec
extern NiColor g_sandWetColor;  // 326bf8

// Loads the texture file into the table's slot unless the slot already holds one.
void LoadLandscapeTexture(const char* path, int id);
// Sends the sand colours to the shaders.
void UpdateSandColorConstants();

// ---- A landscape: a heightmap with its terrain, normal and blend maps, cut into cells that stream in

class FLandscape {
public:
    FLandscape();
    virtual ~FLandscape();
    virtual void UnkVirtual1();
    virtual void UnkVirtual2(float value, bool unk);
    virtual void UnkVirtual3(float value, bool unk);
    virtual void SetTextureOffsetX(float offset);
    virtual void SetTextureOffsetY(float offset);
    // Hang the landscape's models into the scene once it is loaded, and take them out again.
    virtual void AttachModels();
    virtual void DetachModels();
    virtual void UnkVirtual8();
    virtual void UnkVirtual9();
    // Called once the background loader has the landscape's files; false when it was loaded already.
    virtual bool OnContextLoaded();

    // Sets up the landscape from its map files; returns 0, or an error code. cellsX / cellsY get the cell counts.
    int InitLandscape(const char* heightMap, const char* terrainMap, const char* normalMap, const char* blendMap,
                      float scaleX, float scaleY, float scaleZ, int cellWidth, int cellHeight, unsigned int* cellsX,
                      unsigned int* cellsY, int renderMode, int unk13, bool streamed, bool unk15);
    // The heightmap sample under a world position; false (and 0, 0) outside the landscape.
    bool WorldToCell(float x, float y, int* column, int* row);
    // The height at a world position (x and y used), optionally with the surface normal there.
    float GetHeight(const NiPoint3& position, NiPoint3* normal);
    int SetShadowMap(const char* path, int resolution);

    NiNodePtr m_spNode;
    int m_unk8;
    int m_renderModeId;  // eLandscapeRenderMode
    int m_unk10;
    bool m_bUnk14;
    unsigned char m_unk15[0x3f];
    unsigned char* m_heights;  // m_width * m_height samples, 0..255
    unsigned char m_unk58[0x14];
    unsigned int m_width;
    unsigned int m_height;
    unsigned int m_cellsX;
    unsigned int m_cellsY;
    int m_cellWidth;
    int m_cellHeight;
    float m_scaleX;  // world units between two samples
    float m_scaleY;
    float m_scaleZ;
    float m_textureScaleX;
    float m_textureScaleY;
    float m_textureOffsetX;
    float m_textureOffsetY;
    bool m_bLoaded;
    bool m_bStreamed;
    bool m_bUnkA2;
    bool m_bUnkA3;
    bool m_bUnkA4;
    bool m_bUnkA5;
    bool m_bUnkA6;
    LandscapeRenderMode* m_pRenderMode;
};

// ---- The thread that streams landscapes' maps and cells in around a position

// The distances of Landscape.ini [TerrainPaging], in the order the controller keeps them.
enum eTerrainPaging {
    TP_Recalc = 0,
    TP_UnstreamMap = 1,
    TP_StreamMap = 2,
    TP_UnstreamCell = 3,
    TP_CreateCell = 4,
    TP_StreamCell = 5,
    TP_COUNT = 6,
};

// What is read for each of them: only RADIUS.
enum eTerrainPagingParam {
    TPP_Radius = 0,
    TPP_COUNT = 1,
};

class FLandscapeStreamController : public BackgroundLoader {
public:
    // The one controller, made on first use.
    static FLandscapeStreamController* GetStreamController();

    // One streaming pass around the position (none: around the last one); true when it ran.
    bool Update(const NiPoint3* position);
    int GetControlMode();
    void SetControlMode(int mode);
    void AddLandscape(FLandscape* landscape);

    // Asks the controller to stream the landscape's cells in again, as if it had just been added.
    void RefreshLandscape(FLandscape* landscape);  // 116e10

    int m_controlMode;
    NiTArray<FLandscape*> m_landscapes;  // under g_landscapeMutex
    unsigned char m_unk8C[0x18];
    // Landscape.ini [TerrainPaging] <name>_RADIUS, by eTerrainPaging; under g_landscapeMutex.
    float m_pagingParams[TP_COUNT][TPP_COUNT];
    Mutex m_mutex;
    unsigned char m_unkC4[9];
    bool m_bUnkCD;
    unsigned char m_unkCE[0xb2];
};

#endif
