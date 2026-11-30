#pragma once

#include "GameClock.h"
#include "WindowSettings.h"
#include "../Input/InputManager.h"
#include "../Network/NetworkManager.h"
#include "../Rendering/Dx12Renderer.h"
#include "../Scene/GameScene.h"
#include "../Scene/SettingsOverlayScene.h"
#include "../Scene/TitleScene.h"
#include "../UI/InventoryUi.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>

#include <memory>

namespace Kimgane::Client
{
class Mesh;
class TerrainHeightMap;
class LunarTerrainRenderer;
class Texture;

class ClientApplication final
{
public:
    ClientApplication() = default;
    ~ClientApplication();

    ClientApplication(const ClientApplication&) = delete;
    ClientApplication& operator=(const ClientApplication&) = delete;
    ClientApplication(ClientApplication&&) = delete;
    ClientApplication& operator=(ClientApplication&&) = delete;

    [[nodiscard]] int Run(HINSTANCE instance, int commandShow);

private:
    enum class ActiveSceneType
    {
        Title,
        LocalGame,
        OnlineGame
    };

    void InitializeWindow(HINSTANCE instance, int commandShow);
    void InitializeClient();
    //void InitializeNetwork();
    void CreateTestAssets();
    void BuildTitleAndOverlayScenes();
    void BuildGameScene(GameScene& scene);
    void EnterLocalGameScene();
    void EnterOnlineGameScene();
    void OpenSettingsOverlay();
    void CloseSettingsOverlay();
    // 인벤토리를 여닫으면서 게임 조작 입력 차단·커서 표시도 같이 바꿈
    void SetInventoryOpen(bool isOpen);
    // 인벤토리에서 누른 사용·장착·해제 요청을 서버로 보내고, 장착 결과 큐를 비움
    void SendInventoryRequests();
    // 게임 씬에서 I(열기/닫기)·ESC(인벤토리 닫기 또는 설정창) 처리. 이번 프레임 씬 갱신을 건너뛰어야 하면 false.
    [[nodiscard]] bool HandleGameSceneUiInput();
    [[nodiscard]] float GetCameraAspectRatio() const noexcept;
    void SyncCameraToScene();
    [[nodiscard]] int RunMessageLoop();
    void UpdateAndRender();
    void ProcessInput();
    void SendLocalPlayerStatePacket(float deltaTimeSec);
    void ApplyNetworkPlayerLocations();
    void UpdateScene(float deltaTimeSec);
    void HandleTitleSceneAction();
    void HandleSettingsOverlayAction();
    void UpdateCamera(float deltaTimeSec);
    void Render();
    void UpdateWindowTitle(float deltaTimeSec);
    void RefreshWindowTitle() const;
    [[nodiscard]] const Scene* GetActiveScene() const noexcept;
    [[nodiscard]] GameScene* GetActiveGameScene() noexcept;
    [[nodiscard]] const GameScene* GetActiveGameScene() const noexcept;
    [[nodiscard]] const Camera* GetActiveSceneCamera() const noexcept;

    static LRESULT CALLBACK WindowProc(HWND windowHandle, UINT message, WPARAM wParam, LPARAM lParam);

    HWND mWindowHandle = nullptr;
    // 실제 창 안쪽 크기(물리 픽셀)와 UI 배율. InitializeWindow에서 화면 배율로 정함.
    UINT mClientWidthPx = WindowSettings::DEFAULT_CLIENT_WIDTH_PX;
    UINT mClientHeightPx = WindowSettings::DEFAULT_CLIENT_HEIGHT_PX;
    float mUiScale = 1.0F;
    GameClock mGameClock;
    InputManager mInputManager;
    NetworkManager mNetwork;
    std::shared_ptr<Mesh> mCubeMesh;
    std::shared_ptr<Mesh> mPlayerModelMesh;     // 26.07.10 모델 메쉬 멤버 변수 추가
    std::shared_ptr<Texture> mPlayerTexture;
    D3D12_GPU_DESCRIPTOR_HANDLE mPlayerTextureGpuHandle = {};
    std::shared_ptr<Mesh> mNpcModelMesh;    // NPC 모델 메쉬 멤버 변수 추가
    std::shared_ptr<Texture> mNpcTexture;
    D3D12_GPU_DESCRIPTOR_HANDLE mNpcTextureGpuHandle = {};
    std::shared_ptr<LunarEnvironmentAssets> mEnvironmentAssets;
    std::shared_ptr<Texture> mHouseTexture;
    D3D12_GPU_DESCRIPTOR_HANDLE mHouseTextureGpuHandle = {};
    std::shared_ptr<Mesh> mItemBoxBodyMesh;
    std::shared_ptr<Mesh> mItemBoxLidMesh;
    std::shared_ptr<Texture> mItemBoxTexture;
    D3D12_GPU_DESCRIPTOR_HANDLE mItemBoxTextureGpuHandle = {};
    std::shared_ptr<Mesh> mMutationPlayerMesh;
    std::shared_ptr<Texture> mMutationPlayerTexture;
    D3D12_GPU_DESCRIPTOR_HANDLE mMutationPlayerTextureGpuHandle = {};
    std::shared_ptr<Mesh> mPurifierMesh;
    std::shared_ptr<Texture> mPurifierTexture;
    D3D12_GPU_DESCRIPTOR_HANDLE mPurifierTextureGpuHandle = {};
    std::shared_ptr<Mesh> mBarrierFieldMesh;
    std::shared_ptr<Texture> mBarrierFieldTexture;
    D3D12_GPU_DESCRIPTOR_HANDLE mBarrierFieldTextureGpuHandle = {};
    std::shared_ptr<LunarTerrainRenderer> mLunarTerrain;
    std::shared_ptr<Texture> mSkyboxTexture;
    D3D12_GPU_DESCRIPTOR_HANDLE mSkyboxTextureGpuHandle = {};
    std::shared_ptr<Mesh> mUiMesh;
    std::shared_ptr<TerrainHeightMap> mTerrainHeightMap;
    TitleScene mTitleScene;
    SettingsOverlayScene mSettingsOverlayScene;
    std::unique_ptr<GameScene> mActiveGameScene;
    Dx12Renderer mRenderer;
    PlayerHud mPlayerHud;
    InventoryUi mInventoryUi;
    ActiveSceneType mActiveSceneType = ActiveSceneType::Title;
    bool mSettingsOverlayVisible = false;
    bool mShowFpsInWindowTitle = true;
    float mFpsElapsedTimeSec = 0.0F;
    float mLastFps = 0.0F;
    unsigned int mFpsFrameCount = 0U;
};
} // namespace Kimgane::Client
