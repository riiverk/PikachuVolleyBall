#pragma once
#include "Common.h"
#include <string>

class ConnectScreen
{
public:
    enum Control {
        IpLabel = 1001, ServerIp, RoomLabel, RoomNumber, NickLabel, Nickname, JoinButton, LocalPlayButton, Status,
        WaitingTitle, WaitingRoom, WaitingPlayer, WaitingOpponent, WaitingHint, LeaveButton
    };

    void LimitWindowSize(HWND window, MINMAXINFO& limits) const;
    bool Create(HWND window, HINSTANCE instance);
    void Layout(HWND window) const;
    void ShowWaiting(HWND window, bool matched, int roomNumber, const std::wstring& nickname);
    void ShowConnect(HWND window);
    void Hide(HWND window) const;
    void Paint(HWND window) const;
    HBRUSH PaintLabel(HDC dc) const;
    void PaintButton(const DRAWITEMSTRUCT& item) const;
    void Destroy(HWND window);

private:
    friend struct ConnectScreenTestAccess;
    void PaintContent(HDC dc, const RECT& client) const;
    HBITMAP sprites_ = nullptr;
    HBITMAP backdrop_ = nullptr;
    HFONT font_ = nullptr;
    bool waiting_ = false;
};
