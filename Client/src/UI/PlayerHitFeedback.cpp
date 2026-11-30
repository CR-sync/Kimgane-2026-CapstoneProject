#include "Pch.h"

#include "PlayerHitFeedback.h"

#include <algorithm>
#include <cmath>

namespace Kimgane::Client
{
namespace
{
constexpr float HP_TWEEN_SEC = 0.16F;
constexpr float GHOST_HOLD_SEC = 0.24F;
constexpr float GHOST_TWEEN_SEC = 0.52F;
constexpr float VIGNETTE_HOLD_SEC = 0.04F;
constexpr float VIGNETTE_FADE_SEC = 0.50F;
constexpr float FEEDBACK_DURATION_SEC =
    std::max({HP_TWEEN_SEC, GHOST_HOLD_SEC + GHOST_TWEEN_SEC, VIGNETTE_HOLD_SEC + VIGNETTE_FADE_SEC});
} // namespace

void PlayerHitFeedback::Reset(float hpRatio) noexcept
{
    mTargetHpRatio = std::clamp(hpRatio, 0.0F, 1.0F);
    mFromHpRatio = mTargetHpRatio;
    mFromGhostRatio = mTargetHpRatio;
    mRemainingSec = 0.0F;
}

void PlayerHitFeedback::OnDamage(float hpRatio) noexcept
{
    // 연속 피격 시 화면에 그려진 두 막대의 현재 너비에서 다시 시작합니다.
    const auto current = GetView();
    mFromHpRatio = current.hpRatio;
    mFromGhostRatio = current.ghostRatio;
    mTargetHpRatio = std::clamp(hpRatio, 0.0F, 1.0F);
    mRemainingSec = FEEDBACK_DURATION_SEC;
}

void PlayerHitFeedback::Update(float deltaTimeSec) noexcept
{
    mRemainingSec = std::max(0.0F, mRemainingSec - std::max(deltaTimeSec, 0.0F));
}

PlayerHitFeedbackView PlayerHitFeedback::GetView() const noexcept
{
    if (mRemainingSec <= 0.0F)
    {
        return {mTargetHpRatio, mTargetHpRatio, 0.0F};
    }

    const float elapsedSec = FEEDBACK_DURATION_SEC - mRemainingSec;
    const float hpRemaining = 1.0F - std::clamp(elapsedSec / HP_TWEEN_SEC, 0.0F, 1.0F);
    const float hpEase = 1.0F - hpRemaining * hpRemaining * hpRemaining;
    const float ghostProgress = std::clamp((elapsedSec - GHOST_HOLD_SEC) / GHOST_TWEEN_SEC, 0.0F, 1.0F);
    const float ghostEase = ghostProgress * ghostProgress * (3.0F - 2.0F * ghostProgress);
    const float vignetteRemaining =
        1.0F - std::clamp((elapsedSec - VIGNETTE_HOLD_SEC) / VIGNETTE_FADE_SEC, 0.0F, 1.0F);
    return {std::lerp(mFromHpRatio, mTargetHpRatio, hpEase),
            std::lerp(mFromGhostRatio, mTargetHpRatio, ghostEase),
            vignetteRemaining * vignetteRemaining};
}
} // namespace Kimgane::Client
