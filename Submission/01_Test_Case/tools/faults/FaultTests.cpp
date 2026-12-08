#include "FaultHooks.h"
#include "Server.h"
#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
std::atomic<int> failRoomThreads{0}, injectedThreadFailures{0}, realRoomThreads{0};
std::atomic<int> sendTimeouts{0}, timeoutPeerPort{0};
std::atomic<ULONGLONG> longestTimeout{0};
}

HANDLE WINAPI SubmissionCreateThread(LPSECURITY_ATTRIBUTES attributes, SIZE_T stack,
    LPTHREAD_START_ROUTINE entry, LPVOID argument, DWORD flags, LPDWORD id)
{
    if (failRoomThreads.exchange(0) != 0)
    {
        ++injectedThreadFailures;
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    ++realRoomThreads;
    return ::CreateThread(attributes, stack, entry, argument, flags, id);
}

int WSAAPI SubmissionSend(SOCKET socket, const char* bytes, int size, int flags)
{
    const auto begin = GetTickCount64();
    const int result = ::send(socket, bytes, size, flags);
    if (result == SOCKET_ERROR)
    {
        const int error = WSAGetLastError();
        if (error == WSAETIMEDOUT)
        {
            ++sendTimeouts;
            longestTimeout = GetTickCount64() - begin;
            sockaddr_in peer{}; int length = sizeof(peer);
            if (getpeername(socket, reinterpret_cast<sockaddr*>(&peer), &length) == 0)
                timeoutPeerPort = ntohs(peer.sin_port);
        }
        WSASetLastError(error);
    }
    return result;
}

namespace {
void Require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

struct Peer
{
    SOCKET value = INVALID_SOCKET;
    ~Peer() { Close(); }
    void Close() { if (value != INVALID_SOCKET) { shutdown(value, SD_BOTH); closesocket(value); value = INVALID_SOCKET; } }
    void Connect(u_short port, bool stalled = false)
    {
        value = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        Require(value != INVALID_SOCKET, "create test peer");
        if (stalled)
        {
            const int receiveBuffer = 1024;
            Require(setsockopt(value, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char*>(&receiveBuffer), sizeof(receiveBuffer)) == 0,
                "limit the unread peer's kernel receive buffer");
        }
        const DWORD timeout = 1000;
        setsockopt(value, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        setsockopt(value, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        sockaddr_in address{}; address.sin_family = AF_INET; address.sin_port = htons(port);
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        Require(connect(value, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0, "connect to isolated real server");
    }
    template<class Packet> void Send(const Packet& packet)
    {
        const char* bytes = reinterpret_cast<const char*>(&packet);
        int sent = 0;
        while (sent < sizeof(packet))
        {
            const int count = send(value, bytes + sent, static_cast<int>(sizeof(packet)) - sent, 0);
            Require(count > 0, "send complete test packet");
            sent += count;
        }
    }
    void Join(int room)
    {
        JoinRoomPacket packet; packet.roomNo = room;
        std::memcpy(packet.nickname, "fault-test", 11);
        Send(packet);
    }
    bool ReadExact(char* bytes, int size, ULONGLONG deadline)
    {
        int got = 0;
        while (got < size && GetTickCount64() < deadline)
        {
            const int count = recv(value, bytes + got, size - got, 0);
            if (count > 0) { got += count; continue; }
            if (count == SOCKET_ERROR && WSAGetLastError() == WSAETIMEDOUT) continue;
            return false;
        }
        Require(got == size, "receive deadline exceeded");
        return true;
    }
    bool Read(std::array<char, MAX_PACKET_SIZE>& bytes, ULONGLONG deadline)
    {
        PacketHeader header{};
        if (!ReadExact(reinterpret_cast<char*>(&header), sizeof(header), deadline)) return false;
        Require(header.size >= sizeof(header) && header.size <= MAX_PACKET_SIZE && PacketSize(header.type) == header.size,
            "receive a valid server packet during fault recovery");
        std::memcpy(bytes.data(), &header, sizeof(header));
        return ReadExact(bytes.data() + sizeof(header), header.size - sizeof(header), deadline);
    }
    template<class Packet> Packet Receive(PacketType type)
    {
        std::array<char, MAX_PACKET_SIZE> bytes{};
        const auto deadline = GetTickCount64() + 5000;
        while (Read(bytes, deadline))
        {
            PacketHeader header{}; std::memcpy(&header, bytes.data(), sizeof(header));
            if (header.type == type)
            {
                Packet packet; std::memcpy(&packet, bytes.data(), sizeof(packet)); return packet;
            }
        }
        throw std::runtime_error("connection ended before expected packet");
    }
};

struct LiveServer
{
    Server server;
    std::thread accept;
    LiveServer()
    {
        Require(server.InitServer(0), "initialize isolated server on an ephemeral loopback port");
        accept = std::thread([this] { server.AcceptLoop(); });
    }
    ~LiveServer() { server.CloseServer(); if (accept.joinable()) accept.join(); }
    void AwaitEmpty()
    {
        const auto deadline = GetTickCount64() + 5000;
        while (server.GetClientCount() && GetTickCount64() < deadline) Sleep(10);
        Require(server.GetClientCount() == 0, "finished sessions are removed without restarting server");
    }
};

void ReuseRoom(LiveServer& live, int room)
{
    Peer a, b;
    a.Connect(live.server.GetPort()); a.Join(room);
    const auto waiting = a.Receive<JoinResultPacket>(PacketType::JOIN_RESULT);
    Require(waiting.result == JoinResult::Waiting && waiting.myIndex == 0, "reused room is fresh and first seat is available");
    b.Connect(live.server.GetPort()); b.Join(room);
    const auto matched = b.Receive<JoinResultPacket>(PacketType::JOIN_RESULT);
    Require(matched.result == JoinResult::Matched && matched.myIndex == 1, "reused room admits a second client");
    const auto startA = a.Receive<GameStartPacket>(PacketType::GAME_START);
    const auto startB = b.Receive<GameStartPacket>(PacketType::GAME_START);
    Require(startA.stage == 1 && startB.stage == 1, "both rejoined clients start a new stage one");
    a.Send(LeavePacket{}); a.Close(); b.Send(LeavePacket{}); b.Close();
    live.AwaitEmpty();
}

void TcpSendTimeoutFaultTest()
{
    LiveServer live;
    Peer normal, stalled;
    normal.Connect(live.server.GetPort()); normal.Join(8040);
    Require(normal.Receive<JoinResultPacket>(PacketType::JOIN_RESULT).result == JoinResult::Waiting, "normal client waits first");
    stalled.Connect(live.server.GetPort(), true);
    sockaddr_in local{}; int addressSize = sizeof(local);
    Require(getsockname(stalled.value, reinterpret_cast<sockaddr*>(&local), &addressSize) == 0, "identify unread peer's port");
    const int stalledPort = ntohs(local.sin_port);
    stalled.Join(8040); // Intentionally never recv() from this still-open connection.
    normal.Receive<GameStartPacket>(PacketType::GAME_START);
    std::atomic<bool> stop{false};
    std::atomic<int> frames{0};
    std::thread flood([&] {
        ChatPacket chat; std::memset(chat.msg, 'x', MAX_CHAT - 1);
        const auto deadline = GetTickCount64() + 15000;
        try { while (!stop && GetTickCount64() < deadline) { normal.Send(chat); ++frames; } }
        catch (const std::exception&) { /* Backpressure may also stop this producer. */ }
    });
    GameOverPacket result;
    int gameOvers = 0;
    try
    {
        std::array<char, MAX_PACKET_SIZE> bytes{};
        const auto deadline = GetTickCount64() + 20000;
        while (normal.Read(bytes, deadline))
        {
            PacketHeader header{}; std::memcpy(&header, bytes.data(), sizeof(header));
            if (header.type == PacketType::GAME_OVER)
            {
                std::memcpy(&result, bytes.data(), sizeof(result)); ++gameOvers; break;
            }
        }
        stop = true; flood.join();
    }
    catch (...) { stop = true; flood.join(); throw; }
    Require(gameOvers == 1 && result.winner == 0 && result.reason == GameOverReason::Quit,
        "unread peer's send timeout produces a quit victory for the responsive client");
    Require(sendTimeouts > 0 && timeoutPeerPort == stalledPort && longestTimeout >= 2500,
        "a real send times out on the still-open unread peer after the configured three-second timeout");
    const auto blocked = longestTimeout.load();
    normal.Close(); stalled.Close(); live.AwaitEmpty(); ReuseRoom(live, 8040);
    std::printf("DETAIL: timeout_error=%d, blocked_ms=%llu, produced_chat_frames=%d, winner=0, reason=Quit\n",
        WSAETIMEDOUT, static_cast<unsigned long long>(blocked), frames.load());
    std::cout << "PASS: real unread TCP peer hits send timeout, responsive peer receives quit victory, room and sessions are reusable\n";
}

void RoomThreadCreationFailureTest()
{
    LiveServer live;
    Peer a, b;
    a.Connect(live.server.GetPort()); a.Join(8041);
    a.Receive<JoinResultPacket>(PacketType::JOIN_RESULT);
    const int realBefore = realRoomThreads;
    failRoomThreads = 1;
    b.Connect(live.server.GetPort()); b.Join(8041);
    auto endsWithoutStart = [](Peer& peer) {
        std::array<char, MAX_PACKET_SIZE> bytes{};
        const auto deadline = GetTickCount64() + 5000;
        while (peer.Read(bytes, deadline))
        {
            PacketHeader header{}; std::memcpy(&header, bytes.data(), sizeof(header));
            Require(header.type != PacketType::GAME_START, "failed room thread must not start a game");
        }
    };
    endsWithoutStart(a); endsWithoutStart(b);
    Require(injectedThreadFailures == 1 && realRoomThreads == realBefore, "exactly one room CreateThread returns NULL through the test-only API shim");
    a.Close(); b.Close(); live.AwaitEmpty();
    ReuseRoom(live, 8041);
    Require(realRoomThreads > realBefore, "removing the one-shot fault restores actual room thread creation");
    std::cout << "DETAIL: injected_CreateThread_NULL=1, error=" << ERROR_NOT_ENOUGH_MEMORY
        << ", failed_clients_closed=2, game_start_before_recovery=0\n";
    std::cout << "PASS: one-shot room CreateThread failure closes both sessions, removes the failed room and permits a fresh match\n";
}
}

int main()
{
    std::cout << std::unitbuf;
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;
    int code = 0;
    try
    {
        TcpSendTimeoutFaultTest();
        RoomThreadCreationFailureTest();
        std::cout << "ALL FAULT INJECTION CHECKS PASSED\n";
    }
    catch (const std::exception& error) { std::cerr << "FAIL: " << error.what() << '\n'; code = 1; }
    WSACleanup();
    return code;
}
