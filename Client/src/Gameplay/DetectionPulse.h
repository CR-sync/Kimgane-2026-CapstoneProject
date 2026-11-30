#pragma once

#include <DirectXMath.h>

#include <chrono>
#include <span>
#include <vector>

namespace Kimgane::Shared::Physics
{
class CollisionWorld;
}

namespace Kimgane::Client
{
class Camera;
class GameObject;

class DetectionPulse final
{
public:
    struct Target
    {
        int objectId;
        const GameObject* object;
    };

    void Reset() noexcept;
    void Update(bool disconnected) noexcept;
    void Activate(const DirectX::XMFLOAT3& playerPositionM,
                  const Camera& camera,
                  const Kimgane::Shared::Physics::CollisionWorld& world,
                  std::span<const Target> candidates);

    [[nodiscard]] bool IsCoolingDown() const noexcept;
    [[nodiscard]] float GetOpacity() const noexcept;
    [[nodiscard]] std::span<const Target> GetTargets() const noexcept;

private:
    using Clock = std::chrono::steady_clock;

    std::vector<Target> mTargets;
    Clock::time_point mVisibleUntil{};
    Clock::time_point mNextUse{};
};
} // namespace Kimgane::Client
