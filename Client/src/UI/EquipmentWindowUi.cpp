#include "Pch.h"

#include "EquipmentWindowUi.h"

#include "InventoryUiSettings.h"
#include "PlayerHudSettings.h"
#include "TextLabel.h"
#include "../Rendering/Dx12Renderer.h"

#include <cstddef>

namespace Kimgane::Client
{
namespace
{
constexpr int ALIGN_LEFT = static_cast<int>(TextHorizontalAlignment::Left);
constexpr int ALIGN_MIDDLE = static_cast<int>(TextVerticalAlignment::Center);
} // namespace

void EquipmentWindowUi::Open(Kimgane::Shared::Items::ItemId itemId) noexcept
{
    mIsOpen = true;
    mItemId = itemId;
    // 부위 판정은 서버와 같은 Shared 기준을 씀
    const auto slot = Kimgane::Shared::Items::GetItemEquipmentSlot(itemId);
    mTargetSlot = slot == Kimgane::Shared::Items::EquipmentSlot::None ? -1 : static_cast<int>(slot);
}

void EquipmentWindowUi::Close() noexcept
{
    mIsOpen = false;
}

InventoryWindowAction EquipmentWindowUi::Update(const UiPointerState& pointer, float screenWidthPx,
                                                float screenHeightPx, const InventoryEquipState& equipState,
                                                int& clickedSlot) const noexcept
{
    using namespace InventoryUiSettings;

    if (!mIsOpen)
    {
        return InventoryWindowAction::None;
    }

    const UiPanelLayout layout = BuildLayout(screenWidthPx, screenHeightPx);
    // 장착된 칸을 클릭하면 해제
    for (int slotIndex = 0; slotIndex < EQUIP_SLOT_COUNT; ++slotIndex)
    {
        if (equipState.equipment[static_cast<std::size_t>(slotIndex)] != Kimgane::Shared::Items::ItemId::None &&
            InventoryUiDraw::WasButtonClicked(layout.ToScreen(EQUIP_SLOT_RECTS[slotIndex]), pointer, true))
        {
            clickedSlot = slotIndex;
            return InventoryWindowAction::Unequip;
        }
    }
    if (InventoryUiDraw::WasButtonClicked(layout.ToScreen(EQUIP_CANCEL_BUTTON_RECT), pointer, true))
    {
        return InventoryWindowAction::Cancel;
    }
    if (InventoryUiDraw::WasButtonClicked(layout.ToScreen(EQUIP_CONFIRM_BUTTON_RECT), pointer, mTargetSlot >= 0))
    {
        return InventoryWindowAction::Confirm;
    }
    return InventoryWindowAction::None;
}

void EquipmentWindowUi::Queue(Dx12Renderer& renderer, const UiPointerState& pointer,
                              const InventoryEquipState& equipState) const
{
    using namespace InventoryUiSettings;

    if (!mIsOpen)
    {
        return;
    }

    const UiPanelLayout layout =
        BuildLayout(renderer.GetUiWidthPx(), renderer.GetUiHeightPx());
    renderer.QueueUiImage(EQUIP_PANEL_PATH,
                          layout.ToScreen({0.0F, 0.0F, EQUIP_PANEL_SOURCE_WIDTH_PX, EQUIP_PANEL_SOURCE_HEIGHT_PX}));
    renderer.QueueUiText(EQUIP_TITLE_TEXT, layout.ToScreen(EQUIP_TITLE_RECT), TEXT_COLOR,
                         layout.ToScreenSize(EQUIP_TITLE_FONT_SIZE), ALIGN_LEFT, ALIGN_MIDDLE);

    for (int slotIndex = 0; slotIndex < EQUIP_SLOT_COUNT; ++slotIndex)
    {
        const bool isTarget = slotIndex == mTargetSlot;
        const DirectX::XMFLOAT4 rowRect = EQUIP_ROW_RECTS[slotIndex];
        const DirectX::XMFLOAT4 slotRect = EQUIP_SLOT_RECTS[slotIndex];
        // 부위 이름: 행 왼쪽 여백부터 슬롯 왼쪽까지
        const DirectX::XMFLOAT4 labelRect = {rowRect.x + EQUIP_ROW_LABEL_PADDING, rowRect.y,
                                             slotRect.x - rowRect.x - EQUIP_ROW_LABEL_PADDING, rowRect.w};
        renderer.QueueUiText(EQUIP_ROW_LABELS[slotIndex], layout.ToScreen(labelRect),
                             isTarget ? HIGHLIGHT_TEXT_COLOR : TEXT_COLOR, layout.ToScreenSize(EQUIP_ROW_FONT_SIZE),
                             ALIGN_LEFT, ALIGN_MIDDLE);

        const auto equippedItemId = equipState.equipment[static_cast<std::size_t>(slotIndex)];
        InventoryUiDraw::QueueSlot(renderer, layout.ToScreen(slotRect), isTarget,
                                   PlayerHudSettings::GetItemIconPath(equippedItemId));
    }

    const float buttonFontSizePx = layout.ToScreenSize(EQUIP_BUTTON_FONT_SIZE);
    InventoryUiDraw::QueueButton(renderer, layout.ToScreen(EQUIP_CANCEL_BUTTON_RECT), CANCEL_BUTTON_TEXT,
                                 buttonFontSizePx, pointer, true, false);
    InventoryUiDraw::QueueButton(renderer, layout.ToScreen(EQUIP_CONFIRM_BUTTON_RECT), CONFIRM_EQUIP_BUTTON_TEXT,
                                 buttonFontSizePx, pointer, mTargetSlot >= 0, true);
}

UiPanelLayout EquipmentWindowUi::BuildLayout(float screenWidthPx, float screenHeightPx) noexcept
{
    using namespace InventoryUiSettings;

    const float scale = screenHeightPx * EQUIP_PANEL_MAX_SCREEN_HEIGHT_RATIO / EQUIP_PANEL_SOURCE_HEIGHT_PX;
    return UiPanelLayout::Centered(EQUIP_PANEL_SOURCE_WIDTH_PX, EQUIP_PANEL_SOURCE_HEIGHT_PX, scale, screenWidthPx,
                                   screenHeightPx);
}
} // namespace Kimgane::Client
