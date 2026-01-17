# SWatch Architecture

## Overview

SWatch is a Windows desktop application built using MFC (Microsoft Foundation Classes) that displays customizable watch faces as a transparent, always-on-top widget. The application uses a plugin-based architecture where watch faces are loaded dynamically from DLL files.

## High-Level Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     SWatch Application                       │
├─────────────────────────────────────────────────────────────┤
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐       │
│  │  CSWatchApp  │  │   CMainWnd   │  │  CTrayIcon   │       │
│  │  (Settings)  │  │  (Rendering) │  │  (System UI) │       │
│  └──────────────┘  └──────────────┘  └──────────────┘       │
│         │                 │                  │               │
│         └────────────────┼──────────────────┘               │
│                          │                                   │
│              ┌───────────┴───────────┐                       │
│              │    CPluginManager     │                       │
│              │   (Plugin Loading)    │                       │
│              └───────────┬───────────┘                       │
├──────────────────────────┼──────────────────────────────────┤
│                          │ IWatchFace Interface              │
├──────────────────────────┼──────────────────────────────────┤
│  ┌───────────────┐  ┌────┴────────┐  ┌───────────────┐      │
│  │ AnalogClassic │  │DigitalModern│  │  Other Faces  │      │
│  │    (DLL)      │  │    (DLL)    │  │    (DLLs)     │      │
│  └───────────────┘  └─────────────┘  └───────────────┘      │
└─────────────────────────────────────────────────────────────┘
```

## Core Components

### 1. CSWatchApp (SWatch.cpp/h)

The application class derived from `CWinApp`. Responsibilities:

- Application lifecycle management
- GDI+ initialization/shutdown
- Global settings storage and persistence
- Registry interaction for auto-start

**Key Members:**
- `m_pMainWnd` - Pointer to main window
- `m_bAlwaysOnTop`, `m_nOpacity`, etc. - Application settings
- `m_fLatitude`, `m_fLongitude` - Location for weather features

### 2. CMainWnd (MainWnd.cpp/h)

The main transparent layered window. Responsibilities:

- Window creation with `WS_EX_LAYERED` style
- Double-buffered rendering via memory DC
- Plugin face rendering coordination
- User interaction (drag, context menu)
- Timer-based display updates

**Key Methods:**
- `Create()` - Creates the layered window
- `UpdateDisplay()` - Renders current face to screen
- `SetFace()` - Switches active watch face
- `OnContextMenu()` - Handles right-click menu

**Rendering Pipeline:**
```
Timer Tick (1 second)
    │
    ▼
CreateMemoryDC() ──► Create 32-bit ARGB bitmap
    │
    ▼
Clear with transparent color (0x00000000)
    │
    ▼
pFace->Draw(hDC, width, height)
    │
    ▼
pFace->GetRegion() ──► Get shape for hit-testing
    │
    ▼
UpdateLayeredWindow() ──► Composite to screen
```

### 3. CPluginManager (PluginManager.cpp/h)

Handles discovery, loading, and lifecycle of face plugins.

**Key Methods:**
- `ScanPluginFolder()` - Finds DLLs in faces/ directory
- `LoadFace()` - Loads a face DLL and creates instance
- `UnloadFace()` - Destroys instance and unloads DLL

**Plugin Loading Process:**
```
ScanPluginFolder("faces/")
    │
    ▼
For each *.dll:
    LoadLibrary() ──► Load DLL
    │
    ▼
    GetProcAddress("GetFaceApiVersion")
    │
    ▼
    Check API version compatibility
    │
    ▼
    GetProcAddress("CreateWatchFace")
    GetProcAddress("DestroyWatchFace")
    │
    ▼
    Store in PluginEntry list
```

### 4. CTrayIcon (TrayIcon.cpp/h)

System tray icon management using Shell_NotifyIcon API.

**Features:**
- Tray icon with application icon
- Balloon notifications
- Context menu on right-click
- Show/hide on double-click

### 5. CSettingsDlg (SettingsDlg.cpp/h)

Modal settings dialog combining display and location settings.

**Settings Groups:**
- Display: Always on top, Remember position, Opacity
- Startup: Start with Windows
- Location: ZIP code or Coordinates input
- Temperature: Celsius/Fahrenheit selection

## Plugin Interface

### IWatchFace (FacePlugin.h)

Abstract interface that all face plugins must implement:

```cpp
class IWatchFace
{
public:
    // Required
    virtual BOOL Initialize(HWND hHostWnd) = 0;
    virtual void Shutdown() = 0;
    virtual void GetFaceInfo(FaceInfo* pInfo) = 0;
    virtual void Draw(HDC hDC, int nWidth, int nHeight) = 0;
    virtual HRGN GetRegion(int nWidth, int nHeight) = 0;

    // Optional
    virtual BOOL HasSettings() { return FALSE; }
    virtual void ShowSettings(HWND hParent) {}
    virtual void OnResize(int nWidth, int nHeight) {}
    virtual void SetLocation(double lat, double lon) {}
    virtual void SetTemperatureUnit(BOOL bFahrenheit) {}
};
```

### FaceInfo Structure

Metadata about a face plugin:

```cpp
struct FaceInfo
{
    wchar_t szName[64];         // Menu display name
    wchar_t szAuthor[64];       // Author
    wchar_t szDescription[256]; // Description
    int nVersion;               // Plugin version
    int nApiVersion;            // API version (must match)
    int nDefaultWidth;          // Default size
    int nDefaultHeight;
    BOOL bResizable;            // Resize support
    BOOL bSupportsAlpha;        // Alpha channel support
};
```

### Required Exports

Every face DLL must export:

```cpp
extern "C"
{
    IWatchFace* CreateWatchFace();
    void DestroyWatchFace(IWatchFace* pFace);
    int GetFaceApiVersion();
}
```

## Data Flow

### Settings Flow

```
User changes setting in dialog
    │
    ▼
CSettingsDlg::OnOK()
    │
    ▼
theApp.SetXxx() ──► Update CSWatchApp member
    │
    ▼
theApp.SaveSettings() ──► Write to Registry
    │
    ▼
CMainWnd notified ──► Update display/behavior
```

### Location/Weather Flow

```
User sets location in Settings
    │
    ▼
theApp.SetLocation(lat, lon)
    │
    ▼
CMainWnd::OnViewSettings()
    │
    ▼
m_pCurrentFace->SetLocation(lat, lon)
    │
    ▼
Face plugin fetches weather (async)
    │
    ▼
Weather displayed on next Draw()
```

### Face Switching Flow

```
User selects face from menu
    │
    ▼
CMainWnd::OnFaceSelect(nID)
    │
    ▼
CMainWnd::SetFace(nIndex)
    │
    ├──► Unload current face
    │       m_pluginMgr.UnloadFace()
    │
    ├──► Load new face
    │       m_pluginMgr.LoadFace()
    │
    ├──► Initialize face
    │       pFace->Initialize()
    │
    ├──► Set location if available
    │       pFace->SetLocation()
    │
    ├──► Set temperature unit
    │       pFace->SetTemperatureUnit()
    │
    └──► Update display
            UpdateDisplay()
```

## Window Styles

### Main Window

```cpp
// Extended styles
WS_EX_LAYERED      // Per-pixel alpha transparency
WS_EX_TOOLWINDOW   // Hide from taskbar
WS_EX_TOPMOST      // Always on top (optional)

// Base styles
WS_POPUP           // No border/title bar
```

### Transparency Implementation

The window uses `UpdateLayeredWindow()` with:
- 32-bit ARGB bitmap for per-pixel alpha
- `ULW_ALPHA` flag for alpha blending
- `BLENDFUNCTION` with `AC_SRC_ALPHA`

## Registry Storage

Location: `HKEY_CURRENT_USER\Software\DarkClad\SWatch\Settings`

| Key | Type | Description |
|-----|------|-------------|
| AlwaysOnTop | DWORD | 0/1 |
| RememberPosition | DWORD | 0/1 |
| StartWithWindows | DWORD | 0/1 |
| Opacity | DWORD | 50-255 |
| PosX, PosY | DWORD | Window position |
| FaceName | String | Selected face |
| HasLocation | DWORD | 0/1 |
| Latitude | DWORD | lat * 1000000 |
| Longitude | DWORD | lon * 1000000 |
| UseFahrenheit | DWORD | 0/1 |

## Thread Safety

- Main UI runs on the main thread
- Weather fetching in face plugins runs on background threads
- Face plugins must handle thread synchronization internally
- Registry access is thread-safe (Windows handles this)

## Error Handling

- Plugin loading failures are logged, non-fatal
- Invalid plugins are skipped
- API version mismatches prevent loading
- Weather API failures show cached data or "N/A"
