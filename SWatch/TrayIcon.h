// TrayIcon.h - System tray icon header

#pragma once

#include "stdafx.h"

class CTrayIcon
{
public:
    CTrayIcon();
    ~CTrayIcon();

    // Create the tray icon
    BOOL Create(HWND hWnd, UINT uCallbackMsg, UINT uIconID, LPCTSTR szTip);

    // Remove the tray icon
    void Remove();

    // Show a balloon notification
    void ShowBalloon(LPCTSTR szTitle, LPCTSTR szText, DWORD dwInfoFlags = NIIF_INFO);

    // Update the tooltip
    void SetTooltip(LPCTSTR szTip);

    // Update the icon
    void SetIcon(UINT uIconID);
    void SetIcon(HICON hIcon);

    // Check if created
    BOOL IsCreated() const {
        return m_bCreated;
    }

private:
    NOTIFYICONDATA m_nid;
    BOOL m_bCreated;
};
