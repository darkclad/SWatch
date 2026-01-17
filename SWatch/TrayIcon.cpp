// TrayIcon.cpp - System tray icon implementation

#include "stdafx.h"
#include "TrayIcon.h"

CTrayIcon::CTrayIcon()
    : m_bCreated(FALSE)
{
    ZeroMemory(&m_nid, sizeof(m_nid));
}

CTrayIcon::~CTrayIcon()
{
    Remove();
}

BOOL CTrayIcon::Create(HWND hWnd, UINT uCallbackMsg, UINT uIconID, LPCTSTR szTip)
{
    if (m_bCreated)
        return TRUE;

    ZeroMemory(&m_nid, sizeof(m_nid));
    m_nid.cbSize = sizeof(NOTIFYICONDATA);
    m_nid.hWnd = hWnd;
    m_nid.uID = 1;
    m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_nid.uCallbackMessage = uCallbackMsg;
    m_nid.hIcon = LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(uIconID));
    _tcscpy_s(m_nid.szTip, szTip);

    m_bCreated = Shell_NotifyIcon(NIM_ADD, &m_nid);

    // Use version 4 features if available (for balloon tips)
    if (m_bCreated)
    {
        m_nid.uVersion = NOTIFYICON_VERSION_4;
        Shell_NotifyIcon(NIM_SETVERSION, &m_nid);
    }

    return m_bCreated;
}

void CTrayIcon::Remove()
{
    if (m_bCreated)
    {
        Shell_NotifyIcon(NIM_DELETE, &m_nid);
        m_bCreated = FALSE;
    }
}

void CTrayIcon::ShowBalloon(LPCTSTR szTitle, LPCTSTR szText, DWORD dwInfoFlags)
{
    if (!m_bCreated)
        return;

    m_nid.uFlags = NIF_INFO;
    _tcscpy_s(m_nid.szInfoTitle, szTitle);
    _tcscpy_s(m_nid.szInfo, szText);
    m_nid.dwInfoFlags = dwInfoFlags;
    m_nid.uTimeout = 3000;

    Shell_NotifyIcon(NIM_MODIFY, &m_nid);
}

void CTrayIcon::SetTooltip(LPCTSTR szTip)
{
    if (!m_bCreated)
        return;

    m_nid.uFlags = NIF_TIP;
    _tcscpy_s(m_nid.szTip, szTip);

    Shell_NotifyIcon(NIM_MODIFY, &m_nid);
}

void CTrayIcon::SetIcon(UINT uIconID)
{
    if (!m_bCreated)
        return;

    HICON hIcon = LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(uIconID));
    SetIcon(hIcon);
}

void CTrayIcon::SetIcon(HICON hIcon)
{
    if (!m_bCreated)
        return;

    m_nid.uFlags = NIF_ICON;
    m_nid.hIcon = hIcon;

    Shell_NotifyIcon(NIM_MODIFY, &m_nid);
}
