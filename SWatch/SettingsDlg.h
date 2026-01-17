// SettingsDlg.h - Settings dialog header

#pragma once

#include "stdafx.h"
#include "Resource.h"

class CSettingsDlg : public CDialog
{
public:
    CSettingsDlg(CWnd* pParent = nullptr);
    virtual ~CSettingsDlg();

    // Dialog Data
    enum { IDD = IDD_SETTINGS };

    // Location accessors
    BOOL HasLocation() const { return m_bHasLocation; }
    double GetLatitude() const { return m_fLatitude; }
    double GetLongitude() const { return m_fLongitude; }
    BOOL UseFahrenheit() const { return m_nTempUnit == 1; }

protected:
    virtual void DoDataExchange(CDataExchange* pDX) override;
    virtual BOOL OnInitDialog() override;
    virtual void OnOK() override;

    // Message handlers
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg void OnRadioZipCode();
    afx_msg void OnRadioCoords();
    afx_msg void OnBtnClear();

    DECLARE_MESSAGE_MAP()

private:
    void UpdateOpacityLabel();
    void UpdateLocationControlState();
    void UpdateLocationInfo();
    bool LookupZipCode(const CString& strZip, const CString& strCountry);

    // Display controls
    CButton m_checkOnTop;
    CButton m_checkStartup;
    CButton m_checkRememberPos;
    CSliderCtrl m_sliderOpacity;
    CStatic m_staticOpacity;

    // Display values
    BOOL m_bAlwaysOnTop;
    BOOL m_bStartWithWindows;
    BOOL m_bRememberPosition;
    int m_nOpacity;

    // Location values
    int m_nLocationType;        // 0 = ZIP, 1 = Coords
    int m_nTempUnit;            // 0 = Celsius, 1 = Fahrenheit
    CString m_strZipCode;
    CString m_strCountry;
    CString m_strLatitude;
    CString m_strLongitude;
    CString m_strLocationName;
    double m_fLatitude;
    double m_fLongitude;
    BOOL m_bHasLocation;
};
