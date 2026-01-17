// LocationDlg.h - Location settings dialog
#pragma once

#include "stdafx.h"
#include "Resource.h"

class CLocationDlg : public CDialog
{
public:
    CLocationDlg(CWnd* pParent = nullptr);

    enum { IDD = IDD_LOCATION };

    // Result values
    double GetLatitude() const {
        return m_fLatitude;
    }
    double GetLongitude() const {
        return m_fLongitude;
    }
    BOOL HasLocation() const {
        return m_bHasLocation;
    }
    BOOL UseFahrenheit() const {
        return m_nTempUnit == 1;
    }

protected:
    virtual void DoDataExchange(CDataExchange* pDX) override;
    virtual BOOL OnInitDialog() override;
    virtual void OnOK() override;

    afx_msg void OnRadioZipCode();
    afx_msg void OnRadioCoords();
    afx_msg void OnBtnClear();

    DECLARE_MESSAGE_MAP()

private:
    void UpdateControlState();
    void UpdateLocationInfo();
    bool LookupZipCode(const CString& strZip, const CString& strCountry);

    // Controls
    int m_nLocationType;    // 0 = ZIP, 1 = Coords
    int m_nTempUnit;        // 0 = Celsius, 1 = Fahrenheit
    CString m_strZipCode;
    CString m_strCountry;
    CString m_strLatitude;
    CString m_strLongitude;

    // Result
    double m_fLatitude;
    double m_fLongitude;
    BOOL m_bHasLocation;
    CString m_strLocationName;  // Display name from lookup
};
