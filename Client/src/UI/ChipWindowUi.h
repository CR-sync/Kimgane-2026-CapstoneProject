#pragma once

#include "InventoryUiCommon.h"

#include <cstdint>

namespace Kimgane::Client
{
class Dx12Renderer;

// 칩 탭의 '칩 장착' 버튼으로 여는 창. 칩 슬롯 3칸과 전력 게이지(사용 중 → 장착 후)를 보여줌.
// 빈 슬롯 중 첫 칸에 장착되고, 빈 칸이 없거나 전력이 모자라거나 보유 수량만큼 이미 장착했으면 '장착'을 막음.
class ChipWindowUi final
{
public:
    void Open(Kimgane::Shared::Items::ItemId itemId, std::uint64_t ownedQuantity) noexcept;
    void Close() noexcept;
    [[nodiscard]] bool IsOpen() const noexcept { return mIsOpen; }
    [[nodiscard]] Kimgane::Shared::Items::ItemId GetItemId() const noexcept { return mItemId; }

    // 장착될 칸 (빈 슬롯 중 첫 칸). 없으면 -1.
    [[nodiscard]] static int FindEmptySlot(const InventoryEquipState& equipState) noexcept;
    [[nodiscard]] bool CanEquip(const InventoryEquipState& equipState) const noexcept;

    // 장착된 칩 칸을 클릭하면 Unequip을 돌려주고 clickedSlot에 그 칸 번호를 넣음
    [[nodiscard]] InventoryWindowAction Update(const UiPointerState& pointer, float screenWidthPx, float screenHeightPx,
                                               const InventoryEquipState& equipState,
                                               int& clickedSlot) const noexcept;
    void Queue(Dx12Renderer& renderer, const UiPointerState& pointer, const InventoryEquipState& equipState) const;

private:
    [[nodiscard]] static UiPanelLayout BuildLayout(float screenWidthPx, float screenHeightPx) noexcept;
    [[nodiscard]] static int GetUsedPower(const InventoryEquipState& equipState) noexcept;

    void QueuePowerGauge(Dx12Renderer& renderer, const UiPanelLayout& layout, int usedPower, int projectedPower) const;

    bool mIsOpen = false;
    Kimgane::Shared::Items::ItemId mItemId = Kimgane::Shared::Items::ItemId::None;
    std::uint64_t mOwnedQuantity = 0;
};
} // namespace Kimgane::Client
