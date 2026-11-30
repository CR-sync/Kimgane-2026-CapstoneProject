#pragma once

#include "GameObject.h"
#include "../Config/ServerConfig.h"
#include "../Items/Inventory.h"
#include "../../../../Shared/Physics/CharacterMovement.h"
#include "../../../../Shared/World/TestMapSettings.h"
#include "../../../../Shared/Protocol.h"
#include <algorithm>
#include <array>
#include <cmath>

class Player final : public GameObject
{
public:
    explicit Player(int id) : GameObject(id, ObjectType::Player),
        mMovementState(Kimgane::Shared::Physics::MakePlayerMovementState(
            Kimgane::Shared::World::TestMapSettings::PLAYER_SPAWN_POSITION_M)) {}

    // 위치 원본 보관
    [[nodiscard]] const Vec3& GetPositionM() const noexcept override { return mMovementState.positionM; }
    [[nodiscard]] float GetYawRad() const noexcept override { return mYaw; }

    [[nodiscard]] Inventory& GetInventory() noexcept { return mInventory; }
    [[nodiscard]] const Inventory& GetInventory() const noexcept { return mInventory; }

    [[nodiscard]] bool IsBarrierActive() const noexcept { return mIsBarrierActive; }
    [[nodiscard]] float GetBarrierYawRad() const noexcept { return mBarrierYaw; }

    // 방벽 방향은 카메라의 수평 방향이므로 캐릭터 회전과 별도로 저장함.
    void SetBarrierState(bool isActive, float yaw)
    {
        mIsBarrierActive = isActive;
        mBarrierYaw = yaw;
    }

    [[nodiscard]] const std::array<Inventory::ItemId, Kimgane::Shared::Items::CHIP_SLOT_COUNT>& GetEquippedChips() const noexcept
    {
        return mInventory.GetChips();
    }

    // None이면 해제. 장착해도 인벤토리 보유량은 줄이지 않음.
    [[nodiscard]] ChipEquipStatus SetChipSlot(int slotIndex, Inventory::ItemId itemId)
    {
        if (slotIndex < 0 || slotIndex >= Kimgane::Shared::Items::CHIP_SLOT_COUNT)
            return ChipEquipStatus::InvalidSlot;

        using Kimgane::Shared::Items::EquipStatus;
        const auto status = mInventory.TrySetChip(slotIndex, itemId);
        switch (status)
        {
        case EquipStatus::Success: return ChipEquipStatus::Success;
        case EquipStatus::InvalidSlot: return ChipEquipStatus::InvalidSlot;
        case EquipStatus::InvalidItem: return ChipEquipStatus::InvalidItem;
        case EquipStatus::NotOwned:
        case EquipStatus::InsufficientQuantity: return ChipEquipStatus::NotOwned;
        case EquipStatus::PowerExceeded: return ChipEquipStatus::PowerExceeded;
        }
        return ChipEquipStatus::InvalidItem;
    }

    [[nodiscard]] float GetMutation() const noexcept { return mMutation; }

    [[nodiscard]] float GetMoveSpeedMultiplier() const noexcept
    {
        namespace Mutation = PlayerMutationSettings;
        constexpr float mutationPerStage = (Mutation::MAX_VALUE - Mutation::MIN_VALUE) /
                                           Mutation::MOVE_SPEED_PARTITION;
        const float speedStage = std::floor((mMutation - Mutation::MIN_VALUE) / mutationPerStage);
        const float stageRatio = speedStage / Mutation::MOVE_SPEED_PARTITION;
        return std::lerp(Mutation::MIN_MOVE_SPEED_MULTIPLIER, Mutation::MAX_MOVE_SPEED_MULTIPLIER, stageRatio);
    }

    [[nodiscard]] bool UsePuriSyringe()
    {
        namespace Mutation = PlayerMutationSettings;
        if (mMutation <= Mutation::MIN_VALUE ||
            !mInventory.UseItem(Inventory::ItemId::PuriSyringe))
            return false;

        mMutation = std::max(Mutation::MIN_VALUE, mMutation - Mutation::PURI_SYRINGE_AMOUNT);
        return true;
    }

    void UpdateMutation(float deltaTimeSec, bool isPurifying) noexcept
    {
        const float rate = isPurifying ? -PlayerMutationSettings::PURIFICATION_PER_SECOND
                                       : PlayerMutationSettings::GAIN_PER_SECOND;
        mMutation = std::clamp(mMutation + rate * deltaTimeSec,
            PlayerMutationSettings::MIN_VALUE, PlayerMutationSettings::MAX_VALUE);
    }

    char mUserName[MAX_NAME_LEN] = {};
    float mYaw = 0.0F;
    float mMoveYaw = 0.0F;
    bool mMoveUp = false;
    bool mMoveDown = false;
    bool mMoveLeft = false;
    bool mMoveRight = false;
    bool mJumpRequested = false;
    bool mIsPurifying = false;
    Kimgane::Shared::Physics::RigidbodyState mMovementState;

private:
    float mMutation = PlayerMutationSettings::INITIAL_VALUE;
    Inventory mInventory;
    bool mIsBarrierActive = false;
    float mBarrierYaw = 0.0F;
};
