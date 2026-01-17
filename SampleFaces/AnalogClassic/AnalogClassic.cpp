// AnalogClassic.cpp - Classic analog watch face implementation

#include "stdafx.h"
#include "AnalogClassic.h"

CAnalogClassicFace::CAnalogClassicFace()
    : m_hHostWnd(nullptr)
{
}

CAnalogClassicFace::~CAnalogClassicFace()
{
}

BOOL CAnalogClassicFace::Initialize(HWND hHostWnd)
{
    m_hHostWnd = hHostWnd;
    return TRUE;
}

void CAnalogClassicFace::Shutdown()
{
    m_hHostWnd = nullptr;
}

void CAnalogClassicFace::GetFaceInfo(FaceInfo* pInfo)
{
    if (!pInfo)
        return;

    wcscpy_s(pInfo->szName, L"Analog Classic");
    wcscpy_s(pInfo->szAuthor, L"SWatch");
    wcscpy_s(pInfo->szDescription, L"A classic analog watch face with hour, minute, and second hands.");
    pInfo->nVersion = 1;
    pInfo->nApiVersion = FACE_PLUGIN_API_VERSION;
    pInfo->nDefaultWidth = 200;
    pInfo->nDefaultHeight = 200;
    pInfo->bResizable = TRUE;
    pInfo->bSupportsAlpha = TRUE;
}

void CAnalogClassicFace::Draw(HDC hDC, int nWidth, int nHeight)
{
    Gdiplus::Graphics g(hDC);
    g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);

    // Draw components
    DrawBackground(g, nWidth, nHeight);
    DrawTickMarks(g, nWidth, nHeight);
    DrawNumbers(g, nWidth, nHeight);
    DrawHands(g, nWidth, nHeight);
    DrawCenterCap(g, nWidth, nHeight);
}

HRGN CAnalogClassicFace::GetRegion(int nWidth, int nHeight)
{
    // Create elliptical region for round watch face
    return CreateEllipticRgn(0, 0, nWidth, nHeight);
}

void CAnalogClassicFace::DrawBackground(Gdiplus::Graphics& g, int nWidth, int nHeight)
{
    float fCenterX = nWidth / 2.0f;
    float fCenterY = nHeight / 2.0f;
    float fRadius = min(nWidth, nHeight) / 2.0f - 2.0f;

    // Outer shadow
    Gdiplus::SolidBrush shadowBrush(Gdiplus::Color(60, 0, 0, 0));
    g.FillEllipse(&shadowBrush,
        fCenterX - fRadius - 3, fCenterY - fRadius + 3,
        fRadius * 2 + 6, fRadius * 2 + 6);

    // Main bezel (dark metallic)
    Gdiplus::LinearGradientBrush bezelBrush(
        Gdiplus::PointF(0, 0),
        Gdiplus::PointF((float)nWidth, (float)nHeight),
        Gdiplus::Color(255, 80, 80, 85),
        Gdiplus::Color(255, 40, 40, 45));
    g.FillEllipse(&bezelBrush,
        fCenterX - fRadius, fCenterY - fRadius,
        fRadius * 2, fRadius * 2);

    // Inner bezel highlight
    float fInnerRadius = fRadius - 4.0f;
    Gdiplus::Pen innerPen(Gdiplus::Color(80, 255, 255, 255), 1.5f);
    g.DrawEllipse(&innerPen,
        fCenterX - fInnerRadius, fCenterY - fInnerRadius,
        fInnerRadius * 2, fInnerRadius * 2);

    // Face background (off-white/cream with gradient)
    float fFaceRadius = fRadius - 8.0f;
    Gdiplus::LinearGradientBrush faceBrush(
        Gdiplus::PointF(fCenterX - fFaceRadius, fCenterY - fFaceRadius),
        Gdiplus::PointF(fCenterX + fFaceRadius, fCenterY + fFaceRadius),
        Gdiplus::Color(255, 250, 248, 240),
        Gdiplus::Color(255, 235, 230, 220));
    g.FillEllipse(&faceBrush,
        fCenterX - fFaceRadius, fCenterY - fFaceRadius,
        fFaceRadius * 2, fFaceRadius * 2);

    // Subtle inner shadow on face
    Gdiplus::GraphicsPath path;
    path.AddEllipse(fCenterX - fFaceRadius, fCenterY - fFaceRadius,
        fFaceRadius * 2, fFaceRadius * 2);

    Gdiplus::PathGradientBrush pgBrush(&path);
    pgBrush.SetCenterColor(Gdiplus::Color(0, 0, 0, 0));
    Gdiplus::Color surroundColor(30, 0, 0, 0);
    int nColors = 1;
    pgBrush.SetSurroundColors(&surroundColor, &nColors);
    g.FillEllipse(&pgBrush,
        fCenterX - fFaceRadius, fCenterY - fFaceRadius,
        fFaceRadius * 2, fFaceRadius * 2);
}

void CAnalogClassicFace::DrawTickMarks(Gdiplus::Graphics& g, int nWidth, int nHeight)
{
    float fCenterX = nWidth / 2.0f;
    float fCenterY = nHeight / 2.0f;
    float fRadius = min(nWidth, nHeight) / 2.0f - 15.0f;

    for (int i = 0; i < 60; i++)
    {
        float fAngle = (float)(i * 6 - 90) * (float)M_PI / 180.0f;
        float fCos = cosf(fAngle);
        float fSin = sinf(fAngle);

        float fInnerRadius, fWidth;
        Gdiplus::Color color;

        if (i % 5 == 0)
        {
            // Hour marks - shorter to not touch digits
            fInnerRadius = fRadius - 8.0f;
            fWidth = 2.5f;
            color = Gdiplus::Color(255, 40, 40, 45);
        }
        else
        {
            // Minute marks
            fInnerRadius = fRadius - 6.0f;
            fWidth = 1.0f;
            color = Gdiplus::Color(200, 60, 60, 65);
        }

        float fX1 = fCenterX + fInnerRadius * fCos;
        float fY1 = fCenterY + fInnerRadius * fSin;
        float fX2 = fCenterX + fRadius * fCos;
        float fY2 = fCenterY + fRadius * fSin;

        Gdiplus::Pen pen(color, fWidth);
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        g.DrawLine(&pen, fX1, fY1, fX2, fY2);
    }
}

void CAnalogClassicFace::DrawNumbers(Gdiplus::Graphics& g, int nWidth, int nHeight)
{
    float fCenterX = nWidth / 2.0f;
    float fCenterY = nHeight / 2.0f;
    float fRadius = min(nWidth, nHeight) / 2.0f - 38.0f;

    // Calculate font size based on watch size
    float fFontSize = min(nWidth, nHeight) / 12.0f;

    Gdiplus::FontFamily fontFamily(L"Georgia");
    Gdiplus::Font font(&fontFamily, fFontSize, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush brush(Gdiplus::Color(255, 40, 40, 45));
    Gdiplus::StringFormat format;
    format.SetAlignment(Gdiplus::StringAlignmentCenter);
    format.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    for (int i = 1; i <= 12; i++)
    {
        float fAngle = (float)(i * 30 - 90) * (float)M_PI / 180.0f;
        float fX = fCenterX + fRadius * cosf(fAngle);
        float fY = fCenterY + fRadius * sinf(fAngle);

        wchar_t szNum[4];
        swprintf_s(szNum, L"%d", i);

        Gdiplus::RectF rect(fX - 20, fY - 15, 40, 30);
        g.DrawString(szNum, -1, &font, rect, &format, &brush);
    }
}

void CAnalogClassicFace::DrawHands(Gdiplus::Graphics& g, int nWidth, int nHeight)
{
    float fCenterX = nWidth / 2.0f;
    float fCenterY = nHeight / 2.0f;
    float fScale = min(nWidth, nHeight) / 200.0f;

    // Get current time
    SYSTEMTIME st;
    GetLocalTime(&st);

    // Calculate angles (in degrees, 0 = up, clockwise)
    // Hour hand: 30 degrees per hour + 0.5 degrees per minute
    float fHourAngle = (st.wHour % 12) * 30.0f + st.wMinute * 0.5f;

    // Minute hand: 6 degrees per minute + 0.1 degrees per second
    float fMinuteAngle = st.wMinute * 6.0f + st.wSecond * 0.1f;

    // Second hand: 6 degrees per second
    float fSecondAngle = st.wSecond * 6.0f;

    // Draw hour hand (shortest, widest)
    DrawHand(g, fCenterX, fCenterY,
        50.0f * fScale, 5.0f * fScale, fHourAngle,
        Gdiplus::Color(255, 30, 30, 35));

    // Draw minute hand (longer, medium width)
    DrawHand(g, fCenterX, fCenterY,
        70.0f * fScale, 3.5f * fScale, fMinuteAngle,
        Gdiplus::Color(255, 30, 30, 35));

    // Draw second hand (longest, thinnest, red)
    DrawHand(g, fCenterX, fCenterY,
        75.0f * fScale, 1.5f * fScale, fSecondAngle,
        Gdiplus::Color(255, 180, 40, 40), false);

    // Draw counterweight on second hand
    float fCounterAngle = fSecondAngle + 180.0f;
    DrawHand(g, fCenterX, fCenterY,
        15.0f * fScale, 2.5f * fScale, fCounterAngle,
        Gdiplus::Color(255, 180, 40, 40), false);
}

void CAnalogClassicFace::DrawHand(Gdiplus::Graphics& g, float fCenterX, float fCenterY,
    float fLength, float fWidth, float fAngle,
    Gdiplus::Color color, bool bWithShadow)
{
    // Convert angle to radians (0 = up, clockwise)
    float fRadians = (fAngle - 90.0f) * (float)M_PI / 180.0f;
    float fCos = cosf(fRadians);
    float fSin = sinf(fRadians);

    float fEndX = fCenterX + fLength * fCos;
    float fEndY = fCenterY + fLength * fSin;

    // Draw shadow first
    if (bWithShadow)
    {
        Gdiplus::Pen shadowPen(Gdiplus::Color(40, 0, 0, 0), fWidth + 1.0f);
        shadowPen.SetStartCap(Gdiplus::LineCapRound);
        shadowPen.SetEndCap(Gdiplus::LineCapRound);
        g.DrawLine(&shadowPen, fCenterX + 2, fCenterY + 2, fEndX + 2, fEndY + 2);
    }

    // Draw the hand
    Gdiplus::Pen pen(color, fWidth);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&pen, fCenterX, fCenterY, fEndX, fEndY);
}

void CAnalogClassicFace::DrawCenterCap(Gdiplus::Graphics& g, int nWidth, int nHeight)
{
    float fCenterX = nWidth / 2.0f;
    float fCenterY = nHeight / 2.0f;
    float fScale = min(nWidth, nHeight) / 200.0f;
    float fCapRadius = 6.0f * fScale;

    // Shadow
    Gdiplus::SolidBrush shadowBrush(Gdiplus::Color(60, 0, 0, 0));
    g.FillEllipse(&shadowBrush,
        fCenterX - fCapRadius + 1, fCenterY - fCapRadius + 1,
        fCapRadius * 2, fCapRadius * 2);

    // Main cap
    Gdiplus::LinearGradientBrush capBrush(
        Gdiplus::PointF(fCenterX - fCapRadius, fCenterY - fCapRadius),
        Gdiplus::PointF(fCenterX + fCapRadius, fCenterY + fCapRadius),
        Gdiplus::Color(255, 70, 70, 75),
        Gdiplus::Color(255, 30, 30, 35));
    g.FillEllipse(&capBrush,
        fCenterX - fCapRadius, fCenterY - fCapRadius,
        fCapRadius * 2, fCapRadius * 2);

    // Highlight
    float fHighlightRadius = fCapRadius * 0.6f;
    Gdiplus::SolidBrush highlightBrush(Gdiplus::Color(80, 255, 255, 255));
    g.FillEllipse(&highlightBrush,
        fCenterX - fHighlightRadius - fCapRadius * 0.2f,
        fCenterY - fHighlightRadius - fCapRadius * 0.2f,
        fHighlightRadius * 2, fHighlightRadius * 2);

    // Red center dot (for second hand)
    float fDotRadius = 2.0f * fScale;
    Gdiplus::SolidBrush dotBrush(Gdiplus::Color(255, 180, 40, 40));
    g.FillEllipse(&dotBrush,
        fCenterX - fDotRadius, fCenterY - fDotRadius,
        fDotRadius * 2, fDotRadius * 2);
}
