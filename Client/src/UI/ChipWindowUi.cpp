#include "Pch.h"

#include "ChipWindowUi.h"

#include "InventoryUiSettings.h"
#include "PlayerHudSettings.h"
#include "TextLabel.h"
#include "../Rendering/Dx12Renderer.h"

#include <algorithm>
#include <cstddef>
#include <string>

namespace Kimgane::Client
{
namespace
{
using Kimgane::Shared::Items::ItemId;

constexpr int ALIGN_LEFT = static_cast<int>(TextHorizontalAlignment::Left);
constexpr int ALIGN_CENTER = static_cast<int>(TextHorizontalAlignment::Center);
constexpr int ALIGN_RIGHT = static_cast<int>(TextHorizontalAlignment::Right);
constexpr int ALIGN_TOP = static_cast<int>(TextVerticalAlignment::Top);
constexpr int ALIGN_MIDDLE = static_cast<int>(TextVerticalAlignment::Center);

std::wstring FormatPower(int power)
{
    return std::to_wstring(power) + L" / " + std::to_wstring(Kimgane::Shared::Items::CHIP_MAX_POWER);
}
} // namespace

void ChipWindowUi::Open(ItemId itemId, std::uint64_t ownedQuantity) noexcept
{
    mIsOpen = true;
    mItemId = itemId;
    mOwnedQuantity = ownedQuantity;
}

void ChipWindowUi::Close() noexcept
{
    mIsOpen = false;
}

int ChipWindowUi::FindEmptySlot(const InventoryEquipState& equipState) noexcept
{
    for (std::size_t slotIndex = 0; slotIndex < equipState.chips.size(); ++slotIndex)
    {
        if (equipState.chips[slotIndex] == ItemId::None)
        {
            return static_cast<int>(slotIndex);
        }
    }
    return -1;
}

bool ChipWindowUi::CanEquip(const InventoryEquipState& equipState) const noexcept
{
    const int powerCost = Kimgane::Shared::Items::GetItemChipPowerCost(mItemId);
    const auto equippedCount =
        static_cast<std::uint64_t>(std::count(equipState.chips.begin(), equipState.chips.end(), mItemId));
    return FindEmptySlot(equipState) >= 0 && powerCost > 0 &&
           GetUsedPower(equipState) + powerCost <= Kimgane::Shared::Items::CHIP_MAX_POWER &&
           equippedCount < mOwnedQuantity; // 가진 개수보다 많이 꽂을 수 없음
}

InventoryWindowAction ChipWindowUi::Update(const UiPointerState& pointer, float screenWidthPx, float screenHeightPx,
                                           const InventoryEquipState& equipState, int& clickedSlot) const noexcept
{
    using namespace InventoryUiSettings;

    if (!mIsOpen)
    {
        return InventoryWindowAction::None;
    }

    const UiPanelLayout layout = BuildLayout(screenWidthPx, screenHeightPx);
    // 장착된 칩 칸을 클릭하면 해제
    for (int slotIndex = 0; slotIndex < CHIP_SLOT_COUNT; ++slotIndex)
    {
        if (equipState.chips[static_cast<std::size_t>(slotIndex)] != ItemId::None &&
            InventoryUiDraw::WasButtonClicked(layout.ToScreen(CHIP_SLOT_RECTS[slotIndex]), pointer, true))
        {
            clickedSlot = slotIndex;
            return InventoryWindowAction::Unequip;
        }
    }
    if (InventoryUiDraw::WasButtonClicked(layout.ToScreen(CHIP_CANCEL_BUTTON_RECT), pointer, true))
    {
        return InventoryWindowAction::Cancel;
    }
    if (InventoryUiDraw::WasButtonClicked(layout.ToScreen(CHIP_CONFIRM_BUTTON_RECT), pointer, CanEquip(equipState)))
    {
        return InventoryWindowAction::Confirm;
    }
    return InventoryWindowAction::None;
}

void ChipWindowUi::Queue(Dx12Renderer& renderer, const UiPointerState& pointer,
                         const InventoryEquipState& equipState) const
{
    using namespace InventoryUiSettings;

    if (!mIsOpen)
    {
        return;
    }

    const UiPanelLayout layout =
        BuildLayout(renderer.GetUiWidthPx(), renderer.GetUiHeightPx());
    renderer.QueueUiImage(CHIP_PANEL_PATH,
                          layout.ToScreen({0.0F, 0.0F, CHIP_PANEL_SOURCE_WIDTH_PX, CHIP_PANEL_SOURCE_HEIGHT_PX}));
    renderer.QueueUiText(CHIP_TITLE_TEXT, layout.ToScreen(CHIP_TITLE_RECT), TEXT_COLOR,
                         layout.ToScreenSize(CHIP_TITLE_FONT_SIZE), ALIGN_LEFT, ALIGN_MIDDLE);

    // 칩 이름 | 장착 전력 N
    const int powerCost = Kimgane::Shared::Items::GetItemChipPowerCost(mItemId);
    renderer.QueueUiText(GetItemDisplayName(mItemId), layout.ToScreen(CHIP_ITEM_NAME_RECT), TEXT_COLOR,
                         layout.ToScreenSize(CHIP_ITEM_NAME_FONT_SIZE), ALIGN_LEFT, ALIGN_MIDDLE);
    renderer.QueueUiText(std::wstring(POWER_COST_LABEL_TEXT) + L" " + std::to_wstring(powerCost),
                         layout.ToScreen(CHIP_POWER_COST_RECT), SUB_TEXT_COLOR, layout.ToScreenSize(CHIP_TEXT_FONT_SIZE),
                         ALIGN_RIGHT, ALIGN_MIDDLE);

    // 슬롯 3칸: 장착될 칸(빈 칸 중 첫 칸)을 강조
    const bool canEquip = CanEquip(equipState);
    const int targetSlot = canEquip ? FindEmptySlot(equipState) : -1;
    for (int slotIndex = 0; slotIndex < CHIP_SLOT_COUNT; ++slotIndex)
    {
        const DirectX::XMFLOAT4 slotRect = CHIP_SLOT_RECTS[slotIndex];
        const ItemId equippedItemId = equipState.chips[static_cast<std::size_t>(slotIndex)];
        InventoryUiDraw::QueueSlot(renderer, layout.ToScreen(slotRect), slotIndex == targetSlot,
                                   PlayerHudSettings::GetItemIconPath(equippedItemId));

        const DirectX::XMFLOAT4 labelRect = {slotRect.x, slotRect.y + slotRect.w + CHIP_SLOT_LABEL_GAP, slotRect.z,
                                             CHIP_SLOT_LABEL_HEIGHT};
        renderer.QueueUiText(CHIP_SLOT_LABEL_PREFIX + std::to_wstring(slotIndex + 1), layout.ToScreen(labelRect),
                             SUB_TEXT_COLOR, layout.ToScreenSize(CHIP_TEXT_FONT_SIZE), ALIGN_CENTER, ALIGN_TOP);
    }

    // 전력: "사용 중 / 최대 → 장착 후 / 최대" (장착할 수 없으면 현재 값만)
    const int usedPower = GetUsedPower(equipState);
    const int projectedPower = canEquip ? usedPower + powerCost : usedPower;
    renderer.QueueUiText(CHIP_POWER_LABEL_TEXT, layout.ToScreen(CHIP_POWER_LABEL_RECT), TEXT_COLOR,
                         layout.ToScreenSize(CHIP_TEXT_FONT_SIZE), ALIGN_LEFT, ALIGN_MIDDLE);
    const std::wstring powerText =
        canEquip ? FormatPower(usedPower) + L" → " + FormatPower(projectedPower) : FormatPower(usedPower);
    renderer.QueueUiText(powerText, layout.ToScreen(CHIP_POWER_VALUE_RECT), HIGHLIGHT_TEXT_COLOR,
                         layout.ToScreenSize(CHIP_POWER_VALUE_FONT_SIZE), ALIGN_RIGHT, ALIGN_MIDDLE);
    QueuePowerGauge(renderer, layout, usedPower, projectedPower);

    const float buttonFontSizePx = layout.ToScreenSize(BUTTON_FONT_SIZE);
    InventoryUiDraw::QueueButton(renderer, layout.ToScreen(CHIP_CANCEL_BUTTON_RECT), CANCEL_BUTTON_TEXT,
                                 buttonFontSizePx, pointer, true, false);
    InventoryUiDraw::QueueButton(renderer, layout.ToScreen(CHIP_CONFIRM_BUTTON_RECT), CONFIRM_EQUIP_BUTTON_TEXT,
                                 buttonFontSizePx, pointer, canEquip, true);
}

void ChipWindowUi::QueuePowerGauge(Dx12Renderer& renderer, const UiPanelLayout& layout, int usedPower,
                                   int projectedPower) const
{
    using namespace InventoryUiSettings;

    // 전력 1당 세그먼트 하나. 트랙 너비를 세그먼트 수로 나눠 같은 간격으로 반복.
    constexpr int MAX_POWER = Kimgane::Shared::Items::CHIP_MAX_POWER; // 서버와 같은 최대 전력
    const DirectX::XMFLOAT4 track = CHIP_POWER_TRACK_RECT;
    const float segmentWidth =
        (track.z - POWER_SEGMENT_GAP * static_cast<float>(MAX_POWER - 1)) / static_cast<float>(MAX_POWER);
    for (int segmentIndex = 0; segmentIndex < MAX_POWER; ++segmentIndex)
    {
        const wchar_t* imagePath = POWER_SEGMENT_EMPTY_PATH;
        if (segmentIndex < usedPower)
        {
            imagePath = POWER_SEGMENT_FILLED_PATH;
        }
        else if (segmentIndex < projectedPower)
        {
            imagePath = POWER_SEGMENT_PROJECTION_PATH;
        }
        const float segmentX = track.x + (segmentWidth + POWER_SEGMENT_GAP) * static_cast<float>(segmentIndex);
        renderer.QueueUiImage(imagePath, layout.ToScreen({segmentX, track.y, segmentWidth, track.w}));
    }
}

UiPanelLayout ChipWindowUi::BuildLayout(float screenWidthPx, float screenHeightPx) noexcept
{
    using namespace InventoryUiSettings;

    return UiPanelLayout::Centered(CHIP_PANEL_SOURCE_WIDTH_PX, CHIP_PANEL_SOURCE_HEIGHT_PX,
                                   ComputeInventoryPanelScale(screenWidthPx, screenHeightPx), screenWidthPx,
                                   screenHeightPx);
}

int ChipWindowUi::GetUsedPower(const InventoryEquipState& equipState) noexcept
{
    int usedPower = 0;
    for (const ItemId chipItemId : equipState.chips)
    {
        usedPower += Kimgane::Shared::Items::GetItemChipPowerCost(chipItemId);
    }
    return usedPower;
}
} // namespace Kimgane::Client
