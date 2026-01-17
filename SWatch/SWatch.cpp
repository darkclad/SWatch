// SWatch.cpp - Application class implementation

#include "stdafx.h"
#include "SWatch.h"
#include "MainWnd.h"

// The one and only application object
CSWatchApp theApp;

BEGIN_MESSAGE_MAP(CSWatchApp, CWinApp)
END_MESSAGE_MAP()

CSWatchApp::CSWatchApp()
    : m_pMainWnd(nullptr)
    , m_gdiplusToken(0)
    , m_bAlwaysOnTop(TRUE)
    , m_bRememberPosition(TRUE)
    , m_bStartWithWindows(FALSE)
    , m_nOpacity(255)
    , m_ptSavedPosition(100, 100)
    , m_bHasLocation(FALSE)
    , m_fLatitude(0.0)
    , m_fLongitude(0.0)
    , m_bUseFahrenheit(FALSE)
{
}

CSWatchApp::~CSWatchApp()
{
}

BOOL CSWatchApp::InitInstance()
{
    // Initialize common controls
    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icc);

    CWinApp::InitInstance();

    // Set registry key for storing settings
    // Settings will be stored in HKEY_CURRENT_USER\Software\DarkClad\SWatch\Settings
    SetRegistryKey(_T("DarkClad"));

    // Initialize GDI+
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::GdiplusStartup(&m_gdiplusToken, &gdiplusStartupInput, nullptr);

    // Load settings
    LoadSettings();

    // Create main window
    m_pMainWnd = new CMainWnd();
    if (!m_pMainWnd->Create())
    {
        delete m_pMainWnd;
        m_pMainWnd = nullptr;
        return FALSE;
    }

    // Position the window
    if (m_bRememberPosition)
    {
        m_pMainWnd->SetWindowPos(nullptr, m_ptSavedPosition.x, m_ptSavedPosition.y,
            0, 0, SWP_NOSIZE | SWP_NOZORDER);
    }

    // Set the MFC main window pointer
    CWinApp::m_pMainWnd = m_pMainWnd;

    // Show the window
    m_pMainWnd->ShowWindow(SW_SHOW);
    m_pMainWnd->UpdateWindow();

    return TRUE;
}

int CSWatchApp::ExitInstance()
{
    // Save settings
    SaveSettings();

    // Shutdown GDI+
    if (m_gdiplusToken)
    {
        Gdiplus::GdiplusShutdown(m_gdiplusToken);
        m_gdiplusToken = 0;
    }

    return CWinApp::ExitInstance();
}

void CSWatchApp::LoadSettings()
{
    m_bAlwaysOnTop = AfxGetApp()->GetProfileInt(_T("Settings"), _T("AlwaysOnTop"), TRUE);
    m_bRememberPosition = AfxGetApp()->GetProfileInt(_T("Settings"), _T("RememberPosition"), TRUE);
    m_bStartWithWindows = AfxGetApp()->GetProfileInt(_T("Settings"), _T("StartWithWindows"), FALSE);
    m_nOpacity = AfxGetApp()->GetProfileInt(_T("Settings"), _T("Opacity"), 255);
    m_ptSavedPosition.x = AfxGetApp()->GetProfileInt(_T("Settings"), _T("PosX"), 100);
    m_ptSavedPosition.y = AfxGetApp()->GetProfileInt(_T("Settings"), _T("PosY"), 100);
    m_strSavedFaceName = AfxGetApp()->GetProfileString(_T("Settings"), _T("FaceName"), _T(""));

    // Clamp opacity (50-255 range to prevent fully invisible window)
    if (m_nOpacity < 50) m_nOpacity = 50;
    if (m_nOpacity > 255) m_nOpacity = 255;

    // Load location settings
    m_bHasLocation = AfxGetApp()->GetProfileInt(_T("Settings"), _T("HasLocation"), FALSE);
    if (m_bHasLocation)
    {
        // Store as integers (multiplied by 1000000 for precision)
        int nLat = AfxGetApp()->GetProfileInt(_T("Settings"), _T("Latitude"), 0);
        int nLon = AfxGetApp()->GetProfileInt(_T("Settings"), _T("Longitude"), 0);
        m_fLatitude = nLat / 1000000.0;
        m_fLongitude = nLon / 1000000.0;
    }

    // Load temperature unit preference
    m_bUseFahrenheit = AfxGetApp()->GetProfileInt(_T("Settings"), _T("UseFahrenheit"), FALSE);
}

void CSWatchApp::SaveSettings()
{
    AfxGetApp()->WriteProfileInt(_T("Settings"), _T("AlwaysOnTop"), m_bAlwaysOnTop);
    AfxGetApp()->WriteProfileInt(_T("Settings"), _T("RememberPosition"), m_bRememberPosition);
    AfxGetApp()->WriteProfileInt(_T("Settings"), _T("StartWithWindows"), m_bStartWithWindows);
    AfxGetApp()->WriteProfileInt(_T("Settings"), _T("Opacity"), m_nOpacity);

    // Save position (m_ptSavedPosition is updated after each drag)
    AfxGetApp()->WriteProfileInt(_T("Settings"), _T("PosX"), m_ptSavedPosition.x);
    AfxGetApp()->WriteProfileInt(_T("Settings"), _T("PosY"), m_ptSavedPosition.y);

    AfxGetApp()->WriteProfileString(_T("Settings"), _T("FaceName"), m_strSavedFaceName);

    // Save location settings
    AfxGetApp()->WriteProfileInt(_T("Settings"), _T("HasLocation"), m_bHasLocation);
    if (m_bHasLocation)
    {
        // Store as integers (multiplied by 1000000 for precision)
        AfxGetApp()->WriteProfileInt(_T("Settings"), _T("Latitude"), (int)(m_fLatitude * 1000000.0));
        AfxGetApp()->WriteProfileInt(_T("Settings"), _T("Longitude"), (int)(m_fLongitude * 1000000.0));
    }

    // Save temperature unit preference
    AfxGetApp()->WriteProfileInt(_T("Settings"), _T("UseFahrenheit"), m_bUseFahrenheit);
}

void CSWatchApp::SetAlwaysOnTop(BOOL bOnTop)
{
    m_bAlwaysOnTop = bOnTop;
    if (m_pMainWnd && ::IsWindow(m_pMainWnd->GetSafeHwnd()))
    {
        m_pMainWnd->SetWindowPos(bOnTop ? &CWnd::wndTopMost : &CWnd::wndNoTopMost,
            0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    }
}

void CSWatchApp::SetOpacity(int nOpacity)
{
    m_nOpacity = nOpacity;
    if (m_nOpacity < 50) m_nOpacity = 50;
    if (m_nOpacity > 255) m_nOpacity = 255;

    // Notify main window to redraw
    if (m_pMainWnd && ::IsWindow(m_pMainWnd->GetSafeHwnd()))
    {
        m_pMainWnd->Invalidate();
    }
}

void CSWatchApp::SetStartWithWindows(BOOL bStart)
{
    m_bStartWithWindows = bStart;
    SetAutoStart(bStart);
}

void CSWatchApp::SetAutoStart(BOOL bEnable)
{
    HKEY hKey;
    LPCTSTR szRunKey = _T("Software\\Microsoft\\Windows\\CurrentVersion\\Run");

    if (RegOpenKeyEx(HKEY_CURRENT_USER, szRunKey, 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS)
    {
        if (bEnable)
        {
            TCHAR szPath[MAX_PATH];
            GetModuleFileName(nullptr, szPath, MAX_PATH);
            RegSetValueEx(hKey, _T("SWatch"), 0, REG_SZ,
                (LPBYTE)szPath, (DWORD)(_tcslen(szPath) + 1) * sizeof(TCHAR));
        }
        else
        {
            RegDeleteValue(hKey, _T("SWatch"));
        }
        RegCloseKey(hKey);
    }
}

void CSWatchApp::SetLocation(double fLatitude, double fLongitude)
{
    m_fLatitude = fLatitude;
    m_fLongitude = fLongitude;
    m_bHasLocation = TRUE;

    // Notify current face about location change
    if (m_pMainWnd && m_pMainWnd->GetCurrentFace())
    {
        m_pMainWnd->GetCurrentFace()->SetLocation(fLatitude, fLongitude);
    }
}

void CSWatchApp::ClearLocation()
{
    m_fLatitude = 0.0;
    m_fLongitude = 0.0;
    m_bHasLocation = FALSE;
}
