#include "Pch.h"

#include "InventoryUiCommon.h"

#include "InventoryUiSettings.h"
#include "TextLabel.h"
#include "../Rendering/Dx12Renderer.h"

#include <algorithm>

namespace Kimgane::Client
{
UiPanelLayout UiPanelLayout::Centered(float panelWidth, float panelHeight, float scale, float screenWidthPx,
                                      float screenHeightPx) noexcept
{
    UiPanelLayout layout;
    layout.scale = scale;
    layout.originXPx = (screenWidthPx - panelWidth * scale) * 0.5F;
    layout.originYPx = (screenHeightPx - panelHeight * scale) * 0.5F;
    return layout;
}

DirectX::XMFLOAT4 UiPanelLayout::ToScreen(const DirectX::XMFLOAT4& sourceRect) const noexcept
{
    const float leftPx = originXPx + sourceRect.x * scale;
    const float topPx = originYPx + sourceRect.y * scale;
    return {leftPx, topPx, leftPx + sourceRect.z * scale, topPx + sourceRect.w * scale};
}

float ComputeInventoryPanelScale(float screenWidthPx, float screenHeightPx) noexcept
{
    using namespace InventoryUiSettings;
    return std::min(screenWidthPx * PANEL_MAX_SCREEN_WIDTH_RATIO / PANEL_SOURCE_WIDTH_PX,
                    screenHeightPx * PANEL_MAX_SCREEN_HEIGHT_RATIO / PANEL_SOURCE_HEIGHT_PX);
}

namespace InventoryUiDraw
{
bool ContainsPoint(const DirectX::XMFLOAT4& rectPx, const DirectX::XMFLOAT2& pointPx) noexcept
{
    return pointPx.x >= rectPx.x && pointPx.x < rectPx.z && pointPx.y >= rectPx.y && pointPx.y < rectPx.w;
}

DirectX::XMFLOAT4 InsetRect(const DirectX::XMFLOAT4& rectPx, float ratio) noexcept
{
    const float insetPx = (rectPx.z - rectPx.x) * ratio;
    return {rectPx.x + insetPx, rectPx.y + insetPx, rectPx.z - insetPx, rectPx.w - insetPx};
}

bool WasButtonClicked(const DirectX::XMFLOAT4& rectPx, const UiPointerState& pointer, bool isEnabled) noexcept
{
    return isEnabled && pointer.wasClicked && ContainsPoint(rectPx, pointer.cursorPx);
}

void QueueSlot(Dx12Renderer& renderer, const DirectX::XMFLOAT4& rectPx, bool isSelected, const wchar_t* iconPath)
{
    using namespace InventoryUiSettings;

    renderer.QueueUiImage(isSelected ? SLOT_SELECTED_PATH : SLOT_NORMAL_PATH, rectPx);
    if (iconPath != nullptr)
    {
        renderer.QueueUiImage(iconPath, InsetRect(rectPx, SLOT_ICON_INSET_RATIO));
    }
}

void QueueButton(Dx12Renderer& renderer, const DirectX::XMFLOAT4& rectPx, const std::wstring& label, float fontSizePx,
                 const UiPointerState& pointer, bool isEnabled, bool isPrimary)
{
    using namespace InventoryUiSettings;

    if (!isEnabled)
    {
        renderer.QueueUiImage(BUTTON_DEFAULT_PATH, rectPx, DISABLED_BUTTON_OPACITY);
        renderer.QueueUiText(label, rectPx, DISABLED_TEXT_COLOR, fontSizePx,
                             static_cast<int>(TextHorizontalAlignment::Center),
                             static_cast<int>(TextVerticalAlignment::Center));
        return;
    }

    const bool isHovered = ContainsPoint(rectPx, pointer.cursorPx);
    const wchar_t* imagePath = BUTTON_DEFAULT_PATH;
    if (isHovered && pointer.isDown)
    {
        imagePath = BUTTON_PRESSED_PATH;
    }
    else if (isHovered || isPrimary)
    {
        imagePath = BUTTON_HIGHLIGHT_PATH;
    }
    renderer.QueueUiImage(imagePath, rectPx);
    renderer.QueueUiText(label, rectPx, TEXT_COLOR, fontSizePx, static_cast<int>(TextHorizontalAlignment::Center),
                         static_cast<int>(TextVerticalAlignment::Center));
}
} // namespace InventoryUiDraw
} // namespace Kimgane::Client
