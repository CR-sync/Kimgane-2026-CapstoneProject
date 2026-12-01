#pragma once

#include "HealthBarTween.h"

namespace Kimgane::Client
{
struct PlayerHitFeedbackView
{
    float hpRatio = 0.0F;
    float ghostRatio = 0.0F;
    float vignetteOpacity = 0.0F;
};

class PlayerHitFeedback final
{
public:
    void Reset(float hpRatio) noexcept;
    void OnDamage(float hpRatio) noexcept;
    void Update(float deltaTimeSec) noexcept;
    [[nodiscard]] PlayerHitFeedbackView GetView() const noexcept;

private:
    HealthBarTween mHealthBar;
    float mVignetteRemainingSec = 0.0F;
};
} // namespace Kimgane::Client
