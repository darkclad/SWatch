// SettingsDlg.cpp - Settings dialog implementation

#include "stdafx.h"
#include "SettingsDlg.h"
#include "SWatch.h"
#include "../FaceSDK/HttpHelper.h"

BEGIN_MESSAGE_MAP(CSettingsDlg, CDialog)
    ON_WM_HSCROLL()
    ON_BN_CLICKED(IDC_RADIO_ZIPCODE, &CSettingsDlg::OnRadioZipCode)
    ON_BN_CLICKED(IDC_RADIO_COORDS, &CSettingsDlg::OnRadioCoords)
    ON_BN_CLICKED(IDC_BTN_LOOKUP, &CSettingsDlg::OnBtnClear)
END_MESSAGE_MAP()

CSettingsDlg::CSettingsDlg(CWnd* pParent)
    : CDialog(IDD_SETTINGS, pParent)
    , m_bAlwaysOnTop(TRUE)
    , m_bStartWithWindows(FALSE)
    , m_bRememberPosition(TRUE)
    , m_nOpacity(255)
    , m_nLocationType(0)
    , m_nTempUnit(0)
    , m_strCountry(_T("US"))
    , m_fLatitude(0.0)
    , m_fLongitude(0.0)
    , m_bHasLocation(FALSE)
{
}

CSettingsDlg::~CSettingsDlg()
{
}

void CSettingsDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_CHECK_ONTOP, m_checkOnTop);
    DDX_Control(pDX, IDC_CHECK_STARTUP, m_checkStartup);
    DDX_Control(pDX, IDC_CHECK_REMEMBER_POS, m_checkRememberPos);
    DDX_Control(pDX, IDC_SLIDER_OPACITY, m_sliderOpacity);
    DDX_Control(pDX, IDC_STATIC_OPACITY, m_staticOpacity);
    DDX_Radio(pDX, IDC_RADIO_ZIPCODE, m_nLocationType);
    DDX_Radio(pDX, IDC_RADIO_CELSIUS, m_nTempUnit);
    DDX_Text(pDX, IDC_EDIT_ZIPCODE, m_strZipCode);
    DDX_Text(pDX, IDC_EDIT_LATITUDE, m_strLatitude);
    DDX_Text(pDX, IDC_EDIT_LONGITUDE, m_strLongitude);
}

BOOL CSettingsDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // Load current display settings
    m_bAlwaysOnTop = theApp.IsAlwaysOnTop();
    m_bStartWithWindows = theApp.IsStartWithWindows();
    m_bRememberPosition = theApp.IsRememberPosition();
    m_nOpacity = theApp.GetOpacity();

    // Set control values
    m_checkOnTop.SetCheck(m_bAlwaysOnTop ? BST_CHECKED : BST_UNCHECKED);
    m_checkStartup.SetCheck(m_bStartWithWindows ? BST_CHECKED : BST_UNCHECKED);
    m_checkRememberPos.SetCheck(m_bRememberPosition ? BST_CHECKED : BST_UNCHECKED);

    // Setup opacity slider (50-255 internal range, displayed as 0%-100%)
    m_sliderOpacity.SetRange(50, 255);
    m_sliderOpacity.SetPos(m_nOpacity);
    UpdateOpacityLabel();

    // Initialize country combo box
    CComboBox* pCombo = (CComboBox*)GetDlgItem(IDC_COMBO_COUNTRY);
    if (pCombo)
    {
        pCombo->AddString(_T("US - United States"));
        pCombo->AddString(_T("CA - Canada"));
        pCombo->AddString(_T("GB - United Kingdom"));
        pCombo->AddString(_T("DE - Germany"));
        pCombo->AddString(_T("FR - France"));
        pCombo->AddString(_T("AU - Australia"));
        pCombo->AddString(_T("JP - Japan"));
        pCombo->AddString(_T("BR - Brazil"));
        pCombo->AddString(_T("IN - India"));
        pCombo->AddString(_T("CN - China"));
        pCombo->SetCurSel(0);
    }

    // Load current location if set
    if (theApp.HasLocation())
    {
        m_fLatitude = theApp.GetLatitude();
        m_fLongitude = theApp.GetLongitude();
        m_bHasLocation = TRUE;

        // Set coordinates mode
        m_nLocationType = 1;
        m_strLatitude.Format(_T("%.6f"), m_fLatitude);
        m_strLongitude.Format(_T("%.6f"), m_fLongitude);
    }

    // Load temperature unit preference
    m_nTempUnit = theApp.UseFahrenheit() ? 1 : 0;
    UpdateData(FALSE);

    UpdateLocationControlState();
    UpdateLocationInfo();

    return TRUE;
}

void CSettingsDlg::OnOK()
{
    UpdateData(TRUE);

    // Get display values from controls
    m_bAlwaysOnTop = m_checkOnTop.GetCheck() == BST_CHECKED;
    m_bStartWithWindows = m_checkStartup.GetCheck() == BST_CHECKED;
    m_bRememberPosition = m_checkRememberPos.GetCheck() == BST_CHECKED;
    m_nOpacity = m_sliderOpacity.GetPos();

    // Handle location
    if (m_nLocationType == 0)
    {
        // ZIP code mode - lookup coordinates
        CComboBox* pCombo = (CComboBox*)GetDlgItem(IDC_COMBO_COUNTRY);
        CString strCountry;
        if (pCombo)
        {
            pCombo->GetLBText(pCombo->GetCurSel(), strCountry);
        }

        if (!m_strZipCode.IsEmpty())
        {
            if (!LookupZipCode(m_strZipCode, strCountry))
            {
                // Don't close dialog if lookup failed
                return;
            }
        }
    }
    else
    {
        // Coordinates mode - parse directly
        if (!m_strLatitude.IsEmpty() && !m_strLongitude.IsEmpty())
        {
            m_fLatitude = _tstof(m_strLatitude);
            m_fLongitude = _tstof(m_strLongitude);

            // Validate range
            if (m_fLatitude < -90.0 || m_fLatitude > 90.0)
            {
                AfxMessageBox(_T("Latitude must be between -90 and 90."), MB_ICONWARNING);
                return;
            }
            if (m_fLongitude < -180.0 || m_fLongitude > 180.0)
            {
                AfxMessageBox(_T("Longitude must be between -180 and 180."), MB_ICONWARNING);
                return;
            }

            m_bHasLocation = TRUE;
        }
    }

    // Apply display settings
    theApp.SetAlwaysOnTop(m_bAlwaysOnTop);
    theApp.SetStartWithWindows(m_bStartWithWindows);
    theApp.SetRememberPosition(m_bRememberPosition);
    theApp.SetOpacity(m_nOpacity);

    // Save settings
    theApp.SaveSettings();

    CDialog::OnOK();
}

void CSettingsDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
    if (pScrollBar && pScrollBar->GetDlgCtrlID() == IDC_SLIDER_OPACITY)
    {
        m_nOpacity = m_sliderOpacity.GetPos();
        UpdateOpacityLabel();

        // Live preview
        theApp.SetOpacity(m_nOpacity);
    }

    CDialog::OnHScroll(nSBCode, nPos, pScrollBar);
}

void CSettingsDlg::UpdateOpacityLabel()
{
    // Convert 50-255 to percentage (0%-100%)
    // 50 -> 0%, 255 -> 100%
    int nPercent = ((m_nOpacity - 50) * 100) / (255 - 50);
    CString strText;
    strText.Format(_T("%d%%"), nPercent);
    m_staticOpacity.SetWindowText(strText);
}

void CSettingsDlg::UpdateLocationControlState()
{
    UpdateData(TRUE);

    BOOL bZipMode = (m_nLocationType == 0);

    GetDlgItem(IDC_EDIT_ZIPCODE)->EnableWindow(bZipMode);
    GetDlgItem(IDC_COMBO_COUNTRY)->EnableWindow(bZipMode);
    GetDlgItem(IDC_EDIT_LATITUDE)->EnableWindow(!bZipMode);
    GetDlgItem(IDC_EDIT_LONGITUDE)->EnableWindow(!bZipMode);
}

void CSettingsDlg::UpdateLocationInfo()
{
    CString strInfo;
    if (m_bHasLocation)
    {
        if (!m_strLocationName.IsEmpty())
        {
            strInfo.Format(_T("%s\nLat: %.4f, Lon: %.4f"),
                (LPCTSTR)m_strLocationName, m_fLatitude, m_fLongitude);
        }
        else
        {
            strInfo.Format(_T("Lat: %.4f, Lon: %.4f"), m_fLatitude, m_fLongitude);
        }
    }
    else
    {
        strInfo = _T("Not set - Weather features will be disabled");
    }
    SetDlgItemText(IDC_STATIC_LOCATION_INFO, strInfo);
}

void CSettingsDlg::OnRadioZipCode()
{
    UpdateLocationControlState();
}

void CSettingsDlg::OnRadioCoords()
{
    UpdateLocationControlState();
}

void CSettingsDlg::OnBtnClear()
{
    // Clear location
    m_fLatitude = 0.0;
    m_fLongitude = 0.0;
    m_bHasLocation = FALSE;
    m_strLatitude.Empty();
    m_strLongitude.Empty();
    m_strZipCode.Empty();
    m_strLocationName.Empty();
    UpdateData(FALSE);
    UpdateLocationInfo();
}

bool CSettingsDlg::LookupZipCode(const CString& strZip, const CString& strCountry)
{
    if (strZip.IsEmpty())
    {
        return false;
    }

    // Extract country code (first 2 chars before " -")
    CString strCode = strCountry.Left(2);

    // Build Open-Meteo geocoding URL
    CString strUrl;
    strUrl.Format(_T("https://geocoding-api.open-meteo.com/v1/search?name=%s&count=1&language=en&format=json"),
        (LPCTSTR)strZip);

    // Convert URL to wide string for WinHTTP
    std::wstring wUrl(strUrl);
    std::string response = CHttpHelper::HttpGet(wUrl.c_str());

    if (response.empty())
    {
        AfxMessageBox(_T("Failed to connect to geocoding service."), MB_ICONERROR);
        return false;
    }

    // Parse response - look for latitude and longitude in results
    std::string lat = CHttpHelper::GetJsonValue(response, "latitude");
    std::string lon = CHttpHelper::GetJsonValue(response, "longitude");

    if (lat.empty() || lon.empty())
    {
        AfxMessageBox(_T("Location not found. Please try different input or use coordinates directly."), MB_ICONWARNING);
        return false;
    }

    m_fLatitude = CHttpHelper::StringToDouble(lat);
    m_fLongitude = CHttpHelper::StringToDouble(lon);
    m_bHasLocation = TRUE;

    // Get location name for display
    std::string name = CHttpHelper::GetJsonValue(response, "name");
    std::string country = CHttpHelper::GetJsonValue(response, "country");

    // Store location name and update display
    m_strLocationName.Format(_T("%S, %S"), name.c_str(), country.c_str());
    UpdateLocationInfo();

    return true;
}
