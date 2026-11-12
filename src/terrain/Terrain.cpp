#include "terrain/Terrain.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <NiIntegersExtraData.h>
#include <NiSystem.h>
#include <NiTexturingProperty.h>

#include "core/TextFile.h"
#include "game/GameGlobals.h"
#include "render/Renderer.h"
#include "render/SceneLighting.h"
#include "terrain/FLandscape.h"
#include "terrain/LandscapeConfig.h"
#include "terrain/LandscapeShader.h"
#include "terrain/TerrainShader.h"

NiTexturePtr* g_causticTextures;
unsigned int g_causticTextureCount;
float g_canopyDimX;
float g_canopyDimY;
float g_canopyScale;
bool g_bCanopyShaders;
UnkLandscapeCanopy* g_pCanopy;

static const unsigned int s_canopyMinShaderVersion = 11;  // vertex and pixel shaders 1.1
// Canopy map samples per CanopyDim * CanopyScale.
#define CANOPY_MAP_SAMPLES 8.0f
// m_spUnkF0's animation: TERRAIN_UNKF0_FRAMES frames (of TERRAIN_FRAME_TIME) every TERRAIN_UNKF0_PERIOD seconds.
#define TERRAIN_UNKF0_PERIOD 1.75
#define TERRAIN_UNKF0_FRAMES 6.0f
#define TERRAIN_FRAME_TIME (1.0f / 60.0f)

Terrain::Terrain()
{
    m_canopyCells = NULL;
    m_canopyCellFlags = NULL;
    m_canopyWidth = 0;
    m_canopyHeight = 0;
    m_bCanopyDirty = false;
    m_canopyMaps[1] = NULL;
    m_canopyMaps[0] = NULL;
    m_canopyMaps[2] = NULL;
    m_unkC4 = 0;
    m_surfModel = NULL;
    m_treeModel = NULL;
    m_unkModelE0 = NULL;
    m_causticModel = NULL;
    m_spSurfModel = 0;
    m_spTreeModel = 0;
    m_spUnkF0 = 0;
    m_spCausticGeometry = 0;
    m_causticFrame = 0;
    m_bCanopyHidden = false;
    m_bUnkA5 = false;
}

Terrain::~Terrain()
{
    if (m_surfModel != NULL) {
        free(m_surfModel);
        m_surfModel = NULL;
    }
    if (m_treeModel != NULL) {
        free(m_treeModel);
        m_treeModel = NULL;
    }
    if (m_unkModelE0 != NULL) {
        free(m_unkModelE0);
        m_unkModelE0 = NULL;
    }
    if (m_causticModel != NULL) {
        free(m_causticModel);
        m_causticModel = NULL;
    }
    m_surfLines.RemoveAll();
    if (g_pBackgroundLoader->IsContextLoaded(this)) {
        void* buffer;
        g_pBackgroundLoader->CopyBuffer(this, TF_SurfModel, &buffer);
        g_pBackgroundLoader->DestroyBuffer(buffer);
        g_pBackgroundLoader->CopyBuffer(this, TF_TreeModel, &buffer);
        g_pBackgroundLoader->DestroyBuffer(buffer);
        g_pBackgroundLoader->CopyBuffer(this, TF_CausticModel, &buffer);
        g_pBackgroundLoader->DestroyBuffer(buffer);
        // Each canopy map buffer goes where the address of one belongs, and not in index order (NOTES.md,
        // 2026-11-13, u104).
        g_pBackgroundLoader->CopyBuffer(this, TF_CanopyMap, reinterpret_cast<void**>(m_canopyMaps[1]));
        g_pBackgroundLoader->CopyBuffer(this, TF_CanopyMap + 1, reinterpret_cast<void**>(m_canopyMaps[0]));
        g_pBackgroundLoader->CopyBuffer(this, TF_CanopyMap + 2, reinterpret_cast<void**>(m_canopyMaps[2]));
    }
    m_textures.RemoveAll();
    DetachModels();
}

void InitCanopy(UnkLandscapeCanopy* canopy, float dimX, float dimY, float scale)
{
    NiAVObjectPtr spModel;
    g_canopyScale = scale;
    g_canopyDimX = dimX;
    g_canopyDimY = dimY;
    g_pCanopy = canopy;
    g_bCanopyShaders = true;
    unsigned int vertexShaderVersion;
    unsigned int pixelShaderVersion;
    GetSupportedShaderVersions(&vertexShaderVersion, &pixelShaderVersion);
    if (vertexShaderVersion < s_canopyMinShaderVersion || pixelShaderVersion < s_canopyMinShaderVersion) {
        g_bCanopyShaders = false;
    } else if (g_bCanopyShaders) {
        spModel = canopy->GetModel();
        NiGeometry* geometry = NiDynamicCast(NiGeometry, NiDynamicCast(NiAVObject, spModel));
    }
}

void Terrain::DrawCanopy(NiCamera* camera)
{
    if (m_spCanopyNode == NULL || m_bCanopyHidden || !g_pUnkCameraController->m_bHighDetail) {
        return;
    }
    if (m_bCanopyDirty) {
        m_spCanopyNode->Update(0.0f);
        m_bCanopyDirty = false;
    }
    NiBound bound = m_spCanopyNode->GetWorldBound();
    NiPlane* planes = camera->GetCullingPlanes();
    for (unsigned int i = 0; i < NiCamera::MAX_PLANES; i++) {
        if (bound.WhichSide(planes[i]) == NiPlane::NEGATIVE_SIDE) {
            return;
        }
    }
    if (m_canopyCells == NULL) {
        return;
    }
    for (unsigned int i = 0; i < m_canopyWidth / (float)TERRAIN_CANOPY_CELL; i++) {
        for (unsigned int j = 0; j < m_canopyHeight / (float)TERRAIN_CANOPY_CELL; j++) {
            NiAVObject* cell = m_canopyCells[i][j];
            if (cell == NULL) {
                continue;
            }
            bound = cell->GetWorldBound();
            float radius = -bound.GetRadius();
            bool visible = true;
            NiPlane* cellPlanes = camera->GetCullingPlanes();
            for (unsigned int k = 0; k < NiCamera::MAX_PLANES; k++) {
                if (cellPlanes[k].Distance(bound.GetCenter()) <= radius) {
                    visible = false;
                    break;
                }
            }
            if (!visible) {
                continue;
            }
            if (g_bUnkLightingDirty) {
                FUN_004add70(g_unkBattleTimeOfDay);
                FUN_004ad820();
                g_bUnkLightingDirty = false;
            }
            FUN_004ed130(NiDynamicCast(NiExtraData, m_canopyCells[i][j]->GetExtraData("CXD")));
            m_canopyCells[i][j]->SetAppCulled(false);
            m_canopyCells[i][j]->Display(camera);
            m_canopyCells[i][j]->SetAppCulled(true);
        }
    }
}

void Terrain::SetCanopyHidden(bool hidden)
{
    m_bCanopyHidden = hidden;
    m_bCanopyDirty = true;
    if (m_canopyCells == NULL) {
        return;
    }
    for (unsigned int i = 0; i < m_canopyWidth / (float)TERRAIN_CANOPY_CELL; i++) {
        for (unsigned int j = 0; j < m_canopyHeight / (float)TERRAIN_CANOPY_CELL; j++) {
            if (m_canopyCells[i][j] != NULL) {
                m_canopyCells[i][j]->SetAppCulled(true);
            }
        }
    }
}

float Terrain::GetCanopyDensity(float x, float y)
{
    if (!m_bLoaded) {
        return 0.0f;
    }
    const NiPoint3& origin = m_spNode->GetWorldTranslate();
    int row = (int)((origin.y - y) * -CANOPY_MAP_SAMPLES / (g_canopyDimY * g_canopyScale));
    int column = (int)((x - origin.x) * CANOPY_MAP_SAMPLES / (g_canopyScale * g_canopyDimX));
    const unsigned char* density = static_cast<const unsigned char*>(m_canopyMaps[1]);
    return density[column - row * m_canopyWidth] * (1.0f / 255.0f);
}

void Terrain::LoadCanopyMap(const char* path)
{
    char indexedPath[256];
    for (unsigned int i = 0; i < TERRAIN_CANOPY_MAPS; i++) {
        MakeIndexedFilePath(path, indexedPath, i);
        g_pBackgroundLoader->AddFile(this, TF_CanopyMap + i, indexedPath);
    }
}

void Terrain::UpdateModels(float time)
{
    if (m_spSurfModel != NULL) {
        m_spSurfModel->Update(time);
    }
    if (m_spUnkF0 != NULL) {
        double phase = fmod((double)time, TERRAIN_UNKF0_PERIOD);
        unsigned int frame = (unsigned int)(phase * TERRAIN_UNKF0_FRAMES * (float)(1.0 / TERRAIN_UNKF0_PERIOD));
        m_spUnkF0->Update(frame * TERRAIN_FRAME_TIME);
    }
    if (m_spCausticGeometry != NULL) {
        m_causticFrame = (m_causticFrame + 1) % (g_causticTextureCount * 2);
        NiTexturingProperty* texturing =
            NiStaticCast(NiTexturingProperty, m_spCausticGeometry->GetProperty(NiProperty::TEXTURING));
        if (m_causticFrame % 2 == 0) {
            texturing->SetBaseTexture(g_causticTextures[m_causticFrame / 2]);
        }
    }
}

void Terrain::SetSurfModel(const char* path)
{
    if (m_surfModel != NULL) {
        free(m_surfModel);
        m_surfModel = NULL;
    }
    m_surfModel = _strdup(path);
    g_pBackgroundLoader->AddFile(this, TF_SurfModel, m_surfModel);
}

void Terrain::LoadSurfLines(const char* path)
{
    TextFileStream file;
    String line;
    if (file.OpenText(path, FM_Read, (eFileFlags)0, 0) == FR_Ok) {
        while (!file.AtEnd()) {
            if (file.m_bWide == 1) {
                WideString wideLine;
                TextFile_ReadLineWide(&file, &wideLine);
                if (wideLine.m_chars != NULL) {
                    int length = wcslen(wideLine.m_chars);
                    if (length >= 0) {
                        WideString wideCopy(wideLine.m_chars, length);
                        String converted;
                        string_format(&converted, "%S", wideCopy.m_chars);
                        line.Assign(converted.m_chars, converted.Length());
                    }
                }
            } else {
                TextFile_ReadLine(&file, &line);
            }
            float startX;
            float startY;
            float endX;
            float endY;
            if (sscanf(line.m_chars, "line = %f , %f , %f , %f", &startX, &startY, &endX, &endY) == 4) {
                m_surfLines.Add(m_width * m_scaleX * startX);
                m_surfLines.Add(-(m_height * m_scaleY * startY));
                m_surfLines.Add(m_width * m_scaleX * endX);
                m_surfLines.Add(-(m_height * m_scaleY * endY));
            }
        }
        file.Close();
    }
}

void Terrain::SetTreeModel(const char* path)
{
    if (m_treeModel != NULL) {
        free(m_treeModel);
        m_treeModel = NULL;
    }
    m_treeModel = _strdup(path);
    g_pBackgroundLoader->AddFile(this, TF_TreeModel, m_treeModel);
}

void Terrain::SetCausticModel(const char* path)
{
    if (m_causticModel != NULL) {
        free(m_causticModel);
        m_causticModel = NULL;
    }
    m_causticModel = _strdup(path);
    g_pBackgroundLoader->AddFile(this, TF_CausticModel, m_causticModel);
}

bool Terrain::OnContextLoaded()
{
    if (m_bLoaded) {
        return false;
    }
    int canopyWidth = (int)(m_width * (m_scaleX * CANOPY_MAP_SAMPLES / (g_canopyScale * g_canopyDimX)));
    int canopyHeight = (int)(m_height * (m_scaleY * CANOPY_MAP_SAMPLES / (g_canopyDimY * g_canopyScale)));
    g_pBackgroundLoader->CopyBuffer(this, TF_CanopyMap, &m_canopyMaps[0]);
    g_pBackgroundLoader->CopyBuffer(this, TF_CanopyMap + 1, &m_canopyMaps[1]);
    g_pBackgroundLoader->CopyBuffer(this, TF_CanopyMap + 2, &m_canopyMaps[2]);
    for (unsigned int i = 0; i < TERRAIN_CANOPY_MAPS; i++) {
        BackgroundFile* file = g_pBackgroundLoader->GetFile(this, TF_CanopyMap + i);
        if (file->m_pImageInfo->m_width != canopyWidth || file->m_pImageInfo->m_height != canopyHeight) {
            char path[256];
            char text[512];
            strcpy(path, file->m_path);
            sprintf(text,
                    "Loading canopy file [%s]. Dimensions are not correct: (expected [%d, %d], actual [%d, %d]). "
                    "This may cause a crash or canopy artifacts",
                    path, canopyWidth, canopyHeight, file->m_pImageInfo->m_width, file->m_pImageInfo->m_height);
            NiMessageBox(text, "Canopy Error", NULL);
        }
    }
    void* buffer;
    g_pBackgroundLoader->CopyBuffer(this, TF_SurfModel, &buffer);
    m_spSurfModel = static_cast<NiAVObject*>(buffer);
    g_pBackgroundLoader->CopyBuffer(this, TF_TreeModel, &buffer);
    m_spTreeModel = static_cast<NiAVObject*>(buffer);
    g_pBackgroundLoader->CopyBuffer(this, TF_CausticModel, &buffer);
    if (buffer != NULL) {
        NiObject* caustics = static_cast<NiObject*>(buffer);
        m_spCausticGeometry = NiStaticCast(NiGeometry, FindObjectOfType(caustics, &NiGeometry::m_RTTI));
        delete caustics;
    }
    return FLandscape::OnContextLoaded();
}

void Terrain::AttachModels()
{
    FUN_004add70(g_timeOfDay);
    if (g_pUnkCameraController->m_bTerrainShader) {
        if (m_spNode->GetExtraData("LM_SHADER") == NULL) {
            int values[4];
            m_spNode->AddExtraData("LM_SHADER", new NiIntegersExtraData(4, values));
        }
    }
    FUN_004ec270(this);
    if (!g_pUnkCameraController->m_bSurfEnabled) {
        return;
    }
    char text[256];
    if (m_spSurfModel == NULL) {
        sprintf(text, "Error loading surf file: %s", m_surfModel);
        NiMessageBox(text, "Error", NULL);
    } else {
        m_spNode->AttachChild(m_spSurfModel, true);
        m_spSurfModel->SetTranslate(0.0f, 0.0f, g_pUnkCameraController->m_waterLevel * m_scaleZ);
        m_spSurfModel->UpdateProperties();
        m_spSurfModel->UpdateEffects();
        m_spSurfModel->UpdateDownwardPass(0.0f, false);
        m_spSurfModel->SetAppCulled(true);
    }
    if (m_spTreeModel == NULL) {
        sprintf(text, "Error loading tree model: %s", m_treeModel);
        NiMessageBox(text, "Error", NULL);
    } else {
        g_pUnkLitNode->AttachChild(m_spTreeModel, true);
        m_spTreeModel->SetTranslate(m_spNode->GetWorldTranslate());
        m_spTreeModel->UpdateProperties();
        m_spTreeModel->UpdateEffects();
        m_spTreeModel->UpdateDownwardPass(0.0f, false);
        m_spTreeModel->SetAppCulled(true);
    }
    if (m_spCausticGeometry == NULL) {
        sprintf(text, "Error loading caustics file: %s", m_causticModel);
        return;
    }
    if (m_spCausticGeometry->GetProperty(NiProperty::TEXTURING) == NULL) {
        m_spCausticGeometry->AttachProperty(new NiTexturingProperty);
    }
    m_spNode->AttachChild(m_spCausticGeometry, true);
    m_spCausticGeometry->SetTranslate(0.0f, 0.0f, g_pUnkCameraController->m_waterLevel * m_scaleZ);
    m_spCausticGeometry->UpdateProperties();
    m_spCausticGeometry->UpdateEffects();
    m_spCausticGeometry->UpdateDownwardPass(0.0f, false);
    m_spCausticGeometry->SetAppCulled(true);
}

void Terrain::DetachModels()
{
    if (m_spSurfModel != NULL && m_spSurfModel->GetParent() != NULL) {
#ifdef PIRATES_BUGFIX
        // The original asks the tree model's parent, which is not the surf's (and crashes without a tree model).
        m_spSurfModel->GetParent()->DetachChild(m_spSurfModel);
#else
        m_spTreeModel->GetParent()->DetachChild(m_spSurfModel);
#endif
    }
    if (m_spTreeModel != NULL && m_spTreeModel->GetParent() != NULL) {
        m_spTreeModel->GetParent()->DetachChild(m_spTreeModel);
    }
    if (m_spUnkF0 != NULL && m_spUnkF0->GetParent() != NULL) {
        m_spUnkF0->GetParent()->DetachChild(m_spUnkF0);
    }
    if (m_spCausticGeometry != NULL && m_spCausticGeometry->GetParent() != NULL) {
        m_spCausticGeometry->GetParent()->DetachChild(m_spCausticGeometry);
    }
    if (m_canopyMaps[1] != NULL) {
        g_pBackgroundLoader->DestroyBuffer(m_canopyMaps[1]);
    }
    if (m_canopyMaps[0] != NULL) {
        g_pBackgroundLoader->DestroyBuffer(m_canopyMaps[0]);
    }
    if (m_canopyMaps[2] != NULL) {
        g_pBackgroundLoader->DestroyBuffer(m_canopyMaps[2]);
    }
    m_spSurfModel = 0;
    m_spTreeModel = 0;
    m_spUnkF0 = 0;
    m_spCausticGeometry = 0;
    m_canopyMaps[1] = NULL;
    m_canopyMaps[0] = NULL;
    m_canopyMaps[2] = NULL;
    m_unkC4 = 0;
    if (m_spCanopyNode == NULL) {
        return;
    }
    for (unsigned int i = 0;
         i < m_canopyWidth / (float)TERRAIN_CANOPY_CELL + (m_canopyWidth % TERRAIN_CANOPY_CELL != 0); i++) {
        for (unsigned int j = 0;
             j < m_canopyHeight / (float)TERRAIN_CANOPY_CELL + (m_canopyHeight % TERRAIN_CANOPY_CELL != 0); j++) {
            if (m_canopyCells != NULL) {
                NiAVObject* cell = m_canopyCells[i][j];
                if (cell != NULL) {
                    g_pCanopy->ReturnInstance(cell);
                    m_spCanopyNode->DetachChild(m_canopyCells[i][j]);
                }
                m_canopyCells[i][j] = 0;
                m_canopyCellFlags[i][j] = 0;
            }
        }
        if (m_canopyCells != NULL) {
            if (m_canopyCells[i] != NULL) {
                delete[] m_canopyCells[i];
                m_canopyCells[i] = NULL;
            }
            if (m_canopyCellFlags[i] != NULL) {
                delete[] m_canopyCellFlags[i];
                m_canopyCellFlags[i] = NULL;
            }
        }
    }
    if (m_canopyCellFlags != NULL) {
        delete[] m_canopyCellFlags;
        m_canopyCellFlags = NULL;
    }
    if (m_canopyCells != NULL) {
        delete[] m_canopyCells;
        m_canopyCells = NULL;
    }
    if (m_spNode != NULL) {
        m_spNode->DetachChild(m_spCanopyNode);
        m_spCanopyNode = 0;
    }
}
