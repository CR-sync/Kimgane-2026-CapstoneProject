#pragma once

#include "../Rendering/Mesh.h"
#include "../../Shared/Physics/RaycastQueries.h"

#include <memory>
#include <optional>
#include <span>

namespace Kimgane::Client
{
struct BarrierFieldView
{
    const Mesh* mesh = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE texture = {};
    DirectX::XMFLOAT4X4 world = {};
    DirectX::XMFLOAT4 impact = {};
    float opacity = 0.0F;
};

class BarrierField final
{
public:
    void Reset(std::shared_ptr<Mesh> mesh, D3D12_GPU_DESCRIPTOR_HANDLE texture) noexcept;
    void Update(float deltaTimeSec, bool requested) noexcept;
    // 플레이어 발 위치와 방벽 방향에서 방벽의 렌더 위치를 계산합니다.
    [[nodiscard]] BarrierFieldView BuildPlayerView(const DirectX::XMFLOAT3& feetM, float yawRad) const noexcept;
    static constexpr float PLAYER_CENTER_HEIGHT_M = 1.12F;

    // 레이는 월드 미터 단위이며 방향은 정규화된 상태로 전달합니다.
    bool TryBlock(const Kimgane::Shared::Physics::RaycastQueries::Ray& ray,
                  const BarrierFieldView& view) noexcept;

    [[nodiscard]] static std::optional<float> FindIntersection(
        std::span<const MeshTriangle> triangles,
        const Kimgane::Shared::Physics::RaycastQueries::Ray& ray,
        const DirectX::XMFLOAT4X4& world) noexcept;

private:
    std::shared_ptr<Mesh> mMesh;
    D3D12_GPU_DESCRIPTOR_HANDLE mTexture = {};
    DirectX::XMFLOAT3 mImpactLocalM = {};
    float mImpactRemainingSec = 0.0F;
    float mDeployment = 0.0F;
    bool mBlocking = false;
};
} // namespace Kimgane::Client
