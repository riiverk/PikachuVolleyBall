#include "GameClient.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <cwctype>

#pragma comment(lib, "winmm.lib")

namespace
{
bool DecodeText(const char* text, int capacity, std::wstring& out)
{
    int length = 0;
    while (length < capacity && text[length] != '\0') ++length;
    if (length == 0 || length == capacity) return false;
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, length, nullptr, 0);
    if (!count) return false;
    out.resize(count);
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, length, out.data(), count) == count;
}

bool ReadBgmWave(wchar_t* path, WAVEFORMATEX& format, std::vector<char>& samples)
{
    const HMMIO file = mmioOpenW(path, nullptr, MMIO_READ | MMIO_ALLOCBUF);
    if (!file) return false;
    const bool loaded = [&] {
        MMCKINFO wave{};
        wave.fccType = mmioFOURCC('W', 'A', 'V', 'E');
        if (mmioDescend(file, &wave, nullptr, MMIO_FINDRIFF) != MMSYSERR_NOERROR)
            return false;
        MMCKINFO fmt{};
        fmt.ckid = mmioFOURCC('f', 'm', 't', ' ');
        constexpr LONG pcmSize = sizeof(PCMWAVEFORMAT);
        if (mmioDescend(file, &fmt, &wave, MMIO_FINDCHUNK) != MMSYSERR_NOERROR ||
            fmt.cksize < pcmSize || mmioRead(file, reinterpret_cast<char*>(&format), pcmSize) != pcmSize ||
            format.wFormatTag != WAVE_FORMAT_PCM || format.nBlockAlign == 0 ||
            mmioAscend(file, &fmt, 0) != MMSYSERR_NOERROR)
            return false;
        MMCKINFO data{};
        data.ckid = mmioFOURCC('d', 'a', 't', 'a');
        if (mmioDescend(file, &data, &wave, MMIO_FINDCHUNK) != MMSYSERR_NOERROR ||
            data.cksize == 0 || data.cksize > static_cast<DWORD>(std::numeric_limits<LONG>::max()) ||
            data.cksize % format.nBlockAlign != 0)
            return false;
        samples.resize(data.cksize);
        const LONG size = static_cast<LONG>(data.cksize);
        return mmioRead(file, samples.data(), size) == size;
    }();
    mmioClose(file, 0);
    return loaded;
}
}

GameClient::~GameClient()
{
    StopBgm();
    CloseEffects();
    StopRendering();
}

JoinRequestResult GameClient::ConnectAndJoin(const wchar_t* address, const wchar_t* room,
    const wchar_t* nickname, u_short port)
{
    char ip[INET_ADDRSTRLEN]{};
    if (!address || !*address || !WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        address, -1, ip, static_cast<int>(sizeof(ip)), nullptr, nullptr))
        return JoinRequestResult::InvalidAddress;

    int roomNumber = 0;
    if (!room) return JoinRequestResult::InvalidRoom;
    for (const wchar_t* cursor = room; *cursor; ++cursor)
    {
        const int digit = *cursor - L'0';
        if (digit < 0 || digit > 9 || roomNumber > (std::numeric_limits<int>::max() - digit) / 10)
            return JoinRequestResult::InvalidRoom;
        roomNumber = roomNumber * 10 + digit;
    }
    if (roomNumber == 0) return JoinRequestResult::InvalidRoom;

    char nick[MAX_NICK]{};
    if (!nickname || !*nickname || !WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        nickname, -1, nick, static_cast<int>(sizeof(nick)), nullptr, nullptr))
        return JoinRequestResult::InvalidNickname;

    if (port == 0) return JoinRequestResult::ConnectionFailed;
    if (!network_.Connect(ip, port))
        return network_.GetLastError() == WSAEINVAL ? JoinRequestResult::InvalidAddress : JoinRequestResult::ConnectionFailed;
    if (!network_.SendJoinRoom(roomNumber, nick))
    {
        network_.Disconnect();
        return JoinRequestResult::SendFailed;
    }
    input_.Reset();
    joinedNickname_ = nickname;
    joinedRoomNumber_ = roomNumber;
    sceneryStartedAt_ = GetTickCount64();
    return JoinRequestResult::Sent;
}

void GameClient::Disconnect()
{
    StopBgm();
    StopRendering();
    ReleaseInput();
    network_.Disconnect();
    ChangeScene(Scene::Connect);
    scores_.fill(0);
    playerIndex_ = NO_PLAYER;
    stage_ = 0;
    sceneryStartedAt_ = 0;
    stageResult_ = {};
    finalResult_ = {};
    readyKeyDown_ = false;
    EndChat();
    chatHistory_.clear();
    nicknames_.fill({});
    joinedNickname_.clear();
    joinedRoomNumber_ = 0;
}

void GameClient::ChangeScene(Scene scene)
{
    if (scene_ == scene) return;

    if (scene != Scene::StageOver && scene != Scene::Result) scoreSound_ = ScoreSound::None;

    if (scene != Scene::Playing) StopBgm();
    readyKeyDown_ = scene == Scene::StageOver && (input_.GetKeys() & ACTION) != 0;
    if (scene != Scene::Playing && scene != Scene::StageOver)
        CloseEffects();
    if (scene != Scene::Playing && scene != Scene::StageOver && scene != Scene::Result)
        StopRendering();
    ReleaseInput();
    EndChat();
    scene_ = scene;
}

void GameClient::OnKey(UINT msg, WPARAM key)
{
    if (chatting_ || !network_.IsConnected()) return;
    if (scene_ == Scene::StageOver)
    {
        if (key == 'Z')
        {
            if (msg == WM_KEYUP) readyKeyDown_ = false;
            else if (msg == WM_KEYDOWN && !readyKeyDown_)
            {
                readyKeyDown_ = true;
                RequestNextStage();
            }
        }
        return;
    }
    if (scene_ != Scene::Playing) return;

    bool changed = false;
    switch (msg)
    {
    case WM_KEYDOWN: changed = input_.OnKeyDown(key); break;
    case WM_KEYUP: changed = input_.OnKeyUp(key); break;
    }
    if (changed) network_.SendInput(input_.GetKeys());
}

bool GameClient::RequestNextStage()
{
    if (scene_ != Scene::StageOver || chatting_ || !stageResult_.CanContinue() || stageResult_.ready || !network_.IsConnected())
        return false;
    if (!network_.SendNextStage()) return false;
    stageResult_.ready = true;
    return true;
}

void GameClient::ReleaseInput()
{
    if (input_.GetKeys() == 0) return;
    input_.Reset();
    if (network_.IsConnected()) network_.SendInput(0);
}

bool GameClient::BeginChat()
{
    if (scene_ == Scene::Connect || !network_.IsConnected()) return false;
    ReleaseInput();
    readyKeyDown_ = false;
    chatting_ = true;
    return true;
}

ChatSendResult GameClient::SendChat(const wchar_t* text)
{
    if (scene_ == Scene::Connect || !network_.IsConnected()) return ChatSendResult::NotInRoom;
    if (!text || !*text) return ChatSendResult::Empty;
    bool blank = true;
    for (const wchar_t* cursor = text; *cursor; ++cursor)
    {
        if (*cursor < L' ') return ChatSendResult::InvalidText;
        if (!std::iswspace(*cursor)) blank = false;
    }
    if (blank) return ChatSendResult::Empty;
    const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, -1, nullptr, 0, nullptr, nullptr);
    if (bytes == 0) return ChatSendResult::InvalidText;
    if (bytes > MAX_CHAT) return ChatSendResult::TooLong;
    char utf8[MAX_CHAT]{};
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, -1, utf8, MAX_CHAT, nullptr, nullptr))
        return ChatSendResult::InvalidText;
    return network_.SendChat(utf8) ? ChatSendResult::Sent : ChatSendResult::SendFailed;
}

NetEventResult GameClient::OnNetEvent(WPARAM type, LPARAM pkt)
{
    if (!pkt) return NetEventResult::Ignored;

    const auto data = reinterpret_cast<const char*>(pkt);
    switch (type)
    {
    case static_cast<WPARAM>(PacketType::JOIN_RESULT):
    {
        if (scene_ != Scene::Connect && scene_ != Scene::Waiting) break;

        JoinResultPacket reply;
        std::memcpy(&reply, data, sizeof(reply));
        switch (reply.result)
        {
        case JoinResult::Waiting:
        case JoinResult::Matched:
            if (reply.myIndex >= GameConst::PlayerCount) break;
            playerIndex_ = reply.myIndex;
            if (scene_ == Scene::Connect)
            {
                chatHistory_.clear();
                nicknames_.fill({});
                nicknames_[reply.myIndex] = joinedNickname_;
            }
            ChangeScene(Scene::Waiting);
            return reply.result == JoinResult::Waiting ? NetEventResult::Waiting : NetEventResult::Matched;
        case JoinResult::Full:
            return NetEventResult::RoomFull;
        case JoinResult::Rejected:
            return NetEventResult::JoinRejected;
        }
        break;
    }
    case static_cast<WPARAM>(PacketType::GAME_START):
    {
        if (scene_ != Scene::Waiting && scene_ != Scene::StageOver) break;

        GameStartPacket start;
        std::memcpy(&start, data, sizeof(start));
        if (start.stage == 0 || start.stage > GameConst::StageCount || start.serveSide >= GameConst::PlayerCount)
            break;
        if (scene_ == Scene::StageOver && (start.stage != stage_ + 1 || stageResult_.ended)) break;
        scores_.fill(0);
        stage_ = start.stage;
        stageResult_ = {};
        finalResult_ = {};
        for (int i = 0; i < GameConst::PlayerCount; ++i)
        {
            std::wstring nickname;
            if (DecodeText(start.nick[i], MAX_NICK, nickname)) nicknames_[i] = std::move(nickname);
        }
        ChangeScene(Scene::Playing);
        StartBgm();
        return NetEventResult::GameStarted;
    }
    case static_cast<WPARAM>(PacketType::STAGE_OVER):
    {
        if (scene_ != Scene::Playing) break;
        StageOverPacket result;
        std::memcpy(&result, data, sizeof(result));
        if (result.stage != stage_ || result.winner >= GameConst::PlayerCount) break;
        stageResult_ = {result.stage, result.winner, playerIndex_, scores_, nicknames_};
        network_.GetLatestState(stageState_);
        stageState_.phase = Phase::StageOver;
        for (int i = 0; i < GameConst::PlayerCount; ++i)
        {
            stageState_.p[i].x = GameConst::PlayerStartX[i];
            stageState_.p[i].y = GameConst::PlayerGroundY;
            stageState_.p[i].action = i == result.winner ? Action::Win : Action::Lose;
        }
        ChangeScene(Scene::StageOver);
        return NetEventResult::StageEnded;
    }
    case static_cast<WPARAM>(PacketType::GAME_OVER):
    {
        if (scene_ != Scene::Playing && scene_ != Scene::StageOver) break;
        GameOverPacket result;
        std::memcpy(&result, data, sizeof(result));
        if (result.winner >= GameConst::PlayerCount ||
            (result.reason != GameOverReason::Normal && result.reason != GameOverReason::Quit)) break;
        if (result.reason == GameOverReason::Normal && stage_ != GameConst::StageCount) break;
        finalResult_ = {stage_, result.winner, playerIndex_, scores_, nicknames_, result.reason};
        network_.GetLatestState(stageState_);
        stageState_.phase = Phase::GameOver;
        for (int i = 0; i < GameConst::PlayerCount; ++i)
        {
            stageState_.p[i].x = GameConst::PlayerStartX[i];
            stageState_.p[i].y = GameConst::PlayerGroundY;
            stageState_.p[i].action = i == result.winner ? Action::Win : Action::Lose;
            stageState_.p[i].evil = 0;
        }
        stageResult_.ended = true;
        stageResult_.ready = false;
        ChangeScene(Scene::Result);
        return NetEventResult::GameEnded;
    }
    case static_cast<WPARAM>(PacketType::EVENT):
    {
        if (scene_ != Scene::Playing || !network_.IsConnected()) break;
        EventPacket event;
        std::memcpy(&event, data, sizeof(event));
        if (event.who < GameConst::PlayerCount && event.kind == EventKind::Score)
        {
            // EVENT precedes SCORE and the end-of-stage notification on TCP.
            // Wait for the matching scoreboard/result frame before starting its sound.
            scoreSound_ = ScoreSound::AwaitScore;
            return NetEventResult::EffectQueued;
        }
        if (event.who < GameConst::PlayerCount && PlayEffect(event.kind))
            return NetEventResult::EffectPlayed;
        break;
    }
    case static_cast<WPARAM>(PacketType::SCORE):
    {
        if (scene_ != Scene::Playing) break;

        ScorePacket score;
        std::memcpy(&score, data, sizeof(score));
        if (score.scorer >= GameConst::PlayerCount ||
            score.score[0] > GameConst::WinningScore || score.score[1] > GameConst::WinningScore)
            break;
        // The server sends both totals. Copy them rather than counting received notifications.
        if (scoreSound_ == ScoreSound::AwaitScore)
        {
            const bool changed = score.score[0] != scores_[0] || score.score[1] != scores_[1];
            scoreSound_ = !changed ? ScoreSound::None :
                score.score[score.scorer] == GameConst::WinningScore ? ScoreSound::AfterResult : ScoreSound::AfterScore;
        }
        std::copy_n(score.score, scores_.size(), scores_.begin());
        return NetEventResult::ScoreUpdated;
    }
    case static_cast<WPARAM>(PacketType::CHAT):
    {
        if (scene_ == Scene::Connect) break;
        ChatPacket chat;
        std::memcpy(&chat, data, sizeof(chat));
        std::wstring message;
        if (chat.sender >= GameConst::PlayerCount || !DecodeText(chat.msg, MAX_CHAT, message) ||
            std::any_of(message.begin(), message.end(), [](wchar_t ch) { return ch < L' '; }))
            break;
        const std::wstring name = nicknames_[chat.sender].empty()
            ? L"플레이어 " + std::to_wstring(chat.sender + 1) : nicknames_[chat.sender];
        if (chatHistory_.size() == 100) chatHistory_.pop_front();
        chatHistory_.push_back(name + L": " + message);
        return NetEventResult::ChatReceived;
    }
    }
    return NetEventResult::Ignored;
}

void GameClient::StartBgm()
{
    StopBgm();
    if (!network_.IsConnected()) return;
    wchar_t stageOne[] = L"Resources\\sounds\\bgm.wav";
    wchar_t stageTwo[] = L"Resources\\sounds\\Stage2_Bgm.wav";
    WAVEFORMATEX format{};
    if (!ReadBgmWave(stage_ == 1 ? stageOne : stageTwo, format, bgmSamples_) ||
        waveOutOpen(&bgmOutput_, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR)
    {
        StopBgm();
        return;
    }

    bgmBuffer_.lpData = bgmSamples_.data();
    bgmBuffer_.dwBufferLength = static_cast<DWORD>(bgmSamples_.size());
    if (waveOutPrepareHeader(bgmOutput_, &bgmBuffer_, sizeof(bgmBuffer_)) == MMSYSERR_NOERROR)
    {
        bgmBuffer_.dwFlags |= WHDR_BEGINLOOP | WHDR_ENDLOOP;
        bgmBuffer_.dwLoops = MAXDWORD;
        if (waveOutWrite(bgmOutput_, &bgmBuffer_, sizeof(bgmBuffer_)) == MMSYSERR_NOERROR)
            return;
    }
    StopBgm();
}

void GameClient::StopBgm()
{
    if (bgmOutput_)
    {
        waveOutReset(bgmOutput_);
        if ((bgmBuffer_.dwFlags & WHDR_PREPARED) != 0)
            waveOutUnprepareHeader(bgmOutput_, &bgmBuffer_, sizeof(bgmBuffer_));
        waveOutClose(bgmOutput_);
        bgmOutput_ = nullptr;
    }
    bgmBuffer_ = {};
    if (!bgmSamples_.empty()) std::vector<char>{}.swap(bgmSamples_);
}

bool GameClient::PlayEffect(EventKind kind)
{
    // One waveform device per effect lets different sounds play at the same time.
    constexpr std::array files{
        L"Resources\\sounds\\WAVE142_1.wav", // Jump
        L"Resources\\sounds\\WAVE145_1.wav", // Slide
        L"Resources\\sounds\\WAVE141_1.wav", // Spike
        L"Resources\\sounds\\WAVE146_1.wav", // Hit
        L"Resources\\sounds\\WAVE143_1.wav"  // Score
    };
    const auto index = static_cast<std::size_t>(kind);
    if (index >= files.size()) return false;

    auto& device = effectDevices_[index];
    if (device == 0)
    {
        MCI_WAVE_OPEN_PARMSW open{};
        open.lpstrDeviceType = L"waveaudio";
        open.lpstrElementName = files[index];
        if (mciSendCommandW(0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_ELEMENT | MCI_WAIT,
            reinterpret_cast<DWORD_PTR>(&open)) != 0)
            return false;
        device = open.wDeviceID;
    }

    MCI_PLAY_PARMS play{};
    if (mciSendCommandW(device, MCI_PLAY, MCI_FROM, reinterpret_cast<DWORD_PTR>(&play)) == 0)
        return true;
    mciSendCommandW(device, MCI_CLOSE, MCI_WAIT, 0);
    device = 0;
    return false;
}

void GameClient::CloseEffects()
{
    for (auto& device : effectDevices_)
    {
        if (device == 0) continue;
        mciSendCommandW(device, MCI_CLOSE, MCI_WAIT, 0);
        device = 0;
    }
}

bool GameClient::StartRendering(HWND window)
{
    if (scene_ != Scene::Playing || !network_.IsConnected() || !IsWindow(window)) return false;
    StopRendering();
    if (!renderer_.Initialize(window)) return false;
    if (!SetTimer(window, GameConst::FrameTimerId, GameConst::TickMs, nullptr))
    {
        renderer_.Shutdown();
        return false;
    }
    renderWindow_ = window;
    return true;
}

void GameClient::StopRendering()
{
    if (renderWindow_) KillTimer(renderWindow_, GameConst::FrameTimerId);
    renderWindow_ = nullptr;
    renderedPhase_ = Phase::Ready;
    renderer_.Shutdown();
}

bool GameClient::OnTimer()
{
    if (!network_.IsConnected())
    {
        StopBgm();
        if (scene_ != Scene::Result) return false;
    }
    if (!renderWindow_ || (scene_ != Scene::Playing && scene_ != Scene::StageOver && scene_ != Scene::Result)) return false;
    GameStatePacket state;
    if (scene_ == Scene::StageOver || scene_ == Scene::Result) state = stageState_;
    else if (!network_.GetLatestState(state)) return false;

    if (state.phase == Phase::StageOver || state.phase == Phase::GameOver)
    {
        // The server sends a final snapshot. Keep the poses moving while it waits or stops.
        const ULONGLONG now = GetTickCount64();
        if (state.phase != renderedPhase_) resultStartedAt_ = now;
        const auto step = (now - resultStartedAt_) / GameConst::ResultTimerMs;
        constexpr int poseCount = 5;
        constexpr int loserLoopStart = 2;
        for (int i = 0; i < GameConst::PlayerCount; ++i)
        {
            PlayerState& player = state.p[i];
            if (player.action != Action::Win && player.action != Action::Lose) continue;
            player.x = GameConst::PlayerStartX[i];
            player.y = GameConst::PlayerGroundY;
            const auto pose = player.action == Action::Lose && step >= poseCount
                ? loserLoopStart + (step - poseCount) % (poseCount - loserLoopStart)
                : step % poseCount;
            player.frame = static_cast<std::uint16_t>(pose);
        }
    }
    renderedPhase_ = state.phase;
    renderer_.Render(state, scores_, GameConst::ChatPanelHeight, scene_ == Scene::StageOver ? &stageResult_ : nullptr,
        scene_ == Scene::Result ? &finalResult_ : nullptr, stage_, GetTickCount64() - sceneryStartedAt_);
    const bool resultShown = stage_ == GameConst::StageCount ? scene_ == Scene::Result : scene_ == Scene::StageOver;
    if (scoreSound_ == ScoreSound::AfterScore || (scoreSound_ == ScoreSound::AfterResult && resultShown))
    {
        GdiFlush();
        scoreSound_ = ScoreSound::None;
        PlayEffect(EventKind::Score);
    }
    return true;
}
