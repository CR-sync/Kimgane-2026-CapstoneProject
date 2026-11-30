#include "PacketHandler.h"

#include <cmath>

#include "../Core/Session.h"
#include "../Core/Server.h"
#include "../Npc/Npc.h"

void PacketHandler::HandlePacket(Server& server, Session* session, unsigned char* packet)
{
    auto* player = server.GetWorld().FindPlayer(session->GetId());
    if (!player)
        return;

    PACKET_TYPE type = *reinterpret_cast<PACKET_TYPE*>(&packet[1]);

    switch (type)
    {
    case C2S_LOGIN:
        HandleLogin(server, session, *player, packet);
        break;

    case C2S_MOVE_START:
        HandleMoveStart(*player, packet);
        break;

    case C2S_MOVE_STOP:
        HandleMoveStop(*player, packet);
        break;

    case C2S_ROTATE:
        HandleRotate(server, session, *player, packet);
        break;

    case C2S_JUMP:
        HandleJump(*player, packet);
        break;

    case C2S_PLAYER_STATE:
        HandlePlayerState(*player, packet);
        break;

    case C2S_OPEN_ITEM_BOX:
        HandleOpenItemBox(server, session, packet);
        break;

    case C2S_SET_BARRIER_STATE:
        HandleSetBarrierState(server, session, *player, packet);
        break;

    case C2S_SET_CHIP_SLOT:
        HandleSetChipSlot(session, *player, packet);
        break;

    case C2S_SHOOT:
        HandleShoot(server, session, *player, packet);
        break;

    case C2S_SET_EQUIPPED:
        if (packet[0] == sizeof(C2S_SetEquipped) && session->IsConnected())
        {
            const auto& request = *reinterpret_cast<const C2S_SetEquipped*>(packet);
            auto& inventory = player->GetInventory();
            using Status = Kimgane::Shared::Items::EquipStatus;
            Status status = Status::InvalidSlot;
            // 요청의 플레이어 ID 대신 실제 접속 세션의 인벤토리 사용함
            switch (request.target)
            {
            case EquipTarget::Equipment:
                status = inventory.TrySetEquipment(
                    static_cast<Inventory::EquipmentSlot>(request.slotIndex), request.itemId);
                break;
            case EquipTarget::Chip:
                status = inventory.TrySetChip(request.slotIndex, request.itemId);
                break;
            }
            session->SendSetEquippedResult(request, status);
            // 성공 시 클라가 확정 상태로 UI를 갱신하도록 전체 상태 전달함
            if (status == Status::Success)
                session->SendInventoryState(*player);
        }
        break;

    case C2S_START_PURIFICATION:
        if (packet[0] == sizeof(C2S_StartPurification) && session->IsConnected())
            server.StartPurification(*player);
        break;

    case C2S_REQUEST_PURI_SYRINGE:
        if (packet[0] == sizeof(C2S_RequestPuriSyringe) && session->IsConnected())
        {
            const bool used = player->UsePuriSyringe();
            //디버깅용
            // std::cout << "[PuriSyringe RECV] playerId=" << player->GetId()
            //           << " mutation=" << player->GetMutation() << '\n';
            session->SendPuriSyringeResult(*player);
            // 실제로 소비한 경우에만 변경된 전체 상태 전송함
            if (used)
                session->SendInventoryState(*player);
        }
        break;
    }
}


void PacketHandler::HandleOpenItemBox(Server& server, Session* session, unsigned char* packet)
{
    if (packet[0] != sizeof(C2S_OpenItemBox) || !session->IsConnected())
        return;
    const auto& request = *reinterpret_cast<const C2S_OpenItemBox*>(packet);
    server.HandleOpenItemBox(*session, request.objectId);
}

void PacketHandler::HandleSetBarrierState(Server& server, Session* session, Player& player, unsigned char* packet)
{
    if (packet[0] != sizeof(C2S_SetBarrierState) || !session->IsConnected())
        return;

    const auto& request = *reinterpret_cast<const C2S_SetBarrierState*>(packet);
    if (!std::isfinite(request.yaw))
        return;

    // 요청자의 플레이어는 접속 세션으로 이미 식별된 상태.
    player.SetBarrierState(request.isActive, request.yaw);
    for (const auto& recipient : server.GetSessions())
    {
        if (recipient && recipient->IsConnected())
            recipient->SendBarrierState(player);
    }
}

void PacketHandler::HandleSetChipSlot(Session* session, Player& player, unsigned char* packet)
{
    if (packet[0] != sizeof(C2S_SetChipSlot) || !session->IsConnected())
        return;

    const auto& request = *reinterpret_cast<const C2S_SetChipSlot*>(packet);
    const auto status = player.SetChipSlot(request.slotIndex, request.itemId);
    // 실패한 경우에도 서버의 현재 장착 상태를 요청자에게만 반환
    session->SendChipSlotResult(player, request.requestId, status);
    session->SendInventoryState(player);
}

void PacketHandler::HandleLogin(Server& server, Session* session, Player& player, unsigned char* packet)
{
    (void)packet;
    std::cout << "Client[" << session->GetId() << "] Login: " << player.mUserName << std::endl;

    session->SendAvatarInfo(player);
    session->SendPuriSyringeResult(player);
    for (const auto& [id, object] : server.GetWorld().GetObjects())
    {
        if (object->GetType() == GameObject::ObjectType::Npc)
        {
            const auto& npc = static_cast<const Npc&>(*object);
            session->SendAddObject(npc, npc.mMaxHp, npc.mCurrentHp);
        }
        else if (object->GetType() == GameObject::ObjectType::ItemBox)
        {
            session->SendAddObject(*object);
        }
    }

    session->SendLoginSuccess();
    // 로그인 직후 본인의 보유 목록과 장착 상태 전체 전달함
    session->SendInventoryState(player);
    session->SendBarrierState(player);
    for (int i = 0; i < MAX_PLAYERS; ++i)
    {
        if (server.GetSessions()[i] && server.GetSessions()[i]->IsConnected() && server.GetSessions()[i].get() != session)
        {
            const auto* otherPlayer = server.GetWorld().FindPlayer(server.GetSessions()[i]->GetId());
            if (!otherPlayer)
                continue;
            session->SendAddObject(*otherPlayer);
            session->SendBarrierState(*otherPlayer);
            server.GetSessions()[i]->SendAddObject(player);
            server.GetSessions()[i]->SendBarrierState(player);
        }
    }

    // 디버그용 초기 회전값 설정
   /* player.mYaw = 90.0f;
    std::cout << "[MOVE SEND] objectId=" << session->GetId() << " yaw=" << player.mYaw << '\n';*/

    //플레이어 초기 스폰 위치
    std::cout << "[Spawn] Player " << session->GetId() << " Pos(" << player.GetPositionM().x << ", " << player.GetPositionM().y
              << ", " << player.GetPositionM().z << ")\n";


    for (int i = 0; i < MAX_PLAYERS; ++i)
    {
        if (server.GetSessions()[i] && server.GetSessions()[i]->IsConnected())
        {
            server.GetSessions()[i]->SendRotateObject(player);
        }
    }
}

void PacketHandler::HandleMoveStart(Player& player, unsigned char* packet)
{
    auto* movePacket = reinterpret_cast<C2S_Move*>(packet);
    player.mMoveYaw = movePacket->yaw;
    switch (movePacket->direction)
    {
    case UP:
        player.mMoveUp = true;
        break;
    case DOWN:
        player.mMoveDown = true;
        break;
    case LEFT:
        player.mMoveLeft = true;
        break;
    case RIGHT:
        player.mMoveRight = true;
        break;
    }
    //std::cout << "[START] Player " << player.GetId() << '\n';
    //std::cout << "[MOVE START] yaw=" << movePacket->yaw << '\n';
}

void PacketHandler::HandleMoveStop(Player& player, unsigned char* packet)
{
    auto* movePacket = reinterpret_cast<C2S_Move*>(packet);
    player.mMoveYaw = movePacket->yaw;
    switch (movePacket->direction)
    {
    case UP:
        player.mMoveUp = false;
        break;
    case DOWN:
        player.mMoveDown = false;
        break;
    case LEFT:
        player.mMoveLeft = false;
        break;
    case RIGHT:
        player.mMoveRight = false;
        break;
    }
    //std::cout << "[STOP] Player " << player.GetId() << '\n';
}

void PacketHandler::HandleRotate(Server& server, Session* session, Player& player, unsigned char* packet)
{
    auto* rotatePacket = reinterpret_cast<C2S_Rotate*>(packet);

    player.mYaw = rotatePacket->yaw;

    // 브로드캐스트 (이후 sector 기반으로 최적화할 것)
    for (int i = 0; i < MAX_PLAYERS; ++i)
    {
        if (server.GetSessions()[i] && server.GetSessions()[i]->IsConnected() && server.GetSessions()[i].get() != session)
        {
            server.GetSessions()[i]->SendRotateObject(player);
        }
    }
}

void PacketHandler::HandleJump(Player& player, unsigned char* packet)
{
    (void)packet;
    player.mJumpRequested = true;
}

// 클라와 서버 위치 오차 측정
// TODO: 이후 보간 및 보정 로직 구현 필요
void PacketHandler::HandlePlayerState(Player& player, unsigned char* packet)
{
    auto* p = reinterpret_cast<C2S_PlayerState*>(packet);

    /*std::cout << "Server(" << player.GetPositionM().x << ", " << player.GetPositionM().y << ", " << player.GetPositionM().z << ") "
              << "Client("  << p->x << ", "  << p->y << ", "  << p->z << ")\n";*/

    float dx = player.GetPositionM().x - p->x;
    float dy = player.GetPositionM().y - p->y;
    float dz = player.GetPositionM().z - p->z;

    float error = sqrtf(dx * dx + dy * dy + dz * dz);

    if (error > 10.0f)
    {
        /*std::cout << "Server(" << player.GetPositionM().x << ", " << player.GetPositionM().y << ", " << player.GetPositionM().z << ") "
                  << "Client(" << p->x << ", " << p->y << ", " << p->z << ") "
                  << "Error=" << error << '\n';*/
    }
}

void PacketHandler::HandleShoot(Server& server, Session* session, Player& player, unsigned char* packet)
{
    if (packet[0] != sizeof(C2S_Shoot) || !session->IsConnected())
        return;

    auto* shootPacket = reinterpret_cast<const C2S_Shoot*>(packet);
    server.HandleShoot(player, shootPacket->direction);
}
