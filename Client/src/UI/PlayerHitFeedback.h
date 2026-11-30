#pragma once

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
    float mFromHpRatio = 0.0F;
    float mFromGhostRatio = 0.0F;
    float mTargetHpRatio = 0.0F;
    float mRemainingSec = 0.0F;
};
} // namespace Kimgane::Client
