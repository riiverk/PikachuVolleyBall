#include "FinalResultScreen.h"
#include <algorithm>

FinalResultScreen::~FinalResultScreen() { Destroy(); }

bool FinalResultScreen::Create(HWND window, HINSTANCE instance)
{
    Destroy();
    window_ = window;
    font_ = CreateFontW(-17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Malgun Gothic");
    const HWND button = CreateWindowExW(0, L"BUTTON", L"방 나가기", WS_CHILD | BS_OWNERDRAW | WS_TABSTOP,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(LeaveButton)), instance, nullptr);
    if (!button) { Destroy(); return false; }
    SendMessageW(button, WM_SETFONT, reinterpret_cast<WPARAM>(font_ ? font_ : GetStockObject(DEFAULT_GUI_FONT)), FALSE);
    return true;
}

void FinalResultScreen::Destroy()
{
    if (window_)
        if (const HWND button = GetDlgItem(window_, LeaveButton)) DestroyWindow(button);
    if (font_) DeleteObject(font_);
    window_ = nullptr;
    font_ = nullptr;
}

void FinalResultScreen::Show()
{
    Layout();
    ShowWindow(GetDlgItem(window_, LeaveButton), SW_SHOW);
}

void FinalResultScreen::Hide() { ShowWindow(GetDlgItem(window_, LeaveButton), SW_HIDE); }

void FinalResultScreen::Layout() const
{
    if (!window_) return;
    RECT client{};
    GetClientRect(window_, &client);
    const int height = std::max(1L, client.bottom - GameConst::ChatPanelHeight);
    const RECT& rect = FinalResultLayout::Leave;
    const int x = MulDiv(rect.left, client.right, GameConst::WindowWidth);
    const int y = MulDiv(rect.top, height, GameConst::WindowHeight);
    const int right = MulDiv(rect.right, client.right, GameConst::WindowWidth);
    const int bottom = MulDiv(rect.bottom, height, GameConst::WindowHeight);
    MoveWindow(GetDlgItem(window_, LeaveButton), x, y, right - x, bottom - y, TRUE);
}

void FinalResultScreen::PaintButton(const DRAWITEMSTRUCT& item) const
{
    const int saved = SaveDC(item.hDC);
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    SetDCBrushColor(item.hDC, RGB(23, 35, 60));
    FillRect(item.hDC, &item.rcItem, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    RECT inside = item.rcItem;
    InflateRect(&inside, -3, -3);
    SetDCBrushColor(item.hDC, pressed ? RGB(231, 203, 56) : RGB(255, 236, 82));
    FillRect(item.hDC, &inside, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    RECT highlight = inside;
    highlight.bottom = highlight.top + 2;
    SetDCBrushColor(item.hDC, pressed ? RGB(196, 149, 46) : RGB(255, 247, 182));
    FillRect(item.hDC, &highlight, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    if (font_) SelectObject(item.hDC, font_);
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, RGB(23, 35, 60));
    if (pressed) OffsetRect(&inside, 1, 1);
    DrawTextW(item.hDC, L"방 나가기", -1, &inside, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    if (item.itemState & ODS_FOCUS) { InflateRect(&inside, -3, -3); DrawFocusRect(item.hDC, &inside); }
    RestoreDC(item.hDC, saved);
}
