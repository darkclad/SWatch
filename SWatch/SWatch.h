// SWatch.h - Application class header

#pragma once

#include "stdafx.h"
#include "Resource.h"

class CMainWnd;

class CSWatchApp : public CWinApp
{
public:
    CSWatchApp();
    virtual ~CSWatchApp();

    // Overrides
    virtual BOOL InitInstance() override;
    virtual int ExitInstance() override;

    // Settings access
    BOOL IsAlwaysOnTop() const {
        return m_bAlwaysOnTop;
    }
    void SetAlwaysOnTop(BOOL bOnTop);

    BOOL IsRememberPosition() const {
        return m_bRememberPosition;
    }
    void SetRememberPosition(BOOL bRemember) {
        m_bRememberPosition = bRemember;
    }

    BOOL IsStartWithWindows() const {
        return m_bStartWithWindows;
    }
    void SetStartWithWindows(BOOL bStart);

    int GetOpacity() const {
        return m_nOpacity;
    }
    void SetOpacity(int nOpacity);

    CPoint GetSavedPosition() const {
        return m_ptSavedPosition;
    }
    void SetSavedPosition(const CPoint& pt) {
        m_ptSavedPosition = pt;
    }

    // Face selection (by name for persistence)
    CString GetSavedFaceName() const {
        return m_strSavedFaceName;
    }
    void SetSavedFaceName(const CString& strName) {
        m_strSavedFaceName = strName;
    }

    // Location settings
    double GetLatitude() const {
        return m_fLatitude;
    }
    double GetLongitude() const {
        return m_fLongitude;
    }
    BOOL HasLocation() const {
        return m_bHasLocation;
    }
    void SetLocation(double fLatitude, double fLongitude);
    void ClearLocation();

    // Temperature unit
    BOOL UseFahrenheit() const {
        return m_bUseFahrenheit;
    }
    void SetUseFahrenheit(BOOL bFahrenheit) {
        m_bUseFahrenheit = bFahrenheit;
    }

    // Settings persistence
    void LoadSettings();
    void SaveSettings();

    // Get main window
    CMainWnd* GetMainWnd() const {
        return m_pMainWnd;
    }

protected:
    CMainWnd* m_pMainWnd;
    ULONG_PTR m_gdiplusToken;

    // Settings
    BOOL m_bAlwaysOnTop;
    BOOL m_bRememberPosition;
    BOOL m_bStartWithWindows;
    int m_nOpacity;             // 0-255
    CPoint m_ptSavedPosition;
    CString m_strSavedFaceName; // Face name for persistence

    // Location settings
    BOOL m_bHasLocation;
    double m_fLatitude;
    double m_fLongitude;
    BOOL m_bUseFahrenheit;

    // Registry helpers
    CString GetRegistryKey() const {
        return _T("Software\\SWatch");
    }
    void SetAutoStart(BOOL bEnable);

    DECLARE_MESSAGE_MAP()
};

// Global app pointer
extern CSWatchApp theApp;
