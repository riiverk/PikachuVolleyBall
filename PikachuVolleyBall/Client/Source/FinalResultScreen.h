#pragma once
#include "Common.h"
#include <array>
#include <string>

struct FinalResult
{
    std::uint8_t stage = 0, winner = NO_PLAYER, myIndex = NO_PLAYER;
    std::array<std::uint8_t, GameConst::PlayerCount> scores{};
    std::array<std::wstring, GameConst::PlayerCount> names;
    GameOverReason reason = GameOverReason::Normal;
};

namespace FinalResultLayout
{
inline constexpr RECT Leave{475, 733, 685, 802};
}

class FinalResultScreen
{
public:
    enum Control { LeaveButton = 1301 };
    ~FinalResultScreen();
    bool Create(HWND window, HINSTANCE instance);
    void Destroy();
    void Show();
    void Hide();
    void Layout() const;
    void PaintButton(const DRAWITEMSTRUCT& item) const;
private:
    HWND window_ = nullptr;
    HFONT font_ = nullptr;
};
