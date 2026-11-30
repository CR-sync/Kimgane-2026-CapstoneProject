#pragma once

#include <cstddef>
#include <cstdint>

namespace Kimgane::Shared::Items
{
// 클라이언트/서버가 공유하는 아이템 식별용
enum class ItemId : std::uint16_t
{
    None = 0,
    HpPotion = 1,
    Chip = 2,
    Armor = 3,
    PuriSyringe = 4,
    Helmet = 5,
    LowerBodyArmor = 6,
    AssaultRifle = 7,
    DetectionChip = 8,
    // 서버 칩 브랜치의 이름도 같은 아이템을 가리키도록 유지
    DetectionPulseChip = DetectionChip,
    BarrierChip = Chip
};

// 클라이언트 장비 창의 머리·상체·하체·무기 순서와 일치함
enum class EquipmentSlot : std::uint8_t
{
    Head = 0,
    UpperBody = 1,
    LowerBody = 2,
    Weapon = 3,
    None = 255
};

inline constexpr std::size_t EQUIPMENT_SLOT_COUNT = 4;
inline constexpr std::size_t CHIP_SLOT_COUNT = 3;
inline constexpr int CHIP_MAX_POWER = 10;

[[nodiscard]] constexpr EquipmentSlot GetItemEquipmentSlot(ItemId itemId) noexcept
{
    switch (itemId)
    {
    case ItemId::Helmet:
        return EquipmentSlot::Head;
    case ItemId::Armor:
        return EquipmentSlot::UpperBody;
    case ItemId::LowerBodyArmor:
        return EquipmentSlot::LowerBody;
    case ItemId::AssaultRifle:
        return EquipmentSlot::Weapon;
    default:
        return EquipmentSlot::None;
    }
}

// 0이면 장착 가능한 칩이 아님
[[nodiscard]] constexpr int GetItemChipPowerCost(ItemId itemId) noexcept
{
    switch (itemId)
    {
    case ItemId::Chip:
        return 3;
    case ItemId::DetectionChip:
        return 3; // 탐지칩 전력은 우선 기존 칩과 동일하게 설정함
    default:
        return 0;
    }
}

// 장착 요청 검증 결과임
enum class EquipStatus : std::uint8_t
{
    Success,
    InvalidSlot,
    InvalidItem,
    NotOwned,
    InsufficientQuantity,
    PowerExceeded
};

struct ItemReward
{
    ItemId itemId = ItemId::None;
    std::uint32_t quantity = 0;
};
} // namespace Kimgane::Shared::Items
