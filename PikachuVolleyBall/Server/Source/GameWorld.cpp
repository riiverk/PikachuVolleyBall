#include "GameWorld.h"
#include "PlayerMovement.h"
#include "BallPhysics.h"
#include <algorithm>
#include <stdexcept>

GameWorld::GameWorld()
{
    Reset(1, 0);
}

void GameWorld::Reset(int stage, int serveSide)
{
    if (stage < 1 || stage > GameConst::StageCount) throw std::out_of_range("stage");
    if (serveSide < 0 || serveSide >= GameConst::PlayerCount) throw std::out_of_range("serve side");

    // Read the previous result before clearing the scores. Serve side is independent.
    std::uint8_t awakened[GameConst::PlayerCount]{};
    if (stage == 2)
    {
        if (stage_ == 1)
        {
            const int loser = GetLoser();
            if (loser >= 0) awakened[loser] = 1;
        }
        else if (stage_ == 2)
        {
            // Resetting the same second stage keeps the first-stage loser's awakening.
            for (int i = 0; i < GameConst::PlayerCount; ++i)
                awakened[i] = state_.p[i].evil;
        }
    }

    stage_ = stage;
    state_ = GameStatePacket{};
    events_.clear();
    players_ = {};
    scores_.fill(0);
    ResetPlayers();
    for (int i = 0; i < GameConst::PlayerCount; ++i)
    {
        state_.p[i].evil = awakened[i];
    }
    ResetBall(serveSide);
}

void GameWorld::ResetPlayers()
{
    for (int i = 0; i < GameConst::PlayerCount; ++i)
    {
        const auto evil = state_.p[i].evil;
        const auto held = players_[i].input.held;
        state_.p[i] = PlayerState{};
        state_.p[i].x = GameConst::PlayerStartX[i];
        state_.p[i].y = GameConst::PlayerGroundY;
        state_.p[i].evil = evil;
        players_[i] = {};
        // Do not turn a key held across the point into a new jump/slide press.
        players_[i].input.held = held;
    }
}

void GameWorld::Update(const std::uint8_t inputs[GameConst::PlayerCount])
{
    if (inputs == nullptr) throw std::invalid_argument("inputs must contain two player key states");
    if (state_.phase != Phase::Ready && state_.phase != Phase::Playing) return;

    PlayerState previousPlayers[GameConst::PlayerCount];
    std::copy_n(state_.p, GameConst::PlayerCount, previousPlayers);
    ApplyInputs(inputs);
    state_.phase = Phase::Playing;
    // Send both slide starts before any jump or spike events from this tick.
    StartSlides();
    UpdatePlayers(previousPlayers);
    UpdateBall(previousPlayers);
    CheckScore();
    ++state_.tick;
}

void GameWorld::StartSlides()
{
    for (int i = 0; i < GameConst::PlayerCount; ++i)
    {
        PlayerState& player = state_.p[i];
        PlayerRuntime& runtime = players_[i];
        const Action before = player.action;
        StartPlayerSlide(player, runtime.input, runtime.slideCount, runtime.slideDirection);
        if (before != Action::Slide && player.action == Action::Slide)
            events_.push_back({EventKind::Slide, static_cast<std::uint8_t>(i)});
    }
}

void GameWorld::UpdatePlayers(const PlayerState (&previousPlayers)[GameConst::PlayerCount])
{
    for (int i = 0; i < GameConst::PlayerCount; ++i)
    {
        PlayerState& player = state_.p[i];
        PlayerRuntime& runtime = players_[i];
        MovePlayerHorizontally(player, runtime.input, i);

        const Action before = player.action;
        UpdatePlayerJump(player, runtime.input, runtime.velocityY);
        const auto side = static_cast<std::uint8_t>(i);
        if (runtime.input.jump && (player.action == Action::Jump || player.action == Action::Spike))
            events_.push_back({EventKind::Jump, side});
        if (before != Action::Spike && player.action == Action::Spike)
            events_.push_back({EventKind::Spike, side});

        UpdatePlayerSlide(player, i, runtime.slideCount, runtime.slideDirection);
        UpdatePlayerFrame(player, runtime, previousPlayers[i]);
    }
}

void GameWorld::UpdatePlayerFrame(PlayerState& player, PlayerRuntime& runtime, const PlayerState& previous)
{
    constexpr std::array walkFrames{0, 1, 2, 3, 4, 3, 2, 1};
    constexpr int ticksPerWalkFrame = 4;
    constexpr int walkCycleTicks = static_cast<int>(walkFrames.size()) * ticksPerWalkFrame;
    constexpr int jumpDurationTicks = 1 - 2 * GameConst::JumpPower / GameConst::JumpGravity;
    if (player.action == Action::Move && player.x != previous.x)
    {
        player.frame = static_cast<std::uint16_t>(walkFrames[runtime.walkTicks / ticksPerWalkFrame]);
        runtime.walkTicks = (runtime.walkTicks + 1) % walkCycleTicks;
        return;
    }

    runtime.walkTicks = 0;
    if (player.action == Action::Jump)
    {
        // Velocity advances once per tick, so each jump starts its own frame sequence.
        const int airborneTicks = (runtime.velocityY - GameConst::JumpPower) / GameConst::JumpGravity;
        const int ticksToLand = jumpDurationTicks - airborneTicks;
        if (airborneTicks <= 3) player.frame = 0;
        else if (ticksToLand <= 8) player.frame = ticksToLand <= 5 ? 4 : 3;
        else player.frame = static_cast<std::uint16_t>(1 + ((airborneTicks - 4) / 2) % 2);
    }
    else if (player.action == Action::Slide)
    {
        // The slide update has already consumed this tick from the remaining count.
        const int remaining = runtime.slideCount;
        player.frame = remaining >= GameConst::SlideRiseThreshold ? 0 : remaining >= GameConst::SlideGroundFrames ? 1 : 2;
    }
    else if (player.action == Action::Idle || player.action == Action::Move || player.action != previous.action)
        player.frame = 0;
}

void GameWorld::ApplyInputs(const std::uint8_t inputs[GameConst::PlayerCount])
{
    if (inputs == nullptr) throw std::invalid_argument("inputs must contain two player key states");
    for (int i = 0; i < GameConst::PlayerCount; ++i)
    {
        PlayerInput& input = players_[i].input;
        input = DecodePlayerInput(inputs[i], input.held, state_.p[i].action);
    }
}

const PlayerInput& GameWorld::GetPlayerInput(int index) const
{
    return players_.at(index).input;
}
void GameWorld::ResetBall(int serveSide)
{
    ResetBallForServe(state_.ball, serveSide);
    serveSide_ = serveSide;
}

void GameWorld::UpdateBall() { UpdateBall(state_.p); }
void GameWorld::UpdateBall(const PlayerState (&previousPlayers)[GameConst::PlayerCount])
{
    const BallState previous = state_.ball;
    BallState next = previous;
    MoveBallWithGravity(next);

    BallState netBall = next;
    BallState headBall = next;
    float netTime = 0;
    float headTime = 0;
    std::uint8_t hitter = NO_PLAYER;
    const bool hitNet = ReflectBallAtNet(netBall, previous, &netTime);
    const bool hitHead = ReflectBallAtPlayers(headBall, previous, state_.p, previousPlayers, headTime, &hitter);
    // Evaluate both contacts along the same movement and apply the earlier one.
    if (hitHead && (!hitNet || headTime < netTime))
    {
        next = headBall;
        events_.push_back({EventKind::Hit, hitter});
    }
    else if (hitNet) next = netBall;

    ReflectBallAtWalls(next);
    state_.ball = next;
}

void GameWorld::CheckScore()
{
    if (state_.phase != Phase::Playing || state_.ball.y < GameConst::BallFloorY) return;

    constexpr float netCenterX = (GameConst::NetLeft + GameConst::NetRight) / 2.0f;
    const float ballCenterX = state_.ball.x + GameConst::BallCenterX;
    const std::uint8_t scorer = ballCenterX < netCenterX ? 1 : 0;
    GameEvent event{EventKind::Score, scorer};
    std::copy(scores_.begin(), scores_.end(), event.score);
    ++event.score[scorer];
    events_.push_back(event);
    ++scores_[scorer];
    ResetPlayers();

    if (scores_[scorer] < GameConst::WinningScore)
    {
        ResetBall(scorer);
        return;
    }

    state_.ball.y = GameConst::BallFloorY;
    state_.ball.vx = 0;
    state_.ball.vy = 0;
    state_.ball.spike = 0;
    state_.phase = stage_ == GameConst::StageCount ? Phase::GameOver : Phase::StageOver;
    for (int i = 0; i < GameConst::PlayerCount; ++i)
    {
        state_.p[i].action = i == scorer ? Action::Win : Action::Lose;
        state_.p[i].frame = 0;
    }
}

void GameWorld::FillState(GameStatePacket& out) const
{
    out = state_;
}

std::vector<GameEvent> GameWorld::PopEvents()
{
    std::vector<GameEvent> pending;
    pending.swap(events_);
    return pending;
}

bool GameWorld::IsStageOver() const
{
    return GetLoser() >= 0;
}

int GameWorld::GetLoser() const
{
    for (int i = 0; i < GameConst::PlayerCount; ++i)
        if (scores_[i] >= GameConst::WinningScore) return 1 - i;
    return -1;
}
