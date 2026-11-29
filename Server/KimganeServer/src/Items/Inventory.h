#pragma once

#include "../../../../Shared/Items/ItemTypes.h"

#include <cstdint>
#include <array>
#include <map>

// 보유 수량에는 장착 중인 개수도 포함됨
class Inventory
{
public:
    using ItemId = Kimgane::Shared::Items::ItemId;
    using ItemReward = Kimgane::Shared::Items::ItemReward;
    using Quantity = std::uint64_t;
    using EquipmentSlot = Kimgane::Shared::Items::EquipmentSlot;
    using EquipmentState = std::array<ItemId, Kimgane::Shared::Items::EQUIPMENT_SLOT_COUNT>;
    using ChipState = std::array<ItemId, Kimgane::Shared::Items::CHIP_SLOT_COUNT>;

    // 잘못된 ID / 0개 지급이면 저장 상태를 변경X
    [[nodiscard]] bool TryAdd(const ItemReward& reward);
    // 장착 중인 개수를 제외한 여분에서 1개 소비함. 여분이 없으면 false 반환함
    [[nodiscard]] bool UseItem(ItemId itemId);
    // 해당 아이템의 총 보유 수량 반환함
    [[nodiscard]] Quantity GetQuantity(ItemId itemId) const noexcept;
    // 전체 보유 목록을 복사 없이 읽을 수 있도록 반환함
    [[nodiscard]] const std::map<ItemId, Quantity>& GetItems() const noexcept;

    // None을 넣으면 해제함. 검증 실패 시 기존 장착 상태 유지함
    [[nodiscard]] bool SetEquipment(EquipmentSlot slot, ItemId itemId);
    // 칩 슬롯 인덱스는 0~2임. None으로 해제 가능하며 수량과 전력 검증 후 반영함
    [[nodiscard]] bool SetChip(std::size_t slotIndex, ItemId itemId);
    // 패킷 응답에 사용할 구체적인 실패 사유 반환함
    [[nodiscard]] Kimgane::Shared::Items::EquipStatus TrySetEquipment(EquipmentSlot slot, ItemId itemId);
    [[nodiscard]] Kimgane::Shared::Items::EquipStatus TrySetChip(std::size_t slotIndex, ItemId itemId);
    // 장비와 칩 장착 상태를 읽기 전용으로 반환함. 빈 슬롯은 None임
    [[nodiscard]] const EquipmentState& GetEquipment() const noexcept;
    [[nodiscard]] const ChipState& GetChips() const noexcept;
    // 현재 장착한 모든 칩의 전력 비용 합계 반환함
    [[nodiscard]] int GetUsedChipPower() const noexcept;

private:
    // 장착 중인 아이템은 소비되지 않도록 개수 확인함
    [[nodiscard]] Quantity GetEquippedQuantity(ItemId itemId) const noexcept;
    std::map<ItemId, Quantity> mItems; // 아이템 종류별 총 보유 수량
    EquipmentState mEquipment{}; // 머리·상체·하체·무기 순서, 초기값은 None임
    ChipState mChips{}; // 칩 슬롯 1~3에 대응함. 초기값은 None임
};
