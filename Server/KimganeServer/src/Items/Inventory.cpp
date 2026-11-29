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
    case ItemId::Helmet:
    case ItemId::LowerBodyArmor:
    case ItemId::AssaultRifle:
    case ItemId::DetectionChip:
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
    // 장착 중인 개수만 남았다면 소비를 거절해 장착 상태와 보유 수량 일치시킴
    if (it == mItems.end() || it->second <= GetEquippedQuantity(itemId))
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

bool Inventory::SetEquipment(EquipmentSlot slot, ItemId itemId)
{
    return TrySetEquipment(slot, itemId) == Kimgane::Shared::Items::EquipStatus::Success;
}

bool Inventory::SetChip(std::size_t slotIndex, ItemId itemId)
{
    return TrySetChip(slotIndex, itemId) == Kimgane::Shared::Items::EquipStatus::Success;
}

Kimgane::Shared::Items::EquipStatus Inventory::TrySetEquipment(EquipmentSlot slot, ItemId itemId)
{
    using namespace Kimgane::Shared::Items;
    const auto index = static_cast<std::size_t>(slot);
    if (index >= mEquipment.size())
        return EquipStatus::InvalidSlot;
    if (itemId != ItemId::None)
    {
        if (GetItemEquipmentSlot(itemId) != slot)
            return EquipStatus::InvalidItem;
        if (GetQuantity(itemId) == 0)
            return EquipStatus::NotOwned;
    }
    // 검증 성공 후 슬롯만 갱신함. 총 보유 수량은 유지함
    mEquipment[index] = itemId;
    return EquipStatus::Success;
}

Kimgane::Shared::Items::EquipStatus Inventory::TrySetChip(std::size_t slotIndex, ItemId itemId)
{
    using namespace Kimgane::Shared::Items;
    if (slotIndex >= mChips.size())
        return EquipStatus::InvalidSlot;
    const ItemId previous = mChips[slotIndex];
    if (previous == itemId)
        return EquipStatus::Success;
    if (itemId != ItemId::None)
    {
        const int cost = GetItemChipPowerCost(itemId);
        if (cost <= 0)
            return EquipStatus::InvalidItem;
        if (GetQuantity(itemId) == 0)
            return EquipStatus::NotOwned;
        if (GetQuantity(itemId) <= GetEquippedQuantity(itemId))
            return EquipStatus::InsufficientQuantity;
        // 교체할 기존 칩 전력을 제외하고 새 칩 전력 합산함
        const int power = GetUsedChipPower() - GetItemChipPowerCost(previous) + cost;
        if (power > CHIP_MAX_POWER)
            return EquipStatus::PowerExceeded;
    }
    mChips[slotIndex] = itemId;
    return EquipStatus::Success;
}

const Inventory::EquipmentState& Inventory::GetEquipment() const noexcept
{
    return mEquipment;
}

const Inventory::ChipState& Inventory::GetChips() const noexcept
{
    return mChips;
}

int Inventory::GetUsedChipPower() const noexcept
{
    int power = 0;
    for (const auto itemId : mChips)
        power += Kimgane::Shared::Items::GetItemChipPowerCost(itemId);
    return power;
}

Inventory::Quantity Inventory::GetEquippedQuantity(ItemId itemId) const noexcept
{
    // None은 빈 슬롯이므로 장착 개수에 포함하지 않음
    if (itemId == ItemId::None)
        return 0;
    // 같은 칩을 여러 슬롯에 장착할 수 있어 일치하는 항목을 모두 셈
    Quantity quantity = 0;
    for (const auto equippedItem : mEquipment)
    {
        if (equippedItem == itemId)
            ++quantity;
    }
    for (const auto chipItem : mChips)
    {
        if (chipItem == itemId)
            ++quantity;
    }
    return quantity;
}
