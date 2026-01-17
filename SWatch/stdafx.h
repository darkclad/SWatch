// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently,
// but are changed infrequently

#pragma once

#include "targetver.h"

#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers

// Windows Header Files
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>

// MFC Headers
#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions
#include <afxcmn.h>         // MFC support for Windows Common Controls
#include <afxdlgs.h>        // MFC standard dialogs

// ATL for CImage
#include <atlimage.h>

// C RunTime Header Files
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>

// STL
#include <vector>
#include <string>
#include <memory>

// Math
#define _USE_MATH_DEFINES
#include <math.h>

// GDI+
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

// Common Controls
#pragma comment(lib, "comctl32.lib")

// Our shared plugin interface
#include "../FaceSDK/FacePlugin.h"
