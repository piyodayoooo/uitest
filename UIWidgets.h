#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <vector>
#include <string>
#include <memory>

namespace UIConfig {
    const int WINDOW_WIDTH = 400;
    const int WINDOW_HEIGHT = 530;
    const wchar_t* const WINDOW_TITLE = L"MODERN MENU SYSTEM";
    const wchar_t* const FONT_FILE = L"font.ttc";
}

class Animation {
public:
    float current = 0.0f;
    float target = 0.0f;
    float speed = 0.12f;
    void set(float t);
    void setImmediate(float t);
    void update();
};

class Widget {
public:
    virtual ~Widget() = default;
    virtual void update(float mx, float my, bool clicked, bool isDragging) = 0;
    virtual void render(Gdiplus::Graphics& g, Gdiplus::Font* fontBold, Gdiplus::Font* fontReg, Gdiplus::Font* fontLarge, float layerAlpha) = 0;
};

class CharPopAnim {
public:
    wchar_t ch;
    Animation scale;
    bool isRemoving = false;
    CharPopAnim(wchar_t c);
    void update();
};

class UIInputField : public Widget {
private:
    float x, y, w, h;
    std::wstring label;
    bool isFocused = false;
    bool isAllSelected = false;
    Animation hoverAnim;
    Animation focusAnim;
    Animation cursorAlphaAnim;
    Animation cursorXAnim;
    Animation selectionWidthAnim;
    float cursorTime = 0.0f;
    std::wstring& textRef;
    std::vector<CharPopAnim> charAnims;

public:
    UIInputField(std::wstring lb, float px, float py, float pw, float ph, std::wstring& tx);
    void update(float mx, float my, bool clicked, bool isDragging) override;
    void render(Gdiplus::Graphics& g, Gdiplus::Font* fontBold, Gdiplus::Font* fontReg, Gdiplus::Font* fontLarge, float layerAlpha) override;
    void clearSelection();
    void handleCharInput(wchar_t c);
    void selectAll();
    void pasteText(const std::wstring& pastedText);
    bool focused() const;
    void setFocused(bool f);
};

class UIScrollingNumber : public Widget {
private:
    float x, y;
    int& targetValue;
    std::wstring label;
    std::vector<Animation> digitAnims;
public:
    UIScrollingNumber(std::wstring lb, float px, float py, int& val);
    void updateDigits();
    void update(float mx, float my, bool clicked, bool isDragging) override;
    void render(Gdiplus::Graphics& g, Gdiplus::Font* fontBold, Gdiplus::Font* fontReg, Gdiplus::Font* fontLarge, float layerAlpha) override;
};

class UISlider : public Widget {
private:
    std::wstring label;
    int& targetValue;
    int minVal, maxVal;
    float x, y, w, h;
    Animation handleAnim;
    Animation hoverAnim;
    bool isSliding = false;
public:
    UISlider(std::wstring text, float x, float y, float w, float h, int minV, int maxV, int& valueRef);
    void update(float mx, float my, bool clicked, bool isDragging) override;
    void render(Gdiplus::Graphics& g, Gdiplus::Font* fontBold, Gdiplus::Font* fontReg, Gdiplus::Font* fontLarge, float layerAlpha) override;
};

class UISliderCard : public Widget {
private:
    float x, y, w, h;
    std::shared_ptr<UIScrollingNumber> scrollNum;
    std::shared_ptr<UISlider> innerSlider;
public:
    UISliderCard(std::wstring displayLabel, float px, float py, float pw, float ph, int minV, int maxV, int& valueRef);
    void update(float mx, float my, bool clicked, bool isDragging) override;
    void render(Gdiplus::Graphics& g, Gdiplus::Font* fontBold, Gdiplus::Font* fontReg, Gdiplus::Font* fontLarge, float layerAlpha) override;
};

class UIButton : public Widget {
private:
    float x, y, w, h;
    std::wstring label;
    Animation hoverAnim;
    bool wasClicked = false;
public:
    UIButton(std::wstring text, float px, float py, float pw, float ph);
    void update(float mx, float my, bool clicked, bool isDragging) override;
    void render(Gdiplus::Graphics& g, Gdiplus::Font* fontBold, Gdiplus::Font* fontReg, Gdiplus::Font* fontLarge, float layerAlpha) override;
    bool clicked() const;
};

class UIToggle : public Widget {
private:
    std::wstring label;
    bool& targetValue;
    float x, y, w, h;
    Animation hoverAnim;
    Animation toggleAnim;
    bool wasClickedLastFrame = false;
public:
    UIToggle(std::wstring text, float x, float y, float w, float h, bool& valueRef);
    void update(float mx, float my, bool clicked, bool isDragging) override;
    void render(Gdiplus::Graphics& g, Gdiplus::Font* fontBold, Gdiplus::Font* fontReg, Gdiplus::Font* fontLarge, float layerAlpha) override;
};

class UIHeader {
private:
    float x, y, w, h;
    float timeCount = 0.0f;
public:
    UIHeader(float x, float y, float w, float h);
    void update();
    void render(Gdiplus::Graphics& g, Gdiplus::Font* fontBold);
};