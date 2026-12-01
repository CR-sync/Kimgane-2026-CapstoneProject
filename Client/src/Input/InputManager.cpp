#include "Pch.h"

#include "InputManager.h"

#include "InputSettings.h"

#include <algorithm>
#include <cmath>

namespace Kimgane::Client
{
namespace
{
bool IsVirtualKeyDown(int virtualKey) noexcept
{
    return (GetAsyncKeyState(virtualKey) & 0x8000) != 0;
}

DirectX::XMFLOAT2 NormalizeAxis(float x, float y) noexcept
{
    const float lengthSq = x * x + y * y;
    if (lengthSq <= 0.000001F)
    {
        return {0.0F, 0.0F};
    }

    const float invLength = 1.0F / std::sqrt(lengthSq);
    return {x * invLength, y * invLength};
}
} // namespace

// UI가 열려 있을 때 막는 게임 조작 키
const std::array<InputKey, InputManager::GAMEPLAY_KEY_COUNT> InputManager::GAMEPLAY_KEYS = {
    InputKey::MoveForward, InputKey::MoveBackward, InputKey::MoveLeft,   InputKey::MoveRight,
    InputKey::Jump,        InputKey::Aim,          InputKey::Shoot,      InputKey::Interact,
    InputKey::QuickSlot1,  InputKey::QuickSlot2,   InputKey::QuickSlot3, InputKey::QuickSlot4,
    InputKey::QuickSlot5,     InputKey::UseBarrierChip, InputKey::UseScanChip, InputKey::DebugDamagePlayer,
    InputKey::DebugDamageEnemy, InputKey::DebugHeadshotEnemy,
};

void InputManager::Initialize(HWND windowHandle) noexcept
{
    mWindowHandle = windowHandle;
}

void InputManager::BeginFrame() noexcept
{
    mPreviousKeys = mCurrentKeys;
}

void InputManager::Update() noexcept
{
    Update(true);
}

void InputManager::Update(bool acceptsInput) noexcept
{
    BeginFrame();

    if (!acceptsInput)
    {
        mCurrentKeys.fill(false);
        UpdateMouseDelta(acceptsInput);
        return;
    }

    SetKeyDown(InputKey::MoveForward, IsVirtualKeyDown(InputSettings::MOVE_FORWARD_VIRTUAL_KEY));
    SetKeyDown(InputKey::MoveBackward, IsVirtualKeyDown(InputSettings::MOVE_BACKWARD_VIRTUAL_KEY));
    SetKeyDown(InputKey::MoveLeft, IsVirtualKeyDown(InputSettings::MOVE_LEFT_VIRTUAL_KEY));
    SetKeyDown(InputKey::MoveRight, IsVirtualKeyDown(InputSettings::MOVE_RIGHT_VIRTUAL_KEY));
    SetKeyDown(InputKey::Jump, IsVirtualKeyDown(InputSettings::JUMP_VIRTUAL_KEY));
    SetKeyDown(InputKey::Aim, IsVirtualKeyDown(InputSettings::AIM_VIRTUAL_KEY));
    SetKeyDown(InputKey::Shoot, IsVirtualKeyDown(InputSettings::SHOOT_VIRTUAL_KEY));
    SetKeyDown(InputKey::MenuUp,
               IsVirtualKeyDown(InputSettings::MENU_UP_VIRTUAL_KEY) ||
                   IsVirtualKeyDown(InputSettings::MOVE_FORWARD_VIRTUAL_KEY));
    SetKeyDown(InputKey::MenuDown,
               IsVirtualKeyDown(InputSettings::MENU_DOWN_VIRTUAL_KEY) ||
                   IsVirtualKeyDown(InputSettings::MOVE_BACKWARD_VIRTUAL_KEY));
    SetKeyDown(InputKey::Confirm,
               IsVirtualKeyDown(InputSettings::CONFIRM_VIRTUAL_KEY) ||
                   IsVirtualKeyDown(InputSettings::JUMP_VIRTUAL_KEY));
    SetKeyDown(InputKey::Cancel, IsVirtualKeyDown(InputSettings::CANCEL_VIRTUAL_KEY));
    SetKeyDown(InputKey::ToggleColliderDebug,
               IsVirtualKeyDown(InputSettings::COLLIDER_DEBUG_TOGGLE_VIRTUAL_KEY));
    SetKeyDown(InputKey::Interact, IsVirtualKeyDown(InputSettings::INTERACT_VIRTUAL_KEY));
    SetKeyDown(InputKey::UseBarrierChip, IsVirtualKeyDown(InputSettings::USE_BARRIER_CHIP_VIRTUAL_KEY));
    SetKeyDown(InputKey::UseScanChip, IsVirtualKeyDown(InputSettings::USE_SCAN_CHIP_VIRTUAL_KEY));
    SetKeyDown(InputKey::DebugDamagePlayer, IsVirtualKeyDown(InputSettings::DEBUG_DAMAGE_PLAYER_VIRTUAL_KEY));
    SetKeyDown(InputKey::DebugDamageEnemy, IsVirtualKeyDown(InputSettings::DEBUG_DAMAGE_ENEMY_VIRTUAL_KEY));
    SetKeyDown(InputKey::DebugHeadshotEnemy, IsVirtualKeyDown(InputSettings::DEBUG_HEADSHOT_ENEMY_VIRTUAL_KEY));
    for (std::size_t slotIndex = 0; slotIndex < std::size(InputSettings::QUICK_SLOT_VIRTUAL_KEYS); ++slotIndex)
    {
        const auto key = static_cast<InputKey>(static_cast<std::size_t>(InputKey::QuickSlot1) + slotIndex);
        SetKeyDown(key, IsVirtualKeyDown(InputSettings::QUICK_SLOT_VIRTUAL_KEYS[slotIndex]));
    }
    SetKeyDown(InputKey::ToggleInventory, IsVirtualKeyDown(InputSettings::TOGGLE_INVENTORY_VIRTUAL_KEY));
    SetKeyDown(InputKey::UiClick, IsVirtualKeyDown(InputSettings::UI_CLICK_VIRTUAL_KEY));

    if (mGameplayInputBlocked)
    {
        ClearGameplayKeys();
    }
    // UI가 열려 있으면 시점 회전을 멈추고 커서를 보여줌 (커서를 화면 가운데로 되돌리지 않음)
    UpdateMouseDelta(acceptsInput && !mGameplayInputBlocked);
}

void InputManager::SetGameplayInputBlocked(bool isBlocked) noexcept
{
    mGameplayInputBlocked = isBlocked;
    if (isBlocked)
    {
        // 현재 상태만 비우고 이전 상태는 남겨서, 막는 순간 눌려 있던 키가 이번 프레임에 '뗌'(WasKeyReleased)으로 잡히게 함.
        // 온라인에서는 이 '뗌'으로 MoveStop 패킷을 보내므로, 이전 상태까지 지우면 서버에서 캐릭터가 계속 이동함.
        ClearGameplayKeys();
    }
}

void InputManager::SetPixelScale(float pixelScale) noexcept
{
    mPixelScale = pixelScale > 0.0F ? pixelScale : 1.0F;
}

DirectX::XMFLOAT2 InputManager::GetCursorPositionPx() const noexcept
{
    if (mWindowHandle == nullptr)
    {
        return {-1.0F, -1.0F};
    }

    POINT cursorPoint = {};
    GetCursorPos(&cursorPoint);
    ScreenToClient(mWindowHandle, &cursorPoint);
    return {static_cast<float>(cursorPoint.x) / mPixelScale, static_cast<float>(cursorPoint.y) / mPixelScale};
}

void InputManager::ClearGameplayKeys() noexcept
{
    for (InputKey key : GAMEPLAY_KEYS)
    {
        mCurrentKeys[ToIndex(key)] = false;
    }
}

void InputManager::Reset() noexcept
{
    mCurrentKeys.fill(false);
    mPreviousKeys.fill(false);
}

void InputManager::SetKeyDown(InputKey key, bool isDown) noexcept
{
    if (!IsValidKey(key))
    {
        return;
    }

    mCurrentKeys[ToIndex(key)] = isDown;
}

bool InputManager::IsKeyDown(InputKey key) const noexcept
{
    return IsValidKey(key) && mCurrentKeys[ToIndex(key)];
}

bool InputManager::WasKeyPressed(InputKey key) const noexcept
{
    return IsValidKey(key) && mCurrentKeys[ToIndex(key)] && !mPreviousKeys[ToIndex(key)];
}

bool InputManager::WasKeyReleased(InputKey key) const noexcept
{
    return IsValidKey(key) && !mCurrentKeys[ToIndex(key)] && mPreviousKeys[ToIndex(key)];
}

InputState InputManager::GetState() const noexcept
{
    float moveX = 0.0F;
    float moveY = 0.0F;

    if (IsKeyDown(InputKey::MoveRight))
    {
        moveX += 1.0F;
    }

    if (IsKeyDown(InputKey::MoveLeft))
    {
        moveX -= 1.0F;
    }

    if (IsKeyDown(InputKey::MoveForward))
    {
        moveY += 1.0F;
    }

    if (IsKeyDown(InputKey::MoveBackward))
    {
        moveY -= 1.0F;
    }

    InputState state = {};
    state.mMoveAxis = NormalizeAxis(moveX, moveY);
    state.mMouseDeltaPx = mMouseDeltaPx;
    state.mJumpDown = IsKeyDown(InputKey::Jump);
    state.mJumpPressed = WasKeyPressed(InputKey::Jump);
    state.mAimDown = IsKeyDown(InputKey::Aim);
    state.mShootPressed = WasKeyPressed(InputKey::Shoot);
    return state;
}

std::size_t InputManager::ToIndex(InputKey key) noexcept
{
    return static_cast<std::size_t>(key);
}

bool InputManager::IsValidKey(InputKey key) noexcept
{
    return ToIndex(key) < KEY_COUNT;
}

void InputManager::UpdateMouseDelta(bool acceptsInput) noexcept
{
    if (!acceptsInput || mWindowHandle == nullptr)
    {
        if (mCursorHidden)
        {
            ShowCursor(TRUE);
            mCursorHidden = false;
        }
        mMouseDeltaPx = {0.0F, 0.0F};
        return;
    }

    if (!mCursorHidden)
    {
        ShowCursor(FALSE);
        mCursorHidden = true;
    }

    RECT clientRect = {};
    GetClientRect(mWindowHandle, &clientRect);
    POINT centerPoint = {(clientRect.right - clientRect.left) / 2, (clientRect.bottom - clientRect.top) / 2};
    ClientToScreen(mWindowHandle, &centerPoint);

    POINT currentPoint = {};
    GetCursorPos(&currentPoint);

    // 물리 픽셀 이동량을 UI 좌표로 나눔. 화면 배율이 커도 같은 손동작에 카메라가 같은 각도만큼 돌게 함.
    mMouseDeltaPx = {static_cast<float>(currentPoint.x - centerPoint.x) / mPixelScale,
                     static_cast<float>(currentPoint.y - centerPoint.y) / mPixelScale};

    SetCursorPos(centerPoint.x, centerPoint.y);
}

} // namespace Kimgane::Client
