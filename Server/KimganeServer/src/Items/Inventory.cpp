#include "Inventory.h"

bool Inventory::TryAdd(const ItemReward& reward)
{
    if (reward.quantity == 0)
        return false;

    // 지급 가능한 아이템 ID인지 확인함
    switch (reward.itemId)
    {
    case ItemId::HpPotion:
    case ItemId::Chip:
    case ItemId::Armor:
    case ItemId::PuriSyringe:
        break;
    default:
        return false;
    }

    // 처음 얻은 아이템은 새 항목을 만들고, 이미 있으면 수량 합산함
    mItems[reward.itemId] += reward.quantity;
    return true;
}

bool Inventory::UseItem(ItemId itemId)
{
    const auto it = mItems.find(itemId);
    if (it == mItems.end())
        return false;

    // 1개 소비 후 수량이 0이면 보유 목록에서 제거함
    if (--it->second == 0)
        mItems.erase(it);
    return true;
}

Inventory::Quantity Inventory::GetQuantity(ItemId itemId) const noexcept
{
    const auto it = mItems.find(itemId);
    // 아이템 없으면 0반환
    if (it == mItems.end())
        return 0;

    return it->second;
}

const std::map<Inventory::ItemId, Inventory::Quantity>& Inventory::GetItems() const noexcept
{
    return mItems;
}
