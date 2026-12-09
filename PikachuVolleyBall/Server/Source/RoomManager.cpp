#include "RoomManager.h"
#include "Room.h"
#include "ClientSession.h"
#include <cstdio>
#include <new>

RoomManager::RoomManager() { InitializeCriticalSection(&csRooms_); }

RoomManager::~RoomManager()
{
    Clear();
    DeleteCriticalSection(&csRooms_);
}

void RoomManager::Clear()
{
    while (roomCount_ > 0)
    {
        --roomCount_;
        delete rooms_[roomCount_];
        rooms_[roomCount_] = nullptr;
        roomNos_[roomCount_] = 0;
    }
}

int RoomManager::FindRoom(int roomNo) const
{
    for (int i = 0; i < roomCount_; ++i)
        if (roomNos_[i] == roomNo && !rooms_[i]->AllLeft()) return i;
    return -1;
}

static bool PlayersFinished(const Room* room)
{
    for (int i = 0; i < GameConst::PlayerCount; ++i)
    {
        ClientSession* player = room->GetPlayer(i);
        if (player != nullptr && !player->WaitForFinish(0)) return false;
    }
    return true;
}

Room* RoomManager::JoinRoom(int roomNo, ClientSession* s, int& outIdx, std::uint8_t& outResult)
{
    outIdx = -1;
    outResult = static_cast<std::uint8_t>(JoinResult::Rejected);
    if (s == nullptr) return nullptr;
    Room* room = nullptr;
    int seat = -1;
    bool matched = false;
    EnterCriticalSection(&csRooms_);
    int index = FindRoom(roomNo);
    if (index < 0 && roomCount_ < MAX_ROOMS)
    {
        Room* created = new (std::nothrow) Room(roomNo);
        if (created != nullptr)
        {
            index = roomCount_++;
            rooms_[index] = created;
            roomNos_[index] = roomNo;
        }
    }
    if (index >= 0)
    {
        room = rooms_[index];
        seat = room->AddPlayer(s);
        matched = seat >= 0 && room->GetPlayer(1 - seat) != nullptr;
    }
    LeaveCriticalSection(&csRooms_);
    if (room == nullptr)
    {
        std::printf("[rooms] cannot create room %d\n", roomNo);
        return nullptr;
    }
    if (seat < 0)
    {
        outResult = static_cast<std::uint8_t>(JoinResult::Full);
        return nullptr;
    }
    outIdx = seat;
    outResult = static_cast<std::uint8_t>(matched ? JoinResult::Matched : JoinResult::Waiting);
    return room;
}

void RoomManager::RemoveRoom(int roomNo)
{
    Room* removed = nullptr;
    int remaining = 0;
    EnterCriticalSection(&csRooms_);
    const int index = FindRoom(roomNo);
    if (index >= 0)
    {
        // Lecture ch11 RemoveSocketInfo: move the last entry into the removed slot.
        removed = rooms_[index];
        rooms_[index] = rooms_[roomCount_ - 1];
        roomNos_[index] = roomNos_[roomCount_ - 1];
        rooms_[roomCount_ - 1] = nullptr;
        --roomCount_;
    }
    remaining = roomCount_;
    LeaveCriticalSection(&csRooms_);
    if (removed == nullptr) return;
    delete removed;
    std::printf("[rooms] removed room %d, %d left\n", roomNo, remaining);
}

int RoomManager::RemoveFinishedRooms()
{
    Room* removed[MAX_ROOMS]{};
    int removedNos[MAX_ROOMS]{};
    int removedCount = 0;
    EnterCriticalSection(&csRooms_);
    int i = 0;
    while (i < roomCount_)
    {
        Room* room = rooms_[i];
        if (room->AllLeft() && PlayersFinished(room))
        {
            removed[removedCount] = room;
            removedNos[removedCount++] = roomNos_[i];
            rooms_[i] = rooms_[roomCount_ - 1];
            roomNos_[i] = roomNos_[roomCount_ - 1];
            rooms_[roomCount_ - 1] = nullptr;
            --roomCount_;
            continue;
        }
        ++i;
    }
    const int remaining = roomCount_;
    LeaveCriticalSection(&csRooms_);

    for (int k = 0; k < removedCount; ++k)
    {
        ClientSession* players[GameConst::PlayerCount]{};
        for (int p = 0; p < GameConst::PlayerCount; ++p)
            players[p] = removed[k]->GetPlayer(p);
        delete removed[k];
        for (ClientSession* player : players)
            if (player != nullptr) player->ClearRoom();
        std::printf("[rooms] removed room %d, %d left\n", removedNos[k], remaining);
    }
    return removedCount;
}

std::size_t RoomManager::GetRoomCount() const
{
    EnterCriticalSection(&csRooms_);
    const std::size_t count = static_cast<std::size_t>(roomCount_);
    LeaveCriticalSection(&csRooms_);
    return count;
}
