#pragma once

#include "ChipWindowUi.h"
#include "EquipmentWindowUi.h"
#include "InventoryUiCommon.h"
#include "InventoryUiSettings.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace Kimgane::Client
{
class Dx12Renderer;
class InputManager;

struct InventoryItemView
{
    Kimgane::Shared::Items::ItemId itemId = Kimgane::Shared::Items::ItemId::None;
    const wchar_t* iconPath = nullptr;
    std::uint64_t quantity = 0;
};

struct ChipEquipRequest
{
    std::uint8_t slotIndex;
    Kimgane::Shared::Items::ItemId itemId;
};

// 인벤토리 창이 그릴 값 묶음. GameScene이 매 프레임 채워서 넘김.
struct InventoryUiState
{
    // 획득 순서대로. 가방 칸 수(16)를 넘는 아이템은 표시하지 않음.
    std::vector<InventoryItemView> items;
    ChipSlots chips = {};
    bool chipEquipPending = false;
    const wchar_t* chipEquipMessage = nullptr;
};

// I키로 여닫는 인벤토리 창.
// 열려 있는 동안에도 게임은 계속 진행되고, 이동·사격 같은 조작만 InputManager에서 막음.
// - 위쪽 탭(일반/장비/칩)을 클릭하면 그 분류 아이템만 오른쪽 4x4 가방에 보여줌
// - 가방 칸을 클릭하면 왼쪽에 그 아이템의 상세를 보여줌
// - 상세 아래 버튼: 장비 탭은 장비 장착 창, 칩 탭은 칩 장착 창을 엶 (일반 탭의 조합은 미구현)
class InventoryUi final
{
public:
    void Open() noexcept;
    // 장비·칩 장착 창도 같이 닫음
    void Close() noexcept;
    [[nodiscard]] bool IsOpen() const noexcept { return mIsOpen; }
    // 장비·칩 장착 창이 떠 있으면 그것만 닫고 true. ESC는 위에 뜬 창부터 닫음.
    bool CloseSubWindow() noexcept;

    // 클릭 처리. 열려 있을 때만 호출.
    [[nodiscard]] std::optional<ChipEquipRequest> Update(const InputManager& inputManager, float screenWidthPx,
                                                         float screenHeightPx, const InventoryUiState& state);
    void Queue(Dx12Renderer& renderer, const InventoryUiState& state) const;

private:
    [[nodiscard]] static UiPanelLayout BuildLayout(float screenWidthPx, float screenHeightPx) noexcept;
    [[nodiscard]] static DirectX::XMFLOAT4 GetBagSlotSourceRect(int slotIndex) noexcept;
    // 현재 탭에 속한 아이템만 획득 순서대로 (최대 가방 칸 수)
    [[nodiscard]] std::vector<const InventoryItemView*> CollectTabItems(const InventoryUiState& state) const;
    // 칸 개수가 바뀌어도 선택이 범위를 벗어나지 않게 맞춘 선택 칸. 아이템이 없으면 -1.
    [[nodiscard]] int GetValidSelectedIndex(int itemCount) const noexcept;
    [[nodiscard]] const InventoryItemView* FindSelectedItem(const InventoryUiState& state) const;
    // 상세 아래 버튼을 누를 수 있는지 (조합은 아직 기능이 없어서 항상 false)
    [[nodiscard]] bool IsActionButtonEnabled(const InventoryItemView* selectedItem, bool chipEquipPending) const noexcept;

    [[nodiscard]] std::optional<ChipEquipRequest> UpdateSubWindows(float screenWidthPx, float screenHeightPx,
                                                                   const InventoryUiState& state);
    void UpdateMainWindow(float screenWidthPx, float screenHeightPx, const InventoryUiState& state);

    void QueueHeader(Dx12Renderer& renderer, const UiPanelLayout& layout) const;
    void QueueDetail(Dx12Renderer& renderer, const UiPanelLayout& layout,
                     const InventoryItemView* selectedItem, bool chipEquipPending) const;
    void QueueBag(Dx12Renderer& renderer, const UiPanelLayout& layout,
                  const std::vector<const InventoryItemView*>& tabItems, int selectedIndex) const;

    bool mIsOpen = false;
    int mSelectedTabIndex = InventoryUiSettings::GENERAL_TAB_INDEX; // 닫았다 열어도 마지막 탭 유지
    int mSelectedIndex = 0;
    UiPointerState mPointer;
    InventoryEquipState mEquipState;
    EquipmentWindowUi mEquipmentWindow;
    ChipWindowUi mChipWindow;
};
} // namespace Kimgane::Client
