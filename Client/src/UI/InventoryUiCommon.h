#pragma once

#include "../../Shared/Items/ItemTypes.h"

#include <DirectXMath.h>

#include <array>
#include <string>

// 인벤토리·장비 장착·칩 장착 창이 같이 쓰는 배치 계산, 마우스 상태, 버튼 그리기.
namespace Kimgane::Client
{
class Dx12Renderer;

// 패널 원본 좌표 → 화면 좌표 변환. 패널 PNG 원본 크기 기준 좌표에 배율을 곱하고 화면 가운데로 옮김.
struct UiPanelLayout
{
    float originXPx = 0.0F;
    float originYPx = 0.0F;
    float scale = 1.0F;

    // 원본 크기 패널을 scale배로 화면 가운데에 둠
    [[nodiscard]] static UiPanelLayout Centered(float panelWidth, float panelHeight, float scale, float screenWidthPx,
                                                float screenHeightPx) noexcept;
    // (x, y, width, height) 원본 사각형 → (left, top, right, bottom) 화면 사각형
    [[nodiscard]] DirectX::XMFLOAT4 ToScreen(const DirectX::XMFLOAT4& sourceRect) const noexcept;
    [[nodiscard]] float ToScreenSize(float sourceSize) const noexcept { return sourceSize * scale; }
};

// 이번 프레임 마우스 상태 (창 클라이언트 영역 px)
struct UiPointerState
{
    DirectX::XMFLOAT2 cursorPx = {-1.0F, -1.0F};
    bool isDown = false;     // 왼쪽 버튼을 누르고 있음
    bool wasClicked = false; // 이번 프레임에 눌렀음
};

// 서버가 확정한 장착 상태 (S2C_INVENTORY_STATE). 빈 슬롯은 None.
struct InventoryEquipState
{
    // 머리·상체·하체·무기 순서 (InventoryUiSettings::EQUIP_ROW_LABELS와 같음)
    std::array<Kimgane::Shared::Items::ItemId, Kimgane::Shared::Items::EQUIPMENT_SLOT_COUNT> equipment = {};
    std::array<Kimgane::Shared::Items::ItemId, Kimgane::Shared::Items::CHIP_SLOT_COUNT> chips = {}; // 칩 슬롯 1~3
};

// 장착·해제 요청. InventoryUi가 만들고 ClientApplication이 서버에 보냄 (C2S_SET_EQUIPPED).
// 화면은 바로 바꾸지 않고, 서버가 성공 후 보내는 전체 상태 패킷으로 갱신됨.
struct InventoryEquipRequest
{
    bool isChip = false;  // false: 장비 슬롯, true: 칩 슬롯
    int slotIndex = 0;    // 장비 0~3, 칩 0~2
    Kimgane::Shared::Items::ItemId itemId = Kimgane::Shared::Items::ItemId::None; // None이면 해제
};

// 장비·칩 장착 창 버튼 결과
enum class InventoryWindowAction
{
    None,
    Cancel,
    Confirm,
    Unequip // 장착된 슬롯을 클릭함 → 그 슬롯 해제
};

// 인벤토리 창 배율: 원본 패널이 화면의 정해진 비율 안에 들어가도록. 칩 장착 창도 같은 배율을 씀.
[[nodiscard]] float ComputeInventoryPanelScale(float screenWidthPx, float screenHeightPx) noexcept;

namespace InventoryUiDraw
{
[[nodiscard]] bool ContainsPoint(const DirectX::XMFLOAT4& rectPx, const DirectX::XMFLOAT2& pointPx) noexcept;
// 사방을 너비의 ratio만큼 줄인 사각형 (슬롯 틀 안쪽 아이콘 자리)
[[nodiscard]] DirectX::XMFLOAT4 InsetRect(const DirectX::XMFLOAT4& rectPx, float ratio) noexcept;
// 이 버튼을 이번 프레임에 클릭했는지
[[nodiscard]] bool WasButtonClicked(const DirectX::XMFLOAT4& rectPx, const UiPointerState& pointer,
                                    bool isEnabled) noexcept;

// 슬롯 틀 + 아이콘. iconPath가 nullptr이면 틀만.
void QueueSlot(Dx12Renderer& renderer, const DirectX::XMFLOAT4& rectPx, bool isSelected, const wchar_t* iconPath);
// isPrimary: 장착처럼 주요 버튼이면 highlight 이미지가 기본 모양. 마우스를 올리면 highlight, 누르는 동안 pressed.
void QueueButton(Dx12Renderer& renderer, const DirectX::XMFLOAT4& rectPx, const std::wstring& label, float fontSizePx,
                 const UiPointerState& pointer, bool isEnabled, bool isPrimary);
} // namespace InventoryUiDraw
} // namespace Kimgane::Client
