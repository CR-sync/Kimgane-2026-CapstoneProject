#pragma once

#include "../../Shared/Items/ItemTypes.h"

#include <array>
#include <cstdint>
#include <span>

namespace Kimgane::Client::Chip
{
using Kimgane::Shared::Items::ItemId;
using Slots = std::array<ItemId, Kimgane::Shared::Items::CHIP_SLOT_COUNT>;

[[nodiscard]] bool IsEquipped(const Slots& slots, ItemId itemId) noexcept;
[[nodiscard]] int GetUsedPower(const Slots& slots) noexcept;
// 장착 조건을 만족하면 첫 빈 슬롯을 반환합니다. 장착할 수 없으면 -1을 반환합니다.
[[nodiscard]] int FindEquipSlot(const Slots& slots, ItemId itemId, std::uint64_t ownedQuantity) noexcept;

[[nodiscard]] std::span<const ItemId> GetLocalTestItems() noexcept;
void SetLocalTestSlot(Slots& slots, int slotIndex, ItemId itemId) noexcept;
} // namespace Kimgane::Client::Chip
