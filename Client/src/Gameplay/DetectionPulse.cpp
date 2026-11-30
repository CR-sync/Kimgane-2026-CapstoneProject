#include "Pch.h"

#include "DetectionPulse.h"

#include "../Camera/Camera.h"
#include "../Core/GameObject.h"
#include "../Core/SharedVec3Conversion.h"
#include "../../Shared/Physics/CollisionWorld.h"
#include "../../Shared/Physics/RaycastQueries.h"

#include <algorithm>
#include <cmath>

namespace Kimgane::Client
{
namespace
{
namespace SharedPhysics = Kimgane::Shared::Physics;
namespace Raycast = SharedPhysics::RaycastQueries;

constexpr float MAX_RANGE_M = 12.0F;
constexpr float TARGET_HEIGHT_M = 1.15F;
constexpr float OCCLUSION_MARGIN_M = 0.05F;
constexpr std::size_t MAX_TARGETS = 24;
constexpr auto VISIBLE_DURATION = std::chrono::milliseconds(1500);
constexpr auto COOLDOWN = std::chrono::seconds(15);
constexpr float FADE_SECONDS = 0.35F;

bool IsInsideScreen(const DirectX::XMMATRIX& viewProjection, const DirectX::XMFLOAT3& positionM) noexcept
{
    DirectX::XMFLOAT4 clip;
    DirectX::XMStoreFloat4(&clip, DirectX::XMVector3Transform(DirectX::XMLoadFloat3(&positionM), viewProjection));
    return clip.w > 0.0F && std::abs(clip.x) <= clip.w && std::abs(clip.y) <= clip.w &&
           clip.z >= 0.0F && clip.z <= clip.w;
}

bool IsBlockedForPulse(const SharedPhysics::CollisionWorld& world, const SharedPhysics::Vec3& eye,
                       const SharedPhysics::Vec3& target)
{
    const auto delta = SharedPhysics::Subtract(target, eye);
    const float distanceM = std::sqrt(SharedPhysics::Dot(delta, delta));
    if (!(distanceM > OCCLUSION_MARGIN_M))
        return false;

    const Raycast::Ray ray{eye, SharedPhysics::Scale(delta, 1.0F / distanceM),
                          distanceM - OCCLUSION_MARGIN_M};
    constexpr auto OCCLUDER_LAYERS = SharedPhysics::CollisionLayer::STATIC_WORLD |
                                     SharedPhysics::CollisionLayer::TERRAIN;
    for (const auto& body : world.GetBodies())
    {
        Raycast::RaycastHit hit{};
        if (!body.isTrigger && (body.layerMask & OCCLUDER_LAYERS) != 0 && Raycast::RaycastCollisionBody(ray, body, hit))
            return true;
    }
    return false;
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
                              const SharedPhysics::CollisionWorld& world,
                              std::span<const Target> candidates)
{
    const auto now = Clock::now();
    const auto playerM = ToSharedVec3(playerPositionM);
    const auto eyeM = ToSharedVec3(camera.GetEyeM());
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
        if (IsInsideScreen(viewProjection, ToXMFloat3(targetM)) && IsBlockedForPulse(world, eyeM, targetM))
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
