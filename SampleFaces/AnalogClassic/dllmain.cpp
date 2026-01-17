// dllmain.cpp : Defines the entry point for the DLL application.

#include "stdafx.h"
#include "AnalogClassic.h"

// GDI+ token for this DLL
static ULONG_PTR g_gdiplusToken = 0;

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    UNREFERENCED_PARAMETER(hModule);
    UNREFERENCED_PARAMETER(lpReserved);

    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
        {
            // Initialize GDI+
            Gdiplus::GdiplusStartupInput gdiplusStartupInput;
            Gdiplus::GdiplusStartup(&g_gdiplusToken, &gdiplusStartupInput, nullptr);
        }
        break;

    case DLL_PROCESS_DETACH:
        // Shutdown GDI+
        if (g_gdiplusToken)
        {
            Gdiplus::GdiplusShutdown(g_gdiplusToken);
            g_gdiplusToken = 0;
        }
        break;

    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
        break;
    }
    return TRUE;
}

// Export: Create a new face instance
extern "C" __declspec(dllexport) IWatchFace* CreateWatchFace()
{
    return new CAnalogClassicFace();
}

// Export: Destroy a face instance
extern "C" __declspec(dllexport) void DestroyWatchFace(IWatchFace* pFace)
{
    delete pFace;
}

// Export: Get API version
extern "C" __declspec(dllexport) int GetFaceApiVersion()
{
    return FACE_PLUGIN_API_VERSION;
}
