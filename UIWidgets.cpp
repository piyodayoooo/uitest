#include "UIWidgets.h"
#include <cmath>
#include <algorithm>

using namespace Gdiplus;

void Animation::set(float t) { target = t; }
void Animation::setImmediate(float t) { target = current = t; }
void Animation::update() { current += (target - current) * speed; }

CharPopAnim::CharPopAnim(wchar_t c) { ch = c; scale.setImmediate(0.0f); scale.set(1.0f); }
void CharPopAnim::update() { scale.update(); }

UIInputField::UIInputField(std::wstring lb, float px, float py, float pw, float ph, std::wstring& tx)
    : label(lb), x(px), y(py), w(pw), h(ph), textRef(tx) {
    for (wchar_t c : textRef) charAnims.emplace_back(c);
    cursorAlphaAnim.setImmediate(0.0f);
    cursorXAnim.setImmediate(x + 12.0f);
    selectionWidthAnim.setImmediate(0.0f);
    cursorXAnim.speed = 0.25f;
}
void UIInputField::update(float mx, float my, bool clicked, bool isDragging) {
    bool isHover = (mx >= x && mx <= x + w && my >= y && my <= y + h);
    hoverAnim.set(isHover ? 1.0f : 0.0f);
    if (clicked) { isFocused = isHover; if (!isFocused) isAllSelected = false; }
    focusAnim.set(isFocused ? 1.0f : 0.0f);
    selectionWidthAnim.set(isAllSelected ? 1.0f : 0.0f);
    if (isFocused && !isAllSelected) { cursorTime += 0.07f; cursorAlphaAnim.set((sin(cursorTime) + 1.0f) * 0.5f); }
    else { cursorAlphaAnim.set(0.0f); }
    hoverAnim.update(); focusAnim.update(); cursorAlphaAnim.update(); selectionWidthAnim.update();
    charAnims.erase(std::remove_if(charAnims.begin(), charAnims.end(), [](const CharPopAnim& ca) { return ca.isRemoving && ca.scale.current <= 0.02f; }), charAnims.end());
    for (auto& a : charAnims) a.update();
}
void UIInputField::render(Graphics& g, Font* fontBold, Font* fontReg, Font* fontLarge, float layerAlpha) {
    int alpha = static_cast<int>(layerAlpha * (40 + hoverAnim.current * 20 + focusAnim.current * 30));
    SolidBrush bgBrush(Color(alpha, 255, 255, 255));
    GraphicsPath path;
    path.AddArc(x, y, 10.0f, 10.0f, 180.0f, 90.0f); path.AddArc(x + w - 10.0f, y, 10.0f, 10.0f, 270.0f, 90.0f);
    path.AddArc(x + w - 10.0f, y + h - 10.0f, 10.0f, 10.0f, 0.0f, 90.0f); path.AddArc(x, y + h - 10.0f, 10.0f, 10.0f, 90.0f, 90.0f);
    path.CloseFigure(); g.FillPath(&bgBrush, &path);
    int borderAlpha = static_cast<int>(layerAlpha * (100 + focusAnim.current * 155));
    int borderR = static_cast<int>(60 + focusAnim.current * (235 - 60));
    Pen edgePen(Color(borderAlpha, borderR, 125, 45), 1.5f); g.DrawPath(&edgePen, &path);
    if (!isFocused && textRef.empty()) {
        SolidBrush labelBrush(Color(static_cast<BYTE>(layerAlpha * 180), 70, 60, 55));
        g.DrawString(label.c_str(), -1, fontReg, PointF(x + 12.0f, y + 10.0f), &labelBrush);
    }
    float currentX = x + 12.0f; float actualCursorTargetX = currentX; float totalTextW = 0;
    for (const auto& ca : charAnims) { if (!ca.isRemoving) { std::wstring s(1, ca.ch); RectF bound; g.MeasureString(s.c_str(), -1, fontBold, PointF(0, 0), &bound); totalTextW += bound.Width * 0.95f; } }
    if (selectionWidthAnim.current > 0.001f) {
        float progress = selectionWidthAnim.current;
        SolidBrush selectBrush(Color(static_cast<BYTE>(layerAlpha * 120), 0, 120, 215));
        g.FillRectangle(&selectBrush, x + 10.0f, y + 6.0f, (totalTextW + 4.0f) * progress, h - 12.0f);
    }
    for (const auto& ca : charAnims) {
        std::wstring s(1, ca.ch); RectF bound; g.MeasureString(s.c_str(), -1, fontBold, PointF(0, 0), &bound);
        float charW = bound.Width * 0.95f; float scl = ca.scale.current;
        if (!ca.isRemoving) actualCursorTargetX += charW;
        Matrix matOrig; g.GetTransform(&matOrig); Matrix matChar;
        matChar.Translate(currentX + charW / 2.0f, y + h / 2.0f); matChar.Scale(scl, scl); matChar.Translate(-(currentX + charW / 2.0f), -(y + h / 2.0f));
        g.MultiplyTransform(&matChar);
        int textAlpha = static_cast<int>(layerAlpha * (ca.isRemoving ? (scl * 255) : 255));
        float charPositionRatio = (currentX - (x + 10.0f)) / (totalTextW > 0 ? totalTextW : 1.0f);
        bool isCharSelected = (selectionWidthAnim.current >= charPositionRatio);
        int tr = static_cast<int>(60 + (isCharSelected ? (255 - 60) * selectionWidthAnim.current : 0));
        int tg = static_cast<int>(50 + (isCharSelected ? (255 - 50) * selectionWidthAnim.current : 0));
        int tb = static_cast<int>(45 + (isCharSelected ? (255 - 45) * selectionWidthAnim.current : 0));
        SolidBrush dynamicTextBrush(Color(textAlpha, tr, tg, tb));
        g.DrawString(s.c_str(), -1, fontBold, PointF(currentX, y + (h - bound.Height) / 2.0f), &dynamicTextBrush);
        g.SetTransform(&matOrig); currentX += charW * scl;
    }
    cursorXAnim.set(actualCursorTargetX); cursorXAnim.update();
    if ((isFocused && !isAllSelected) || cursorAlphaAnim.current > 0.01f) {
        int curAlpha = static_cast<int>(layerAlpha * (100 + cursorAlphaAnim.current * 155));
        SolidBrush cursorBrush(Color(curAlpha, borderR, 125, 45));
        float cursorWidth = 1.5f + (cursorAlphaAnim.current * 1.0f); float cursorPadding = 8.0f + (1.0f - cursorAlphaAnim.current) * 2.0f;
        g.FillRectangle(&cursorBrush, cursorXAnim.current, y + cursorPadding, cursorWidth, h - (cursorPadding * 2.0f));
    }
}
void UIInputField::clearSelection() { isAllSelected = false; }
void UIInputField::handleCharInput(wchar_t c) {
    if (!isFocused) return;
    cursorAlphaAnim.setImmediate(1.0f);
    if (isAllSelected && (c == L'\b' || c >= 32)) { for (auto& ca : charAnims) { ca.isRemoving = true; ca.scale.set(0.0f); } textRef.clear(); isAllSelected = false; if (c == L'\b') return; }
    if (c == L'\b') { auto it = std::find_if(charAnims.rbegin(), charAnims.rend(), [](const CharPopAnim& ca) { return !ca.isRemoving; }); if (it != charAnims.rend()) { if (!textRef.empty()) textRef.pop_back(); it->isRemoving = true; it->scale.set(0.0f); } }
    else if (c >= 32) { textRef += c; charAnims.emplace_back(c); }
}
void UIInputField::selectAll() { if (isFocused) isAllSelected = true; }
void UIInputField::pasteText(const std::wstring& pastedText) {
    if (!isFocused) return;
    if (isAllSelected) { charAnims.clear(); textRef.clear(); isAllSelected = false; }
    for (wchar_t c : pastedText) { if (c >= 32) { textRef += c; charAnims.emplace_back(c); } }
}
bool UIInputField::focused() const { return isFocused; }
void UIInputField::setFocused(bool f) { isFocused = f; if (!f) isAllSelected = false; }

UIScrollingNumber::UIScrollingNumber(std::wstring lb, float px, float py, int& val) : label(lb), x(px), y(py), targetValue(val) { updateDigits(); }
void UIScrollingNumber::updateDigits() {
    std::wstring str = std::to_wstring(targetValue);
    while (digitAnims.size() < str.length()) { Animation a; a.speed = 0.2f; if (!digitAnims.empty()) a.current = a.target = digitAnims.back().target; digitAnims.push_back(a); }
    while (digitAnims.size() > str.length()) digitAnims.pop_back();
    for (size_t i = 0; i < str.length(); ++i) digitAnims[i].set(static_cast<float>(str[i] - L'0'));
}
void UIScrollingNumber::update(float mx, float my, bool clicked, bool isDragging) { updateDigits(); for (auto& a : digitAnims) a.update(); }
void UIScrollingNumber::render(Graphics& g, Font* fontBold, Font* fontReg, Font* fontLarge, float layerAlpha) {
    SolidBrush textBrush(Color(static_cast<BYTE>(layerAlpha * 255), 50, 40, 30)); g.DrawString(label.c_str(), -1, fontBold, PointF(x, y), &textBrush);
    RectF lbBound; g.MeasureString(label.c_str(), -1, fontBold, PointF(x, y), &lbBound); float currentX = x + lbBound.Width + 6.0f;
    for (size_t i = 0; i < digitAnims.size(); ++i) {
        float val = digitAnims[i].current; int num1 = static_cast<int>(val) % 10; int num2 = (num1 + 1) % 10; float off = val - static_cast<int>(val);
        RectF digitRect(currentX, y - 2.0f, 18.0f, 22.0f); Region reg(digitRect); g.SetClip(&reg);
        std::wstring n1 = std::to_wstring(num1); std::wstring n2 = std::to_wstring(num2);
        g.DrawString(n1.c_str(), -1, fontBold, PointF(currentX, y - off * 22.0f), &textBrush); g.DrawString(n2.c_str(), -1, fontBold, PointF(currentX, y + 22.0f - off * 22.0f), &textBrush);
        g.ResetClip(); currentX += 14.0f;
    }
}

UISlider::UISlider(std::wstring text, float x, float y, float w, float h, int minV, int maxV, int& valueRef) : label(text), minVal(minV), maxVal(maxV), targetValue(valueRef), x(x), y(y), w(w), h(h) {
    float currentPct = static_cast<float>(targetValue - minVal) / (maxVal - minVal); handleAnim.setImmediate(x + 15.0f + (currentPct * (w - 30.0f)));
}
void UISlider::update(float mx, float my, bool clicked, bool isDragging) {
    bool isHover = (mx >= x && mx <= x + w && my >= y && my <= y + h); hoverAnim.set((isHover || isSliding) ? 1.0f : 0.0f);
    if (isHover && clicked) isSliding = true; if (!isDragging) isSliding = false;
    if (isSliding) { float pct = (mx - (x + 15.0f)) / (w - 30.0f); pct = (std::max)(0.0f, (std::min)(1.0f, pct)); targetValue = minVal + static_cast<int>(pct * (maxVal - minVal)); }
    float p = static_cast<float>(targetValue - minVal) / (maxVal - minVal); handleAnim.set(x + 15.0f + (p * (w - 30.0f))); handleAnim.update(); hoverAnim.update();
}
void UISlider::render(Graphics& g, Font* fontBold, Font* fontReg, Font* fontLarge, float layerAlpha) {
    float barY = y + (h / 2.0f) + 8.0f, barW = w - 30.0f;
    Pen bgPen(Color(static_cast<BYTE>(layerAlpha * 80), 160, 150, 140), 4.0f); g.DrawLine(&bgPen, x + 15.0f, barY, x + 15.0f + barW, barY);
    Pen fillPen(Color(static_cast<BYTE>(layerAlpha * 255), 235, 115, 40), 4.0f); g.DrawLine(&fillPen, x + 15.0f, barY, handleAnim.current, barY);
    float size = 12.0f + (hoverAnim.current * 4.0f);
    SolidBrush handleBrush(Color(static_cast<BYTE>(layerAlpha * 255), 235, 115, 40)); g.FillEllipse(&handleBrush, handleAnim.current - size / 2.0f, barY - size / 2.0f, size, size);
}

UISliderCard::UISliderCard(std::wstring displayLabel, float px, float py, float pw, float ph, int minV, int maxV, int& valueRef) : x(px), y(py), w(pw), h(ph) {
    scrollNum = std::make_shared<UIScrollingNumber>(displayLabel, x + 15.0f, y + 12.0f, valueRef);
    innerSlider = std::make_shared<UISlider>(L"", x, y + 15.0f, w, h - 15.0f, minV, maxV, valueRef);
}
void UISliderCard::update(float mx, float my, bool clicked, bool isDragging) { scrollNum->update(mx, my, clicked, isDragging); innerSlider->update(mx, my, clicked, isDragging); }
void UISliderCard::render(Graphics& g, Font* fontBold, Font* fontReg, Font* fontLarge, float layerAlpha) {
    GraphicsPath path; path.AddArc(x, y, 16.0f, 16.0f, 180.0f, 90.0f); path.AddArc(x + w - 16.0f, y, 16.0f, 16.0f, 270.0f, 90.0f); path.AddArc(x + w - 16.0f, y + h - 16.0f, 16.0f, 16.0f, 0.0f, 90.0f); path.AddArc(x, y + h - 16.0f, 16.0f, 16.0f, 90.0f, 90.0f); path.CloseFigure();
    SolidBrush bgBrush(Color(static_cast<BYTE>(layerAlpha * 40), 255, 255, 255)); g.FillPath(&bgBrush, &path);
    Pen edgePen(Color(static_cast<BYTE>(layerAlpha * 45), 60, 40, 30), 1.0f); g.DrawPath(&edgePen, &path);
    scrollNum->render(g, fontBold, fontReg, fontLarge, layerAlpha); innerSlider->render(g, fontBold, fontReg, fontLarge, layerAlpha);
}

UIButton::UIButton(std::wstring text, float px, float py, float pw, float ph) : label(text), x(px), y(py), w(pw), h(ph) {}
void UIButton::update(float mx, float my, bool clicked, bool isDragging) {
    bool isHover = (mx >= x && mx <= x + w && my >= y && my <= y + h); hoverAnim.set(isHover ? 1.0f : 0.0f); hoverAnim.update(); wasClicked = (isHover && clicked);
}
void UIButton::render(Graphics& g, Font* fontBold, Font* fontReg, Font* fontLarge, float layerAlpha) {
    int alpha = static_cast<int>(layerAlpha * (200 + hoverAnim.current * 55)); SolidBrush bgBrush(Color(alpha, 235, 125, 40));
    GraphicsPath path; path.AddArc(x, y, 10.0f, 10.0f, 180.0f, 90.0f); path.AddArc(x + w - 10.0f, y, 10.0f, 10.0f, 270.0f, 90.0f); path.AddArc(x + w - 10.0f, y + h - 10.0f, 10.0f, 10.0f, 0.0f, 90.0f); path.AddArc(x, y + h - 10.0f, 10.0f, 10.0f, 90.0f, 90.0f); path.CloseFigure(); g.FillPath(&bgBrush, &path);
    SolidBrush textBrush(Color(static_cast<BYTE>(layerAlpha * 255), 255, 255, 255)); StringFormat format; format.SetAlignment(StringAlignmentCenter); format.SetLineAlignment(StringAlignmentCenter); g.DrawString(label.c_str(), -1, fontBold, RectF(x, y, w, h), &format, &textBrush);
}
bool UIButton::clicked() const { return wasClicked; }

UIToggle::UIToggle(std::wstring text, float x, float y, float w, float h, bool& valueRef) : label(text), targetValue(valueRef), x(x), y(y), w(w), h(h) { toggleAnim.setImmediate(targetValue ? 1.0f : 0.0f); }
void UIToggle::update(float mx, float my, bool clicked, bool isDragging) {
    bool isHover = (mx >= x && mx <= x + w && my >= y && my <= y + h); hoverAnim.set(isHover ? 1.0f : 0.0f);
    if (isHover && clicked && !wasClickedLastFrame) targetValue = !targetValue; wasClickedLastFrame = clicked;
    toggleAnim.set(targetValue ? 1.0f : 0.0f); hoverAnim.update(); toggleAnim.update();
}
void UIToggle::render(Graphics& g, Font* fontBold, Font* fontReg, Font* fontLarge, float layerAlpha) {
    int r = static_cast<int>(255 - (toggleAnim.current * 15)), gr = static_cast<int>(255 - (toggleAnim.current * 70)), b = static_cast<int>(255 - (toggleAnim.current * 150));
    int alpha = static_cast<int>(layerAlpha * (40 + hoverAnim.current * 30 + toggleAnim.current * 40));
    GraphicsPath path; path.AddArc(x, y, 16.0f, 16.0f, 180.0f, 90.0f); path.AddArc(x + w - 16.0f, y, 16.0f, 16.0f, 270.0f, 90.0f); path.AddArc(x + w - 16.0f, y + h - 16.0f, 16.0f, 16.0f, 0.0f, 90.0f); path.AddArc(x, y + h - 16.0f, 16.0f, 16.0f, 90.0f, 90.0f); path.CloseFigure();
    SolidBrush bgBrush(Color(alpha, r, gr, b)); g.FillPath(&bgBrush, &path);
    SolidBrush textBrush(Color(static_cast<BYTE>(layerAlpha * 255), 50, 40, 30)); g.DrawString(label.c_str(), -1, fontBold, PointF(x + 15.0f, y + (h - 18.0f) / 2.0f), &textBrush);
    float swW = 44.0f, swH = 22.0f; float swX = x + w - swW - 15.0f; float swY = y + (h - swH) / 2.0f;
    int swR = static_cast<int>(180 + (toggleAnim.current * (235 - 180))); SolidBrush swBrush(Color(static_cast<BYTE>(layerAlpha * 255), swR, 125, 45));
    g.FillEllipse(&swBrush, swX, swY, swH, swH); g.FillEllipse(&swBrush, swX + swW - swH, swY, swH, swH); g.FillRectangle(&swBrush, swX + swH / 2.0f, swY, swW - swH, swH);
    float knobX = swX + 2.0f + (toggleAnim.current * (swW - swH)); SolidBrush knobBrush(Color(static_cast<BYTE>(layerAlpha * 255), 255, 255, 255)); g.FillEllipse(&knobBrush, knobX, swY + 2.0f, swH - 4.0f, swH - 4.0f);
}

UIHeader::UIHeader(float x, float y, float w, float h) : x(x), y(y), w(w), h(h) {}
void UIHeader::update() { timeCount += 0.02f; }
void UIHeader::render(Graphics& g, Font* fontBold) {
    LinearGradientBrush grad1(PointF(x, y), PointF(x + w, y + h), Color(255, 240, 125, 45), Color(255, 254, 238, 224));
    g.FillRectangle(&grad1, x, y, w, h);

    float pulseX = x + w / 2.0f + sin(timeCount * 1.1f) * 160.0f + cos(timeCount * 0.4f) * 50.0f;
    float pulseY = y + h / 2.0f + cos(timeCount * 0.9f) * 200.0f + sin(timeCount * 0.6f) * 40.0f;

    GraphicsPath radialPath;
    radialPath.AddEllipse(-360.0f, -360.0f, 720.0f, 720.0f);

    PathGradientBrush pgb(&radialPath);
    Color centerColor(160, 255, 200, 130); 
    int count = 1;
    Color edgeColor(0, 255, 255, 255);  
    pgb.SetCenterColor(centerColor);
    pgb.SetSurroundColors(&edgeColor, &count);

    Matrix brushMatrix;
    brushMatrix.Translate(pulseX, pulseY);
    pgb.SetTransform(&brushMatrix);

    g.FillRectangle(&pgb, x, y, w, h);

    GraphicsPath vignettePath;
    vignettePath.AddRectangle(RectF(x, y, w, h));
    PathGradientBrush vgb(&vignettePath);
    vgb.SetCenterColor(Color(0, 0, 0, 0));
    int edgeCount = 1;
    Color vEdge(22, 15, 8, 4);
    vgb.SetSurroundColors(&vEdge, &edgeCount);
    g.FillRectangle(&vgb, x, y, w, h);

    SolidBrush titleBarBg(Color(25, 0, 0, 0));
    g.FillRectangle(&titleBarBg, x, y, w, 40.0f);
    SolidBrush titleTextBrush(Color(255, 60, 48, 42));
    g.DrawString(UIConfig::WINDOW_TITLE, -1, fontBold, PointF(x + 15.0f, y + 13.0f), &titleTextBrush);
    g.DrawString(L"X", -1, fontBold, PointF(x + w - 30.0f, y + 11.0f), &titleTextBrush);
}