#pragma once
#include "GameConst.h"
#include "Protocol.h"
#include "PlayerInput.h"
#include <array>
#include <vector>

struct GameEvent
{
    EventKind kind;
    std::uint8_t who;
    std::uint8_t score[GameConst::PlayerCount]{}; // Score immediately after this event.
};

class GameWorld
{
public:
    GameWorld();
    void Reset(int stage, int serveSide);
    void Update(const std::uint8_t inputs[GameConst::PlayerCount]);
    void ApplyInputs(const std::uint8_t inputs[GameConst::PlayerCount]);
    const PlayerInput& GetPlayerInput(int index) const;
    void UpdateBall();
    void ResetBall(int serveSide);
    void CheckScore();
    // Copy the current packet on the same thread that advances this world.
    void FillState(GameStatePacket& out) const;
    // Drain events in the order they were recorded on the world thread.
    std::vector<GameEvent> PopEvents();
    bool IsStageOver() const;
    int GetLoser() const; // Returns -1 until a player reaches the winning score.
private:
    friend struct GameWorldTestAccess;
    struct PlayerRuntime
    {
        PlayerInput input{};
        int velocityY = 0;
        int walkTicks = 0;
        int slideCount = 0;
        int slideDirection = 0;
    };

    void UpdateBall(const PlayerState (&previousPlayers)[GameConst::PlayerCount]);
    void StartSlides();
    void ResetPlayers();
    void UpdatePlayers(const PlayerState (&previousPlayers)[GameConst::PlayerCount]);
    static void UpdatePlayerFrame(PlayerState& player, PlayerRuntime& runtime, const PlayerState& previous);
    GameStatePacket state_{};
    std::vector<GameEvent> events_;
    std::array<PlayerRuntime, GameConst::PlayerCount> players_{};
    std::array<std::uint8_t, GameConst::PlayerCount> scores_{};
    int stage_ = 1;
    int serveSide_ = 0;
};
