#pragma once

#include <dxgiformat.h>

#include <DirectXMath.h>

#include <array>

namespace Kimgane::Client::RenderSettings
{
inline constexpr unsigned int FRAME_COUNT = 2;
inline constexpr DXGI_FORMAT RENDER_TARGET_FORMAT = DXGI_FORMAT_B8G8R8A8_UNORM;
inline constexpr DXGI_FORMAT DEPTH_STENCIL_FORMAT = DXGI_FORMAT_D32_FLOAT;
inline constexpr std::array<float, 4> CLEAR_COLOR = {0.05F, 0.08F, 0.12F, 1.0F};
inline constexpr unsigned int MAX_TEXTURE_DESCRIPTORS = 32;

inline constexpr float CROSSHAIR_SIZE_PX = 10.0F;
inline constexpr float CROSSHAIR_THICKNESS_PX = 2.0F;
inline const DirectX::XMFLOAT4 CROSSHAIR_COLOR = {1.0F, 1.0F, 1.0F, 1.0F};

// 체력바 최대 크기 (가까이 있을 때). 거리에 따라 아래 배율만큼 줄여 그림.
inline constexpr float HEALTH_BAR_WIDTH_PX = 60.0F;
inline constexpr float HEALTH_BAR_HEIGHT_PX = 8.0F;
// 체력바 거리 LOD (카메라 ~ 체력바 거리 기준)
// - FULL_SIZE 거리 안: 최대 크기
// - FULL_SIZE ~ MAX_VISIBLE: 최대 크기 → MIN_SCALE 배로 선형 감소
// - MAX_VISIBLE 밖: 그리지 않음 (가림 판정 Raycast도 생략)
inline constexpr float HEALTH_BAR_FULL_SIZE_DISTANCE_M = 5.0F;
inline constexpr float HEALTH_BAR_MAX_VISIBLE_DISTANCE_M = 30.0F;
inline constexpr float HEALTH_BAR_MIN_SCALE = 0.4F;
inline const DirectX::XMFLOAT4 HEALTH_BAR_BACKGROUND_COLOR = {0.12F, 0.02F, 0.02F, 0.85F};
inline const DirectX::XMFLOAT4 HEALTH_BAR_FILL_COLOR = {0.9F, 0.1F, 0.13F, 1.0F};
inline const DirectX::XMFLOAT4 HEALTH_BAR_GHOST_COLOR = {1.0F, 0.5F, 0.49F, 0.92F};

inline constexpr unsigned int MAX_DAMAGE_NUMBER_COUNT = 64;
inline constexpr float DAMAGE_NUMBER_LIFETIME_SEC = 1.1F;
inline constexpr float DAMAGE_NUMBER_FADE_DURATION_SEC = 0.45F;
inline constexpr float DAMAGE_NUMBER_RISE_SPEED_MPS = 1.0F;
inline constexpr float DAMAGE_NUMBER_HEIGHT_GAP_M = 0.3F;
inline constexpr float DAMAGE_NUMBER_HORIZONTAL_SPACING_PX = 14.0F;
inline constexpr unsigned int DAMAGE_NUMBER_LANE_COUNT = 3;
inline constexpr float DAMAGE_NUMBER_WIDTH_PX = 180.0F;
inline constexpr float DAMAGE_NUMBER_HEIGHT_PX = 52.0F;
inline constexpr float DAMAGE_NUMBER_FONT_SIZE_DIP = 30.0F;
inline constexpr float DAMAGE_NUMBER_SHADOW_OFFSET_PX = 2.0F;
inline const DirectX::XMFLOAT4 DAMAGE_NUMBER_COLOR = {1.0F, 0.85F, 0.25F, 1.0F};
inline constexpr float HEADSHOT_NUMBER_WIDTH_PX = 260.0F;
inline constexpr float HEADSHOT_NUMBER_HEIGHT_PX = 66.0F;
inline constexpr float HEADSHOT_NUMBER_FONT_SIZE_DIP = 38.0F;
inline constexpr float HEADSHOT_NUMBER_POP_SIZE_DIP = 10.0F;
inline constexpr float HEADSHOT_NUMBER_POP_DURATION_SEC = 0.15F;
inline const DirectX::XMFLOAT4 HEADSHOT_NUMBER_COLOR = {1.0F, 0.39F, 0.12F, 1.0F};

// 화면 HUD 글자(QueueUiText) 그림자 거리. HUD 글자는 데미지 숫자보다 작아서 그림자도 짧게 둠.
inline constexpr float UI_TEXT_SHADOW_OFFSET_PX = 1.5F;
} // namespace Kimgane::Client::RenderSettings
