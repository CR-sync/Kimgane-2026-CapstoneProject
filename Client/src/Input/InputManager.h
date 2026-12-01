#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>

#include <DirectXMath.h>

#include <array>
#include <cstddef>

namespace Kimgane::Client
{
enum class InputKey : std::size_t
{
    MoveForward,
    MoveBackward,
    MoveLeft,
    MoveRight,
    Jump,
    Aim,
    Shoot,
    MenuUp,
    MenuDown,
    Confirm,
    Cancel,
    ToggleColliderDebug,
    Interact,
    UseBarrierChip,
    UseScanChip,
    QuickSlot1,
    QuickSlot2,
    QuickSlot3,
    QuickSlot4,
    QuickSlot5,
    ToggleInventory,
    UiClick,
    DebugDamagePlayer,
    DebugDamageEnemy,
    DebugHeadshotEnemy,
    Count
};

struct InputState
{
    DirectX::XMFLOAT2 mMoveAxis = {0.0F, 0.0F};
    DirectX::XMFLOAT2 mMouseDeltaPx = {0.0F, 0.0F};
    bool mJumpDown = false;
    bool mJumpPressed = false;
    bool mAimDown = false;
    bool mShootPressed = false;
};

class InputManager final
{
public:
    void Initialize(HWND windowHandle) noexcept;
    void BeginFrame() noexcept;
    void Update() noexcept;
    void Update(bool acceptsInput) noexcept;
    void Reset() noexcept;

    void SetKeyDown(InputKey key, bool isDown) noexcept;
    // 인벤토리 같은 UI가 열려 있는 동안 게임 조작과 마우스 시점 회전을 막고 커서를 보여줌.
    // 게임 진행 자체는 멈추지 않음. UI용 키(I, ESC, 클릭)는 계속 읽음.
    void SetGameplayInputBlocked(bool isBlocked) noexcept;
    [[nodiscard]] bool IsGameplayInputBlocked() const noexcept { return mGameplayInputBlocked; }
    // 화면 배율(150%면 1.5). 커서 위치와 마우스 이동량을 이 값으로 나눠 UI 좌표(100% 기준 px)로 돌려줌.
    void SetPixelScale(float pixelScale) noexcept;
    // 창 클라이언트 영역 기준 마우스 커서 위치(UI 좌표 px). 창이 없으면 (-1, -1).
    [[nodiscard]] DirectX::XMFLOAT2 GetCursorPositionPx() const noexcept;

    [[nodiscard]] bool IsKeyDown(InputKey key) const noexcept;
    [[nodiscard]] bool WasKeyPressed(InputKey key) const noexcept;
    [[nodiscard]] bool WasKeyReleased(InputKey key) const noexcept;
    [[nodiscard]] InputState GetState() const noexcept;

private:
    [[nodiscard]] static std::size_t ToIndex(InputKey key) noexcept;
    [[nodiscard]] static bool IsValidKey(InputKey key) noexcept;
    void UpdateMouseDelta(bool acceptsInput) noexcept;
    void ClearGameplayKeys() noexcept;

    static constexpr std::size_t KEY_COUNT = static_cast<std::size_t>(InputKey::Count);
    static constexpr std::size_t GAMEPLAY_KEY_COUNT = 18;
    static const std::array<InputKey, GAMEPLAY_KEY_COUNT> GAMEPLAY_KEYS;
    
    std::array<bool, KEY_COUNT> mCurrentKeys = {};
    std::array<bool, KEY_COUNT> mPreviousKeys = {};
    HWND mWindowHandle = nullptr;
    DirectX::XMFLOAT2 mMouseDeltaPx = {0.0F, 0.0F};
    bool mCursorHidden = false;
    bool mGameplayInputBlocked = false;
    float mPixelScale = 1.0F;
};
} // namespace Kimgane::Client
