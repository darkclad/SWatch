// stdafx.h : include file for the AnalogClassic face plugin

#pragma once

#include "targetver.h"

#include <windows.h>
#include <objidl.h>   // Required for IStream used by GDI+

// ATL for CImage
#include <atlimage.h>

// GDI+
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

// Math
#define _USE_MATH_DEFINES
#include <math.h>

// Plugin interface
// Note: FACE_PLUGIN_EXPORTS is defined in project settings
#include "../../FaceSDK/FacePlugin.h"
