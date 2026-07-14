#include <windows.h>
#include <gdiplus.h>
#include <vector>
#include <memory>
#include <string>
#include <cmath>
#include <algorithm>

#include "ResourceFont.h"
#include "UIWidgets.h"

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(linker, "/subsystem:\"windows\" /entry:\"mainCRTStartup\"")

using namespace Gdiplus;

bool g_isLicensed = false;

class UltimateFluidUI {
private:
    HWND hWnd;
    std::shared_ptr<UIHeader> header;
    std::vector<std::shared_ptr<Widget>> settingsWidgets;
    std::vector<std::shared_ptr<Widget>> licenseWidgets;
    std::wstring licenseInput = L"";
    std::shared_ptr<UIButton> verifyBtn;
    std::shared_ptr<UIInputField> licenseField;

    bool isToggle = true, isstrafe = false, ismotioncheck = true, issnaptap = true;

    int CPS_Rate = 150;
    int FOV_Value = 90;
    int Smoothness = 20; 

    Animation windowScaleAnim;
    Animation licenseAlphaAnim;
    Animation notificationAnim;
    int notificationTimer = 0;
    bool isClosing = false;
    float winBaseX = 400.0f, winBaseY = 300.0f; float winTargetX = 400.0f, winTargetY = 300.0f;
    bool isWindowDragging = false; POINT dragStartMousePos;
    PrivateFontCollection* pFontCollection = nullptr;
    Font* fontBold = nullptr, * fontReg = nullptr, * fontLarge = nullptr;
    bool isLeftMouseClicked = false, isMousePressed = false;
    GdiplusStartupInput gdiplusStartupInput; ULONG_PTR gdiplusToken;

public:
    UltimateFluidUI() { hWnd = NULL; }
    ~UltimateFluidUI() { delete fontBold; delete fontReg; delete fontLarge; delete pFontCollection; GdiplusShutdown(gdiplusToken); }

    void InitUI(HWND hwnd) {
        hWnd = hwnd; GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL); LoadEmbeddedFont(); SetTimer(hWnd, 1, 1, NULL);
        windowScaleAnim.current = 0.01f; windowScaleAnim.set(1.0f);
        licenseAlphaAnim.setImmediate(1.0f); notificationAnim.setImmediate(0.0f);

        header = std::make_shared<UIHeader>(0, 0, UIConfig::WINDOW_WIDTH, UIConfig::WINDOW_HEIGHT);

        licenseField = std::make_shared<UIInputField>(L"Enter License Key...", 40.0f, 220.0f, 320.0f, 45.0f, licenseInput);
        verifyBtn = std::make_shared<UIButton>(L"VERIFY LICENSE", 100.0f, 285.0f, 200.0f, 40.0f);
        licenseWidgets.push_back(licenseField); licenseWidgets.push_back(verifyBtn);

        settingsWidgets.push_back(std::make_shared<UIToggle>(L"Toggle Mode", 30.0f, 65.0f, 340.0f, 50.0f, isToggle));
        settingsWidgets.push_back(std::make_shared<UIToggle>(L"Strafe", 30.0f, 130.0f, 340.0f, 50.0f, isstrafe));
        settingsWidgets.push_back(std::make_shared<UIToggle>(L"Motion Check", 30.0f, 195.0f, 340.0f, 50.0f, ismotioncheck));
        settingsWidgets.push_back(std::make_shared<UIToggle>(L"Snap Tap", 30.0f, 260.0f, 340.0f, 50.0f, issnaptap));

        settingsWidgets.push_back(std::make_shared<UISliderCard>(L"CPS Rate:", 30.0f, 325.0f, 340.0f, 75.0f, 0, 300, CPS_Rate));

        // settingsWidgets.push_back(std::make_shared<UISliderCard>(L"CPS Rate:", 30.0f, 410.0f, 340.0f, 75.0f, 60, 120, FOV_Value));
    }

    void VerifyLicenseBackground(std::wstring licenseKey) {
        if (licenseKey == L"LIC-1234") {
            g_isLicensed = true; licenseField->setFocused(false);
            notificationAnim.set(1.0f); notificationTimer = 100;
        }
    }

    void OnTimer() {
        if (isWindowDragging) {
            if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000)) {
                POINT cm; GetCursorPos(&cm);
                winTargetX += (cm.x - dragStartMousePos.x); winTargetY += (cm.y - dragStartMousePos.y); dragStartMousePos = cm;
            }
            else { isWindowDragging = false; ReleaseCapture(); }
        }
        winBaseX += (winTargetX - winBaseX) * 0.16f; winBaseY += (winTargetY - winBaseY) * 0.16f;
        windowScaleAnim.update(); licenseAlphaAnim.update(); notificationAnim.update(); header->update();

        if (notificationTimer > 0) {
            notificationTimer--;
            if (notificationTimer == 0) { notificationAnim.set(0.0f); licenseAlphaAnim.set(0.0f); }
        }

        float scale = windowScaleAnim.current;
        int curW = static_cast<int>(UIConfig::WINDOW_WIDTH * scale), curH = static_cast<int>(UIConfig::WINDOW_HEIGHT * scale);
        int curX = static_cast<int>(winBaseX + (UIConfig::WINDOW_WIDTH - curW) / 2.0f), curY = static_cast<int>(winBaseY + (UIConfig::WINDOW_HEIGHT - curH) / 2.0f);
        SetWindowRgn(hWnd, CreateRoundRectRgn(0, 0, curW + 1, curH + 1, static_cast<int>(24 * scale), static_cast<int>(24 * scale)), FALSE);
        MoveWindow(hWnd, curX, curY, curW, curH, FALSE);

        if (isClosing && windowScaleAnim.current <= 0.05f) PostQuitMessage(0);

        POINT p; GetCursorPos(&p); ScreenToClient(hWnd, &p);
        if (licenseAlphaAnim.current < 0.5f) {
            for (auto& w : settingsWidgets) w->update(p.x / scale, p.y / scale, isLeftMouseClicked, isMousePressed);
        }
        else {
            for (auto& w : licenseWidgets) w->update(p.x / scale, p.y / scale, isLeftMouseClicked, isMousePressed);
            if (verifyBtn->clicked()) VerifyLicenseBackground(licenseInput);
        }
        isLeftMouseClicked = false; InvalidateRect(hWnd, NULL, FALSE);
    }

    void OnPaint(HDC hdc) {
        float scale = windowScaleAnim.current;
        int curW = static_cast<int>(UIConfig::WINDOW_WIDTH * scale), curH = static_cast<int>(UIConfig::WINDOW_HEIGHT * scale);
        HDC mDC = CreateCompatibleDC(hdc); HBITMAP mBM = CreateCompatibleBitmap(hdc, curW, curH); SelectObject(mDC, mBM);
        Graphics g(mDC); g.SetSmoothingMode(SmoothingModeAntiAlias);

        float t = licenseAlphaAnim.current;
        g.Clear(Color(255, static_cast<int>(254 + (240 - 254) * t), static_cast<int>(240 + (235 - 240) * t), static_cast<int>(228 + (230 - 228) * t)));
        g.ScaleTransform(scale, scale); header->render(g, fontBold);

        if (t > 0.001f) {
            Matrix orig; g.GetTransform(&orig); g.TranslateTransform(0, (1.0f - t) * 40.0f);
            SolidBrush textBrush(Color(static_cast<BYTE>(t * 255), 60, 50, 45));
            g.DrawString(L"License required", -1, fontLarge, PointF(100, 130), &textBrush);
            g.DrawString(L"Please enter your key to access settings.", -1, fontReg, PointF(65, 175), &textBrush);
            for (auto& w : licenseWidgets) w->render(g, fontBold, fontReg, fontLarge, t);
            g.SetTransform(&orig);
        }

        if (t < 0.999f) {
            float st = 1.0f - t;
            Matrix orig; g.GetTransform(&orig); g.TranslateTransform(0, (1.0f - st) * -40.0f);
            for (auto& w : settingsWidgets) w->render(g, fontBold, fontReg, fontLarge, st);
            g.SetTransform(&orig);
        }

        if (notificationAnim.current > 0.001f) {
            float ny = -60.0f + (notificationAnim.current * 110.0f);
            SolidBrush nBg(Color(240, 46, 204, 113));
            g.FillRectangle(&nBg, 120.0f, ny, 160.0f, 40.0f);
            SolidBrush nTx(Color(255, 255, 255, 255)); StringFormat sf; sf.SetAlignment(StringAlignmentCenter); sf.SetLineAlignment(StringAlignmentCenter);
            g.DrawString(L"Success!", -1, fontBold, RectF(120, ny, 160, 40), &sf, &nTx);
        }

        BitBlt(hdc, 0, 0, curW, curH, mDC, 0, 0, SRCCOPY); DeleteObject(mBM); DeleteDC(mDC);
    }

    void OnLButtonDown() {
        POINT p; GetCursorPos(&p); ScreenToClient(hWnd, &p); float sc = windowScaleAnim.current;
        float rx = p.x / sc, ry = p.y / sc;
        if (rx >= (UIConfig::WINDOW_WIDTH - 40) && rx <= UIConfig::WINDOW_WIDTH && ry >= 0 && ry <= 40) { isClosing = true; windowScaleAnim.set(0.01f); }
        else if (ry >= 0 && ry <= 40 && rx >= 0 && rx < (UIConfig::WINDOW_WIDTH - 40)) { isWindowDragging = true; GetCursorPos(&dragStartMousePos); SetCapture(hWnd); }
        else { isLeftMouseClicked = true; isMousePressed = true; }
    }
    void OnLButtonUp() { if (isWindowDragging) { isWindowDragging = false; ReleaseCapture(); } isMousePressed = false; }
    void OnChar(wchar_t c) { if (licenseAlphaAnim.current > 0.5f && c != 1) licenseField->handleCharInput(c); }
    void OnKeyDown(WPARAM wp) {
        if (licenseAlphaAnim.current > 0.5f && licenseField->focused()) {
            if (wp == 'A' && (GetKeyState(VK_CONTROL) & 0x8000)) licenseField->selectAll();
            else if (wp == 'V' && (GetKeyState(VK_CONTROL) & 0x8000)) {
                if (OpenClipboard(hWnd)) {
                    HANDLE hD = GetClipboardData(CF_UNICODETEXT);
                    if (hD) { wchar_t* pT = (wchar_t*)GlobalLock(hD); if (pT) licenseField->pasteText(pT); GlobalUnlock(hD); }
                    CloseClipboard();
                }
            }
            else if (wp != VK_CONTROL && wp != VK_BACK) licenseField->clearSelection();
        }
    }

private:
    void LoadEmbeddedFont() {
        pFontCollection = new PrivateFontCollection();
        Status status = pFontCollection->AddFontFile(UIConfig::FONT_FILE);
        if (status != Status::Ok) {
            std::wstring fb = L"../" + std::wstring(UIConfig::FONT_FILE);
            status = pFontCollection->AddFontFile(fb.c_str());
        }
        if (status == Status::Ok && pFontCollection->GetFamilyCount() > 0) {
            int numFamilies = pFontCollection->GetFamilyCount();
            std::unique_ptr<FontFamily[]> fams(new FontFamily[numFamilies]);
            int numFound = 0; pFontCollection->GetFamilies(numFamilies, fams.get(), &numFound);
            if (numFound > 0) {
                fontBold = new Font(&fams[0], 11.0f, FontStyleBold, UnitPixel);
                fontReg = new Font(&fams[0], 10.0f, FontStyleRegular, UnitPixel);
                fontLarge = new Font(&fams[0], 13.0f, FontStyleBold, UnitPixel);
                return;
            }
        }
        FontFamily df(L"Arial");
        fontBold = new Font(&df, 11.0f, FontStyleBold, UnitPixel); fontReg = new Font(&df, 10.0f, FontStyleRegular, UnitPixel); fontLarge = new Font(&df, 13.0f, FontStyleBold, UnitPixel);
    }
};

UltimateFluidUI uiMain;
LRESULT CALLBACK WndProc(HWND hwnd, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CREATE: uiMain.InitUI(hwnd); break;
    case WM_LBUTTONDOWN: uiMain.OnLButtonDown(); break;
    case WM_LBUTTONUP: uiMain.OnLButtonUp(); break;
    case WM_TIMER: uiMain.OnTimer(); break;
    case WM_PAINT: { PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps); uiMain.OnPaint(hdc); EndPaint(hwnd, &ps); break; }
    case WM_CHAR: uiMain.OnChar((wchar_t)wp); break;
    case WM_KEYDOWN: uiMain.OnKeyDown(wp); break;
    case WM_DESTROY: PostQuitMessage(0); break;
    default: return DefWindowProc(hwnd, m, wp, lp);
    }
    return 0;
}

int main() {
    HINSTANCE hi = GetModuleHandle(NULL); WNDCLASS wc = {}; wc.lpfnWndProc = WndProc; wc.hInstance = hi;
    wc.lpszClassName = L"UltimateFluidUI_V14_Fixed"; wc.hCursor = LoadCursor(NULL, IDC_ARROW); RegisterClass(&wc);
    HWND hw = CreateWindowEx(0, wc.lpszClassName, L"Modern Menu", WS_POPUP | WS_VISIBLE, 400, 300, UIConfig::WINDOW_WIDTH, UIConfig::WINDOW_HEIGHT, NULL, NULL, hi, NULL);
    MSG mg; while (GetMessage(&mg, NULL, 0, 0)) { TranslateMessage(&mg); DispatchMessage(&mg); }
    return 0;
}