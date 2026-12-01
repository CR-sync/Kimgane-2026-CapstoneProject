#include "Pch.h"

#include "HealthBarTween.h"

#include <algorithm>
#include <cmath>

namespace Kimgane::Client
{
namespace
{
constexpr float HP_TWEEN_SEC = 0.16F;
constexpr float GHOST_HOLD_SEC = 0.24F;
constexpr float GHOST_TWEEN_SEC = 0.52F;
constexpr float TWEEN_DURATION_SEC = GHOST_HOLD_SEC + GHOST_TWEEN_SEC;
} // namespace

void HealthBarTween::Reset(float hpRatio) noexcept
{
    mTargetRatio = std::clamp(hpRatio, 0.0F, 1.0F);
    mStart = {mTargetRatio, mTargetRatio};
    mRemainingSec = 0.0F;
}

void HealthBarTween::OnDamage(float hpRatio) noexcept
{
    // 연속 피격도 현재 표시 너비에서 이어집니다.
    mStart = GetRatios();
    mTargetRatio = std::clamp(hpRatio, 0.0F, 1.0F);
    mRemainingSec = TWEEN_DURATION_SEC;
}

void HealthBarTween::Update(float deltaTimeSec) noexcept
{
    mRemainingSec = std::max(0.0F, mRemainingSec - std::max(deltaTimeSec, 0.0F));
}

HealthBarRatios HealthBarTween::GetRatios() const noexcept
{
    if (mRemainingSec <= 0.0F)
    {
        return {mTargetRatio, mTargetRatio};
    }

    const float elapsedSec = TWEEN_DURATION_SEC - mRemainingSec;
    const float hpRemaining = 1.0F - std::clamp(elapsedSec / HP_TWEEN_SEC, 0.0F, 1.0F);
    const float hpEase = 1.0F - hpRemaining * hpRemaining * hpRemaining;
    const float ghostProgress = std::clamp((elapsedSec - GHOST_HOLD_SEC) / GHOST_TWEEN_SEC, 0.0F, 1.0F);
    const float ghostEase = ghostProgress * ghostProgress * (3.0F - 2.0F * ghostProgress);
    return {std::lerp(mStart.hp, mTargetRatio, hpEase), std::lerp(mStart.ghost, mTargetRatio, ghostEase)};
}
} // namespace Kimgane::Client
