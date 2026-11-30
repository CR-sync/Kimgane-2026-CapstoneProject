#include "Pch.h"

#include "InventoryUi.h"

#include "../Input/InputManager.h"
#include "../Rendering/Dx12Renderer.h"
#include "TextLabel.h"

#include <algorithm>
#include <cstddef>
#include <string>

namespace Kimgane::Client
{
namespace
{
using InventoryUiDraw::ContainsPoint;

constexpr int ALIGN_LEFT = static_cast<int>(TextHorizontalAlignment::Left);
constexpr int ALIGN_CENTER = static_cast<int>(TextHorizontalAlignment::Center);
constexpr int ALIGN_RIGHT = static_cast<int>(TextHorizontalAlignment::Right);
constexpr int ALIGN_TOP = static_cast<int>(TextVerticalAlignment::Top);
constexpr int ALIGN_MIDDLE = static_cast<int>(TextVerticalAlignment::Center);
constexpr int ALIGN_BOTTOM = static_cast<int>(TextVerticalAlignment::Bottom);
} // namespace

void InventoryUi::Open() noexcept
{
    mIsOpen = true;
    mSelectedIndex = 0; // 열 때마다 첫 아이템부터 보여줌
}

void InventoryUi::Close() noexcept
{
    mIsOpen = false;
    mEquipmentWindow.Close();
    mChipWindow.Close();
}

bool InventoryUi::CloseSubWindow() noexcept
{
    if (!mEquipmentWindow.IsOpen() && !mChipWindow.IsOpen())
    {
        return false;
    }
    mEquipmentWindow.Close();
    mChipWindow.Close();
    return true;
}

void InventoryUi::Update(const InputManager& inputManager, float screenWidthPx, float screenHeightPx,
                         const InventoryUiState& state)
{
    if (!mIsOpen)
    {
        return;
    }

    mPointer.cursorPx = inputManager.GetCursorPositionPx();
    mPointer.isDown = inputManager.IsKeyDown(InputKey::UiClick);
    mPointer.wasClicked = inputManager.WasKeyPressed(InputKey::UiClick);

    // 장착 창이 떠 있으면 클릭은 그 창만 받음
    if (mEquipmentWindow.IsOpen() || mChipWindow.IsOpen())
    {
        UpdateSubWindows(screenWidthPx, screenHeightPx, state.equipState);
        return;
    }
    UpdateMainWindow(screenWidthPx, screenHeightPx, state);
}

bool InventoryUi::PopEquipRequest(InventoryEquipRequest& request)
{
    if (mPendingEquipRequests.empty())
    {
        return false;
    }
    request = mPendingEquipRequests.front();
    mPendingEquipRequests.erase(mPendingEquipRequests.begin());
    return true;
}

bool InventoryUi::PopUseItemRequest(Kimgane::Shared::Items::ItemId& itemId)
{
    if (mPendingUseItems.empty())
    {
        return false;
    }
    itemId = mPendingUseItems.front();
    mPendingUseItems.erase(mPendingUseItems.begin());
    return true;
}

void InventoryUi::UpdateSubWindows(float screenWidthPx, float screenHeightPx, const InventoryEquipState& equipState)
{
    using Kimgane::Shared::Items::ItemId;

    // 장착 상태는 여기서 바꾸지 않고 서버에 요청만 함. 성공하면 서버가 전체 상태를 보내서 화면이 갱신됨.
    int clickedSlot = -1;
    if (mEquipmentWindow.IsOpen())
    {
        const InventoryWindowAction action =
            mEquipmentWindow.Update(mPointer, screenWidthPx, screenHeightPx, equipState, clickedSlot);
        if (action == InventoryWindowAction::Confirm)
        {
            mPendingEquipRequests.push_back({false, mEquipmentWindow.GetTargetSlot(), mEquipmentWindow.GetItemId()});
        }
        else if (action == InventoryWindowAction::Unequip)
        {
            mPendingEquipRequests.push_back({false, clickedSlot, ItemId::None});
        }
        // 해제는 창을 열어둔 채로 (해제 후 바로 장착할 수 있게)
        if (action == InventoryWindowAction::Confirm || action == InventoryWindowAction::Cancel)
        {
            mEquipmentWindow.Close();
        }
        return;
    }

    const InventoryWindowAction action =
        mChipWindow.Update(mPointer, screenWidthPx, screenHeightPx, equipState, clickedSlot);
    if (action == InventoryWindowAction::Confirm)
    {
        mPendingEquipRequests.push_back({true, ChipWindowUi::FindEmptySlot(equipState), mChipWindow.GetItemId()});
    }
    else if (action == InventoryWindowAction::Unequip)
    {
        mPendingEquipRequests.push_back({true, clickedSlot, ItemId::None});
    }
    if (action == InventoryWindowAction::Confirm || action == InventoryWindowAction::Cancel)
    {
        mChipWindow.Close();
    }
}

void InventoryUi::UpdateMainWindow(float screenWidthPx, float screenHeightPx, const InventoryUiState& state)
{
    using namespace InventoryUiSettings;

    if (!mPointer.wasClicked)
    {
        return;
    }

    const UiPanelLayout layout = BuildLayout(screenWidthPx, screenHeightPx);
    for (int tabIndex = 0; tabIndex < TAB_COUNT; ++tabIndex)
    {
        if (ContainsPoint(layout.ToScreen(TAB_RECTS[tabIndex]), mPointer.cursorPx))
        {
            if (tabIndex != mSelectedTabIndex)
            {
                mSelectedTabIndex = tabIndex;
                mSelectedIndex = 0; // 탭을 바꾸면 그 탭의 첫 아이템부터
            }
            return;
        }
    }

    const int itemCount = static_cast<int>(CollectTabItems(state).size());
    for (int slotIndex = 0; slotIndex < itemCount; ++slotIndex)
    {
        if (ContainsPoint(layout.ToScreen(GetBagSlotSourceRect(slotIndex)), mPointer.cursorPx))
        {
            mSelectedIndex = slotIndex; // 빈 칸 클릭은 무시하고 기존 선택 유지
            return;
        }
    }

    const InventoryItemView* selectedItem = FindSelectedItem(state);
    if (mSelectedTabIndex == GENERAL_TAB_INDEX)
    {
        // 사용 요청만 모아두고, 수량은 서버 결과 패킷으로 갱신됨
        if (InventoryUiDraw::WasButtonClicked(layout.ToScreen(USE_BUTTON_RECT), mPointer,
                                              IsUseButtonEnabled(selectedItem)))
        {
            mPendingUseItems.push_back(selectedItem->itemId);
        }
        // TODO: 조합 규칙이 정해지면 '조합' 클릭 시 조합 창 연결 (지금은 IsCraftButtonEnabled가 항상 false)
        return;
    }
    if (!InventoryUiDraw::WasButtonClicked(layout.ToScreen(ACTION_BUTTON_RECT), mPointer,
                                           IsActionButtonEnabled(selectedItem)))
    {
        return;
    }
    if (mSelectedTabIndex == EQUIPMENT_TAB_INDEX)
    {
        mEquipmentWindow.Open(selectedItem->itemId);
    }
    else if (mSelectedTabIndex == CHIP_TAB_INDEX)
    {
        mChipWindow.Open(selectedItem->itemId, selectedItem->quantity);
    }
}

void InventoryUi::Queue(Dx12Renderer& renderer, const InventoryUiState& state) const
{
    if (!mIsOpen)
    {
        return;
    }

    const UiPanelLayout layout =
        BuildLayout(renderer.GetUiWidthPx(), renderer.GetUiHeightPx());
    renderer.QueueUiImage(InventoryUiSettings::PANEL_PATH,
                          layout.ToScreen({0.0F, 0.0F, InventoryUiSettings::PANEL_SOURCE_WIDTH_PX,
                                           InventoryUiSettings::PANEL_SOURCE_HEIGHT_PX}));

    const std::vector<const InventoryItemView*> tabItems = CollectTabItems(state);
    const int selectedIndex = GetValidSelectedIndex(static_cast<int>(tabItems.size()));
    QueueHeader(renderer, layout);
    QueueDetail(renderer, layout, selectedIndex >= 0 ? tabItems[static_cast<std::size_t>(selectedIndex)] : nullptr);
    QueueBag(renderer, layout, tabItems, selectedIndex);

    // 장착 창은 인벤토리 위에 겹쳐 그림
    mEquipmentWindow.Queue(renderer, mPointer, state.equipState);
    mChipWindow.Queue(renderer, mPointer, state.equipState);
}

UiPanelLayout InventoryUi::BuildLayout(float screenWidthPx, float screenHeightPx) noexcept
{
    using namespace InventoryUiSettings;

    return UiPanelLayout::Centered(PANEL_SOURCE_WIDTH_PX, PANEL_SOURCE_HEIGHT_PX,
                                   ComputeInventoryPanelScale(screenWidthPx, screenHeightPx), screenWidthPx,
                                   screenHeightPx);
}

DirectX::XMFLOAT4 InventoryUi::GetBagSlotSourceRect(int slotIndex) noexcept
{
    using namespace InventoryUiSettings;

    const int column = slotIndex % BAG_COLUMNS;
    const int row = slotIndex / BAG_COLUMNS;
    return {BAG_ORIGIN_X + BAG_STEP_X * static_cast<float>(column), BAG_ORIGIN_Y + BAG_STEP_Y * static_cast<float>(row),
            BAG_SLOT_SIZE, BAG_SLOT_SIZE};
}

std::vector<const InventoryItemView*> InventoryUi::CollectTabItems(const InventoryUiState& state) const
{
    std::vector<const InventoryItemView*> tabItems;
    for (const InventoryItemView& item : state.items)
    {
        if (InventoryUiSettings::GetItemTabIndex(item.itemId) != mSelectedTabIndex)
        {
            continue;
        }
        tabItems.push_back(&item);
        if (static_cast<int>(tabItems.size()) >= InventoryUiSettings::BAG_SLOT_COUNT)
        {
            break;
        }
    }
    return tabItems;
}

int InventoryUi::GetValidSelectedIndex(int itemCount) const noexcept
{
    if (itemCount == 0)
    {
        return -1;
    }
    // 선택한 아이템을 다 써서 칸이 줄면 마지막 칸으로 옮김
    return std::clamp(mSelectedIndex, 0, itemCount - 1);
}

const InventoryItemView* InventoryUi::FindSelectedItem(const InventoryUiState& state) const
{
    const std::vector<const InventoryItemView*> tabItems = CollectTabItems(state);
    const int selectedIndex = GetValidSelectedIndex(static_cast<int>(tabItems.size()));
    return selectedIndex >= 0 ? tabItems[static_cast<std::size_t>(selectedIndex)] : nullptr;
}

bool InventoryUi::IsActionButtonEnabled(const InventoryItemView* selectedItem) const noexcept
{
    using namespace InventoryUiSettings;

    if (selectedItem == nullptr)
    {
        return false;
    }
    switch (mSelectedTabIndex)
    {
    case EQUIPMENT_TAB_INDEX:
        return Kimgane::Shared::Items::GetItemEquipmentSlot(selectedItem->itemId) !=
               Kimgane::Shared::Items::EquipmentSlot::None;
    case CHIP_TAB_INDEX:
        return Kimgane::Shared::Items::GetItemChipPowerCost(selectedItem->itemId) > 0;
    default:
        return false; // 일반 탭은 사용·조합 버튼을 따로 판정
    }
}

bool InventoryUi::IsUseButtonEnabled(const InventoryItemView* selectedItem) noexcept
{
    return selectedItem != nullptr && selectedItem->quantity > 0 &&
           InventoryUiSettings::IsItemUsable(selectedItem->itemId);
}

bool InventoryUi::IsCraftButtonEnabled(const InventoryItemView* selectedItem) noexcept
{
    (void)selectedItem;
    return false; // TODO: 조합 규칙이 정해지면 조합 가능한 아이템인지 판정
}

void InventoryUi::QueueHeader(Dx12Renderer& renderer, const UiPanelLayout& layout) const
{
    using namespace InventoryUiSettings;

    renderer.QueueUiText(TITLE_TEXT, layout.ToScreen(TITLE_RECT), TEXT_COLOR, layout.ToScreenSize(TITLE_FONT_SIZE),
                         ALIGN_LEFT, ALIGN_MIDDLE);

    for (int tabIndex = 0; tabIndex < TAB_COUNT; ++tabIndex)
    {
        const bool isSelected = tabIndex == mSelectedTabIndex;
        const DirectX::XMFLOAT4 tabRectPx = layout.ToScreen(TAB_RECTS[tabIndex]);
        renderer.QueueUiImage(isSelected ? TAB_SELECTED_PATH : TAB_DEFAULT_PATH, tabRectPx);
        renderer.QueueUiText(TAB_LABELS[tabIndex], tabRectPx,
                             isSelected ? TAB_SELECTED_TEXT_COLOR : TAB_DEFAULT_TEXT_COLOR,
                             layout.ToScreenSize(TAB_FONT_SIZE), ALIGN_CENTER, ALIGN_MIDDLE);
    }
}

void InventoryUi::QueueDetail(Dx12Renderer& renderer, const UiPanelLayout& layout,
                              const InventoryItemView* selectedItem) const
{
    using namespace InventoryUiSettings;

    const DirectX::XMFLOAT4 iconFrameRectPx = layout.ToScreen(DETAIL_ICON_RECT);
    InventoryUiDraw::QueueSlot(renderer, iconFrameRectPx, false,
                               selectedItem != nullptr ? selectedItem->iconPath : nullptr);
    renderer.QueueUiFillRect(layout.ToScreen(DETAIL_DIVIDER_RECT), DIVIDER_COLOR);
    // 아이템이 없어도 버튼 자리는 흐리게 보여줌
    const float buttonFontSizePx = layout.ToScreenSize(BUTTON_FONT_SIZE);
    if (mSelectedTabIndex == GENERAL_TAB_INDEX)
    {
        InventoryUiDraw::QueueButton(renderer, layout.ToScreen(USE_BUTTON_RECT), USE_BUTTON_TEXT, buttonFontSizePx,
                                     mPointer, IsUseButtonEnabled(selectedItem), true);
        InventoryUiDraw::QueueButton(renderer, layout.ToScreen(CRAFT_BUTTON_RECT), CRAFT_BUTTON_TEXT, buttonFontSizePx,
                                     mPointer, IsCraftButtonEnabled(selectedItem), true);
    }
    else
    {
        InventoryUiDraw::QueueButton(renderer, layout.ToScreen(ACTION_BUTTON_RECT),
                                     ACTION_BUTTON_LABELS[mSelectedTabIndex], buttonFontSizePx, mPointer,
                                     IsActionButtonEnabled(selectedItem), true);
    }

    if (selectedItem == nullptr)
    {
        renderer.QueueUiText(EMPTY_DETAIL_TEXT, layout.ToScreen(DESCRIPTION_RECT), SUB_TEXT_COLOR,
                             layout.ToScreenSize(DESCRIPTION_FONT_SIZE), ALIGN_LEFT, ALIGN_TOP);
        return;
    }

    const InventoryItemView& item = *selectedItem;
    const float quantityFontSizePx = layout.ToScreenSize(QUANTITY_FONT_SIZE);
    renderer.QueueUiText(GetItemDisplayName(item.itemId), layout.ToScreen(DETAIL_TITLE_RECT), TEXT_COLOR,
                         layout.ToScreenSize(DETAIL_TITLE_FONT_SIZE), ALIGN_LEFT, ALIGN_MIDDLE);
    renderer.QueueUiText(QUANTITY_LABEL_TEXT, layout.ToScreen(QUANTITY_LABEL_RECT), SUB_TEXT_COLOR, quantityFontSizePx,
                         ALIGN_LEFT, ALIGN_MIDDLE);
    renderer.QueueUiText(std::to_wstring(item.quantity), layout.ToScreen(QUANTITY_VALUE_RECT), TEXT_COLOR,
                         quantityFontSizePx, ALIGN_RIGHT, ALIGN_MIDDLE);

    // 칩은 장착 전력 줄을 하나 더
    const int powerCost = Kimgane::Shared::Items::GetItemChipPowerCost(item.itemId);
    if (powerCost > 0)
    {
        renderer.QueueUiText(POWER_COST_LABEL_TEXT, layout.ToScreen(POWER_COST_LABEL_RECT), SUB_TEXT_COLOR,
                             quantityFontSizePx, ALIGN_LEFT, ALIGN_MIDDLE);
        renderer.QueueUiText(std::to_wstring(powerCost), layout.ToScreen(POWER_COST_VALUE_RECT), HIGHLIGHT_TEXT_COLOR,
                             quantityFontSizePx, ALIGN_RIGHT, ALIGN_MIDDLE);
    }

    renderer.QueueUiText(GetItemDescription(item.itemId), layout.ToScreen(DESCRIPTION_RECT), SUB_TEXT_COLOR,
                         layout.ToScreenSize(DESCRIPTION_FONT_SIZE), ALIGN_LEFT, ALIGN_TOP);
}

void InventoryUi::QueueBag(Dx12Renderer& renderer, const UiPanelLayout& layout,
                           const std::vector<const InventoryItemView*>& tabItems, int selectedIndex) const
{
    using namespace InventoryUiSettings;

    const int itemCount = static_cast<int>(tabItems.size());
    const float textInsetPx = layout.ToScreenSize(SLOT_TEXT_INSET);

    for (int slotIndex = 0; slotIndex < BAG_SLOT_COUNT; ++slotIndex)
    {
        const DirectX::XMFLOAT4 slotRectPx = layout.ToScreen(GetBagSlotSourceRect(slotIndex));
        if (slotIndex >= itemCount)
        {
            renderer.QueueUiImage(SLOT_NORMAL_PATH, slotRectPx, EMPTY_SLOT_OPACITY);
            continue;
        }

        const InventoryItemView& item = *tabItems[static_cast<std::size_t>(slotIndex)];
        InventoryUiDraw::QueueSlot(renderer, slotRectPx, slotIndex == selectedIndex, item.iconPath);
        renderer.QueueUiText(std::to_wstring(item.quantity),
                             {slotRectPx.x, slotRectPx.y, slotRectPx.z - textInsetPx, slotRectPx.w - textInsetPx * 0.6F},
                             TEXT_COLOR, layout.ToScreenSize(SLOT_COUNT_FONT_SIZE), ALIGN_RIGHT, ALIGN_BOTTOM);
    }
}
} // namespace Kimgane::Client
