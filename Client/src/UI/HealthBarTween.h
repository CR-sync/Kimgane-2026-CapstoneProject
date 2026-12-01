#pragma once

namespace Kimgane::Client
{
struct HealthBarRatios
{
    float hp = 0.0F;
    float ghost = 0.0F;
};

// 실제 체력값과 렌더러에 의존하지 않는 두 체력바의 트위닝.
class HealthBarTween final
{
public:
    void Reset(float hpRatio) noexcept;
    void OnDamage(float hpRatio) noexcept;
    void Update(float deltaTimeSec) noexcept;
    [[nodiscard]] HealthBarRatios GetRatios() const noexcept;

private:
    HealthBarRatios mStart;
    float mTargetRatio = 0.0F;
    float mRemainingSec = 0.0F;
};
} // namespace Kimgane::Client
