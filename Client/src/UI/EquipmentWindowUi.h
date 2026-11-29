#pragma once

#include "InventoryUiCommon.h"

namespace Kimgane::Client
{
class Dx12Renderer;

// 장비 탭의 '장비 장착' 버튼으로 여는 세로 창. 오른쪽에 머리/상체 갑옷/하체 갑옷/무기 4칸을 보여주고,
// 고른 아이템이 들어갈 부위를 강조함. '장착'을 누르면 InventoryUi가 장착 상태에 기록함.
// TODO: 왼쪽 영역에 3D 플레이어 모델 표시
class EquipmentWindowUi final
{
public:
    void Open(Kimgane::Shared::Items::ItemId itemId) noexcept;
    void Close() noexcept;
    [[nodiscard]] bool IsOpen() const noexcept { return mIsOpen; }
    [[nodiscard]] Kimgane::Shared::Items::ItemId GetItemId() const noexcept { return mItemId; }
    // 아이템이 들어갈 부위 (EQUIP_ROW_LABELS 순서). 장착할 수 없으면 -1.
    [[nodiscard]] int GetTargetSlot() const noexcept { return mTargetSlot; }

    [[nodiscard]] InventoryWindowAction Update(const UiPointerState& pointer, float screenWidthPx,
                                               float screenHeightPx) const noexcept;
    void Queue(Dx12Renderer& renderer, const UiPointerState& pointer, const InventoryEquipState& equipState) const;

private:
    [[nodiscard]] static UiPanelLayout BuildLayout(float screenWidthPx, float screenHeightPx) noexcept;

    bool mIsOpen = false;
    Kimgane::Shared::Items::ItemId mItemId = Kimgane::Shared::Items::ItemId::None;
    int mTargetSlot = -1;
};
} // namespace Kimgane::Client
