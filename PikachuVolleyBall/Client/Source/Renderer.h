#pragma once
#include "Common.h"
#include <array>
struct StageResult;
struct FinalResult;

// Online renderer for server game states.
class Renderer
{
public:
    Renderer() = default;
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool Initialize(HWND window);
    // GAME_STATE has no stage field; GameClient supplies the latest GAME_START stage.
    void Render(const GameStatePacket& state, std::array<std::uint8_t, GameConst::PlayerCount> scores = {},
        int bottomInset = 0, const StageResult* result = nullptr, const FinalResult* finalResult = nullptr,
        std::uint8_t stage = 1, std::uint64_t sceneryTimeMs = 0);
    void Shutdown();

private:
    friend struct RendererTestAccess;

    void DrawPlayer(const PlayerState& player, int side);
    void DrawAwakeningWarning(const PlayerState& player, int side);
    void DrawStageResult(const StageResult& result, const GameStatePacket& state);
    void DrawFinalResult(const FinalResult& result, const GameStatePacket& state);
    void UpdateBallRotation(const GameStatePacket& state);
    void UpdateSpikeTrail(const GameStatePacket& state);
    void DrawSpikeTrail();

    std::uint32_t lastBallTick_ = 0;
    int ballDirection_ = 0;
    int ballRotationMs_ = 0;
    int ballFrame_ = 0;

    struct TrailPoint { double x, y; };
    std::array<TrailPoint, 8> spikeTrail_{};
    std::size_t spikeTrailCount_ = 0;
    std::uint32_t lastSpikeTick_ = 0;

    HWND window_ = nullptr;
    HDC backBufferDC_ = nullptr;
    HBITMAP backBuffer_ = nullptr;
    HGDIOBJ originalBackBuffer_ = nullptr;
    HDC spriteDC_ = nullptr;
    HBITMAP spriteSheet_ = nullptr;
    HGDIOBJ originalSprite_ = nullptr;
    HBITMAP warning_ = nullptr;
    HDC mirroredSpriteDC_ = nullptr;
    HBITMAP mirroredSprite_ = nullptr;
    HGDIOBJ originalMirroredSprite_ = nullptr;
    HDC shadeDC_ = nullptr;
    HBITMAP shade_ = nullptr;
    HGDIOBJ originalShade_ = nullptr;
    std::array<HFONT, 4> resultFonts_{};
    std::array<HFONT, 3> finalFonts_{};
};
