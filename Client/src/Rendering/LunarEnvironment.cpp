#include "Pch.h"
#include "LunarEnvironment.h"
#include "ObjModelMesh.h"
#include "../Scene/Scene.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace Kimgane::Client
{
namespace
{
// 건물·돌 거리별 LOD 전환 스위치. false면 항상 LOD0(가장 정밀한 메쉬)으로 그림.
// TODO: LOD를 완전히 뺄지 FPS를 비교해 보고 결정. 빼기로 하면 LOD1~3 로드와 UpdateLod를 삭제.
constexpr bool ENVIRONMENT_LOD_ENABLED = false;
} // namespace

std::shared_ptr<LunarEnvironmentAssets> LunarEnvironmentAssets::Load(ID3D12Device& device)
{
    auto result = std::make_shared<LunarEnvironmentAssets>();
    std::unordered_map<std::string, std::array<std::shared_ptr<Mesh>, 4>> cache;
    for (auto placement : Shared::World::LoadEnvironmentLayout(L"Assets/LunarKit/layout.txt"))
    {
        auto [iter, inserted] = cache.try_emplace(placement.meshPrefix);
        if (inserted)
        {
            ObjModelMeshLoadOptions options;
            options.defaultColorLinear = {1, 1, 1, 1};
            for (unsigned int lod = 0; lod < 4; ++lod)
                iter->second[lod] = ObjModelMesh::Load(device,
                    placement.meshPrefix + "_LOD" + std::to_string(lod) + ".obj", options);
        }
        result->mInstances.push_back({std::move(placement), iter->second});
    }
    return result;
}

void LunarEnvironment::Build(Scene& scene, const std::shared_ptr<LunarEnvironmentAssets>& assets,
                             D3D12_GPU_DESCRIPTOR_HANDLE texture)
{
    mEntries.clear();
    if (!assets) throw std::invalid_argument("달 환경 배치에 필요한 메쉬가 로드되지 않았습니다.");
    for (const auto& item : assets->GetInstances())
    {
        auto& obj = scene.CreateObject(item.placement.id);
        const auto& p = item.placement.positionM;
        obj.GetTransform().SetPositionM({p.x, p.y, p.z});
        obj.GetTransform().SetRotationRad({0, DirectX::XMConvertToRadians(item.placement.yawDeg), 0});
        obj.SetMesh(item.lodMeshes[0]);
        const bool rock = item.placement.meshPrefix.find("/rock_") != std::string::npos;
        obj.GetMaterial().SetSurface(rock ? 0.0F : 0.15F, rock ? 0.96F : 0.72F);
        obj.GetMaterial().SetTextureGpuHandle(texture);
        const auto& extents = item.lodMeshes[0]->GetLocalAabb().Extents;
        const float radiusM = std::sqrt(extents.x * extents.x + extents.y * extents.y + extents.z * extents.z);
        mEntries.push_back({&obj, item.lodMeshes, 0, radiusM});
    }
}

void LunarEnvironment::UpdateLod(const DirectX::XMFLOAT3& cameraPositionM)
{
    // 꺼져 있으면 아무것도 안 함 → Build에서 넣은 LOD0 메쉬를 그대로 씀
    if constexpr (ENVIRONMENT_LOD_ENABLED)
    {
        for (auto& entry : mEntries)
        {
            const auto& p = entry.object->GetTransform().GetPositionM();
            const float dx = p.x - cameraPositionM.x, dy = p.y - cameraPositionM.y, dz = p.z - cameraPositionM.z;
            const float distanceM = std::max(0.0F, std::sqrt(dx * dx + dy * dy + dz * dz) - entry.radiusM);
            const auto next = Shared::World::SelectEnvironmentLod(distanceM, entry.lod);
            if (next != entry.lod)
            {
                entry.object->SetMesh(entry.meshes[next]);
                entry.lod = next;
            }
        }
    }
    else
    {
        (void)cameraPositionM;
    }
}
} // namespace Kimgane::Client
