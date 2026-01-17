# SWatch - Transparent Watch Application

A Windows desktop application that displays customizable watch faces as a transparent, always-on-top widget. Features a plugin-based architecture allowing third-party watch face development.

## Features

- **Transparent Layered Window** - Per-pixel alpha transparency with arbitrary shape support
- **Always-On-Top** - Optional setting to keep the watch visible above other windows
- **Plugin-Based Faces** - Load custom watch faces from DLL plugins
- **System Tray Integration** - Minimize to tray, quick access menu
- **Weather Display** - Current temperature and conditions (requires location)
- **Customizable Settings** - Opacity, position memory, auto-start with Windows
- **Temperature Units** - Celsius or Fahrenheit display

## Screenshots

The application displays as a floating transparent widget on your desktop. Right-click for the context menu to access settings and switch between installed watch faces.

## Requirements

- Windows 10 or later
- Visual Studio 2019 or later (for building)
- MFC (Microsoft Foundation Classes)

## Building

### Prerequisites

1. Visual Studio 2019+ with C++ desktop development workload
2. MFC libraries installed (via Visual Studio Installer)

### Build Steps

1. Open `SWatch.sln` in Visual Studio
2. Select configuration (Debug/Release) and platform (x86/x64)
3. Build Solution (Ctrl+Shift+B)

The main executable will be in `bin\$(Configuration)\$(Platform)\SWatch.exe`

Watch face plugins will be built to `bin\$(Configuration)\$(Platform)\faces\`

## Project Structure

```
SWatch.C/
├── SWatch/                    # Main application
│   ├── SWatch.cpp/h          # Application class (settings, lifecycle)
│   ├── MainWnd.cpp/h         # Main layered window (rendering, interaction)
│   ├── PluginManager.cpp/h   # Plugin discovery and loading
│   ├── SettingsDlg.cpp/h     # Settings dialog
│   ├── TrayIcon.cpp/h        # System tray management
│   └── res/                  # Application resources (icons)
│
├── FaceSDK/                  # Plugin SDK (shared headers)
│   ├── FacePlugin.h          # Plugin interface definition
│   └── HttpHelper.h/cpp      # HTTP utilities for weather API
│
├── SampleFaces/              # Sample watch face plugins
│   ├── AnalogClassic/        # Classic analog watch face
│   └── DigitalModern/        # Modern digital watch with weather
│
└── faces/                    # Runtime plugin directory
```

## Usage

### Basic Operation

1. **Launch** - Run SWatch.exe, the watch appears on your desktop
2. **Move** - Left-click and drag to reposition
3. **Context Menu** - Right-click for options:
   - Face selection (switch between installed faces)
   - Always On Top toggle
   - Settings dialog
   - Exit
4. **System Tray** - Click the tray icon to show/hide, right-click for menu

### Settings

Access via right-click menu → Settings:

| Setting | Description |
|---------|-------------|
| Always on top | Keep watch above other windows |
| Remember position | Restore position on startup |
| Opacity | Window transparency (0-100%) |
| Start with Windows | Auto-launch on login |
| Location | Set location for weather features |
| Temperature Unit | Celsius or Fahrenheit |

### Location Setup

For weather display in supported faces:

1. Open Settings
2. Enter ZIP/Postal code OR coordinates
3. Select country (for ZIP lookup)
4. Click OK to save

Weather data is fetched from Open-Meteo API (free, no API key required).

## Plugin Development

### Overview

Watch faces are implemented as DLLs that export a standard interface. The main application loads plugins from the `faces\` subdirectory.

### Plugin Interface

All plugins must implement the `IWatchFace` interface defined in `FaceSDK/FacePlugin.h`:

```cpp
class IWatchFace
{
public:
    virtual ~IWatchFace() {}

    // Lifecycle
    virtual BOOL Initialize(HWND hHostWnd) = 0;
    virtual void Shutdown() = 0;

    // Information
    virtual void GetFaceInfo(FaceInfo* pInfo) = 0;

    // Rendering - draw to 32-bit ARGB DC
    virtual void Draw(HDC hDC, int nWidth, int nHeight) = 0;

    // Shape - return HRGN for non-rectangular faces (or NULL)
    virtual HRGN GetRegion(int nWidth, int nHeight) = 0;

    // Optional: Settings dialog
    virtual BOOL HasSettings() { return FALSE; }
    virtual void ShowSettings(HWND hParent) {}

    // Optional: Resize notification
    virtual void OnResize(int nWidth, int nHeight) {}

    // Optional: Location for weather (API v2+)
    virtual void SetLocation(double fLatitude, double fLongitude) {}

    // Optional: Temperature unit (API v3+)
    virtual void SetTemperatureUnit(BOOL bFahrenheit) {}
};
```

### Required Exports

Plugins must export these C functions:

```cpp
extern "C"
{
    // Create a new face instance
    __declspec(dllexport) IWatchFace* CreateWatchFace();

    // Destroy a face instance
    __declspec(dllexport) void DestroyWatchFace(IWatchFace* pFace);

    // Get API version for compatibility
    __declspec(dllexport) int GetFaceApiVersion();
}
```

### FaceInfo Structure

```cpp
struct FaceInfo
{
    wchar_t szName[64];         // Display name in menu
    wchar_t szAuthor[64];       // Author name
    wchar_t szDescription[256]; // Description
    int nVersion;               // Plugin version
    int nApiVersion;            // Must match FACE_PLUGIN_API_VERSION
    int nDefaultWidth;          // Default width in pixels
    int nDefaultHeight;         // Default height in pixels
    BOOL bResizable;            // Can be resized?
    BOOL bSupportsAlpha;        // Supports per-pixel alpha?
};
```

### API Versions

| Version | Features |
|---------|----------|
| 1 | Base interface |
| 2 | Added SetLocation() for weather support |
| 3 | Added SetTemperatureUnit() for C/F preference |

### Creating a New Face

1. Create a new DLL project in Visual Studio
2. Add `FaceSDK/FacePlugin.h` to include path
3. Define `FACE_PLUGIN_EXPORTS` before including the header
4. Implement your face class deriving from `IWatchFace`
5. Implement the three required export functions
6. Build and copy DLL to `faces\` directory

### Drawing Guidelines

- The DC provided to `Draw()` is a 32-bit ARGB memory DC
- Clear with transparent color (0x00000000) for transparent areas
- Use GDI+ for anti-aliased drawing and alpha blending
- The application calls `Draw()` every second (for clock updates)
- For weather, implement `SetLocation()` and fetch data asynchronously

### Example: Minimal Face

```cpp
#define FACE_PLUGIN_EXPORTS
#include "FacePlugin.h"

class CMinimalFace : public IWatchFace
{
public:
    BOOL Initialize(HWND hHostWnd) override { return TRUE; }
    void Shutdown() override {}

    void GetFaceInfo(FaceInfo* pInfo) override
    {
        wcscpy_s(pInfo->szName, L"Minimal");
        wcscpy_s(pInfo->szAuthor, L"Your Name");
        wcscpy_s(pInfo->szDescription, L"A minimal watch face");
        pInfo->nVersion = 1;
        pInfo->nApiVersion = FACE_PLUGIN_API_VERSION;
        pInfo->nDefaultWidth = 200;
        pInfo->nDefaultHeight = 200;
        pInfo->bResizable = FALSE;
        pInfo->bSupportsAlpha = TRUE;
    }

    void Draw(HDC hDC, int nWidth, int nHeight) override
    {
        // Your drawing code here using GDI/GDI+
    }

    HRGN GetRegion(int nWidth, int nHeight) override
    {
        // Return NULL for rectangular, or create a region
        return CreateEllipticRgn(0, 0, nWidth, nHeight);
    }
};

extern "C"
{
    __declspec(dllexport) IWatchFace* CreateWatchFace()
    {
        return new CMinimalFace();
    }

    __declspec(dllexport) void DestroyWatchFace(IWatchFace* pFace)
    {
        delete pFace;
    }

    __declspec(dllexport) int GetFaceApiVersion()
    {
        return FACE_PLUGIN_API_VERSION;
    }
}
```

## Included Watch Faces

### AnalogClassic

A classic analog watch face with:
- Hour, minute, and second hands
- Traditional clock face design
- Circular shape with transparent background

### DigitalModern

A modern digital watch face featuring:
- Large 7-segment LED-style time display
- Current date
- Weather information (temperature, humidity, conditions)
- Rounded rectangle shape

## Technical Details

### Layered Window

The application uses `WS_EX_LAYERED` window style with `UpdateLayeredWindow()` for per-pixel alpha transparency. This allows:
- Smooth anti-aliased edges
- Semi-transparent areas
- Non-rectangular window shapes

### Rendering Pipeline

1. Create 32-bit ARGB memory DC
2. Clear with transparent color
3. Call plugin's `Draw()` method
4. Get region from plugin's `GetRegion()`
5. Call `UpdateLayeredWindow()` with alpha blend
6. Update window region for hit-testing

### Weather API

Weather data is fetched from [Open-Meteo](https://open-meteo.com/):
- Free API, no key required
- Geocoding for ZIP/postal code lookup
- Current weather conditions
- Updates every 10 minutes

## Settings Storage

Settings are stored in the Windows Registry:
```
HKEY_CURRENT_USER\Software\DarkClad\SWatch\Settings
```

| Value | Type | Description |
|-------|------|-------------|
| AlwaysOnTop | DWORD | 1 = enabled |
| RememberPosition | DWORD | 1 = enabled |
| StartWithWindows | DWORD | 1 = enabled |
| Opacity | DWORD | 50-255 |
| PosX, PosY | DWORD | Window position |
| FaceName | String | Selected face name |
| HasLocation | DWORD | 1 = location set |
| Latitude, Longitude | DWORD | Location × 1000000 |
| UseFahrenheit | DWORD | 1 = Fahrenheit |

## License

This project is provided as-is for educational purposes.

## Contributing

Contributions welcome! Areas of interest:
- New watch face designs
- Additional weather providers
- Timezone support
- Animation improvements
- High DPI support

## Troubleshooting

### Watch doesn't appear
- Check if it's minimized to system tray
- Look for the tray icon and click to show

### Watch face not loading
- Ensure DLL is in the `faces\` subdirectory
- Check API version compatibility
- Verify DLL architecture matches (x86/x64)

### Weather not updating
- Verify location is set in Settings
- Check internet connection
- Weather updates every 10 minutes

### Window appears with title bar
- This is a Windows DWM issue
- Restart the application
- Check for conflicting window managers
