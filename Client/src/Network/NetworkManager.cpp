#include "Pch.h"
#include <iostream>
#include <cmath>
#include <WinSock2.h>
#include <WS2tcpip.h>

#include "NetworkManager.h"

#pragma comment(lib, "ws2_32.lib")

namespace Kimgane::Client
{
    namespace
    {
        constexpr int SOCKET_RECV_BUFFER_BYTES = 8 * 1024;
        constexpr int MAX_RECV_CALLS_PER_FRAME = 8;
        constexpr float PLAYER_STATE_SYNC_INTERVAL_SEC = 0.2f;
        using ObjectType = Kimgane::Shared::World::ObjectType;

        bool IsCharacter(ObjectType type) noexcept
        {
            return type == ObjectType::Player || type == ObjectType::Npc;
        }

        bool IsValidObjectId(int id, ObjectType type) noexcept
        {
            switch (type)
            {
            case ObjectType::Player: return id >= 0 && id < MAX_PLAYERS;
            case ObjectType::Npc:
            case ObjectType::ItemBox: return id >= MAX_PLAYERS;
            default: return false;
            }
        }
    }

    bool NetworkManager::Initialize()
    {
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);

        mSocket = socket(AF_INET, SOCK_STREAM, 0);

        if (INVALID_SOCKET == mSocket)
        {
            WSACleanup();
            return false;
        }

        SOCKADDR_IN serverAddr = {};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(PORT);

        InetPton(AF_INET, L"127.0.0.1", &serverAddr.sin_addr);

        if (connect(mSocket, reinterpret_cast<SOCKADDR*>(&serverAddr), sizeof(serverAddr)) == SOCKET_ERROR)
        {
            std::cout << "[Network] 서버 연결 실패\n";
            closesocket(mSocket);
            mSocket = INVALID_SOCKET;
            WSACleanup();

            return false;
        }

        u_long nonBlocking = 1;
        if (ioctlsocket(mSocket, FIONBIO, &nonBlocking) == SOCKET_ERROR)
        {
            std::cout << "[Network] 논블로킹 설정 실패: " << WSAGetLastError() << '\n';
            Shutdown();
            return false;
        }

        mIsConnected = true;
        std::cout << "[Network] 서버 연결 성공\n";

        C2S_Login loginPacket{};

        loginPacket.size = sizeof(loginPacket);
        loginPacket.type = C2S_LOGIN;

        send(mSocket, reinterpret_cast<char*>(&loginPacket), sizeof(loginPacket), 0);

        std::cout << "[Network] 로그인 패킷 전송: " << sizeof(C2S_Login) << "바이트\n";

        return true;
    }

    void NetworkManager::SetItemQuantity(Kimgane::Shared::Items::ItemId itemId, std::uint64_t totalQuantity)
    {
        // 다 쓴 아이템은 인벤토리와 획득 순서에서 모두 지움 → 다시 얻으면 처음 획득처럼 맨 뒤에 붙음
        // (아이템 사용 패킷이 생기면 그 응답 처리에서도 이 함수를 부르면 됨)
        if (totalQuantity == 0)
        {
            mInventory.erase(itemId);
            std::erase(mItemAcquireOrder, itemId);
            return;
        }

        // 처음 보는 아이템이면 획득 순서 맨 뒤에 추가 (이미 있으면 순서는 그대로, 수량만 갱신)
        if (mInventory.find(itemId) == mInventory.end())
        {
            mItemAcquireOrder.push_back(itemId);
        }
        mInventory[itemId] = totalQuantity;
    }

    void NetworkManager::Shutdown()
    {
        if (mSocket != INVALID_SOCKET)
        {
            closesocket(mSocket);
            mSocket = INVALID_SOCKET;
        }
        mIsConnected = false;
        mObjects.clear();
        mInventory.clear();
        mItemAcquireOrder.clear();
        mEquipment = {};
        mChips = {};
        mOpenItemBoxResults = {};
        mChipSlotResults = {};
        mSetEquippedResults = {};
        mLocationUpdates = {};
        mRemovedPlayers = {};
        mDamageEvents = {};
        mMyPlayerId = -1;
        mCurrentPacketSize = mSavedPacketSize = mReadCursor = 0;
        mPlayerStateSyncTimer = 0.0f;

        WSACleanup();
    }

    void NetworkManager::Update(float deltaTime)
    {
        (void)deltaTime;

        if (!mIsConnected)
            return;

        char recvBuffer[SOCKET_RECV_BUFFER_BYTES];

        for (int i = 0; i < MAX_RECV_CALLS_PER_FRAME && mIsConnected; ++i)
        {
            const int receivedBytes = recv(mSocket, recvBuffer, SOCKET_RECV_BUFFER_BYTES, 0);
            if (receivedBytes > 0)
            {
                ProcessData(recvBuffer, receivedBytes);
                continue;
            }

            if (receivedBytes == 0)
            {
                std::cout << "[Network] 서버 연결 끊김\n";
                Shutdown();
            }
            else
            {
                const int error = WSAGetLastError();
                if (error != WSAEWOULDBLOCK)
                    Shutdown();
            }
            return;
        }
    }

    bool NetworkManager::IsConnected() const noexcept
    {
        return mIsConnected && mSocket != INVALID_SOCKET;
    }

    bool NetworkManager::ConsumePlayerStateSyncTick(float deltaTimeSec) noexcept
    {
        if (!IsConnected())
        {
            mPlayerStateSyncTimer = 0.0f;
            return false;
        }

        mPlayerStateSyncTimer += std::max(deltaTimeSec, 0.0f);
        if (mPlayerStateSyncTimer < PLAYER_STATE_SYNC_INTERVAL_SEC)
        {
            return false;
        }

        mPlayerStateSyncTimer = 0.0f;
        return true;
    }

    void NetworkManager::SendMoveStart(int direction, float yaw)
    {
        if (!IsConnected())
        {
            return;
        }

        //std::cout << "[Network] Send Move Start:"<< direction << std::endl;
        C2S_Move packet{};

        packet.size = sizeof(packet);
        packet.type = C2S_MOVE_START;
        packet.direction = static_cast<DIRECTION>(direction);
        packet.yaw = yaw;

        send(mSocket, reinterpret_cast<char*>(&packet), packet.size, 0);
    }

    void NetworkManager::SendMoveStop(int direction, float yaw)
    {
        if (!IsConnected())
        {
            return;
        }

        std::cout << "[Network] 이동 정지 전송: " << direction << std::endl;
        C2S_Move packet{};

        packet.size = sizeof(packet);
        packet.type = C2S_MOVE_STOP;
        packet.direction = static_cast<DIRECTION>(direction);
        packet.yaw = yaw;

        send(mSocket, reinterpret_cast<char*>(&packet), packet.size, 0);
    }

    bool NetworkManager::GetPlayerLocation(int* id, float* x, float* y, float* z, float* yaw)
    {
        if (mLocationUpdates.empty())
        {
            return false;
        }

        LocationUpdate update = mLocationUpdates.front();
        mLocationUpdates.pop();

        // 회전 패킷 업데이트 디버깅
        //std::cout << "[POP] " << update.playerId << " (" << update.x << ", " << update.y << ", " << update.z << ", "
        //          << update.yaw << ")\n";

        *id = update.playerId;
        *x = update.x;
        *y = update.y;
        *z = update.z;
        *yaw = update.yaw;

        return true;
    }

    bool NetworkManager::GetRemovedPlayer(int* playerId)
    {
        if (mRemovedPlayers.empty())
        {
            return false;
        }

        *playerId = mRemovedPlayers.front();
        mRemovedPlayers.pop();
        std::cout << "[REMOVE POP] " << *playerId << '\n';

        return true;
    }

    bool NetworkManager::GetDamageEvent(DamageEvent& event)
    {
        if (mDamageEvents.empty())
            return false;
        event = mDamageEvents.front();
        mDamageEvents.pop();
        return true;
    }

    void NetworkManager::SendOpenItemBox(int objectId)
    {
        if (!IsConnected() || objectId < 0)
            return;
        C2S_OpenItemBox packet{};
        packet.size = sizeof(packet);
        packet.type = C2S_OPEN_ITEM_BOX;
        packet.objectId = objectId;
        send(mSocket, reinterpret_cast<char*>(&packet), sizeof(packet), 0);
        //std::cout << "[OPEN_BOX SEND] objectId=" << objectId << " size=" << sizeof(packet) << '\n';
    }

    void NetworkManager::SendSetChipSlot(std::uint32_t requestId, std::uint8_t slotIndex,
        Kimgane::Shared::Items::ItemId itemId)
    {
        if (!IsConnected())
            return;

        C2S_SetChipSlot packet{};
        packet.size = sizeof(packet);
        packet.type = C2S_SET_CHIP_SLOT;
        packet.requestId = requestId;
        packet.slotIndex = slotIndex;
        packet.itemId = itemId;
        send(mSocket, reinterpret_cast<char*>(&packet), sizeof(packet), 0);
    }

    bool NetworkManager::GetChipSlotResult(S2C_SetChipSlotResult& result)
    {
        if (mChipSlotResults.empty())
            return false;
        result = mChipSlotResults.front();
        mChipSlotResults.pop();
        return true;
    }

    void NetworkManager::SendSetEquipped(EquipTarget target, std::uint8_t slotIndex,
                                         Kimgane::Shared::Items::ItemId itemId)
    {
        if (!IsConnected())
            return;
        C2S_SetEquipped packet{};
        packet.size = sizeof(packet);
        packet.type = C2S_SET_EQUIPPED;
        packet.target = target;
        packet.slotIndex = slotIndex;
        packet.itemId = itemId;
        // 장착 가능 여부는 서버에서 최종 검증함
        send(mSocket, reinterpret_cast<char*>(&packet), sizeof(packet), 0);
    }

    bool NetworkManager::GetSetEquippedResult(S2C_SetEquippedResult& result)
    {
        if (mSetEquippedResults.empty())
            return false;
        result = mSetEquippedResults.front();
        mSetEquippedResults.pop();
        return true;
    }

    bool NetworkManager::SendSetBarrierState(bool isActive, float yaw)
    {
        if (!IsConnected() || !std::isfinite(yaw))
            return false;

        C2S_SetBarrierState packet{};
        packet.size = sizeof(packet);
        packet.type = C2S_SET_BARRIER_STATE;
        packet.isActive = isActive;
        packet.yaw = yaw;
        const int sentBytes = send(mSocket, reinterpret_cast<const char*>(&packet), packet.size, 0);
        if (sentBytes == packet.size)
            return true;
        if (sentBytes == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK)
            return false;

        // 일부만 쓰인 패킷 뒤에 다른 패킷을 이어 보내면 스트림 경계가 깨집니다.
        Shutdown();
        return false;
    }

    void NetworkManager::SendStartPurification()
    {
        if (!IsConnected())
            return;

        C2S_StartPurification packet{};
        packet.size = sizeof(packet);
        packet.type = C2S_START_PURIFICATION;
        send(mSocket, reinterpret_cast<char*>(&packet), sizeof(packet), 0);
    }

    void NetworkManager::SendUsePuriSyringe()
    {
        if (!IsConnected())
            return;

        C2S_RequestPuriSyringe packet{};
        packet.size = sizeof(packet);
        packet.type = C2S_REQUEST_PURI_SYRINGE;
        send(mSocket, reinterpret_cast<char*>(&packet), sizeof(packet), 0);
        //디버깅용
        // std::cout << "[PuriSyringe SEND] packetSize=" << sizeof(packet) << '\n';
    }

    bool NetworkManager::GetOpenItemBoxResult(S2C_OpenItemBoxResult& result)
    {
        if (mOpenItemBoxResults.empty())
            return false;
        result = mOpenItemBoxResults.front();
        mOpenItemBoxResults.pop();
        return true;
    }

    void NetworkManager::ProcessPacket(unsigned char* packet)
    {
        PACKET_TYPE type{};
        memcpy(&type, packet + 1, sizeof(type));
        std::size_t expectedSize = 0;
        switch (type)
        {
        case S2C_LOGIN_RESULT: expectedSize = sizeof(S2C_LoginResult); break;
        case S2C_AVATAR_INFO: expectedSize = sizeof(S2C_AvatarInfo); break;
        case S2C_ADD_OBJECT: expectedSize = sizeof(S2C_AddObject); break;
        case S2C_MOVE_OBJECT: expectedSize = sizeof(S2C_MoveObject); break;
        case S2C_DAMAGE: expectedSize = sizeof(S2C_Damage); break;
        case S2C_REMOVE_OBJECT: expectedSize = sizeof(S2C_RemoveObject); break;
        case S2C_ROTATE: expectedSize = sizeof(S2C_Rotate); break;
        case S2C_BARRIER_STATE: expectedSize = sizeof(S2C_BarrierState); break;
        case S2C_OPEN_ITEM_BOX_RESULT: expectedSize = sizeof(S2C_OpenItemBoxResult); break;
        case S2C_SET_CHIP_SLOT_RESULT: expectedSize = sizeof(S2C_SetChipSlotResult); break;
        case S2C_PURI_SYRING_RESULT: expectedSize = sizeof(S2C_PuriSyringResult); break;
        case S2C_INVENTORY_STATE: expectedSize = sizeof(S2C_InventoryState); break;
        case S2C_SET_EQUIPPED_RESULT: expectedSize = sizeof(S2C_SetEquippedResult); break;
        default: return;
        }

        if (packet[0] != expectedSize)
        {
            std::cout << "[Network] 패킷 크기 불일치: packetType=" << static_cast<int>(type)
                      << " received=" << static_cast<int>(packet[0])
                      << " expected=" << expectedSize << '\n';
            Shutdown();
            return;
        }

        switch (type)
        {
        case S2C_LOGIN_RESULT:
        {
            const auto& message = *reinterpret_cast<const S2C_LoginResult*>(packet);
            if (message.success)
            {
                std::cout << "[Network] 로그인 성공\n";
            }
            else
                Shutdown();
            break;
        }
        case S2C_BARRIER_STATE:
        {
            const auto& message = *reinterpret_cast<const S2C_BarrierState*>(packet);
            if (!IsValidObjectId(message.objectId, ObjectType::Player) || !std::isfinite(message.yaw))
                return;

            auto it = mObjects.find(message.objectId);
            if (it == mObjects.end() || !it->second.mIsActive || it->second.mType != ObjectType::Player)
                return;

            it->second.mIsBarrierActive = message.isActive;
            it->second.mBarrierYaw = message.yaw;
            break;
        }
        case S2C_SET_CHIP_SLOT_RESULT:
        {
            const auto& message = *reinterpret_cast<const S2C_SetChipSlotResult*>(packet);
            switch (message.status)
            {
            case ChipEquipStatus::Success:
            case ChipEquipStatus::InvalidSlot:
            case ChipEquipStatus::InvalidItem:
            case ChipEquipStatus::NotOwned:
            case ChipEquipStatus::PowerExceeded:
                break;
            default:
                return;
            }

            using ItemId = Kimgane::Shared::Items::ItemId;
            for (int i = 0; i < Kimgane::Shared::Items::CHIP_SLOT_COUNT; ++i)
            {
                if (message.chips[i] != ItemId::None && message.chips[i] != ItemId::BarrierChip &&
                    message.chips[i] != ItemId::DetectionPulseChip)
                    return;
            }

            // 실패 응답도 서버의 현재 슬롯을 포함하므로 동일하게 반영
            for (int i = 0; i < Kimgane::Shared::Items::CHIP_SLOT_COUNT; ++i)
                mChips[i] = message.chips[i];
            mChipSlotResults.push(message);
            break;
        }
        case S2C_OPEN_ITEM_BOX_RESULT:
        {
            const auto& message = *reinterpret_cast<const S2C_OpenItemBoxResult*>(packet);
            using ItemId = Kimgane::Shared::Items::ItemId;
            switch (message.status)
            {
            case OpenItemBoxStatus::Success:
                if (message.quantity == 0 || message.totalQuantity < message.quantity)
                    return;

                switch (message.itemId)
                {
                case ItemId::HpPotion:
                case ItemId::Chip:
                case ItemId::Armor:
                case ItemId::PuriSyringe:
                case ItemId::Helmet:
                case ItemId::LowerBodyArmor:
                case ItemId::AssaultRifle:
                case ItemId::DetectionChip:
                    break;

                default:
                    return;
                }
                SetItemQuantity(message.itemId, message.totalQuantity);
                break;

            case OpenItemBoxStatus::NotFound:
            case OpenItemBoxStatus::NotItemBox:
            case OpenItemBoxStatus::TooFar:
            case OpenItemBoxStatus::RewardFailed:
                break;

            default:
                return;
            }
            //std::cout << "[OPEN_BOX RECV] objectId=" << message.objectId
                      //<< " status=" << static_cast<int>(message.status)
                      //<< " item=" << static_cast<int>(message.itemId)
                      //<< " quantity=" << message.quantity << " serverTotal=" << message.totalQuantity
                      //<< " clientTotal=" << GetItemQuantity(message.itemId) << '\n';
            mOpenItemBoxResults.push(message);
            break;
        }
        case S2C_SET_EQUIPPED_RESULT:
        {
            const auto& message = *reinterpret_cast<const S2C_SetEquippedResult*>(packet);
            // UI에서 성공 여부와 실패 사유를 확인할 수 있도록 보관함
            mSetEquippedResults.push(message);
            break;
        }
        case S2C_INVENTORY_STATE:
        {
            const auto& message = *reinterpret_cast<const S2C_InventoryState*>(packet);
            // 전체 상태이므로 기존 목록에 없는 항목도 제거함
            // 남아 있는 아이템의 클라 획득 순서는 유지함
            for (const auto itemId : mItemAcquireOrder)
            {
                bool found = false;
                for (const auto& item : message.items)
                {
                    if (item.itemId == itemId && item.quantity > 0)
                    {
                        found = true;
                        break;
                    }
                }
                if (!found)
                    mInventory.erase(itemId);
            }
            std::erase_if(mItemAcquireOrder, [this](const auto itemId)
            {
                return mInventory.find(itemId) == mInventory.end();
            });
            // 서버의 총 보유량으로 덮어씀. 새 항목은 패킷 순서대로 추가됨
            for (const auto& item : message.items)
                SetItemQuantity(item.itemId, item.quantity);
            for (std::size_t i = 0; i < mEquipment.size(); ++i)
                mEquipment[i] = message.equipment[i];
            for (std::size_t i = 0; i < mChips.size(); ++i)
                mChips[i] = message.chips[i];
            break;
        }
        case S2C_PURI_SYRING_RESULT:
        {
            const auto& message = *reinterpret_cast<const S2C_PuriSyringResult*>(packet);
            SetItemQuantity(Kimgane::Shared::Items::ItemId::PuriSyringe, message.quantity);
            //디버깅용
            // std::cout << "[PuriSyringe RECV] quantity=" << message.quantity << '\n';
            break;
        }
        case S2C_AVATAR_INFO:
        {
            const auto& message = *reinterpret_cast<const S2C_AvatarInfo*>(packet);
            if (!IsValidObjectId(message.playerId, ObjectType::Player))
                return;
            mMyPlayerId = message.playerId;
            auto& state = mObjects[message.playerId];
            state = {true, ObjectType::Player, message.x, message.y, message.z, message.yaw, 0, 0,
                     message.mutation, message.moveSpeed};
            //디버깅용
            // std::cout << "[Mutation RECV] S2C_AVATAR_INFO playerId=" << message.playerId
            //           << " value=" << state.mMutation << std::endl;
            mLocationUpdates.push({message.playerId, state.mX, state.mY, state.mZ, state.mYaw});
            break;
        }
        case S2C_ADD_OBJECT:
        {
            const auto& message = *reinterpret_cast<const S2C_AddObject*>(packet);
            // 디버깅
            //std::cout << "[ADD_OBJECT RECV] size=" << static_cast<int>(message.size)
            //          << " packetType=" << static_cast<int>(message.type)
            //          << " objectId=" << message.objectId
            //          << " objectType=" << static_cast<int>(message.objectType)
            //          << " pos=(" << message.x << ", " << message.y << ", " << message.z << ')'
            //          << " yaw=" << message.yaw
            //          << " maxHp=" << message.maxHp << " currentHp=" << message.currentHp << '\n';
            if (!IsValidObjectId(message.objectId, message.objectType))
            {
                std::cout << "[ADD_OBJECT REJECT] 잘못된 오브젝트 ID 또는 타입\n";
                return;
            }
            auto& state = mObjects[message.objectId];
            state = {true, message.objectType, message.x, message.y, message.z, message.yaw,
                     message.maxHp, message.currentHp, message.mutation, message.moveSpeed};
            //디버깅용
            // if (state.mType == ObjectType::Player)
            //     std::cout << "[Mutation RECV] S2C_ADD_OBJECT playerId=" << message.objectId
            //               << " value=" << state.mMutation << std::endl;
            // 상자는 상태만 저장 씬 연결은 별도로 필요
            if (IsCharacter(state.mType))
                mLocationUpdates.push({message.objectId, state.mX, state.mY, state.mZ, state.mYaw});
            break;
        }
        case S2C_MOVE_OBJECT:
        {
            const auto& message = *reinterpret_cast<const S2C_MoveObject*>(packet);
            auto it = mObjects.find(message.objectId);
            if (it == mObjects.end())
                return;
            auto& state = it->second;
            state.mX = message.x;
            state.mY = message.y;
            state.mZ = message.z;
            state.mYaw = message.yaw;
            //디버깅용
            // if (state.mType == ObjectType::Player && std::floor(state.mMutation) != std::floor(message.mutation))
            //     std::cout << "[Mutation RECV] S2C_MOVE_OBJECT playerId=" << message.objectId
            //               << " value=" << message.mutation << std::endl;
            state.mMutation = message.mutation;
            state.mMoveSpeed = message.moveSpeed;
            if (IsCharacter(state.mType))
                mLocationUpdates.push({message.objectId, state.mX, state.mY, state.mZ, state.mYaw});
            break;
        }
        case S2C_DAMAGE:
        {
            const auto& message = *reinterpret_cast<const S2C_Damage*>(packet);
            auto it = mObjects.find(message.targetId);
            if (it == mObjects.end())
                return;
            it->second.mMaxHp = message.maxHp;
            it->second.mCurrentHp = message.currentHp;
            if (message.damage > 0 && message.targetId != mMyPlayerId && IsCharacter(it->second.mType))
            {
                // 같은 수신 버퍼의 REMOVE가 상태를 지워도 마지막 피격 위치와 데미지는 보존합니다.
                const auto& target = it->second;
                mDamageEvents.push({message.targetId, message.damage, {target.mX, target.mY, target.mZ}});
            }
            std::cout << "[DAMAGE RECV] attackerId=" << message.attackerId
                      << " targetId=" << message.targetId << " damage=" << message.damage
                      << " maxHp=" << message.maxHp << " currentHp=" << message.currentHp << '\n';
            break;
        }
        case S2C_REMOVE_OBJECT:
        {
            const auto& message = *reinterpret_cast<const S2C_RemoveObject*>(packet);
            auto it = mObjects.find(message.objectId);
            if (it == mObjects.end())
                return;
            if (IsCharacter(it->second.mType))
                mRemovedPlayers.push(message.objectId);
            //const bool wasItemBox = it->second.mType == ObjectType::ItemBox;
            mObjects.erase(it);
            //if (wasItemBox)
                //std::cout << "[ITEM_BOX REMOVE RECV] objectId=" << message.objectId
                          //<< " remaining=" << (FindObject(message.objectId) != nullptr) << '\n';
            break;
        }
        case S2C_ROTATE:
        {
            const auto& message = *reinterpret_cast<const S2C_Rotate*>(packet);
            auto it = mObjects.find(message.objectId);
            if (it == mObjects.end())
                return;
            auto& state = it->second;
            state.mYaw = message.yaw;
            if (IsCharacter(state.mType))
                mLocationUpdates.push({message.objectId, state.mX, state.mY, state.mZ, state.mYaw});
            break;
        }
        default:
            break;
        }
    }

    void NetworkManager::ProcessData(char* buffer, size_t receivedBytes)
    {
        unsigned char* packet = reinterpret_cast<unsigned char*>(buffer);

        int dataSize = static_cast<int>(receivedBytes);

        while (dataSize > 0)
        {
            if (mCurrentPacketSize == 0)
            {
                if (packet[0] < 1 + sizeof(PACKET_TYPE) || packet[0] > BUF_SIZE)
                {
                    Shutdown();
                    return;
                }
                mCurrentPacketSize = packet[0];
                mSavedPacketSize = mCurrentPacketSize;
                mReadCursor = 0;
            }

            int bytesToCopy = std::min(dataSize, mCurrentPacketSize);

            memcpy(mPacketBuffer + mReadCursor, packet, bytesToCopy);

            mReadCursor += bytesToCopy;
            mCurrentPacketSize -= bytesToCopy;

            dataSize -= bytesToCopy;
            packet += bytesToCopy;

            if (mCurrentPacketSize == 0)
            {
                ProcessPacket(reinterpret_cast<unsigned char*>(mPacketBuffer));
                if (!mIsConnected)
                    return;

                mReadCursor = 0;
                mSavedPacketSize = 0;
            }
        }
    }

    void NetworkManager::SendRotate(float yaw)
    {
        if (!IsConnected())
        {
            return;
        }

        C2S_Rotate packet{};

        packet.size = sizeof(packet);
        packet.type = C2S_ROTATE;
        packet.playerId = mMyPlayerId;
        packet.yaw = yaw;

        send(mSocket, reinterpret_cast<char*>(&packet), packet.size, 0);
    }

    void NetworkManager::SendJump()
    {
        if (!IsConnected())
        {
            return;
        }

        //std::cout << " [Jump Send] " << '\n';
        C2S_Jump packet{};

        packet.size = sizeof(packet);
        packet.type = C2S_JUMP;

        send(mSocket, reinterpret_cast<char*>(&packet), packet.size, 0);
    }

    void NetworkManager::SendShoot(const DirectX::XMFLOAT3& direction)
    {
        if (!IsConnected())
        {
            return;
        }

        C2S_Shoot packet{};
        packet.size = sizeof(packet);
        packet.type = C2S_SHOOT;
        packet.playerId = mMyPlayerId;
        packet.direction.x = direction.x;
        packet.direction.y = direction.y;
        packet.direction.z = direction.z;

        int sentBytes = send(mSocket, reinterpret_cast<char*>(&packet), packet.size, 0);

        std::cout << "[SHOOT SEND] playerId=" << packet.playerId << " direction=(" << packet.direction.x << ", "
                  << packet.direction.y << ", " << packet.direction.z << ')' << " bytes=" << sentBytes << '/'
                  << static_cast<int>(packet.size) << '\n';
        
    }

    void NetworkManager::SendPlayerState(const DirectX::XMFLOAT3& pos, float yaw, bool isGrounded)
    {
        if (!IsConnected())
        {
            return;
        }

        C2S_PlayerState packet{};

        packet.size = sizeof(packet);
        packet.type = C2S_PLAYER_STATE;

        packet.x = pos.x;
        packet.y = pos.y;
        packet.z = pos.z;

        packet.yaw = yaw;
        packet.isGrounded = isGrounded;

        send(mSocket, reinterpret_cast<char*>(&packet), sizeof(packet), 0);
    }

} // namespace Kimgane::Client
