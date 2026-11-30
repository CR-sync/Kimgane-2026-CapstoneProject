#pragma once

#include <DirectXMath.h>

#include "../../Shared/Items/ItemTypes.h"

// I키 인벤토리 창의 배치, 색, 이미지 경로.
// 좌표는 Assets/Textures/UI/Inventory/Inventory_PNG_Assets/layout.json의 inventory 패널 값(배경 PNG 원본 1360x808 기준)을
// 그대로 옮긴 것이고, 그릴 때 화면 크기에 맞춘 배율을 곱함. 사각형은 (x, y, width, height).
namespace Kimgane::Client::InventoryUiSettings
{
// ---------------------------------------------------------------------------
// 이미지 경로
// ---------------------------------------------------------------------------
inline constexpr wchar_t PANEL_PATH[] = L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Panels/inventory-main.png";
inline constexpr wchar_t TAB_DEFAULT_PATH[] = L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Controls/tab-default.png";
inline constexpr wchar_t TAB_SELECTED_PATH[] =
    L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Controls/tab-selected.png";
inline constexpr wchar_t SLOT_NORMAL_PATH[] = L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Slots/slot-normal.png";
inline constexpr wchar_t SLOT_SELECTED_PATH[] =
    L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Slots/slot-selected.png";

// ---------------------------------------------------------------------------
// 화면 배치: 원본 크기 패널을 화면 가운데에 두고, 화면의 이 비율 안에 들어가도록 축소/확대
// ---------------------------------------------------------------------------
inline constexpr float PANEL_SOURCE_WIDTH_PX = 1360.0F;
inline constexpr float PANEL_SOURCE_HEIGHT_PX = 808.0F;
inline constexpr float PANEL_MAX_SCREEN_WIDTH_RATIO = 0.70F;
inline constexpr float PANEL_MAX_SCREEN_HEIGHT_RATIO = 0.78F;

// 패널 원본 좌표 (x, y, width, height)
inline const DirectX::XMFLOAT4 TITLE_RECT = {64.0F, 34.0F, 520.0F, 90.0F};
inline const DirectX::XMFLOAT4 TAB_RECTS[] = {
    {677.0F, 52.0F, 180.0F, 64.0F},
    {869.0F, 52.0F, 180.0F, 64.0F},
    {1061.0F, 52.0F, 180.0F, 64.0F},
};
inline const DirectX::XMFLOAT4 DETAIL_ICON_RECT = {60.0F, 172.0F, 238.0F, 238.0F};
inline const DirectX::XMFLOAT4 DETAIL_TITLE_RECT = {308.0F, 194.0F, 260.0F, 60.0F};
inline const DirectX::XMFLOAT4 QUANTITY_LABEL_RECT = {310.0F, 284.0F, 150.0F, 40.0F};
inline const DirectX::XMFLOAT4 QUANTITY_VALUE_RECT = {480.0F, 284.0F, 88.0F, 40.0F};
// 상세 정보와 설명 사이 구분선 (배경 PNG에 없어서 직접 그림)
inline const DirectX::XMFLOAT4 DETAIL_DIVIDER_RECT = {68.0F, 428.0F, 500.0F, 2.0F};
inline const DirectX::XMFLOAT4 DESCRIPTION_RECT = {68.0F, 448.0F, 500.0F, 152.0F};
// 칩 탭에서만 보유 수량 아래에 보여주는 '장착 전력' 줄 (layout.json에 없어서 미리보기 위치에 맞춤)
inline const DirectX::XMFLOAT4 POWER_COST_LABEL_RECT = {310.0F, 330.0F, 150.0F, 40.0F};
inline const DirectX::XMFLOAT4 POWER_COST_VALUE_RECT = {480.0F, 330.0F, 88.0F, 40.0F};
// 상세 아래 버튼 (장비: 장비 장착, 칩: 칩 장착)
inline const DirectX::XMFLOAT4 ACTION_BUTTON_RECT = {68.0F, 656.0F, 500.0F, 72.0F};
// 일반 탭은 같은 자리를 반으로 나눠 왼쪽 '사용', 오른쪽 '조합' (가운데 간격 12px)
inline const DirectX::XMFLOAT4 USE_BUTTON_RECT = {68.0F, 656.0F, 244.0F, 72.0F};
inline const DirectX::XMFLOAT4 CRAFT_BUTTON_RECT = {324.0F, 656.0F, 244.0F, 72.0F};

// 오른쪽 가방 칸: 4 x 4
inline constexpr int BAG_COLUMNS = 4;
inline constexpr int BAG_ROWS = 4;
inline constexpr int BAG_SLOT_COUNT = BAG_COLUMNS * BAG_ROWS;
inline constexpr float BAG_ORIGIN_X = 668.0F;
inline constexpr float BAG_ORIGIN_Y = 172.0F;
inline constexpr float BAG_SLOT_SIZE = 134.0F;
inline constexpr float BAG_STEP_X = 152.0F;
inline constexpr float BAG_STEP_Y = 142.0F;

// 슬롯 PNG 테두리 안쪽 투명 여백 때문에 아이콘을 사방으로 이 비율만큼 안쪽에 둠 (퀵슬롯과 같은 값)
inline constexpr float SLOT_ICON_INSET_RATIO = 0.16F;
// 수량 글자를 슬롯 틀 안쪽에 두기 위한 여백 (원본 px)
inline constexpr float SLOT_TEXT_INSET = 18.0F;
// 빈 칸은 틀을 반투명하게 (사용 안내.txt 권장값)
inline constexpr float EMPTY_SLOT_OPACITY = 0.5F;

// 버튼: 주요 버튼(장착 등)은 highlight가 기본 모양, 보조 버튼(취소)은 default. 누르는 동안 pressed.
inline constexpr wchar_t BUTTON_DEFAULT_PATH[] =
    L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Controls/button-default.png";
inline constexpr wchar_t BUTTON_HIGHLIGHT_PATH[] =
    L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Controls/button-highlight.png";
inline constexpr wchar_t BUTTON_PRESSED_PATH[] =
    L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Controls/button-pressed.png";
// 누를 수 없는 버튼은 흐리게
inline constexpr float DISABLED_BUTTON_OPACITY = 0.45F;

// ---------------------------------------------------------------------------
// 글자: 크기는 원본 px 기준이고 패널 배율을 곱해 씀
// ---------------------------------------------------------------------------
inline constexpr wchar_t TITLE_TEXT[] = L"인벤토리";
inline constexpr const wchar_t* TAB_LABELS[] = {L"일반", L"장비", L"칩"};
inline constexpr wchar_t QUANTITY_LABEL_TEXT[] = L"보유 수량";
inline constexpr wchar_t EMPTY_DETAIL_TEXT[] = L"선택한 아이템이 없습니다.";
inline constexpr wchar_t POWER_COST_LABEL_TEXT[] = L"장착 전력";
inline constexpr const wchar_t* ACTION_BUTTON_LABELS[] = {L"", L"장비 장착", L"칩 장착"}; // 일반 탭은 아래 두 버튼
inline constexpr wchar_t USE_BUTTON_TEXT[] = L"사용";
inline constexpr wchar_t CRAFT_BUTTON_TEXT[] = L"조합";
inline constexpr float BUTTON_FONT_SIZE = 30.0F;

inline constexpr float TITLE_FONT_SIZE = 48.0F;
inline constexpr float TAB_FONT_SIZE = 28.0F;
inline constexpr float DETAIL_TITLE_FONT_SIZE = 40.0F;
inline constexpr float QUANTITY_FONT_SIZE = 26.0F;
inline constexpr float DESCRIPTION_FONT_SIZE = 26.0F;
inline constexpr float SLOT_COUNT_FONT_SIZE = 24.0F;

inline const DirectX::XMFLOAT4 TEXT_COLOR = {1.0F, 1.0F, 1.0F, 1.0F};
inline const DirectX::XMFLOAT4 SUB_TEXT_COLOR = {0.72F, 0.78F, 0.86F, 1.0F};
inline const DirectX::XMFLOAT4 TAB_SELECTED_TEXT_COLOR = {0.55F, 0.95F, 1.0F, 1.0F};
inline const DirectX::XMFLOAT4 TAB_DEFAULT_TEXT_COLOR = {0.85F, 0.88F, 0.92F, 1.0F};
inline const DirectX::XMFLOAT4 DIVIDER_COLOR = {0.55F, 0.62F, 0.72F, 0.45F};
inline const DirectX::XMFLOAT4 HIGHLIGHT_TEXT_COLOR = {0.55F, 0.95F, 1.0F, 1.0F};
inline const DirectX::XMFLOAT4 DISABLED_TEXT_COLOR = {0.55F, 0.58F, 0.62F, 1.0F};

// 탭 순서는 TAB_RECTS / TAB_LABELS와 같음. 탭을 누르면 그 분류의 아이템만 가방에 보여줌.
inline constexpr int GENERAL_TAB_INDEX = 0;
inline constexpr int EQUIPMENT_TAB_INDEX = 1;
inline constexpr int CHIP_TAB_INDEX = 2;
inline constexpr int TAB_COUNT = 3;

// 아이템이 들어갈 탭. TODO: 기획서 아이템 분류가 확정되면 맞춰 수정
[[nodiscard]] constexpr int GetItemTabIndex(Kimgane::Shared::Items::ItemId itemId) noexcept
{
    using Kimgane::Shared::Items::ItemId;
    switch (itemId)
    {
    case ItemId::Armor:
    case ItemId::Helmet:
    case ItemId::LowerBodyArmor:
    case ItemId::AssaultRifle:
        return EQUIPMENT_TAB_INDEX;
    case ItemId::Chip:
    case ItemId::DetectionChip:
        return CHIP_TAB_INDEX;
    case ItemId::HpPotion:
    case ItemId::PuriSyringe:
    default:
        return GENERAL_TAB_INDEX;
    }
}

// 일반 탭 '사용' 버튼을 누를 수 있는 아이템. 서버에 사용 패킷이 있는 소모품만 (퀵슬롯 F 사용과 같은 기준).
// TODO: 체력 회복약 등은 사용 패킷이 생기면 case 추가 (ClientApplication::SendInventoryRequests에도 추가)
[[nodiscard]] constexpr bool IsItemUsable(Kimgane::Shared::Items::ItemId itemId) noexcept
{
    return itemId == Kimgane::Shared::Items::ItemId::PuriSyringe;
}

[[nodiscard]] constexpr const wchar_t* GetItemDisplayName(Kimgane::Shared::Items::ItemId itemId) noexcept
{
    using Kimgane::Shared::Items::ItemId;
    switch (itemId)
    {
    case ItemId::HpPotion:
        return L"체력 회복약";
    case ItemId::Chip:
        return L"방벽 칩";
    case ItemId::Armor:
        return L"방어구";
    case ItemId::PuriSyringe:
        return L"정화 주사기";
    case ItemId::Helmet:
        return L"헬멧";
    case ItemId::LowerBodyArmor:
        return L"하체 방어구";
    case ItemId::AssaultRifle:
        return L"돌격 소총";
    case ItemId::DetectionChip:
        return L"스캔 칩";
    default:
        return L"알 수 없는 아이템";
    }
}

// TODO: 기획서 아이템 설명이 확정되면 문구 교체
[[nodiscard]] constexpr const wchar_t* GetItemDescription(Kimgane::Shared::Items::ItemId itemId) noexcept
{
    using Kimgane::Shared::Items::ItemId;
    switch (itemId)
    {
    case ItemId::HpPotion:
        return L"체력을 회복하는 의료용 약품입니다.";
    case ItemId::Chip:
        return L"E를 누르는 동안 전방에 방벽을 펼칩니다.";
    case ItemId::Armor:
        return L"몸을 보호하는 금속 방어구입니다.";
    case ItemId::PuriSyringe:
        return L"변이 수치를 낮추는 정화 주사기입니다.";
    case ItemId::Helmet:
        return L"머리를 보호하는 헬멧입니다.";
    case ItemId::LowerBodyArmor:
        return L"다리를 보호하는 하체 방어구입니다.";
    case ItemId::AssaultRifle:
        return L"연사가 가능한 돌격 소총입니다.";
    case ItemId::DetectionChip:
        return L"Q를 눌러 벽 뒤의 적을 잠시 표시합니다.";
    default:
        return L"";
    }
}

// ===========================================================================
// 장비 장착 창 (Panels/equipment-panel.png, 원본 808x1360). 장비 탭의 '장비 장착' 버튼으로 엶.
// ===========================================================================
inline constexpr wchar_t EQUIP_PANEL_PATH[] =
    L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Panels/equipment-panel.png";
inline constexpr float EQUIP_PANEL_SOURCE_WIDTH_PX = 808.0F;
inline constexpr float EQUIP_PANEL_SOURCE_HEIGHT_PX = 1360.0F;
// 세로로 긴 창이라 화면 높이 기준으로 맞춤
inline constexpr float EQUIP_PANEL_MAX_SCREEN_HEIGHT_RATIO = 0.90F;

inline const DirectX::XMFLOAT4 EQUIP_TITLE_RECT = {54.0F, 48.0F, 670.0F, 88.0F};
// TODO: 이 영역에 3D 플레이어 모델을 정면으로 표시 (지금은 배경만)
inline const DirectX::XMFLOAT4 EQUIP_PLAYER_VIEWPORT_RECT = {48.0F, 204.0F, 360.0F, 960.0F};
inline constexpr int EQUIP_SLOT_COUNT = 4;
inline const DirectX::XMFLOAT4 EQUIP_ROW_RECTS[EQUIP_SLOT_COUNT] = {
    {438.0F, 204.0F, 322.0F, 220.0F},
    {438.0F, 450.0F, 322.0F, 220.0F},
    {438.0F, 694.0F, 322.0F, 220.0F},
    {438.0F, 938.0F, 322.0F, 220.0F},
};
inline const DirectX::XMFLOAT4 EQUIP_SLOT_RECTS[EQUIP_SLOT_COUNT] = {
    {625.0F, 254.0F, 120.0F, 120.0F},
    {625.0F, 500.0F, 120.0F, 120.0F},
    {625.0F, 744.0F, 120.0F, 120.0F},
    {625.0F, 988.0F, 120.0F, 120.0F},
};
inline constexpr const wchar_t* EQUIP_ROW_LABELS[EQUIP_SLOT_COUNT] = {L"머리", L"상체 갑옷", L"하체 갑옷", L"무기"};
// 행 왼쪽 끝과 부위 이름 사이 여백 (원본 px)
inline constexpr float EQUIP_ROW_LABEL_PADDING = 24.0F;
inline const DirectX::XMFLOAT4 EQUIP_CANCEL_BUTTON_RECT = {48.0F, 1240.0F, 340.0F, 68.0F};
inline const DirectX::XMFLOAT4 EQUIP_CONFIRM_BUTTON_RECT = {420.0F, 1240.0F, 340.0F, 68.0F};

inline constexpr wchar_t EQUIP_TITLE_TEXT[] = L"장비 장착";
inline constexpr wchar_t CANCEL_BUTTON_TEXT[] = L"취소";
inline constexpr wchar_t CONFIRM_EQUIP_BUTTON_TEXT[] = L"장착";
inline constexpr float EQUIP_TITLE_FONT_SIZE = 50.0F;
inline constexpr float EQUIP_ROW_FONT_SIZE = 34.0F;
inline constexpr float EQUIP_BUTTON_FONT_SIZE = 32.0F;

// 장비 아이템이 들어갈 부위는 서버 검증과 같아야 해서 Shared의 GetItemEquipmentSlot을 씀.
// EQUIP_ROW_LABELS 순서 = Shared EquipmentSlot 순서 (머리·상체·하체·무기)
static_assert(EQUIP_SLOT_COUNT == static_cast<int>(Kimgane::Shared::Items::EQUIPMENT_SLOT_COUNT),
              "장비 슬롯 칸 수가 Shared와 다름");

// ===========================================================================
// 칩 장착 창 (Panels/chip-panel.png, 원본 1024x696). 칩 탭의 '칩 장착' 버튼으로 엶.
// ===========================================================================
inline constexpr wchar_t CHIP_PANEL_PATH[] = L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Panels/chip-panel.png";
inline constexpr float CHIP_PANEL_SOURCE_WIDTH_PX = 1024.0F;
inline constexpr float CHIP_PANEL_SOURCE_HEIGHT_PX = 696.0F;
// 인벤토리 창과 같은 배율로 그림

inline const DirectX::XMFLOAT4 CHIP_TITLE_RECT = {54.0F, 38.0F, 900.0F, 68.0F};
inline const DirectX::XMFLOAT4 CHIP_ITEM_NAME_RECT = {60.0F, 156.0F, 500.0F, 44.0F};
// 아이템 이름 오른쪽 끝의 '장착 전력 N' (layout.json에 없어서 미리보기 위치에 맞춤)
inline const DirectX::XMFLOAT4 CHIP_POWER_COST_RECT = {560.0F, 156.0F, 404.0F, 44.0F};
inline constexpr int CHIP_SLOT_COUNT = 3;
inline const DirectX::XMFLOAT4 CHIP_SLOT_RECTS[CHIP_SLOT_COUNT] = {
    {94.0F, 232.0F, 170.0F, 170.0F},
    {426.0F, 232.0F, 170.0F, 170.0F},
    {758.0F, 232.0F, 170.0F, 170.0F},
};
// 슬롯 아래 '슬롯 N' 글자 높이와 슬롯과의 간격 (원본 px)
inline constexpr float CHIP_SLOT_LABEL_GAP = 6.0F;
inline constexpr float CHIP_SLOT_LABEL_HEIGHT = 40.0F;
inline const DirectX::XMFLOAT4 CHIP_POWER_LABEL_RECT = {60.0F, 470.0F, 160.0F, 38.0F};
inline const DirectX::XMFLOAT4 CHIP_POWER_VALUE_RECT = {620.0F, 470.0F, 340.0F, 38.0F};
inline const DirectX::XMFLOAT4 CHIP_POWER_TRACK_RECT = {60.0F, 520.0F, 900.0F, 20.0F};
inline const DirectX::XMFLOAT4 CHIP_CANCEL_BUTTON_RECT = {522.0F, 594.0F, 190.0F, 66.0F};
inline const DirectX::XMFLOAT4 CHIP_CONFIRM_BUTTON_RECT = {734.0F, 594.0F, 230.0F, 66.0F};

// 전력 게이지: 같은 간격으로 세그먼트를 반복. 밝은 청록 = 사용 중, 어두운 청록 = 장착 후 늘어날 양
inline constexpr wchar_t POWER_SEGMENT_EMPTY_PATH[] =
    L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Gauges/power-segment-empty.png";
inline constexpr wchar_t POWER_SEGMENT_FILLED_PATH[] =
    L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Gauges/power-segment-filled.png";
inline constexpr wchar_t POWER_SEGMENT_PROJECTION_PATH[] =
    L"Assets/Textures/UI/Inventory/Inventory_PNG_Assets/Gauges/power-segment-projection.png";
inline constexpr float POWER_SEGMENT_GAP = 8.0F;

inline constexpr wchar_t CHIP_TITLE_TEXT[] = L"칩 장착";
inline constexpr wchar_t CHIP_SLOT_LABEL_PREFIX[] = L"슬롯 ";
inline constexpr wchar_t CHIP_POWER_LABEL_TEXT[] = L"전력";
inline constexpr float CHIP_TITLE_FONT_SIZE = 46.0F;
inline constexpr float CHIP_ITEM_NAME_FONT_SIZE = 34.0F;
inline constexpr float CHIP_TEXT_FONT_SIZE = 28.0F;
inline constexpr float CHIP_POWER_VALUE_FONT_SIZE = 30.0F;

// 칩 최대 전력·칩별 전력은 서버 검증과 같아야 해서 Shared/Items/ItemTypes.h 값을 씀
// (CHIP_MAX_POWER, GetItemChipPowerCost)
static_assert(CHIP_SLOT_COUNT == static_cast<int>(Kimgane::Shared::Items::CHIP_SLOT_COUNT),
              "칩 슬롯 칸 수가 Shared와 다름");
} // namespace Kimgane::Client::InventoryUiSettings
