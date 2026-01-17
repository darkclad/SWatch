// AnalogClassic.h - Classic analog watch face

#pragma once

#include "stdafx.h"

class CAnalogClassicFace : public IWatchFace
{
public:
    CAnalogClassicFace();
    virtual ~CAnalogClassicFace();

    // IWatchFace implementation
    virtual BOOL Initialize(HWND hHostWnd) override;
    virtual void Shutdown() override;
    virtual void GetFaceInfo(FaceInfo* pInfo) override;
    virtual void Draw(HDC hDC, int nWidth, int nHeight) override;
    virtual HRGN GetRegion(int nWidth, int nHeight) override;

private:
    // Drawing helpers
    void DrawBackground(Gdiplus::Graphics& g, int nWidth, int nHeight);
    void DrawTickMarks(Gdiplus::Graphics& g, int nWidth, int nHeight);
    void DrawNumbers(Gdiplus::Graphics& g, int nWidth, int nHeight);
    void DrawHands(Gdiplus::Graphics& g, int nWidth, int nHeight);
    void DrawHand(Gdiplus::Graphics& g, float fCenterX, float fCenterY,
                  float fLength, float fWidth, float fAngle,
                  Gdiplus::Color color, bool bWithShadow = true);
    void DrawCenterCap(Gdiplus::Graphics& g, int nWidth, int nHeight);

    HWND m_hHostWnd;
};
