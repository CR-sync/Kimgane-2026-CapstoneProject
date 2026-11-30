#include "Pch.h"

#include "DetectionPulse.h"

#include "../Camera/Camera.h"
#include "../Core/GameObject.h"
#include "../Core/SharedVec3Conversion.h"

#include <algorithm>
#include <cmath>

namespace Kimgane::Client
{
namespace
{
namespace SharedPhysics = Kimgane::Shared::Physics;

constexpr float MAX_RANGE_M = 50.0F;
constexpr float TARGET_HEIGHT_M = 1.15F;
constexpr std::size_t MAX_TARGETS = 24;
constexpr auto VISIBLE_DURATION = std::chrono::milliseconds(1500);
constexpr auto COOLDOWN = std::chrono::seconds(0); // 연속 발동 테스트용
constexpr float FADE_SECONDS = 0.35F;

bool IsInsideScreen(const DirectX::XMMATRIX& viewProjection, const DirectX::XMFLOAT3& positionM) noexcept
{
    DirectX::XMFLOAT4 clip;
    DirectX::XMStoreFloat4(&clip, DirectX::XMVector3Transform(DirectX::XMLoadFloat3(&positionM), viewProjection));
    return clip.w > 0.0F && std::abs(clip.x) <= clip.w && std::abs(clip.y) <= clip.w &&
           clip.z >= 0.0F && clip.z <= clip.w;
}
} // namespace

void DetectionPulse::Reset() noexcept
{
    mTargets.clear();
    mVisibleUntil = {};
    mNextUse = {};
}

void DetectionPulse::Update(bool disconnected) noexcept
{
    if (disconnected)
    {
        mVisibleUntil = {};
    }
    if (Clock::now() >= mVisibleUntil)
    {
        mTargets.clear();
    }
}

void DetectionPulse::Activate(const DirectX::XMFLOAT3& playerPositionM,
                              const Camera& camera,
                              std::span<const Target> candidates)
{
    const auto now = Clock::now();
    const auto playerM = ToSharedVec3(playerPositionM);
    const auto viewProjection = camera.GetViewProjectionMatrix();

    struct RankedTarget
    {
        Target target;
        float distanceSquared;
    };
    std::vector<RankedTarget> rankedTargets;
    for (const auto& candidate : candidates)
    {
        const GameObject* object = candidate.object;
        if (object == nullptr || !object->IsActive())
        {
            continue;
        }

        auto targetM = ToSharedVec3(object->GetTransform().GetPositionM());
        const auto delta = SharedPhysics::Subtract(targetM, playerM);
        const float distanceSquared = SharedPhysics::Dot(delta, delta);
        if (!(distanceSquared <= MAX_RANGE_M * MAX_RANGE_M))
        {
            continue;
        }

        targetM.y += TARGET_HEIGHT_M;
        // 가려진 픽셀은 실제 월드 깊이와 대상 깊이를 비교하는 렌더 패스가 판정합니다.
        if (IsInsideScreen(viewProjection, ToXMFloat3(targetM)))
        {
            rankedTargets.push_back({candidate, distanceSquared});
        }
    }

    std::sort(rankedTargets.begin(), rankedTargets.end(), [](const RankedTarget& a, const RankedTarget& b) {
        if (a.distanceSquared == b.distanceSquared)
        {
            return a.target.objectId < b.target.objectId;
        }
        return a.distanceSquared < b.distanceSquared;
    });
    const auto targetCount = std::min(rankedTargets.size(), MAX_TARGETS);
    mTargets.clear();
    mTargets.reserve(targetCount);
    for (std::size_t i = 0; i < targetCount; ++i)
    {
        mTargets.push_back(rankedTargets[i].target);
    }

    mNextUse = now + COOLDOWN;
    mVisibleUntil = now + VISIBLE_DURATION;
}

bool DetectionPulse::IsCoolingDown() const noexcept
{
    return Clock::now() < mNextUse;
}

float DetectionPulse::GetOpacity() const noexcept
{
    const float remaining = std::chrono::duration<float>(mVisibleUntil - Clock::now()).count();
    return std::clamp(remaining / FADE_SECONDS, 0.0F, 1.0F);
}

std::span<const DetectionPulse::Target> DetectionPulse::GetTargets() const noexcept
{
    return mTargets;
}
} // namespace Kimgane::Client
