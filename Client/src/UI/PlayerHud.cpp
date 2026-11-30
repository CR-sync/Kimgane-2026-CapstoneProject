#include "Pch.h"

#include "PlayerHud.h"

#include "../Rendering/Dx12Renderer.h"
#include "TextLabel.h"

#include <algorithm>
#include <cmath>
#include <cwchar>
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
constexpr int ALIGN_BOTTOM = static_cast<int>(TextVerticalAlignment::Bottom);

// 줄 맨 왼쪽의 상태 아이콘 영역
DirectX::XMFLOAT4 BuildStatusIconRect(float rowBottomPx) noexcept
{
    using namespace PlayerHudSettings;
    const float centerYPx = rowBottomPx - STATUS_ROW_HEIGHT_PX * 0.5F;
    const float halfPx = STATUS_ICON_SIZE_PX * 0.5F;
    return {SCREEN_MARGIN_PX, centerYPx - halfPx, SCREEN_MARGIN_PX + STATUS_ICON_SIZE_PX, centerYPx + halfPx};
}

// 아이콘 오른쪽, 줄 가운데에 높이 barHeightPx인 바 영역
DirectX::XMFLOAT4 BuildStatusBarRect(float rowBottomPx, float barHeightPx) noexcept
{
    using namespace PlayerHudSettings;
    const float leftPx = SCREEN_MARGIN_PX + STATUS_ICON_SIZE_PX + STATUS_ICON_TO_BAR_GAP_PX;
    const float centerYPx = rowBottomPx - STATUS_ROW_HEIGHT_PX * 0.5F;
    const float halfPx = barHeightPx * 0.5F;
    return {leftPx, centerYPx - halfPx, leftPx + STATUS_BAR_WIDTH_PX, centerYPx + halfPx};
}

void QueueBarFill(Dx12Renderer& renderer,
                  const DirectX::XMFLOAT4& barRect,
                  float startRatio,
                  float endRatio,
                  const DirectX::XMFLOAT4& fillColor)
{
    const float clampedEnd = std::clamp(endRatio, 0.0F, 1.0F);
    if (clampedEnd > startRatio)
    {
        const float widthPx = barRect.z - barRect.x;
        renderer.QueueUiFillRect({barRect.x + widthPx * startRatio, barRect.y,
                                  barRect.x + widthPx * clampedEnd, barRect.w}, fillColor);
    }
}
} // namespace

void PlayerHud::Queue(Dx12Renderer& renderer, const PlayerHudState& state) const
{
    using namespace PlayerHudSettings;

    renderer.SetDamageVignetteOpacity(state.hitFeedback.vignetteOpacity);

    // 아래에서부터 한 줄씩 위로 쌓음
    const float firstRowBottomPx = renderer.GetUiHeightPx() - SCREEN_MARGIN_PX;
    const float rowStepPx = STATUS_ROW_HEIGHT_PX + STATUS_ROW_GAP_PX;
    QueueHpRow(renderer, state, firstRowBottomPx);
    QueueMutationRow(renderer, state, firstRowBottomPx - rowStepPx);
    QueueSpeedRow(renderer, state, firstRowBottomPx - rowStepPx * 2.0F);

    QueueQuickSlots(renderer, state);
    QueueInteractionPrompt(renderer, state);
}

void PlayerHud::QueueHpRow(Dx12Renderer& renderer, const PlayerHudState& state, float rowBottomPx) const
{
    using namespace PlayerHudSettings;

    renderer.QueueUiImage(STATUS_HEALTH_ICON_PATH, BuildStatusIconRect(rowBottomPx));

    const DirectX::XMFLOAT4 barRect = BuildStatusBarRect(rowBottomPx, HP_BAR_HEIGHT_PX);
    renderer.QueueUiFillRect(barRect, STATUS_BAR_BACKGROUND_COLOR);
    QueueBarFill(renderer, barRect, 0.0F, state.hitFeedback.hpRatio, HP_BAR_FILL_COLOR);
    QueueBarFill(renderer, barRect, state.hitFeedback.hpRatio, state.hitFeedback.ghostRatio, HP_BAR_GHOST_COLOR);
    renderer.QueueUiStrokeRect(barRect, STATUS_BAR_BORDER_COLOR, 1.0F);

    // 바 안쪽 오른쪽에 "현재 / 최대"
    renderer.QueueUiText(std::to_wstring(std::max(state.currentHp, 0)) + L" / " + std::to_wstring(state.maxHp),
                         {barRect.x, barRect.y, barRect.z - STATUS_BAR_TEXT_PADDING_PX, barRect.w}, STATUS_TEXT_COLOR,
                         STATUS_FONT_SIZE_DIP, ALIGN_RIGHT, ALIGN_MIDDLE);
}

void PlayerHud::QueueMutationRow(Dx12Renderer& renderer, const PlayerHudState& state, float rowBottomPx) const
{
    using namespace PlayerHudSettings;

    renderer.QueueUiImage(STATUS_MUTATION_ICON_PATH, BuildStatusIconRect(rowBottomPx));

    const DirectX::XMFLOAT4 barRect = BuildStatusBarRect(rowBottomPx, MUTATION_BAR_HEIGHT_PX);
    renderer.QueueUiFillRect(barRect, STATUS_BAR_BACKGROUND_COLOR);
    QueueBarFill(renderer, barRect, 0.0F, state.mutationRatio, MUTATION_BAR_FILL_COLOR);
    renderer.QueueUiStrokeRect(barRect, STATUS_BAR_BORDER_COLOR, 1.0F);

    // 바 오른쪽 바깥에 퍼센트
    const int percent = static_cast<int>(std::lround(std::clamp(state.mutationRatio, 0.0F, 1.0F) * 100.0F));
    const float textLeftPx = barRect.z + STATUS_BAR_TEXT_PADDING_PX;
    renderer.QueueUiText(std::to_wstring(percent) + L"%",
                         {textLeftPx, rowBottomPx - STATUS_ROW_HEIGHT_PX, textLeftPx + 60.0F, rowBottomPx},
                         STATUS_TEXT_COLOR, STATUS_FONT_SIZE_DIP, ALIGN_LEFT, ALIGN_MIDDLE);
}

void PlayerHud::QueueSpeedRow(Dx12Renderer& renderer, const PlayerHudState& state, float rowBottomPx) const
{
    using namespace PlayerHudSettings;

    renderer.QueueUiImage(STATUS_SPEED_ICON_PATH, BuildStatusIconRect(rowBottomPx));

    wchar_t speedText[32] = {};
    std::swprintf(speedText, std::size(speedText), L"%.1f m/s", state.moveSpeedMps);
    const float textLeftPx = SCREEN_MARGIN_PX + STATUS_ICON_SIZE_PX + STATUS_ICON_TO_BAR_GAP_PX;
    renderer.QueueUiText(speedText,
                         {textLeftPx, rowBottomPx - STATUS_ROW_HEIGHT_PX, textLeftPx + STATUS_BAR_WIDTH_PX, rowBottomPx},
                         SPEED_TEXT_COLOR, STATUS_FONT_SIZE_DIP, ALIGN_LEFT, ALIGN_MIDDLE);
}

void PlayerHud::QueueQuickSlots(Dx12Renderer& renderer, const PlayerHudState& state) const
{
    using namespace PlayerHudSettings;

    const float screenWidthPx = renderer.GetUiWidthPx();
    const float screenHeightPx = renderer.GetUiHeightPx();
    const float totalWidthPx =
        QUICK_SLOT_SIZE_PX * QUICK_SLOT_COUNT + QUICK_SLOT_GAP_PX * static_cast<float>(QUICK_SLOT_COUNT - 1);
    const float startLeftPx = (screenWidthPx - totalWidthPx) * 0.5F;
    const float bottomPx = screenHeightPx - SCREEN_MARGIN_PX;
    const float topPx = bottomPx - QUICK_SLOT_SIZE_PX;
    const float iconInsetPx = QUICK_SLOT_SIZE_PX * QUICK_SLOT_ICON_INSET_RATIO;
    const float textInsetPx = QUICK_SLOT_TEXT_INSET_PX;

    for (int slotIndex = 0; slotIndex < QUICK_SLOT_COUNT; ++slotIndex)
    {
        const QuickSlotState& slot = state.quickSlots[static_cast<size_t>(slotIndex)];
        const float leftPx = startLeftPx + (QUICK_SLOT_SIZE_PX + QUICK_SLOT_GAP_PX) * static_cast<float>(slotIndex);
        const float rightPx = leftPx + QUICK_SLOT_SIZE_PX;
        const bool isChip = Kimgane::Shared::Items::GetItemChipPowerCost(slot.itemId) > 0;
        const bool isSelected = slotIndex == state.selectedQuickSlotIndex;

        // 1) 슬롯 틀 (선택된 칸은 청록 테두리 버전)
        renderer.QueueUiImage(isSelected ? QUICK_SLOT_FRAME_SELECTED_PATH : QUICK_SLOT_FRAME_PATH,
                              {leftPx, topPx, rightPx, bottomPx});

        // 2) 아이템 아이콘. 빈 칸(ItemId::None)은 아이콘·수량 없이 틀만 그림
        const bool hasQuantity = slot.itemId != ItemId::None;
        if (slot.iconPath != nullptr)
        {
            const bool isAvailable = hasQuantity && slot.quantity > 0 && (!isChip || slot.chipEquipped);
            const float opacity = isAvailable ? 1.0F : QUICK_SLOT_UNAVAILABLE_OPACITY;
            renderer.QueueUiImage(slot.iconPath,
                                  {leftPx + iconInsetPx, topPx + iconInsetPx, rightPx - iconInsetPx, bottomPx - iconInsetPx},
                                  opacity);
        }

        // 3) 왼쪽 위 슬롯 번호(1~5). Q와 E는 장착 칩의 별도 발동 키입니다.
        renderer.QueueUiText(std::to_wstring(slotIndex + 1),
                             {leftPx + textInsetPx, topPx + textInsetPx * 0.6F, rightPx, bottomPx}, QUICK_SLOT_TEXT_COLOR,
                             QUICK_SLOT_KEY_FONT_SIZE_DIP, ALIGN_LEFT, ALIGN_TOP);

        // 4) 오른쪽 아래 보유 수량
        if (hasQuantity)
        {
            renderer.QueueUiText(std::to_wstring(slot.quantity),
                                 {leftPx, topPx, rightPx - textInsetPx, bottomPx - textInsetPx * 0.6F},
                                 QUICK_SLOT_TEXT_COLOR, QUICK_SLOT_COUNT_FONT_SIZE_DIP, ALIGN_RIGHT, ALIGN_BOTTOM);
        }
    }
}

void PlayerHud::QueueInteractionPrompt(Dx12Renderer& renderer, const PlayerHudState& state) const
{
    using namespace PlayerHudSettings;

    if (state.interactionPrompt == nullptr)
    {
        return;
    }

    // 퀵슬롯 바로 위 가운데에 [배경 → 테두리 → 글자]
    const float screenWidthPx = renderer.GetUiWidthPx();
    const float quickSlotTopPx = renderer.GetUiHeightPx() - SCREEN_MARGIN_PX - QUICK_SLOT_SIZE_PX;
    const float bottomPx = quickSlotTopPx - INTERACTION_PROMPT_GAP_ABOVE_QUICK_SLOT_PX;
    const float leftPx = (screenWidthPx - state.interactionPromptWidthPx) * 0.5F;
    const DirectX::XMFLOAT4 rectPx = {leftPx, bottomPx - INTERACTION_PROMPT_HEIGHT_PX,
                                      leftPx + state.interactionPromptWidthPx, bottomPx};

    renderer.QueueUiFillRect(rectPx, INTERACTION_PROMPT_BACKGROUND_COLOR);
    renderer.QueueUiStrokeRect(rectPx, INTERACTION_PROMPT_BORDER_COLOR, 1.0F);
    renderer.QueueUiText(state.interactionPrompt, rectPx, INTERACTION_PROMPT_TEXT_COLOR,
                         INTERACTION_PROMPT_FONT_SIZE_DIP, ALIGN_CENTER, ALIGN_MIDDLE);
}
} // namespace Kimgane::Client
