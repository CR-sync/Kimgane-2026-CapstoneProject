#include "Pch.h"

#include "Chip.h"

#include <algorithm>
#include <cstddef>

namespace Kimgane::Client::Chip
{
namespace
{
using Kimgane::Shared::Items::CHIP_MAX_POWER;
using Kimgane::Shared::Items::GetItemChipPowerCost;

constexpr std::array LOCAL_TEST_CHIPS{ItemId::Chip, ItemId::DetectionChip};
} // namespace

bool IsEquipped(const Slots& slots, ItemId itemId) noexcept
{
    return itemId != ItemId::None && std::find(slots.begin(), slots.end(), itemId) != slots.end();
}

int GetUsedPower(const Slots& slots) noexcept
{
    int usedPower = 0;
    for (const auto chipId : slots)
    {
        usedPower += GetItemChipPowerCost(chipId);
    }
    return usedPower;
}

int FindEquipSlot(const Slots& slots, ItemId itemId, std::uint64_t ownedQuantity) noexcept
{
    const int powerCost = GetItemChipPowerCost(itemId);
    if (powerCost <= 0 || GetUsedPower(slots) + powerCost > CHIP_MAX_POWER)
    {
        return -1;
    }

    const auto emptySlot = std::find(slots.begin(), slots.end(), ItemId::None);
    const auto equippedCount = static_cast<std::uint64_t>(std::count(slots.begin(), slots.end(), itemId));
    if (emptySlot == slots.end() || equippedCount >= ownedQuantity)
    {
        return -1;
    }

    return static_cast<int>(emptySlot - slots.begin());
}

std::span<const ItemId> GetLocalTestItems() noexcept
{
    return LOCAL_TEST_CHIPS;
}

void SetLocalTestSlot(Slots& slots, int slotIndex, ItemId itemId) noexcept
{
    if (slotIndex < 0 || static_cast<std::size_t>(slotIndex) >= slots.size())
    {
        return;
    }

    auto& slot = slots[static_cast<std::size_t>(slotIndex)];
    if (itemId == ItemId::None ||
        (slot == ItemId::None &&
         std::find(LOCAL_TEST_CHIPS.begin(), LOCAL_TEST_CHIPS.end(), itemId) != LOCAL_TEST_CHIPS.end() &&
         FindEquipSlot(slots, itemId, 1) >= 0))
    {
        slot = itemId;
    }
}
} // namespace Kimgane::Client::Chip
