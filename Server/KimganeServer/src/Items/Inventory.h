#pragma once

#include "../../../../Shared/Items/ItemTypes.h"

#include <cstdint>
#include <map>

// 슬롯과 보유량 상한은 두지 않고 무한 합산하는 상태
class Inventory
{
public:
    using ItemId = Kimgane::Shared::Items::ItemId;
    using ItemReward = Kimgane::Shared::Items::ItemReward;
    using Quantity = std::uint64_t;

    // 잘못된 ID / 0개 지급이면 저장 상태를 변경X
    [[nodiscard]] bool TryAdd(const ItemReward& reward);
    // 보유 아이템 1개 소비, 없으면 false 반환함
    [[nodiscard]] bool UseItem(ItemId itemId);
    // 해당 아이템의 총 보유 수량 반환함
    [[nodiscard]] Quantity GetQuantity(ItemId itemId) const noexcept;
    // 전체 보유 목록을 복사 없이 읽을 수 있도록 반환함
    [[nodiscard]] const std::map<ItemId, Quantity>& GetItems() const noexcept;

private:
    std::map<ItemId, Quantity> mItems;
};
