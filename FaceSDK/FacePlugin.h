// FacePlugin.h - Shared plugin interface for SWatch
// This header is shared between the main application and all face plugins
#pragma once

#include <windows.h>

// Plugin API version for compatibility checking
// Version 2: Added location support (SetLocation)
// Version 3: Added temperature unit support (SetTemperatureUnit)
#define FACE_PLUGIN_API_VERSION 3

// Face information structure
struct FaceInfo
{
    wchar_t szName[64];         // Display name
    wchar_t szAuthor[64];       // Author name
    wchar_t szDescription[256]; // Description
    int nVersion;               // Plugin version
    int nApiVersion;            // API version (must match FACE_PLUGIN_API_VERSION)
    int nDefaultWidth;          // Default width in pixels
    int nDefaultHeight;         // Default height in pixels
    BOOL bResizable;            // Can be resized?
    BOOL bSupportsAlpha;        // Supports per-pixel alpha?
};

// Plugin interface - all face plugins must implement this
class IWatchFace
{
public:
    virtual ~IWatchFace() {
    }

    // Lifecycle management
    // Initialize is called when the face is loaded
    // hHostWnd is the main window handle for reference
    virtual BOOL Initialize(HWND hHostWnd) = 0;

    // Shutdown is called before the face is unloaded
    virtual void Shutdown() = 0;

    // Get face information
    virtual void GetFaceInfo(FaceInfo* pInfo) = 0;

    // Rendering - plugin draws the watch face to the provided DC
    // The DC is a 32-bit ARGB memory DC
    // nWidth and nHeight are the current dimensions
    virtual void Draw(HDC hDC, int nWidth, int nHeight) = 0;

    // Get the shape region for non-rectangular faces
    // Return NULL for rectangular faces
    // The caller is responsible for deleting the returned region
    virtual HRGN GetRegion(int nWidth, int nHeight) = 0;

    // Settings support (optional)
    virtual BOOL HasSettings() {
        return FALSE;
    }
    virtual void ShowSettings(HWND hParent) {
        UNREFERENCED_PARAMETER(hParent);
    }

    // Called when the window is resized
    virtual void OnResize(int nWidth, int nHeight) {
        UNREFERENCED_PARAMETER(nWidth);
        UNREFERENCED_PARAMETER(nHeight);
    }

    // Location support (API version 2+)
    // Called when user sets location for weather/timezone features
    // fLatitude and fLongitude are in decimal degrees (e.g., 40.7128, -74.0060 for NYC)
    virtual void SetLocation(double fLatitude, double fLongitude) {
        UNREFERENCED_PARAMETER(fLatitude);
        UNREFERENCED_PARAMETER(fLongitude);
    }

    // Temperature unit support (API version 3+)
    // Called when user changes temperature unit preference
    // bFahrenheit: TRUE = Fahrenheit, FALSE = Celsius
    virtual void SetTemperatureUnit(BOOL bFahrenheit) {
        UNREFERENCED_PARAMETER(bFahrenheit);
    }
};

// Plugin export function signatures
// These functions MUST be exported from the face DLL

#ifdef FACE_PLUGIN_EXPORTS
#define FACE_API __declspec(dllexport)
#else
#define FACE_API __declspec(dllimport)
#endif

extern "C"
{
    // Create a new face instance
    FACE_API IWatchFace* CreateWatchFace();

    // Destroy a face instance
    FACE_API void DestroyWatchFace(IWatchFace* pFace);

    // Get the API version this plugin was built with
    FACE_API int GetFaceApiVersion();
}

// Function pointer types for dynamic loading
typedef IWatchFace* (*PFN_CreateWatchFace)();
typedef void (*PFN_DestroyWatchFace)(IWatchFace*);
typedef int (*PFN_GetFaceApiVersion)();
