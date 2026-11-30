#include "Pch.h"

#include "BarrierField.h"
#include "../Core/SharedVec3Conversion.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Kimgane::Client
{
namespace
{
using namespace DirectX;
using Kimgane::Shared::Physics::RaycastQueries::Ray;

constexpr float PLAYER_FORWARD_OFFSET_M = 0.72F;
constexpr float DEPLOY_SECONDS = 0.22F;
constexpr float RETRACT_SECONDS = 0.16F;
constexpr float IMPACT_SECONDS = 0.38F;
constexpr float MIN_VISIBLE_DEPLOYMENT = 0.001F;
} // namespace

void BarrierField::Reset(std::shared_ptr<Mesh> mesh, D3D12_GPU_DESCRIPTOR_HANDLE texture) noexcept
{
    mMesh = std::move(mesh);
    mTexture = texture;
    mDeployment = 0.0F;
    mBlocking = false;
    mImpactRemainingSec = 0.0F;
}

void BarrierField::Update(float deltaTimeSec, bool requested) noexcept
{
    mBlocking = requested;
    const float step = requested ? deltaTimeSec / DEPLOY_SECONDS : -deltaTimeSec / RETRACT_SECONDS;
    mDeployment = std::clamp(mDeployment + step, 0.0F, 1.0F);
    mImpactRemainingSec = std::max(0.0F, mImpactRemainingSec - deltaTimeSec);
}

BarrierFieldView BarrierField::BuildPlayerView(const XMFLOAT3& feetM, float yawRad) const noexcept
{
    if (!mMesh || mDeployment <= MIN_VISIBLE_DEPLOYMENT)
    {
        return {};
    }

    const XMFLOAT3 centerM{feetM.x + std::sin(yawRad) * PLAYER_FORWARD_OFFSET_M,
                           feetM.y + PLAYER_CENTER_HEIGHT_M,
                           feetM.z + std::cos(yawRad) * PLAYER_FORWARD_OFFSET_M};
    const float expansion = mDeployment * mDeployment * (3.0F - 2.0F * mDeployment);
    const XMMATRIX world = XMMatrixScaling(expansion, expansion, 1.0F) * XMMatrixRotationY(yawRad) *
                           XMMatrixTranslation(centerM.x, centerM.y, centerM.z);
    BarrierFieldView view;
    view.mesh = mMesh.get();
    view.texture = mTexture;
    XMStoreFloat4x4(&view.world, world);
    XMStoreFloat4(&view.impact, XMVector3TransformCoord(XMLoadFloat3(&mImpactLocalM), world));
    view.impact.w = mImpactRemainingSec / IMPACT_SECONDS;
    view.opacity = expansion;
    return view;
}

std::optional<float> BarrierField::FindIntersection(std::span<const MeshTriangle> triangles, const Ray& ray,
                                                    const XMFLOAT4X4& world) noexcept
{
    const XMFLOAT3 originM = ToXMFloat3(ray.originM);
    const XMFLOAT3 direction = ToXMFloat3(ray.directionM);
    const XMVECTOR origin = XMLoadFloat3(&originM);
    const XMVECTOR heading = XMLoadFloat3(&direction);
    const XMMATRIX modelToWorld = XMLoadFloat4x4(&world);
    float closestM = ray.maxDistanceM;
    std::optional<float> hit;
    for (const MeshTriangle& triangle : triangles)
    {
        const XMVECTOR a = XMVector3TransformCoord(XMLoadFloat3(&triangle.aM), modelToWorld);
        const XMVECTOR b = XMVector3TransformCoord(XMLoadFloat3(&triangle.bM), modelToWorld);
        const XMVECTOR c = XMVector3TransformCoord(XMLoadFloat3(&triangle.cM), modelToWorld);
        float distanceM = 0.0F;
        if (TriangleTests::Intersects(origin, heading, a, b, c, distanceM) && distanceM < closestM)
        {
            closestM = distanceM;
            hit = distanceM;
        }
    }
    return hit;
}

bool BarrierField::TryBlock(const Ray& ray, const BarrierFieldView& view) noexcept
{
    if (!mBlocking || view.mesh == nullptr)
    {
        return false;
    }

    const auto hit = FindIntersection(view.mesh->GetLocalTriangles(), ray, view.world);
    if (!hit)
    {
        return false;
    }

    const auto impact = ToXMFloat3(Kimgane::Shared::Physics::Add(
        ray.originM, Kimgane::Shared::Physics::Scale(ray.directionM, *hit)));
    const XMMATRIX inverse = XMMatrixInverse(nullptr, XMLoadFloat4x4(&view.world));
    XMStoreFloat3(&mImpactLocalM, XMVector3TransformCoord(XMLoadFloat3(&impact), inverse));
    mImpactRemainingSec = IMPACT_SECONDS;
    return true;
}
} // namespace Kimgane::Client
