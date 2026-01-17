// MainWnd.cpp - Main transparent layered window implementation

#include "stdafx.h"
#include "MainWnd.h"
#include "SWatch.h"
#include "SettingsDlg.h"
#include "Resource.h"
#include <dwmapi.h>

#pragma comment(lib, "dwmapi.lib")

LPCTSTR CMainWnd::s_szClassName = _T("SWatchMainWnd");

BEGIN_MESSAGE_MAP(CMainWnd, CWnd)
    ON_WM_PAINT()
    ON_WM_TIMER()
    ON_WM_LBUTTONDOWN()
    ON_WM_RBUTTONUP()
    ON_WM_CONTEXTMENU()
    ON_WM_CLOSE()
    ON_WM_DESTROY()
    ON_WM_NCCALCSIZE()
    ON_WM_NCHITTEST()
    ON_MESSAGE(WM_TRAYICON, &CMainWnd::OnTrayIcon)
    ON_COMMAND(ID_FILE_EXIT, &CMainWnd::OnFileExit)
    ON_COMMAND(ID_VIEW_ALWAYSONTOP, &CMainWnd::OnViewAlwaysOnTop)
    ON_UPDATE_COMMAND_UI(ID_VIEW_ALWAYSONTOP, &CMainWnd::OnUpdateViewAlwaysOnTop)
    ON_COMMAND(ID_VIEW_SETTINGS, &CMainWnd::OnViewSettings)
    ON_COMMAND(ID_TRAY_SHOW, &CMainWnd::OnTrayShow)
    ON_COMMAND(ID_TRAY_SETTINGS, &CMainWnd::OnTraySettings)
    ON_COMMAND(ID_TRAY_EXIT, &CMainWnd::OnTrayExit)
    ON_COMMAND_RANGE(ID_FACE_FIRST, ID_FACE_LAST, &CMainWnd::OnFaceSelect)
END_MESSAGE_MAP()

CMainWnd::CMainWnd()
    : m_pCurrentFace(nullptr)
    , m_nCurrentFaceIndex(-1)
    , m_hMemDC(nullptr)
    , m_hMemBitmap(nullptr)
    , m_hOldBitmap(nullptr)
    , m_nWidth(200)
    , m_nHeight(200)
    , m_pBitmapBits(nullptr)
    , m_bDragging(FALSE)
{
}

CMainWnd::~CMainWnd()
{
    DestroyMemoryDC();
}

void CMainWnd::RegisterWindowClass()
{
    WNDCLASS wc = { 0 };
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = ::DefWindowProc;
    wc.hInstance = AfxGetInstanceHandle();
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;  // No background brush for transparent window
    wc.lpszClassName = s_szClassName;
    wc.hIcon = LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_SWATCH));

    AfxRegisterClass(&wc);
}

BOOL CMainWnd::Create()
{
    // Register our window class
    RegisterWindowClass();

    // Scan for plugins first
    TCHAR szPath[MAX_PATH];
    GetModuleFileName(nullptr, szPath, MAX_PATH);
    CString strPath = szPath;
    int nPos = strPath.ReverseFind(_T('\\'));
    if (nPos > 0)
    {
        strPath = strPath.Left(nPos + 1) + _T("faces");
    }
    m_pluginMgr.ScanPluginFolder(strPath);

    // Determine initial size
    int nWidth = 200;
    int nHeight = 200;

    // Find saved face by name, fallback to first available
    int nSavedFace = FindFaceByName(theApp.GetSavedFaceName());
    if (nSavedFace >= 0)
    {
        const PluginEntry& entry = m_pluginMgr.GetPlugin(nSavedFace);
        nWidth = entry.info.nDefaultWidth;
        nHeight = entry.info.nDefaultHeight;
    }
    else if (m_pluginMgr.GetPluginCount() > 0)
    {
        // Fallback to first available face
        nSavedFace = 0;
        const PluginEntry& entry = m_pluginMgr.GetPlugin(0);
        nWidth = entry.info.nDefaultWidth;
        nHeight = entry.info.nDefaultHeight;
    }

    // Create extended styles for layered, topmost, tool window (no taskbar)
    DWORD dwExStyle = WS_EX_LAYERED | WS_EX_TOOLWINDOW;
    if (theApp.IsAlwaysOnTop())
    {
        dwExStyle |= WS_EX_TOPMOST;
    }

    // Create the window
    CRect rcWnd(theApp.GetSavedPosition(), CSize(nWidth, nHeight));

    if (!CreateEx(dwExStyle, s_szClassName, _T("SWatch"),
        WS_POPUP, rcWnd, nullptr, 0))
    {
        return FALSE;
    }

    // Disable DWM window frame/shadow
    DWMNCRENDERINGPOLICY policy = DWMNCRP_DISABLED;
    DwmSetWindowAttribute(m_hWnd, DWMWA_NCRENDERING_POLICY, &policy, sizeof(policy));

    // Also extend frame into client area to remove any remaining frame
    MARGINS margins = { -1, -1, -1, -1 };
    DwmExtendFrameIntoClientArea(m_hWnd, &margins);

    // Store dimensions
    m_nWidth = nWidth;
    m_nHeight = nHeight;

    // Create memory DC
    CreateMemoryDC(m_nWidth, m_nHeight);

    // Create tray icon
    m_trayIcon.Create(m_hWnd, WM_TRAYICON, IDI_SWATCH, _T("SWatch"));

    // Load the saved face (nSavedFace already resolved above)
    if (nSavedFace >= 0)
    {
        SetFace(nSavedFace);
    }

    // Start the timer (1 second interval)
    SetTimer(IDT_CLOCK, 1000, nullptr);

    // Initial draw
    UpdateDisplay();

    return TRUE;
}

void CMainWnd::CreateMemoryDC(int nWidth, int nHeight)
{
    DestroyMemoryDC();

    HDC hScreenDC = ::GetDC(nullptr);
    m_hMemDC = CreateCompatibleDC(hScreenDC);

    // Create a 32-bit DIB section for alpha support
    BITMAPINFO bmi = { 0 };
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = nWidth;
    bmi.bmiHeader.biHeight = -nHeight;  // Top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    m_hMemBitmap = CreateDIBSection(hScreenDC, &bmi, DIB_RGB_COLORS, &m_pBitmapBits, nullptr, 0);
    m_hOldBitmap = (HBITMAP)SelectObject(m_hMemDC, m_hMemBitmap);

    ::ReleaseDC(nullptr, hScreenDC);
}

void CMainWnd::DestroyMemoryDC()
{
    if (m_hMemDC)
    {
        if (m_hOldBitmap)
        {
            SelectObject(m_hMemDC, m_hOldBitmap);
            m_hOldBitmap = nullptr;
        }
        DeleteDC(m_hMemDC);
        m_hMemDC = nullptr;
    }

    if (m_hMemBitmap)
    {
        DeleteObject(m_hMemBitmap);
        m_hMemBitmap = nullptr;
    }

    m_pBitmapBits = nullptr;
}

void CMainWnd::UpdateDisplay()
{
    if (!m_hMemDC || !m_hWnd)
        return;

    // Clear the memory DC with transparent pixels
    memset(m_pBitmapBits, 0, m_nWidth * m_nHeight * 4);

    // Draw the face if we have one
    if (m_pCurrentFace)
    {
        m_pCurrentFace->Draw(m_hMemDC, m_nWidth, m_nHeight);
    }
    else
    {
        // Draw a default placeholder (gray circle)
        Gdiplus::Graphics g(m_hMemDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

        Gdiplus::SolidBrush brush(Gdiplus::Color(180, 100, 100, 100));
        g.FillEllipse(&brush, 0, 0, m_nWidth - 1, m_nHeight - 1);

        Gdiplus::Pen pen(Gdiplus::Color(200, 150, 150, 150), 2.0f);
        g.DrawEllipse(&pen, 1, 1, m_nWidth - 3, m_nHeight - 3);

        // Draw "No Face" text
        Gdiplus::FontFamily fontFamily(L"Arial");
        Gdiplus::Font font(&fontFamily, 14, Gdiplus::FontStyleBold);
        Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 200, 200, 200));
        Gdiplus::StringFormat format;
        format.SetAlignment(Gdiplus::StringAlignmentCenter);
        format.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        Gdiplus::RectF rect(0, 0, (float)m_nWidth, (float)m_nHeight);
        g.DrawString(L"No Face", -1, &font, rect, &format, &textBrush);
    }

    // Get window position
    CRect rcWnd;
    GetWindowRect(&rcWnd);

    // Update the layered window
    POINT ptSrc = { 0, 0 };
    POINT ptDst = { rcWnd.left, rcWnd.top };
    SIZE size = { m_nWidth, m_nHeight };

    BLENDFUNCTION blend = { 0 };
    blend.BlendOp = AC_SRC_OVER;
    blend.BlendFlags = 0;
    blend.SourceConstantAlpha = (BYTE)theApp.GetOpacity();
    blend.AlphaFormat = AC_SRC_ALPHA;

    HDC hScreenDC = ::GetDC(nullptr);
    ::UpdateLayeredWindow(m_hWnd, hScreenDC, &ptDst, &size, m_hMemDC, &ptSrc, 0, &blend, ULW_ALPHA);
    ::ReleaseDC(nullptr, hScreenDC);

    // Update window region for hit testing
    if (m_pCurrentFace)
    {
        HRGN hRgn = m_pCurrentFace->GetRegion(m_nWidth, m_nHeight);
        if (hRgn)
        {
            SetWindowRgn(hRgn, FALSE);
            // Note: SetWindowRgn takes ownership of the region
        }
        else
        {
            SetWindowRgn(nullptr, FALSE);
        }
    }
}

void CMainWnd::SetFace(int nIndex)
{
    // Unload current face
    if (m_pCurrentFace && m_nCurrentFaceIndex >= 0)
    {
        m_pCurrentFace->Shutdown();
        m_pluginMgr.UnloadFace(m_pCurrentFace, m_nCurrentFaceIndex);
        m_pCurrentFace = nullptr;
    }

    m_nCurrentFaceIndex = -1;

    // Load new face
    if (nIndex >= 0 && nIndex < m_pluginMgr.GetPluginCount())
    {
        m_pCurrentFace = m_pluginMgr.LoadFace(nIndex);
        if (m_pCurrentFace)
        {
            m_nCurrentFaceIndex = nIndex;

            // Initialize the face
            m_pCurrentFace->Initialize(m_hWnd);

            // Pass location to face if available
            if (theApp.HasLocation())
            {
                m_pCurrentFace->SetLocation(theApp.GetLatitude(), theApp.GetLongitude());
            }

            // Pass temperature unit preference
            m_pCurrentFace->SetTemperatureUnit(theApp.UseFahrenheit());

            // Get face info for dimensions
            FaceInfo info;
            m_pCurrentFace->GetFaceInfo(&info);

            // Resize if needed
            if (info.nDefaultWidth != m_nWidth || info.nDefaultHeight != m_nHeight)
            {
                m_nWidth = info.nDefaultWidth;
                m_nHeight = info.nDefaultHeight;
                CreateMemoryDC(m_nWidth, m_nHeight);
                SetWindowPos(nullptr, 0, 0, m_nWidth, m_nHeight, SWP_NOMOVE | SWP_NOZORDER);
            }

            // Save the selection by name (for persistence across sessions)
            const PluginEntry& entry = m_pluginMgr.GetPlugin(nIndex);
            theApp.SetSavedFaceName(entry.info.szName);
        }
    }

    // Redraw
    UpdateDisplay();
}

int CMainWnd::FindFaceByName(const CString& strName)
{
    if (strName.IsEmpty())
        return -1;

    int nCount = m_pluginMgr.GetPluginCount();
    for (int i = 0; i < nCount; i++)
    {
        const PluginEntry& entry = m_pluginMgr.GetPlugin(i);
        if (strName.Compare(entry.info.szName) == 0)
        {
            return i;
        }
    }
    return -1;  // Not found
}

void CMainWnd::OnPaint()
{
    CPaintDC dc(this);
    // Painting is handled by UpdateLayeredWindow
}

void CMainWnd::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == IDT_CLOCK)
    {
        UpdateDisplay();
    }
    CWnd::OnTimer(nIDEvent);
}

void CMainWnd::OnLButtonDown(UINT nFlags, CPoint point)
{
    // Start dragging
    m_bDragging = TRUE;
    m_ptDragStart = point;
    SetCapture();

    // Handle drag
    MSG msg;
    while (GetCapture() == this)
    {
        if (!::GetMessage(&msg, nullptr, 0, 0))
        {
            AfxPostQuitMessage((int)msg.wParam);
            break;
        }

        if (msg.message == WM_LBUTTONUP)
        {
            ReleaseCapture();
            m_bDragging = FALSE;

            // Save position after drag ends
            if (theApp.IsRememberPosition())
            {
                CRect rcWnd;
                GetWindowRect(&rcWnd);
                theApp.SetSavedPosition(rcWnd.TopLeft());
            }
            break;
        }
        else if (msg.message == WM_MOUSEMOVE && m_bDragging)
        {
            CPoint ptCurrent;
            GetCursorPos(&ptCurrent);

            CRect rcWnd;
            GetWindowRect(&rcWnd);

            int nNewX = ptCurrent.x - m_ptDragStart.x;
            int nNewY = ptCurrent.y - m_ptDragStart.y;

            SetWindowPos(nullptr, nNewX, nNewY, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
            UpdateDisplay();
        }
        else
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
        }
    }

    CWnd::OnLButtonDown(nFlags, point);
}

void CMainWnd::OnRButtonUp(UINT nFlags, CPoint point)
{
    ClientToScreen(&point);
    OnContextMenu(this, point);
    CWnd::OnRButtonUp(nFlags, point);
}

void CMainWnd::OnContextMenu(CWnd* /*pWnd*/, CPoint point)
{
    // Build face submenu using raw HMENU (not CMenu) to avoid double-destroy issues
    HMENU hFaceMenu = ::CreatePopupMenu();

    int nCount = m_pluginMgr.GetPluginCount();
    if (nCount == 0)
    {
        ::AppendMenu(hFaceMenu, MF_STRING | MF_GRAYED, 0, _T("(No faces found)"));
    }
    else
    {
        for (int i = 0; i < nCount; i++)
        {
            const PluginEntry& entry = m_pluginMgr.GetPlugin(i);
            UINT nFlags = MF_STRING;
            if (i == m_nCurrentFaceIndex)
            {
                nFlags |= MF_CHECKED;
            }
            ::AppendMenu(hFaceMenu, nFlags, ID_FACE_FIRST + i, entry.info.szName);
        }
    }

    // Create popup menu
    HMENU hPopupMenu = ::CreatePopupMenu();
    ::AppendMenu(hPopupMenu, MF_POPUP, (UINT_PTR)hFaceMenu, _T("&Face"));
    ::AppendMenu(hPopupMenu, MF_SEPARATOR, 0, nullptr);
    ::AppendMenu(hPopupMenu, MF_STRING | (theApp.IsAlwaysOnTop() ? MF_CHECKED : 0),
        ID_VIEW_ALWAYSONTOP, _T("&Always On Top"));
    ::AppendMenu(hPopupMenu, MF_SEPARATOR, 0, nullptr);
    ::AppendMenu(hPopupMenu, MF_STRING, ID_VIEW_SETTINGS, _T("&Settings..."));
    ::AppendMenu(hPopupMenu, MF_SEPARATOR, 0, nullptr);
    ::AppendMenu(hPopupMenu, MF_STRING, ID_FILE_EXIT, _T("E&xit"));

    // SetForegroundWindow is required for the menu to close properly
    SetForegroundWindow();

    // Show menu and get selected command directly (TPM_RETURNCMD)
    // TPM_NONOTIFY prevents WM_COMMAND from being sent - we handle it ourselves
    UINT nCmd = ::TrackPopupMenu(hPopupMenu,
        TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
        point.x, point.y, 0, m_hWnd, nullptr);

    // Destroy popup menu (this also destroys the attached face submenu)
    ::DestroyMenu(hPopupMenu);

    // Post a null message to ensure menu closes properly on some Windows versions
    PostMessage(WM_NULL, 0, 0);

    // Handle the selected command (menu is now destroyed)
    if (nCmd != 0)
    {
        if (nCmd >= ID_FACE_FIRST && nCmd <= ID_FACE_LAST)
        {
            OnFaceSelect(nCmd);
        }
        else if (nCmd == ID_VIEW_ALWAYSONTOP)
        {
            OnViewAlwaysOnTop();
        }
        else if (nCmd == ID_VIEW_SETTINGS)
        {
            OnViewSettings();
        }
        else if (nCmd == ID_FILE_EXIT)
        {
            OnFileExit();
        }
    }
}

void CMainWnd::OnClose()
{
    // Hide to tray instead of closing
    ShowWindow(SW_HIDE);
}

void CMainWnd::OnDestroy()
{
    // Stop timer
    KillTimer(IDT_CLOCK);

    // Remove tray icon
    m_trayIcon.Remove();

    // Unload face
    if (m_pCurrentFace && m_nCurrentFaceIndex >= 0)
    {
        m_pCurrentFace->Shutdown();
        m_pluginMgr.UnloadFace(m_pCurrentFace, m_nCurrentFaceIndex);
        m_pCurrentFace = nullptr;
    }

    CWnd::OnDestroy();
    PostQuitMessage(0);
}

LRESULT CMainWnd::OnTrayIcon(WPARAM wParam, LPARAM lParam)
{
    if (lParam == WM_LBUTTONDBLCLK)
    {
        // Show the window
        ShowWindow(SW_SHOW);
        SetForegroundWindow();
    }
    else if (lParam == WM_RBUTTONUP)
    {
        // Show tray menu
        CPoint pt;
        GetCursorPos(&pt);

        CMenu menu;
        menu.LoadMenu(IDR_TRAYMENU);
        CMenu* pPopup = menu.GetSubMenu(0);
        if (pPopup)
        {
            // Need to set foreground window for menu to work properly
            SetForegroundWindow();
            pPopup->TrackPopupMenu(TPM_RIGHTALIGN | TPM_BOTTOMALIGN | TPM_RIGHTBUTTON,
                pt.x, pt.y, this);
            PostMessage(WM_NULL, 0, 0);  // Fix for menu disappearing issue
        }
    }
    return 0;
}

void CMainWnd::OnFileExit()
{
    DestroyWindow();
}

void CMainWnd::OnViewAlwaysOnTop()
{
    theApp.SetAlwaysOnTop(!theApp.IsAlwaysOnTop());
}

void CMainWnd::OnUpdateViewAlwaysOnTop(CCmdUI* pCmdUI)
{
    pCmdUI->SetCheck(theApp.IsAlwaysOnTop());
}

void CMainWnd::OnViewSettings()
{
    CSettingsDlg dlg(this);
    if (dlg.DoModal() == IDOK)
    {
        // Handle location settings
        if (dlg.HasLocation())
        {
            theApp.SetLocation(dlg.GetLatitude(), dlg.GetLongitude());
        }
        else
        {
            theApp.ClearLocation();
        }

        // Save temperature unit preference
        theApp.SetUseFahrenheit(dlg.UseFahrenheit());

        // Notify face about temperature unit change
        if (m_pCurrentFace)
        {
            m_pCurrentFace->SetTemperatureUnit(dlg.UseFahrenheit());
        }

        UpdateDisplay();
    }
}

void CMainWnd::OnFaceSelect(UINT nID)
{
    int nIndex = nID - ID_FACE_FIRST;
    if (nIndex >= 0 && nIndex < m_pluginMgr.GetPluginCount())
    {
        SetFace(nIndex);
        // Save settings immediately so face persists
        theApp.SaveSettings();
    }
}

void CMainWnd::OnTrayShow()
{
    ShowWindow(SW_SHOW);
    SetForegroundWindow();
}

void CMainWnd::OnTraySettings()
{
    OnViewSettings();
}

void CMainWnd::OnTrayExit()
{
    DestroyWindow();
}

void CMainWnd::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp)
{
    // Don't call base class - by not modifying the rects and not calling base,
    // we tell Windows that the entire window rect is client area (no title bar)
    UNREFERENCED_PARAMETER(bCalcValidRects);
    UNREFERENCED_PARAMETER(lpncsp);
}

LRESULT CMainWnd::OnNcHitTest(CPoint point)
{
    UNREFERENCED_PARAMETER(point);
    // Always return HTCLIENT to indicate the entire window is client area
    return HTCLIENT;
}
