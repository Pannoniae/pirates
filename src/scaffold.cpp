// Build scaffold, not part of the reconstruction: one translation unit that includes every dependency the game
// compiles against, so both configurations of pirates.vcxproj have something to build before the first reconstructed
// translation unit exists. Delete it when that one lands.
#include <windows.h>
#include <d3dx9.h>
#include <NiMain.h>
#include <NiAnimation.h>
#include <NiCollision.h>
#include <NiDX9Renderer.h>
#include <mss.h>
#ifdef PIRATES_MODERN
#include <bink.h>
#endif

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    NiInit();
    {
        NiNodePtr spNode = new NiNode;
        spNode->SetTranslate(NiPoint3(1.0f, 2.0f, 3.0f));
        spNode->Update(0.0f);

        D3DXMATRIX kMat;
        D3DXMatrixRotationY(&kMat, 0.5f);
    }
    NiShutdown();

    // referenced so the imports are kept, never called
    if (GetTickCount() == 0)
    {
        AIL_startup();
#ifdef PIRATES_MODERN
        BinkClose(BinkOpen("", 0));
#endif
        NiDX9Renderer::Create(0, 0, (NiDX9Renderer::FlagType)0, 0, 0);
    }
    return 0;
}
