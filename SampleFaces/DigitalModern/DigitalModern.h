// DigitalModern.h - Modern digital watch face with 7-segment display

#pragma once

#include "stdafx.h"
#include <string>

class CDigitalModernFace : public IWatchFace
{
public:
    CDigitalModernFace();
    virtual ~CDigitalModernFace();

    // IWatchFace implementation
    virtual BOOL Initialize(HWND hHostWnd) override;
    virtual void Shutdown() override;
    virtual void GetFaceInfo(FaceInfo* pInfo) override;
    virtual void Draw(HDC hDC, int nWidth, int nHeight) override;
    virtual HRGN GetRegion(int nWidth, int nHeight) override;
    virtual void SetLocation(double fLatitude, double fLongitude) override;
    virtual void SetTemperatureUnit(BOOL bFahrenheit) override;

private:
    // 7-segment display drawing
    // Segment layout:
    //   AAA
    //  F   B
    //   GGG
    //  E   C
    //   DDD
    void DrawSegmentDigit(Gdiplus::Graphics& g, int nDigit, float fX, float fY,
                          float fWidth, float fHeight, Gdiplus::Color color,
                          Gdiplus::Color dimColor);

    void DrawSegment(Gdiplus::Graphics& g, int nSegment, float fX, float fY,
                     float fWidth, float fHeight, Gdiplus::Color color, bool bOn);

    void DrawColon(Gdiplus::Graphics& g, float fX, float fY, float fHeight,
                   Gdiplus::Color color, bool bOn);

    // Layout sections
    void DrawBackground(Gdiplus::Graphics& g, int nWidth, int nHeight);
    void DrawTimeDisplay(Gdiplus::Graphics& g, int nWidth, int nHeight);
    void DrawDayOfWeek(Gdiplus::Graphics& g, int nWidth, int nHeight);
    void DrawInfoPanel(Gdiplus::Graphics& g, int nWidth, int nHeight);

    // Small digit drawing for info panel
    void DrawSmallDigit(Gdiplus::Graphics& g, int nDigit, float fX, float fY,
                        float fWidth, float fHeight, Gdiplus::Color color);

    HWND m_hHostWnd;
    bool m_bColonVisible;  // For blinking colon

    // Location and weather
    bool m_bHasLocation;
    double m_fLatitude;
    double m_fLongitude;

    // Weather data (cached)
    bool m_bHasWeather;
    double m_fTemperature;      // In API units (Celsius by default)
    int m_nHumidity;            // Percentage
    int m_nWeatherCode;         // WMO weather code
    DWORD m_dwLastWeatherUpdate;// Tick count of last update
    bool m_bUseFahrenheit;      // Temperature display preference

    // Weather fetching (runs in background)
    void FetchWeather();
    static DWORD WINAPI WeatherThreadProc(LPVOID lpParam);
    HANDLE m_hWeatherThread;
    bool m_bWeatherThreadRunning;
};

// Segment patterns for digits 0-9
// Bits: 0=A, 1=B, 2=C, 3=D, 4=E, 5=F, 6=G
static const BYTE g_segmentPatterns[10] = {
    0x3F,  // 0: ABCDEF
    0x06,  // 1: BC
    0x5B,  // 2: ABDEG
    0x4F,  // 3: ABCDG
    0x66,  // 4: BCFG
    0x6D,  // 5: ACDFG
    0x7D,  // 6: ACDEFG
    0x07,  // 7: ABC
    0x7F,  // 8: ABCDEFG
    0x6F,  // 9: ABCDFG
};
