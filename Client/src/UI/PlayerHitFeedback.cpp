#include "Pch.h"

#include "PlayerHitFeedback.h"

#include <algorithm>

namespace Kimgane::Client
{
namespace
{
constexpr float VIGNETTE_HOLD_SEC = 0.04F;
constexpr float VIGNETTE_FADE_SEC = 0.50F;
} // namespace

void PlayerHitFeedback::Reset(float hpRatio) noexcept
{
    mHealthBar.Reset(hpRatio);
    mVignetteRemainingSec = 0.0F;
}

void PlayerHitFeedback::OnDamage(float hpRatio) noexcept
{
    mHealthBar.OnDamage(hpRatio);
    mVignetteRemainingSec = VIGNETTE_HOLD_SEC + VIGNETTE_FADE_SEC;
}

void PlayerHitFeedback::Update(float deltaTimeSec) noexcept
{
    const float elapsedSec = std::max(deltaTimeSec, 0.0F);
    mHealthBar.Update(elapsedSec);
    mVignetteRemainingSec = std::max(0.0F, mVignetteRemainingSec - elapsedSec);
}

PlayerHitFeedbackView PlayerHitFeedback::GetView() const noexcept
{
    const auto health = mHealthBar.GetRatios();
    const float vignette = std::clamp(mVignetteRemainingSec / VIGNETTE_FADE_SEC, 0.0F, 1.0F);
    return {health.hp, health.ghost, vignette * vignette};
}
} // namespace Kimgane::Client
