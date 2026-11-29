#pragma once

namespace Kimgane::Client::WindowSettings
{
// 화면 배율 100%(96 DPI) 기준 창 안쪽 크기. 2D UI 좌표도 이 크기 기준.
// 실제 창은 시스템 화면 배율을 곱한 크기로 만듦 (150%면 1920x1080). ClientApplication::InitializeWindow 참고.
inline constexpr unsigned int DEFAULT_CLIENT_WIDTH_PX = 1280;
inline constexpr unsigned int DEFAULT_CLIENT_HEIGHT_PX = 720;
// 화면 배율 기준값 (Windows 100% = 96 DPI)
inline constexpr float BASE_DPI = 96.0F;
inline constexpr wchar_t WINDOW_CLASS_NAME[] = L"KimganeClientWindowClass";
inline constexpr wchar_t WINDOW_TITLE[] = L"Kimgane Client";
} // namespace Kimgane::Client::WindowSettings
