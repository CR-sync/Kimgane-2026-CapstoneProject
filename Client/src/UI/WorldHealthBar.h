#pragma once

#include "HealthBarTween.h"

#include <DirectXMath.h>

#include <algorithm>

namespace Kimgane::Client
{
// 캐릭터 머리 위에 뜨는 체력바 데이터. 그리기(투영·가림 판정)는 렌더러가 함.
class WorldHealthBar final
{
public:
    // displayHeightOffsetM: 발 위치에서 바를 그릴 높이, visibilityHeightOffsetM: 가려짐을 판단할 몸통 높이
    WorldHealthBar(float displayHeightOffsetM, float visibilityHeightOffsetM) noexcept
        : mDisplayHeightOffsetM(displayHeightOffsetM), mVisibilityHeightOffsetM(visibilityHeightOffsetM)
    {
    }

    void SetHp(int currentHp, int maxHp) noexcept
    {
        maxHp = std::max(0, maxHp);
        currentHp = std::clamp(currentHp, 0, maxHp);
        if (currentHp == mCurrentHp && maxHp == mMaxHp)
        {
            return;
        }

        const float ratio = maxHp > 0 ? static_cast<float>(currentHp) / static_cast<float>(maxHp) : 0.0F;
        if (maxHp == mMaxHp && currentHp < mCurrentHp)
        {
            mTween.OnDamage(ratio);
        }
        else
        {
            mTween.Reset(ratio);
        }

        mCurrentHp = currentHp;
        mMaxHp = maxHp;
    }

    void Update(float deltaTimeSec) noexcept
    {
        mTween.Update(deltaTimeSec);
    }

    [[nodiscard]] bool HasHealth() const noexcept { return mMaxHp > 0; }
    [[nodiscard]] int GetCurrentHp() const noexcept { return mCurrentHp; }
    [[nodiscard]] HealthBarRatios GetRatios() const noexcept { return mTween.GetRatios(); }

    [[nodiscard]] float GetDisplayHeightOffsetM() const noexcept
    {
        return mDisplayHeightOffsetM;
    }

    [[nodiscard]] float GetVisibilityHeightOffsetM() const noexcept
    {
        return mVisibilityHeightOffsetM;
    }

private:
    float mDisplayHeightOffsetM = 0.0F;
    float mVisibilityHeightOffsetM = 0.0F;
    int mCurrentHp = 0;
    int mMaxHp = 0;
    HealthBarTween mTween;
};

// 렌더러에 넘기는 체력바 한 개: 주인 발 위치 + 체력바 데이터.
struct WorldHealthBarView
{
    DirectX::XMFLOAT3 footPositionM = {};
    const WorldHealthBar* healthBar = nullptr;
};
} // namespace Kimgane::Client
