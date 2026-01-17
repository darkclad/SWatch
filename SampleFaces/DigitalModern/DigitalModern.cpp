// DigitalModern.cpp - Modern digital watch face implementation

#include "stdafx.h"
#include "DigitalModern.h"
#include "../FaceSDK/HttpHelper.h"

CDigitalModernFace::CDigitalModernFace()
    : m_hHostWnd(nullptr)
    , m_bColonVisible(true)
    , m_bHasLocation(false)
    , m_fLatitude(0.0)
    , m_fLongitude(0.0)
    , m_bHasWeather(false)
    , m_fTemperature(0.0)
    , m_nHumidity(0)
    , m_nWeatherCode(0)
    , m_dwLastWeatherUpdate(0)
    , m_bUseFahrenheit(false)
    , m_hWeatherThread(nullptr)
    , m_bWeatherThreadRunning(false)
{
}

CDigitalModernFace::~CDigitalModernFace()
{
    // Wait for weather thread to finish
    if (m_hWeatherThread)
    {
        m_bWeatherThreadRunning = false;
        WaitForSingleObject(m_hWeatherThread, 5000);
        CloseHandle(m_hWeatherThread);
        m_hWeatherThread = nullptr;
    }
}

BOOL CDigitalModernFace::Initialize(HWND hHostWnd)
{
    m_hHostWnd = hHostWnd;
    return TRUE;
}

void CDigitalModernFace::Shutdown()
{
    // Stop weather thread
    if (m_hWeatherThread)
    {
        m_bWeatherThreadRunning = false;
        WaitForSingleObject(m_hWeatherThread, 3000);
        CloseHandle(m_hWeatherThread);
        m_hWeatherThread = nullptr;
    }
    m_hHostWnd = nullptr;
}

void CDigitalModernFace::SetLocation(double fLatitude, double fLongitude)
{
    m_fLatitude = fLatitude;
    m_fLongitude = fLongitude;
    m_bHasLocation = true;
    m_bHasWeather = false;  // Reset weather to trigger new fetch
    m_dwLastWeatherUpdate = 0;
}

void CDigitalModernFace::SetTemperatureUnit(BOOL bFahrenheit)
{
    bool bNewValue = (bFahrenheit != FALSE);
    if (m_bUseFahrenheit != bNewValue)
    {
        m_bUseFahrenheit = bNewValue;
        // Re-fetch weather with new unit
        m_bHasWeather = false;
        m_dwLastWeatherUpdate = 0;
    }
}

void CDigitalModernFace::FetchWeather()
{
    if (!m_bHasLocation)
        return;

    // Build URL - request temperature in the appropriate unit
    wchar_t szUrl[512];
    if (m_bUseFahrenheit)
    {
        swprintf_s(szUrl, L"https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,relative_humidity_2m,weather_code&temperature_unit=fahrenheit",
            m_fLatitude, m_fLongitude);
    }
    else
    {
        swprintf_s(szUrl, L"https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,relative_humidity_2m,weather_code",
            m_fLatitude, m_fLongitude);
    }

    std::string response = CHttpHelper::HttpGet(szUrl);

    if (!response.empty())
    {
        // First extract the "current" object to avoid getting values from "current_units"
        std::string currentObj = CHttpHelper::GetJsonObject(response, "current");

        if (!currentObj.empty())
        {
            // Parse values from within the "current" object
            std::string temp = CHttpHelper::GetJsonValue(currentObj, "temperature_2m");
            std::string humidity = CHttpHelper::GetJsonValue(currentObj, "relative_humidity_2m");
            std::string weatherCode = CHttpHelper::GetJsonValue(currentObj, "weather_code");

            if (!temp.empty())
            {
                m_fTemperature = CHttpHelper::StringToDouble(temp);
                m_nHumidity = CHttpHelper::StringToInt(humidity);
                m_nWeatherCode = CHttpHelper::StringToInt(weatherCode);
                m_bHasWeather = true;
            }
        }
    }

    m_dwLastWeatherUpdate = GetTickCount();
}

DWORD WINAPI CDigitalModernFace::WeatherThreadProc(LPVOID lpParam)
{
    CDigitalModernFace* pThis = (CDigitalModernFace*)lpParam;
    pThis->FetchWeather();
    pThis->m_bWeatherThreadRunning = false;
    return 0;
}

void CDigitalModernFace::GetFaceInfo(FaceInfo* pInfo)
{
    if (!pInfo)
        return;

    wcscpy_s(pInfo->szName, L"Digital Modern");
    wcscpy_s(pInfo->szAuthor, L"SWatch");
    wcscpy_s(pInfo->szDescription, L"Modern digital clock with 7-segment display, day indicator, and info panel.");
    pInfo->nVersion = 1;
    pInfo->nApiVersion = FACE_PLUGIN_API_VERSION;
    pInfo->nDefaultWidth = 400;
    pInfo->nDefaultHeight = 150;
    pInfo->bResizable = TRUE;
    pInfo->bSupportsAlpha = TRUE;
}

void CDigitalModernFace::Draw(HDC hDC, int nWidth, int nHeight)
{
    Gdiplus::Graphics g(hDC);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);

    // Toggle colon visibility for blinking effect
    m_bColonVisible = !m_bColonVisible;

    // Check if we need to fetch weather (every 15 minutes)
    if (m_bHasLocation && !m_bWeatherThreadRunning)
    {
        DWORD dwNow = GetTickCount();
        DWORD dwElapsed = dwNow - m_dwLastWeatherUpdate;

        // Fetch weather if never fetched or 15 minutes have passed
        if (m_dwLastWeatherUpdate == 0 || dwElapsed > 15 * 60 * 1000)
        {
            m_bWeatherThreadRunning = true;
            m_hWeatherThread = CreateThread(nullptr, 0, WeatherThreadProc, this, 0, nullptr);
        }
    }

    // Draw components
    DrawBackground(g, nWidth, nHeight);
    DrawDayOfWeek(g, nWidth, nHeight);
    DrawTimeDisplay(g, nWidth, nHeight);
    DrawInfoPanel(g, nWidth, nHeight);
}

HRGN CDigitalModernFace::GetRegion(int nWidth, int nHeight)
{
    // Rounded rectangle region
    float fRadius = min(nWidth, nHeight) * 0.1f;
    return CreateRoundRectRgn(0, 0, nWidth + 1, nHeight + 1, (int)fRadius, (int)fRadius);
}

void CDigitalModernFace::DrawBackground(Gdiplus::Graphics& g, int nWidth, int nHeight)
{
    float fWidth = (float)nWidth;
    float fHeight = (float)nHeight;
    float fRadius = min(fWidth, fHeight) * 0.1f;

    // Create rounded rectangle path
    Gdiplus::GraphicsPath path;
    path.AddArc(0.0f, 0.0f, fRadius * 2.0f, fRadius * 2.0f, 180.0f, 90.0f);
    path.AddArc(fWidth - fRadius * 2.0f, 0.0f, fRadius * 2.0f, fRadius * 2.0f, 270.0f, 90.0f);
    path.AddArc(fWidth - fRadius * 2.0f, fHeight - fRadius * 2.0f, fRadius * 2.0f, fRadius * 2.0f, 0.0f, 90.0f);
    path.AddArc(0.0f, fHeight - fRadius * 2.0f, fRadius * 2.0f, fRadius * 2.0f, 90.0f, 90.0f);
    path.CloseFigure();

    // Dark gradient background
    Gdiplus::LinearGradientBrush bgBrush(
        Gdiplus::PointF(0.0f, 0.0f),
        Gdiplus::PointF(0.0f, fHeight),
        Gdiplus::Color(250, 15, 15, 20),
        Gdiplus::Color(250, 5, 5, 10));
    g.FillPath(&bgBrush, &path);

    // Subtle border
    Gdiplus::Pen borderPen(Gdiplus::Color(100, 60, 60, 70), 2.0f);
    g.DrawPath(&borderPen, &path);
}

void CDigitalModernFace::DrawDayOfWeek(Gdiplus::Graphics& g, int nWidth, int nHeight)
{
    // Get current day of week
    SYSTEMTIME st;
    GetLocalTime(&st);
    int nDayOfWeek = st.wDayOfWeek;  // 0 = Sunday

    const wchar_t* days[] = { L"SUN", L"MON", L"TUE", L"WED", L"THU", L"FRI", L"SAT" };

    // Calculate position (left side)
    float fX = nWidth * 0.03f;
    float fY = nHeight * 0.15f;
    float fLineHeight = nHeight * 0.11f;

    // Font for day names
    float fFontSize = nHeight * 0.08f;
    Gdiplus::FontFamily fontFamily(L"Consolas");
    Gdiplus::Font font(&fontFamily, fFontSize, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush dimBrush(Gdiplus::Color(80, 100, 100, 110));
    Gdiplus::SolidBrush activeBrush(Gdiplus::Color(255, 0, 180, 230));  // Cyan for active day

    Gdiplus::StringFormat format;
    format.SetAlignment(Gdiplus::StringAlignmentNear);

    for (int i = 0; i < 7; i++)
    {
        // Reorder to start from Monday (1=MON, 2=TUE, ..., 0=SUN at end)
        int dayIndex = (i + 1) % 7;

        Gdiplus::RectF rect(fX, fY + i * fLineHeight, nWidth * 0.12f, fLineHeight);

        if (dayIndex == nDayOfWeek)
        {
            g.DrawString(days[dayIndex], -1, &font, rect, &format, &activeBrush);
        }
        else
        {
            g.DrawString(days[dayIndex], -1, &font, rect, &format, &dimBrush);
        }
    }
}

void CDigitalModernFace::DrawTimeDisplay(Gdiplus::Graphics& g, int nWidth, int nHeight)
{
    // Get current time
    SYSTEMTIME st;
    GetLocalTime(&st);

    int nHour = st.wHour;
    int nMinute = st.wMinute;

    // Main time display colors - cyan/blue
    Gdiplus::Color activeColor(255, 0, 200, 255);
    Gdiplus::Color dimColor(40, 0, 150, 200);

    // Calculate dimensions for main digits
    float fDigitWidth = nWidth * 0.13f;
    float fDigitHeight = nHeight * 0.7f;
    float fDigitSpacing = nWidth * 0.02f;
    float fColonWidth = nWidth * 0.04f;

    // Center the time display
    float fTotalWidth = fDigitWidth * 4 + fDigitSpacing * 3 + fColonWidth;
    float fStartX = nWidth * 0.15f + (nWidth * 0.55f - fTotalWidth) / 2;
    float fStartY = (nHeight - fDigitHeight) / 2;

    // Draw hour (2 digits)
    int nHourTens = nHour / 10;
    int nHourOnes = nHour % 10;

    DrawSegmentDigit(g, nHourTens, fStartX, fStartY, fDigitWidth, fDigitHeight, activeColor, dimColor);
    fStartX += fDigitWidth + fDigitSpacing;

    DrawSegmentDigit(g, nHourOnes, fStartX, fStartY, fDigitWidth, fDigitHeight, activeColor, dimColor);
    fStartX += fDigitWidth + fDigitSpacing;

    // Draw colon (blinking)
    DrawColon(g, fStartX, fStartY, fDigitHeight, activeColor, m_bColonVisible);
    fStartX += fColonWidth + fDigitSpacing;

    // Draw minute (2 digits)
    int nMinTens = nMinute / 10;
    int nMinOnes = nMinute % 10;

    DrawSegmentDigit(g, nMinTens, fStartX, fStartY, fDigitWidth, fDigitHeight, activeColor, dimColor);
    fStartX += fDigitWidth + fDigitSpacing;

    DrawSegmentDigit(g, nMinOnes, fStartX, fStartY, fDigitWidth, fDigitHeight, activeColor, dimColor);
}

void CDigitalModernFace::DrawInfoPanel(Gdiplus::Graphics& g, int nWidth, int nHeight)
{
    // Right side panel with humidity and temperature
    float fPanelX = nWidth * 0.78f;
    float fPanelY = nHeight * 0.12f;
    float fPanelWidth = nWidth * 0.2f;
    float fPanelHeight = nHeight * 0.76f;

    // White/light color for info digits
    Gdiplus::Color infoColor(255, 230, 230, 235);
    Gdiplus::Color dimInfoColor(60, 150, 150, 160);

    // Small digit dimensions
    float fSmallDigitW = fPanelWidth * 0.28f;
    float fSmallDigitH = fPanelHeight * 0.25f;

    // Use real weather data if available, otherwise show dashes
    int nHumidity = m_bHasWeather ? m_nHumidity : -1;
    int nTemperature = m_bHasWeather ? (int)m_fTemperature : -1;

    // Draw humidity (top)
    float fHumidityY = fPanelY;

    // Humidity icon (water drop approximation using circles)
    Gdiplus::SolidBrush iconBrush(Gdiplus::Color(150, 150, 150, 160));
    float fIconSize = fSmallDigitH * 0.3f;
    // Simple alarm/clock icons
    Gdiplus::Pen iconPen(Gdiplus::Color(150, 150, 150, 160), 1.5f);
    g.DrawEllipse(&iconPen, fPanelX, fHumidityY + fSmallDigitH * 0.35f, fIconSize, fIconSize);
    g.DrawLine(&iconPen, fPanelX + fIconSize/2, fHumidityY + fSmallDigitH * 0.35f,
               fPanelX + fIconSize/2, fHumidityY + fSmallDigitH * 0.35f - fIconSize * 0.3f);

    // Humidity digits
    float fDigitX = fPanelX + fIconSize + fPanelWidth * 0.08f;
    if (nHumidity >= 0)
    {
        DrawSmallDigit(g, nHumidity / 10, fDigitX, fHumidityY, fSmallDigitW, fSmallDigitH, infoColor);
        DrawSmallDigit(g, nHumidity % 10, fDigitX + fSmallDigitW * 1.1f, fHumidityY, fSmallDigitW, fSmallDigitH, infoColor);
    }
    else
    {
        // Draw dashes when no data
        Gdiplus::Pen dashPen(dimInfoColor, 2.0f);
        g.DrawLine(&dashPen, fDigitX + fSmallDigitW * 0.2f, fHumidityY + fSmallDigitH * 0.5f,
                   fDigitX + fSmallDigitW * 0.8f, fHumidityY + fSmallDigitH * 0.5f);
        g.DrawLine(&dashPen, fDigitX + fSmallDigitW * 1.3f, fHumidityY + fSmallDigitH * 0.5f,
                   fDigitX + fSmallDigitW * 1.9f, fHumidityY + fSmallDigitH * 0.5f);
    }

    // Percent symbol
    Gdiplus::FontFamily fontFamily(L"Arial");
    Gdiplus::Font symbolFont(&fontFamily, fSmallDigitH * 0.4f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush textBrush(infoColor);
    g.DrawString(L"%", -1, &symbolFont,
                 Gdiplus::PointF(fDigitX + fSmallDigitW * 2.2f, fHumidityY + fSmallDigitH * 0.1f), &textBrush);

    // Draw temperature (bottom)
    float fTempY = fPanelY + fPanelHeight * 0.55f;

    // Second icon
    g.DrawEllipse(&iconPen, fPanelX, fTempY + fSmallDigitH * 0.35f, fIconSize, fIconSize);
    g.DrawLine(&iconPen, fPanelX + fIconSize * 0.3f, fTempY + fSmallDigitH * 0.35f + fIconSize/2,
               fPanelX + fIconSize * 0.7f, fTempY + fSmallDigitH * 0.35f + fIconSize/2);

    // Temperature digits
    if (nTemperature >= 0 && nTemperature < 100)
    {
        DrawSmallDigit(g, nTemperature / 10, fDigitX, fTempY, fSmallDigitW, fSmallDigitH, infoColor);
        DrawSmallDigit(g, nTemperature % 10, fDigitX + fSmallDigitW * 1.1f, fTempY, fSmallDigitW, fSmallDigitH, infoColor);
    }
    else if (nTemperature < 0 && nTemperature > -10)
    {
        // Negative single digit
        Gdiplus::Pen minusPen(infoColor, 2.0f);
        g.DrawLine(&minusPen, fDigitX + fSmallDigitW * 0.2f, fTempY + fSmallDigitH * 0.5f,
                   fDigitX + fSmallDigitW * 0.8f, fTempY + fSmallDigitH * 0.5f);
        DrawSmallDigit(g, -nTemperature, fDigitX + fSmallDigitW * 1.1f, fTempY, fSmallDigitW, fSmallDigitH, infoColor);
    }
    else
    {
        // Draw dashes when no data
        Gdiplus::Pen dashPen(dimInfoColor, 2.0f);
        g.DrawLine(&dashPen, fDigitX + fSmallDigitW * 0.2f, fTempY + fSmallDigitH * 0.5f,
                   fDigitX + fSmallDigitW * 0.8f, fTempY + fSmallDigitH * 0.5f);
        g.DrawLine(&dashPen, fDigitX + fSmallDigitW * 1.3f, fTempY + fSmallDigitH * 0.5f,
                   fDigitX + fSmallDigitW * 1.9f, fTempY + fSmallDigitH * 0.5f);
    }

    // Degree symbol and unit (C or F)
    float fDegreeX = fDigitX + fSmallDigitW * 2.2f;
    float fDegreeY = fTempY + fSmallDigitH * 0.1f;
    float fDegreeSize = fSmallDigitH * 0.2f;
    Gdiplus::Pen degreePen(infoColor, 2.0f);
    g.DrawEllipse(&degreePen, fDegreeX, fDegreeY, fDegreeSize, fDegreeSize);
    g.DrawString(m_bUseFahrenheit ? L"F" : L"C", -1, &symbolFont,
                 Gdiplus::PointF(fDegreeX + fDegreeSize * 1.2f, fTempY + fSmallDigitH * 0.1f), &textBrush);
}

void CDigitalModernFace::DrawSegmentDigit(Gdiplus::Graphics& g, int nDigit, float fX, float fY,
                                           float fWidth, float fHeight, Gdiplus::Color color,
                                           Gdiplus::Color dimColor)
{
    if (nDigit < 0 || nDigit > 9)
        return;

    BYTE pattern = g_segmentPatterns[nDigit];

    // Draw all 7 segments
    for (int i = 0; i < 7; i++)
    {
        bool bOn = (pattern & (1 << i)) != 0;
        DrawSegment(g, i, fX, fY, fWidth, fHeight, bOn ? color : dimColor, bOn);
    }
}

void CDigitalModernFace::DrawSegment(Gdiplus::Graphics& g, int nSegment, float fX, float fY,
                                      float fWidth, float fHeight, Gdiplus::Color color, bool bOn)
{
    // Segment dimensions
    float fSegThickness = fHeight * 0.1f;
    float fSegGap = fSegThickness * 0.25f;  // Gap between segments
    float fHalfThick = fSegThickness / 2;

    // Key positions
    float fLeft = fX + fSegGap;
    float fRight = fX + fWidth - fSegGap;
    float fTop = fY + fSegGap;
    float fBottom = fY + fHeight - fSegGap;
    float fMiddle = fY + fHeight / 2;
    float fHCenter = fX + fWidth / 2;

    // Horizontal segment length (shorter to avoid overlap with verticals)
    float fHorizLeft = fLeft + fSegThickness + fSegGap * 2;
    float fHorizRight = fRight - fSegThickness - fSegGap * 2;

    // Vertical segment positions (start after horizontal segments)
    float fVertTopStart = fTop + fSegThickness + fSegGap;
    float fVertTopEnd = fMiddle - fHalfThick - fSegGap;
    float fVertBottomStart = fMiddle + fHalfThick + fSegGap;
    float fVertBottomEnd = fBottom - fSegThickness - fSegGap;

    Gdiplus::GraphicsPath path;
    Gdiplus::PointF points[6];

    switch (nSegment)
    {
    case 0: // A - top horizontal
        points[0] = Gdiplus::PointF(fHorizLeft, fTop);
        points[1] = Gdiplus::PointF(fHorizRight, fTop);
        points[2] = Gdiplus::PointF(fHorizRight + fHalfThick, fTop + fHalfThick);
        points[3] = Gdiplus::PointF(fHorizRight, fTop + fSegThickness);
        points[4] = Gdiplus::PointF(fHorizLeft, fTop + fSegThickness);
        points[5] = Gdiplus::PointF(fHorizLeft - fHalfThick, fTop + fHalfThick);
        break;

    case 1: // B - top right vertical
        points[0] = Gdiplus::PointF(fRight - fHalfThick, fVertTopStart - fHalfThick);
        points[1] = Gdiplus::PointF(fRight, fVertTopStart);
        points[2] = Gdiplus::PointF(fRight, fVertTopEnd);
        points[3] = Gdiplus::PointF(fRight - fHalfThick, fVertTopEnd + fHalfThick);
        points[4] = Gdiplus::PointF(fRight - fSegThickness, fVertTopEnd);
        points[5] = Gdiplus::PointF(fRight - fSegThickness, fVertTopStart);
        break;

    case 2: // C - bottom right vertical
        points[0] = Gdiplus::PointF(fRight - fHalfThick, fVertBottomStart - fHalfThick);
        points[1] = Gdiplus::PointF(fRight, fVertBottomStart);
        points[2] = Gdiplus::PointF(fRight, fVertBottomEnd);
        points[3] = Gdiplus::PointF(fRight - fHalfThick, fVertBottomEnd + fHalfThick);
        points[4] = Gdiplus::PointF(fRight - fSegThickness, fVertBottomEnd);
        points[5] = Gdiplus::PointF(fRight - fSegThickness, fVertBottomStart);
        break;

    case 3: // D - bottom horizontal
        points[0] = Gdiplus::PointF(fHorizLeft - fHalfThick, fBottom - fHalfThick);
        points[1] = Gdiplus::PointF(fHorizLeft, fBottom - fSegThickness);
        points[2] = Gdiplus::PointF(fHorizRight, fBottom - fSegThickness);
        points[3] = Gdiplus::PointF(fHorizRight + fHalfThick, fBottom - fHalfThick);
        points[4] = Gdiplus::PointF(fHorizRight, fBottom);
        points[5] = Gdiplus::PointF(fHorizLeft, fBottom);
        break;

    case 4: // E - bottom left vertical
        points[0] = Gdiplus::PointF(fLeft + fHalfThick, fVertBottomStart - fHalfThick);
        points[1] = Gdiplus::PointF(fLeft + fSegThickness, fVertBottomStart);
        points[2] = Gdiplus::PointF(fLeft + fSegThickness, fVertBottomEnd);
        points[3] = Gdiplus::PointF(fLeft + fHalfThick, fVertBottomEnd + fHalfThick);
        points[4] = Gdiplus::PointF(fLeft, fVertBottomEnd);
        points[5] = Gdiplus::PointF(fLeft, fVertBottomStart);
        break;

    case 5: // F - top left vertical
        points[0] = Gdiplus::PointF(fLeft + fHalfThick, fVertTopStart - fHalfThick);
        points[1] = Gdiplus::PointF(fLeft + fSegThickness, fVertTopStart);
        points[2] = Gdiplus::PointF(fLeft + fSegThickness, fVertTopEnd);
        points[3] = Gdiplus::PointF(fLeft + fHalfThick, fVertTopEnd + fHalfThick);
        points[4] = Gdiplus::PointF(fLeft, fVertTopEnd);
        points[5] = Gdiplus::PointF(fLeft, fVertTopStart);
        break;

    case 6: // G - middle horizontal
        points[0] = Gdiplus::PointF(fHorizLeft - fHalfThick, fMiddle);
        points[1] = Gdiplus::PointF(fHorizLeft, fMiddle - fHalfThick);
        points[2] = Gdiplus::PointF(fHorizRight, fMiddle - fHalfThick);
        points[3] = Gdiplus::PointF(fHorizRight + fHalfThick, fMiddle);
        points[4] = Gdiplus::PointF(fHorizRight, fMiddle + fHalfThick);
        points[5] = Gdiplus::PointF(fHorizLeft, fMiddle + fHalfThick);
        break;
    }

    path.AddPolygon(points, 6);

    Gdiplus::SolidBrush brush(color);
    g.FillPath(&brush, &path);
}

void CDigitalModernFace::DrawColon(Gdiplus::Graphics& g, float fX, float fY, float fHeight,
                                    Gdiplus::Color color, bool bOn)
{
    float fDotSize = fHeight * 0.08f;
    float fCenterX = fX + fDotSize;

    Gdiplus::Color drawColor = bOn ? color : Gdiplus::Color(40, color.GetR(), color.GetG(), color.GetB());
    Gdiplus::SolidBrush brush(drawColor);

    // Top dot
    float fTopY = fY + fHeight * 0.3f;
    g.FillEllipse(&brush, fCenterX - fDotSize/2, fTopY - fDotSize/2, fDotSize, fDotSize);

    // Bottom dot
    float fBottomY = fY + fHeight * 0.7f;
    g.FillEllipse(&brush, fCenterX - fDotSize/2, fBottomY - fDotSize/2, fDotSize, fDotSize);
}

void CDigitalModernFace::DrawSmallDigit(Gdiplus::Graphics& g, int nDigit, float fX, float fY,
                                         float fWidth, float fHeight, Gdiplus::Color color)
{
    if (nDigit < 0 || nDigit > 9)
        return;

    BYTE pattern = g_segmentPatterns[nDigit];
    Gdiplus::Color dimColor(50, color.GetR(), color.GetG(), color.GetB());

    // Draw all 7 segments with smaller dimensions
    for (int i = 0; i < 7; i++)
    {
        bool bOn = (pattern & (1 << i)) != 0;
        DrawSegment(g, i, fX, fY, fWidth, fHeight, bOn ? color : dimColor, bOn);
    }
}
