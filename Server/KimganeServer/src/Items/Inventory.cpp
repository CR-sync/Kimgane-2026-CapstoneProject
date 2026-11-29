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
    // None이나 범위 밖의 장비 부위가 들어오면 배열 접근 전에 거절함
    const auto index = static_cast<std::size_t>(slot);
    if (index >= mEquipment.size())
        return false;
    // 해제 요청은 부위만 확인함. 장착 요청은 아이템 부위와 보유 여부도 확인함
    if (itemId != ItemId::None &&
        (Kimgane::Shared::Items::GetItemEquipmentSlot(itemId) != slot || GetQuantity(itemId) == 0))
        return false;

    // 교체해도 총 보유 수량은 그대로 유지함
    mEquipment[index] = itemId;
    return true;
}

bool Inventory::SetChip(std::size_t slotIndex, ItemId itemId)
{
    using Kimgane::Shared::Items::GetItemChipPowerCost;
    if (slotIndex >= mChips.size())
        return false;
    const ItemId previous = mChips[slotIndex];
    // 같은 슬롯에 같은 칩을 다시 요청하면 기존 상태로 성공 처리함
    if (previous == itemId)
        return true;
    if (itemId != ItemId::None)
    {
        const int cost = GetItemChipPowerCost(itemId);
        // 칩 종류인지 확인하고, 다른 슬롯에 장착한 개수를 제외한 여분이 있는지 확인함
        if (cost <= 0 || GetQuantity(itemId) <= GetEquippedQuantity(itemId))
            return false;

        // 교체할 슬롯의 기존 전력을 제외한 뒤 새 칩 전력 합산함
        const int power = GetUsedChipPower() - GetItemChipPowerCost(previous) + cost;
        if (power > Kimgane::Shared::Items::CHIP_MAX_POWER)
            return false;
    }
    // 모든 검증을 통과한 뒤 반영함. None이면 해당 슬롯만 비움
    mChips[slotIndex] = itemId;
    return true;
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
