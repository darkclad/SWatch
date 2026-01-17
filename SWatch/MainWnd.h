// MainWnd.h - Main transparent layered window header

#pragma once

#include "stdafx.h"
#include "PluginManager.h"
#include "TrayIcon.h"

class CMainWnd : public CWnd
{
public:
    CMainWnd();
    virtual ~CMainWnd();

    // Create the window
    BOOL Create();

    // Get the current face
    IWatchFace* GetCurrentFace() const {
        return m_pCurrentFace;
    }

    // Set the current face by index
    void SetFace(int nIndex);

    // Find face by name, returns -1 if not found
    int FindFaceByName(const CString& strName);

    // Get the plugin manager
    CPluginManager& GetPluginManager() {
        return m_pluginMgr;
    }

protected:
    // Window creation
    void RegisterWindowClass();
    void CreateLayeredWindow();

    // Rendering
    void UpdateDisplay();
    void CreateMemoryDC(int nWidth, int nHeight);
    void DestroyMemoryDC();

    // Message handlers
    afx_msg void OnPaint();
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
    afx_msg void OnClose();
    afx_msg void OnDestroy();
    afx_msg LRESULT OnTrayIcon(WPARAM wParam, LPARAM lParam);
    afx_msg void OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp);
    afx_msg LRESULT OnNcHitTest(CPoint point);

    // Menu command handlers
    afx_msg void OnFileExit();
    afx_msg void OnViewAlwaysOnTop();
    afx_msg void OnUpdateViewAlwaysOnTop(CCmdUI* pCmdUI);
    afx_msg void OnViewSettings();
    afx_msg void OnFaceSelect(UINT nID);
    afx_msg void OnTrayShow();
    afx_msg void OnTraySettings();
    afx_msg void OnTrayExit();

    DECLARE_MESSAGE_MAP()

private:
    // Plugin management
    CPluginManager m_pluginMgr;
    IWatchFace* m_pCurrentFace;
    int m_nCurrentFaceIndex;

    // System tray
    CTrayIcon m_trayIcon;

    // Memory DC for double buffering
    HDC m_hMemDC;
    HBITMAP m_hMemBitmap;
    HBITMAP m_hOldBitmap;
    int m_nWidth;
    int m_nHeight;
    void* m_pBitmapBits;

    // Dragging support
    BOOL m_bDragging;
    CPoint m_ptDragStart;

    // Window class name
    static LPCTSTR s_szClassName;
};
