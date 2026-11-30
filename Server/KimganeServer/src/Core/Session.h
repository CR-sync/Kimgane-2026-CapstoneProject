#pragma once

#include "../Pch.h"
#include "../Config/ServerConfig.h"

class GameObject;
class Player;

enum IOType
{
    IO_SEND,
    IO_RECV,
    IO_ACCEPT
};

class ExpOver
{
public:
    WSAOVERLAPPED mOver;
    IOType mIoType = IO_RECV;
    WSABUF mWsa;
    char mBuffer[BUF_SIZE]{};

    ExpOver()
    {
        ZeroMemory(&mOver, sizeof(mOver));
        mWsa.buf = mBuffer;
        mWsa.len = BUF_SIZE;
    }

    ExpOver(IOType ioType) : mIoType(ioType)
    {
        ZeroMemory(&mOver, sizeof(mOver));
        mWsa.buf = mBuffer;
        mWsa.len = BUF_SIZE;
    }
};

class Session
{
public:
    ExpOver mRecvOver;
    int mPrevRecv{};

public:
    Session();
    ~Session();

    SOCKET GetSocket() const;
    int GetId() const;
    ULONG_PTR GetConnectionId() const noexcept { return mConnectionId; }
    bool IsConnected() const;

    void Connect(SOCKET socket, int id, ULONG_PTR connectionId);
    void Disconnect();

    bool DoRecv();
    bool HasPendingRecv() const noexcept { return mRecvPending; }
    void CompleteRecv() noexcept { mRecvPending = false; }
    void DoSend(int size, char* buffer);

    void SendOpenItemBoxResult(int objectId, OpenItemBoxStatus status,
        Kimgane::Shared::Items::ItemReward reward = {}, std::uint64_t totalQuantity = 0);
    void SendChipSlotResult(const Player& player, std::uint32_t requestId, ChipEquipStatus status);
    void SendLoginSuccess();
    void SendAvatarInfo(const Player& player);
    void SendInventoryState(const Player& player);
    void SendSetEquippedResult(const C2S_SetEquipped& request, Kimgane::Shared::Items::EquipStatus status);
    void SendPuriSyringeResult(const Player& player);
    void SendMoveObject(const GameObject& object);
    void SendAddObject(const GameObject& object, int maxHp = 0, int currentHp = 0);
    void SendRemoveObject(int objectId);
    void SendRotateObject(const GameObject& object);
    void SendBarrierState(const Player& player);
    void SendDamage(int attackerId, int targetId, int damage, int maxHp, int currentHp);

private:
    SOCKET mClient;
    int mId;
    ULONG_PTR mConnectionId = 0;
    bool mIsConnected;
    bool mRecvPending = false;
};
