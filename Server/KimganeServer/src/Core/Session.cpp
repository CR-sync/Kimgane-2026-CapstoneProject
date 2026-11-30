#include "Session.h"
#include "../World/Player.h"

Session::Session()
{
    mClient = INVALID_SOCKET;
    mId = -1;
    mIsConnected = false;
}
Session::~Session()
{
    if (mIsConnected)
        closesocket(mClient);
}

SOCKET Session::GetSocket() const
{
    return mClient;
}
int Session::GetId() const
{
    return mId;
}
bool Session::IsConnected() const
{
    return mIsConnected;
}

void Session::Connect(SOCKET socket, int id, ULONG_PTR connectionId)
{
    mClient = socket;
    mId = id;
    mConnectionId = connectionId;
    mIsConnected = true;
}
void Session::Disconnect()
{
    mIsConnected = false;

    if (mClient != INVALID_SOCKET)
    {
        closesocket(mClient);
        mClient = INVALID_SOCKET;
    }
}

bool Session::DoRecv()
{
    DWORD recv_flag = 0;
    ZeroMemory(&mRecvOver.mOver, sizeof(mRecvOver.mOver));
    mRecvOver.mIoType = IO_RECV;
    // 패킷 재조립
    mRecvOver.mWsa.len = BUF_SIZE - mPrevRecv;
    mRecvOver.mWsa.buf = mRecvOver.mBuffer + mPrevRecv;
    const int result = WSARecv(mClient, &mRecvOver.mWsa, 1, 0, &recv_flag, &mRecvOver.mOver, nullptr);
    mRecvPending = result == 0 || WSAGetLastError() == WSA_IO_PENDING;
    return mRecvPending;
}
void Session::DoSend(int size, char* buffer)
{
    ExpOver* o = new ExpOver(IO_SEND);
    o->mWsa.len = size;
    memcpy(o->mBuffer, buffer, size);
    if (WSASend(mClient, &o->mWsa, 1, 0, 0, &o->mOver, nullptr) == SOCKET_ERROR &&
        WSAGetLastError() != WSA_IO_PENDING)
        delete o;
}

void Session::SendOpenItemBoxResult(int objectId, OpenItemBoxStatus status,
    Kimgane::Shared::Items::ItemReward reward, std::uint64_t totalQuantity)
{
    S2C_OpenItemBoxResult packet{};
    packet.size = sizeof(packet);
    packet.type = S2C_OPEN_ITEM_BOX_RESULT;
    packet.objectId = objectId;
    packet.status = status;
    packet.itemId = reward.itemId;
    packet.quantity = reward.quantity;
    packet.totalQuantity = totalQuantity;
    //std::cout << "[OPEN_BOX RESULT SEND] playerId=" << GetId() << " objectId=" << objectId
              //<< " status=" << static_cast<int>(status)
              //<< " item=" << static_cast<int>(reward.itemId)
              //<< " quantity=" << reward.quantity << " total=" << totalQuantity << '\n';
    DoSend(sizeof(packet), reinterpret_cast<char*>(&packet));
}

void Session::SendChipSlotResult(const Player& player, std::uint32_t requestId, ChipEquipStatus status)
{
    S2C_SetChipSlotResult packet{};
    packet.size = sizeof(packet);
    packet.type = S2C_SET_CHIP_SLOT_RESULT;
    packet.requestId = requestId;
    packet.status = status;

    const auto& chips = player.GetEquippedChips();
    for (int i = 0; i < Kimgane::Shared::Items::CHIP_SLOT_COUNT; ++i)
        packet.chips[i] = chips[i];

    DoSend(sizeof(packet), reinterpret_cast<char*>(&packet));
}

void Session::SendLoginSuccess()
{
    S2C_LoginResult loginResultPacket;
    loginResultPacket.size = sizeof(S2C_LoginResult);
    loginResultPacket.type = S2C_LOGIN_RESULT;
    loginResultPacket.success = true;
    DoSend(loginResultPacket.size, reinterpret_cast<char*>(&loginResultPacket));
}
void Session::SendAvatarInfo(const Player& player)
{
    const auto& position = player.GetPositionM();
    S2C_AvatarInfo packet{};
    packet.size = sizeof(packet);
    packet.type = S2C_AVATAR_INFO;
    packet.playerId = player.GetId();
    packet.x = position.x;
    packet.y = position.y;
    packet.z = position.z;
    packet.yaw = player.GetYawRad();
    packet.mutation = player.GetMutation();
    packet.moveSpeed = player.GetMoveSpeedMultiplier();
    //디버깅용
    // std::cout << "[Mutation SEND] S2C_AVATAR_INFO playerId=" << packet.playerId
    //           << " value=" << packet.mutation << std::endl;
    DoSend(sizeof(packet), reinterpret_cast<char*>(&packet));
}

void Session::SendInventoryState(const Player& player)
{
    using ItemId = Inventory::ItemId;
    // 패킷에는 현재 정의된 아이템 8종을 모두 담음
    constexpr ItemId itemIds[] = {
        ItemId::HpPotion, ItemId::Chip, ItemId::Armor, ItemId::PuriSyringe,
        ItemId::Helmet, ItemId::LowerBodyArmor, ItemId::AssaultRifle, ItemId::DetectionChip
    };
    S2C_InventoryState packet{};
    // 아이템을 추가할 때 전송 목록과 패킷 배열 크기를 함께 수정하도록 확인함
    static_assert(sizeof(packet.items) / sizeof(packet.items[0]) == sizeof(itemIds) / sizeof(itemIds[0]));
    packet.size = sizeof(packet);
    packet.type = S2C_INVENTORY_STATE;
    const auto& inventory = player.GetInventory();
    // 미보유 아이템도 수량 0으로 담아 클라의 기존 목록을 초기화할 수 있게 함
    for (std::size_t i = 0; i < sizeof(itemIds) / sizeof(itemIds[0]); ++i)
        packet.items[i] = {itemIds[i], inventory.GetQuantity(itemIds[i])};
    // 보유 수량만으로는 장착 여부를 알 수 없어 슬롯별 장착 ID도 함께 담음
    for (std::size_t i = 0; i < inventory.GetEquipment().size(); ++i)
        packet.equipment[i] = inventory.GetEquipment()[i];
    for (std::size_t i = 0; i < inventory.GetChips().size(); ++i)
        packet.chips[i] = inventory.GetChips()[i];
    // 이 세션의 클라이언트에게만 전송함
    DoSend(sizeof(packet), reinterpret_cast<char*>(&packet));
}

void Session::SendSetEquippedResult(const C2S_SetEquipped& request, Kimgane::Shared::Items::EquipStatus status)
{
    S2C_SetEquippedResult packet{};
    packet.size = sizeof(packet);
    packet.type = S2C_SET_EQUIPPED_RESULT;
    packet.target = request.target;
    packet.slotIndex = request.slotIndex;
    packet.itemId = request.itemId;
    packet.status = status;
    DoSend(sizeof(packet), reinterpret_cast<char*>(&packet));
}

void Session::SendPuriSyringeResult(const Player& player)
{
    S2C_PuriSyringResult packet{};
    packet.size = sizeof(packet);
    packet.type = S2C_PURI_SYRING_RESULT;
    packet.quantity = player.GetInventory().GetQuantity(Inventory::ItemId::PuriSyringe);
    //디버깅용
    // std::cout << "[PuriSyringe SEND] playerId=" << player.GetId()
    //           << " quantity=" << packet.quantity << '\n';
    DoSend(sizeof(packet), reinterpret_cast<char*>(&packet));
}

void Session::SendMoveObject(const GameObject& object)
{
    const auto& position = object.GetPositionM();
    S2C_MoveObject packet{};
    packet.size = sizeof(packet);
    packet.type = S2C_MOVE_OBJECT;
    packet.objectId = object.GetId();
    packet.x = position.x;
    packet.y = position.y;
    packet.z = position.z;
    packet.yaw = object.GetYawRad();
    packet.moveSpeed = 1.0F;
    if (object.GetType() == GameObject::ObjectType::Player)
    {
        const auto& player = static_cast<const Player&>(object);
        packet.mutation = player.GetMutation();
        packet.moveSpeed = player.GetMoveSpeedMultiplier();
    }
    DoSend(sizeof(packet), reinterpret_cast<char*>(&packet));
}

void Session::SendAddObject(const GameObject& object, int maxHp, int currentHp)
{
    const auto& position = object.GetPositionM();
    S2C_AddObject packet{};
    packet.size = sizeof(packet);
    packet.type = S2C_ADD_OBJECT;
    packet.objectId = object.GetId();
    packet.objectType = object.GetType();
    packet.x = position.x;
    packet.y = position.y;
    packet.z = position.z;
    packet.yaw = object.GetYawRad();
    packet.maxHp = maxHp;
    packet.currentHp = currentHp;
    packet.moveSpeed = 1.0F;
    if (object.GetType() == GameObject::ObjectType::Player)
    {
        const auto& player = static_cast<const Player&>(object);
        packet.mutation = player.GetMutation();
        packet.moveSpeed = player.GetMoveSpeedMultiplier();
        //디버깅용
        // std::cout << "[Mutation SEND] S2C_ADD_OBJECT playerId=" << packet.objectId
        //           << " recipientId=" << GetId() << " value=" << packet.mutation << std::endl;
    }
    // 디버깅: 오브젝트 정보를 제대로 보내는지 확인
    //std::cout << "[ADD_OBJECT SEND] recipientId=" << GetId()
    //          << " size=" << static_cast<int>(packet.size)
    //          << " packetType=" << static_cast<int>(packet.type)
    //          << " objectId=" << packet.objectId
    //          << " objectType=" << static_cast<int>(packet.objectType)
    //          << " pos=(" << packet.x << ", " << packet.y << ", " << packet.z << ')'
    //          << " yaw=" << packet.yaw
    //          << " maxHp=" << packet.maxHp << " currentHp=" << packet.currentHp << '\n';
    DoSend(sizeof(packet), reinterpret_cast<char*>(&packet));
}

void Session::SendRemoveObject(int objectId)
{
    S2C_RemoveObject removeObjectPacket;
    removeObjectPacket.size = sizeof(S2C_RemoveObject);
    removeObjectPacket.type = S2C_REMOVE_OBJECT;
    removeObjectPacket.objectId = objectId;
    DoSend(removeObjectPacket.size, reinterpret_cast<char*>(&removeObjectPacket));
}

void Session::SendRotateObject(const GameObject& object)
{
    S2C_Rotate packet{};
    packet.size = sizeof(packet);
    packet.type = S2C_ROTATE;
    packet.objectId = object.GetId();
    packet.yaw = object.GetYawRad();
    DoSend(sizeof(packet), reinterpret_cast<char*>(&packet));
}

void Session::SendDamage(int attackerId, int targetId, int damage, int maxHp, int currentHp)
{
    S2C_Damage packet{};
    packet.size = sizeof(packet);
    packet.type = S2C_DAMAGE;
    packet.attackerId = attackerId;
    packet.targetId = targetId;
    packet.damage = damage;
    packet.maxHp = maxHp;
    packet.currentHp = currentHp;

    DoSend(packet.size, reinterpret_cast<char*>(&packet));

     std::cout << "[DAMAGE SEND] recipientId=" << GetId()
               << " attackerId=" << packet.attackerId << " targetId=" << packet.targetId
               << " damage=" << packet.damage << " maxHp=" << packet.maxHp
               << " currentHp=" << packet.currentHp << '\n';
}

void Session::SendBarrierState(const Player& player)
{
    S2C_BarrierState packet{};
    packet.size = sizeof(packet);
    packet.type = S2C_BARRIER_STATE;
    packet.objectId = player.GetId();
    packet.isActive = player.IsBarrierActive();
    packet.yaw = player.GetBarrierYawRad();
    DoSend(sizeof(packet), reinterpret_cast<char*>(&packet));
}
