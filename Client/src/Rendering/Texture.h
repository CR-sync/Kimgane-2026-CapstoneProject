#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>

#include <filesystem>
#include <memory>

namespace Kimgane::Client
{
    class Texture final
    {
    public:
        // isColorTexture: 기본색(BaseColor)처럼 사람이 보는 색을 담은 텍스처면 true.
        // 파일 포맷에 sRGB 표시가 없어도 sRGB로 읽게 해서, 셰이더가 선형 색으로 받음 (지형·LunarKit은 이미 sRGB 포맷).
        // 노멀·ORM 같은 데이터 텍스처와 스카이박스는 false.
        static std::shared_ptr<Texture> Load(ID3D12Device& device, ID3D12CommandQueue& commandQueue,
                                             const std::filesystem::path& filePath, bool isColorTexture = false);
        static std::shared_ptr<Texture> CreateWhite1x1(ID3D12Device& device, ID3D12CommandQueue& commandQueue);

        Texture() = default;
        Texture(const Texture&) = delete;
        Texture& operator=(const Texture&) = delete;

        [[nodiscard]] ID3D12Resource& GetResource() const noexcept;
        [[nodiscard]] bool IsCubeMap() const noexcept { return mIsCubeMap; }

    private:
        Microsoft::WRL::ComPtr<ID3D12Resource> mResource;
        bool mIsCubeMap = false;
    };
} // namespace Kimgane::Client
