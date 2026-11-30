#include "Pch.h"

#include "GameScene.h"

#include "TestSceneSettings.h"
#include "../Camera/CameraSettings.h"
#include "../Core/SharedVec3Conversion.h"
#include "../Core/VectorMath.h"
#include "../Gameplay/PlayerControllerSettings.h"
#include "../Input/InputManager.h"
#include "../Network/NetworkManager.h"
#include "../Rendering/RenderSettings.h"
#include "../Terrain/LunarTerrainRenderer.h"
#include "../../Shared/Geometry/CollisionBoxLoader.h"
#include "../../Shared/Items/ItemBoxSettings.h"
#include "../../Shared/Physics/CharacterMovementWorld.h"
#include "../../Shared/Physics/RaycastQueries.h"

#include <DirectXMath.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace Kimgane::Client
{
namespace
{
namespace SharedPhysics = Kimgane::Shared::Physics;
namespace MapSettings = Kimgane::Shared::World::TestMapSettings;
namespace Pulse
{
constexpr float MAX_RANGE_M = 12.0F;
constexpr float TARGET_HEIGHT_M = 1.15F;
constexpr float OCCLUSION_MARGIN_M = 0.05F;
constexpr std::size_t MAX_TARGETS = 24;
constexpr auto VISIBLE_DURATION = std::chrono::milliseconds(1500);
constexpr auto COOLDOWN = std::chrono::seconds(15);
} // namespace Pulse
namespace Raycast = SharedPhysics::RaycastQueries;
using Kimgane::Shared::Items::ItemId;
using PulseClock = std::chrono::steady_clock;
constexpr float PULSE_FADE_SECONDS = .35F;
constexpr int LOCAL_PULSE_TARGET_ID = -2;
constexpr SharedPhysics::ObjectId LOCAL_PULSE_WALL_ID = -4;

constexpr std::array LOCAL_CHIPS{ItemId::Chip, ItemId::DetectionChip};
constexpr auto CHIP_EQUIP_TIMEOUT = std::chrono::seconds(5);

const wchar_t* ChipEquippedMessage(ItemId itemId) noexcept
{
    return itemId == ItemId::Chip ? L"방벽 칩 장착 완료 [E]" : L"스캔 칩 장착 완료 [Q]";
}

const wchar_t* ChipEquipFailureMessage(Kimgane::Shared::Items::EquipStatus status) noexcept
{
    using Kimgane::Shared::Items::EquipStatus;
    switch (status)
    {
    case EquipStatus::NotOwned:
    case EquipStatus::InsufficientQuantity:
        return L"장착할 수 있는 칩이 부족합니다";
    case EquipStatus::PowerExceeded:
        return L"칩 전력 한도를 초과했습니다";
    case EquipStatus::InvalidSlot:
        return L"칩 슬롯을 확인해 주세요";
    default:
        return L"칩 장착 요청이 거절되었습니다";
    }
}
constexpr float BARRIER_HEIGHT_M = 1.12F;
constexpr float BARRIER_FORWARD_OFFSET_M = 0.72F;
// 정면의 스캔 시험 벽은 3m에 둡니다. 방벽 시험탄은 그 벽 앞에서 시작합니다.
constexpr float TEST_SHOT_RANGE_M = 2.4F;
constexpr float TEST_SHOT_RESULT_SECONDS = 1.4F;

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
    if (!(distanceM > Pulse::OCCLUSION_MARGIN_M))
        return false;

    const Raycast::Ray ray{eye, SharedPhysics::Scale(delta, 1.0F / distanceM),
                          distanceM - Pulse::OCCLUSION_MARGIN_M};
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

void GameScene::Build(std::shared_ptr<Mesh> cubeMesh,
                      ID3D12Device& device,
                      std::shared_ptr<Mesh> playerModelMesh,        // 모델 메쉬 매개변수 추가
                      D3D12_GPU_DESCRIPTOR_HANDLE playerTextureGpuHandle, // 플레이어 텍스처 SRV 핸들
                      std::shared_ptr<Mesh> npcModelMesh,    // NPC 모델 메쉬 매개변수 추가
                      D3D12_GPU_DESCRIPTOR_HANDLE npcTextureGpuHandle, // NPC 텍스처 SRV 핸들
                      const std::shared_ptr<LunarEnvironmentAssets>& environmentAssets,
                      D3D12_GPU_DESCRIPTOR_HANDLE houseTextureGpuHandle, // 집 텍스처 SRV 핸들
                      std::shared_ptr<Mesh> itemBoxBodyMesh,       // 아이템 박스 본체 메쉬
                      std::shared_ptr<Mesh> itemBoxLidMesh,        // 아이템 박스 뚜껑 메쉬
                      D3D12_GPU_DESCRIPTOR_HANDLE itemBoxTextureGpuHandle, // 아이템 박스 텍스처 SRV 핸들
                      std::shared_ptr<Mesh> mutationPlayerMesh,    // 중간 변이 플레이어 메쉬
                      D3D12_GPU_DESCRIPTOR_HANDLE mutationPlayerTextureGpuHandle, // 중간 변이 플레이어 텍스처 SRV 핸들
                      std::shared_ptr<Mesh> purifierMesh,          // 정화기 메쉬
                      D3D12_GPU_DESCRIPTOR_HANDLE purifierTextureGpuHandle, // 정화기 텍스처 SRV 핸들
                      std::shared_ptr<Mesh> barrierFieldMesh,
                      D3D12_GPU_DESCRIPTOR_HANDLE barrierFieldTexture,
                      std::shared_ptr<LunarTerrainRenderer> terrainRenderer,
                      std::shared_ptr<const TerrainHeightMap> terrainHeightMap,
                      const InputManager& inputManager,
                      NetworkManager& networkManager,
                      float cameraAspectRatio)
{
    if (!terrainHeightMap)
    {
        throw std::invalid_argument("GameScene에 지형 높이 데이터가 없습니다.");
    }
    mDetectionTargets.clear();
    mDetectionTestTarget = nullptr;
    mDetectionVisibleUntil = {};
    mDetectionNextUse = {};
    Clear();
    mColliderDebugDraw.Initialize(device, terrainHeightMap, ToXMFloat3(MapSettings::TERRAIN_POSITION_M));
    mNetworkManager = &networkManager;
    mInputManager = &inputManager;
    mDamageNumbers.clear();
    mNextDamageNumberLane = 0;
    mMapCollision.Load(terrainHeightMap->GetSharedData());
    mIsLocalPlayerCollidingWithHouse = false;

    const bool usesPlayerModel = playerModelMesh != nullptr;
    PlayerAppearance playerAppearance;
    playerAppearance.normalMesh = usesPlayerModel ? std::move(playerModelMesh) : cubeMesh; // 모델이 없으면 큐브로 대체
    playerAppearance.normalTextureGpuHandle = playerTextureGpuHandle;
    playerAppearance.mutationMesh = std::move(mutationPlayerMesh);
    playerAppearance.mutationTextureGpuHandle = mutationPlayerTextureGpuHandle;

    NetworkObjectAssets networkObjectAssets;
    networkObjectAssets.playerAppearance = playerAppearance;
    // NPC 모델이 없으면 플레이어 메쉬로 대체
    networkObjectAssets.npcMesh = npcModelMesh != nullptr ? std::move(npcModelMesh) : playerAppearance.normalMesh;
    networkObjectAssets.npcTextureGpuHandle = npcTextureGpuHandle;
    networkObjectAssets.itemBoxBodyMesh = std::move(itemBoxBodyMesh);
    networkObjectAssets.itemBoxLidMesh = std::move(itemBoxLidMesh);
    networkObjectAssets.itemBoxTextureGpuHandle = itemBoxTextureGpuHandle;
    networkObjectAssets.itemBoxCollisionBoxes =
        Kimgane::Shared::Geometry::CollisionBoxLoader::Load(Kimgane::Shared::Items::ItemBoxAssetSettings::COLLISION_PATH);
    if (!UsesNetworkInput())
    {
        BuildDetectionPulseTest(cubeMesh, networkObjectAssets);
    }
    mNetworkObjects.Reset(*this, networkManager, mMapCollision.GetWorld(), std::move(networkObjectAssets));
    mInteraction.Reset(inputManager, networkManager, mMapCollision, mNetworkObjects);
    mBarrierField.Reset(std::move(barrierFieldMesh), barrierFieldTexture);
    mBarrierTestResult = nullptr;
    mBarrierTestResultRemainingSec = 0.0F;
    mLocalChips.fill(ItemId::None);
    mPendingChipEquip.reset();
    mChipEquipMessage = nullptr;

    DirectionalLight& light = GetDirectionalLight();
    light.SetDirection({0.65F, -0.8F, 0.45F});
    light.SetColorLinear({0.91F, 0.95F, 1.0F});
    light.SetIntensity(3.05F);
    light.SetAmbientStrength(0.16F);

    // 지형은 LunarTerrainRenderer가 따로 그림. 씬 오브젝트로는 만들지 않음.
    SetTerrain(std::move(terrainRenderer));

    // 지형·집·정화기 충돌은 위의 mMapCollision.Load()가 Shared 월드에 등록함(서버와 같은 함수).
    mEnvironment.Build(*this, environmentAssets, houseTextureGpuHandle);

    CreatePurifier(std::move(purifierMesh), purifierTextureGpuHandle);

    LocalPlayer& localPlayer = CreateObject<LocalPlayer>("Local Player", playerAppearance, inputManager, networkManager);
    Material& playerMaterial = localPlayer.GetMaterial();
    // 모델 메쉬를 쓰면 흰색(텍스처 색 그대로), 큐브로 대체됐으면 녹색
    playerMaterial.SetBaseColorLinear(usesPlayerModel ? TestSceneSettings::PLAYER_MODEL_BASE_COLOR_LINEAR
                                                      : TestSceneSettings::PLAYER_BASE_COLOR_LINEAR);
    playerMaterial.SetSurface(0.0F, 0.42F);
    localPlayer.SetNetworkInputEnabled(UsesNetworkInput());
    mLocalPlayer = &localPlayer;
    // 캐릭터 입력/중력/적분/충돌은 서버와 같은 Shared Step에서 처리함.
    auto spawnState = SharedPhysics::MakePlayerMovementState(MapSettings::PLAYER_SPAWN_POSITION_M);
    SharedPhysics::ResolveCharacterContactsInWorld(spawnState, MapSettings::LOCAL_PLAYER_COLLIDER_ID,
                                                   mMapCollision.GetWorld());
    localPlayer.ResetMovementState(spawnState);
    mGameplayCamera = std::make_unique<SpringArmCamera>();
    mGameplayCamera->SetLens(CameraSettings::DEFAULT_FOV_Y_RAD,
                            cameraAspectRatio,
                            CameraSettings::DEFAULT_NEAR_CLIP_M,
                            LunarRenderSettings::FAR_CLIP_M);
    mGameplayCamera->UpdateEye(
        VectorMath::Add(localPlayer.GetTransform().GetPositionM(), TestSceneSettings::PLAYER_CAMERA_TARGET_OFFSET_M));
    localPlayer.SetCamera(mGameplayCamera.get());
    mPhysicsClock.Reset();
}

void GameScene::BuildDetectionPulseTest(const std::shared_ptr<Mesh>& cubeMesh, const NetworkObjectAssets& assets)
{
    // 로컬 테스트 시작 지점에서 정면(+Z)에 벽과 NPC가 각각 3m, 6m 앞에 놓인다.
    constexpr SharedPhysics::Vec3 WALL_SIZE_M{3.0F, 2.6F, .35F};
    constexpr float WALL_OFFSET_M = 3.0F;
    constexpr float NPC_OFFSET_M = 6.0F;
    const auto floorAt = [this](float offsetM)
    {
        auto point = MapSettings::PLAYER_SPAWN_POSITION_M;
        point.z += offsetM;
        SharedPhysics::TerrainSample sample{};
        if (mMapCollision.GetTerrainSampler().SampleHeightAtWorld(point, sample))
            point.y = sample.heightM;
        return point;
    };

    auto wallCenter = floorAt(WALL_OFFSET_M);
    wallCenter.y += WALL_SIZE_M.y * .5F - .1F;
    auto& wall = CreateObject("Detection Pulse Test Wall");
    wall.SetMesh(cubeMesh);
    wall.GetTransform().SetPositionM(ToXMFloat3(wallCenter));
    wall.GetTransform().SetScale(ToXMFloat3(SharedPhysics::Scale(WALL_SIZE_M, 1.0F / TestSceneSettings::CUBE_SIZE_M)));
    wall.GetMaterial().SetBaseColorLinear({.32F, .37F, .43F, 1.0F});
    const SharedPhysics::Box collisionBox{wallCenter, SharedPhysics::Scale(WALL_SIZE_M, .5F)};
    mMapCollision.GetWorld().AddOrUpdateBody({LOCAL_PULSE_WALL_ID, collisionBox,
        SharedPhysics::CollisionLayer::STATIC_WORLD, SharedPhysics::CollisionLayer::ALL, false});

    auto& npc = CreateObject<Npc>("Detection Pulse Test NPC", ToXMFloat3(floorAt(NPC_OFFSET_M)), 0.0F);
    npc.SetMesh(assets.npcMesh);
    npc.GetMaterial().SetTextureGpuHandle(assets.npcTextureGpuHandle);
    npc.GetMaterial().SetBaseColorLinear(TestSceneSettings::NPC_MODEL_BASE_COLOR_LINEAR);
    mDetectionTestTarget = &npc;
}

const GameObject* GameScene::FindDetectionTarget(int objectId) const noexcept
{
    return objectId == LOCAL_PULSE_TARGET_ID ? mDetectionTestTarget : mNetworkObjects.FindDetectionTarget(objectId);
}

void GameScene::ScanDetectionPulse()
{
    mDetectionTargets.clear();
    const auto playerPositionM = ToSharedVec3(GetLocalPlayerPositionM());
    const auto eyeM = ToSharedVec3(mGameplayCamera->GetEyeM());
    const auto viewProjection = mGameplayCamera->GetViewProjectionMatrix();
    const auto consider = [&](int id)
    {
        const GameObject* object = FindDetectionTarget(id);
        if (object == nullptr || !object->IsActive())
            return;
        auto targetM = ToSharedVec3(object->GetTransform().GetPositionM());
        const auto delta = SharedPhysics::Subtract(targetM, playerPositionM);
        const float distanceSquared = SharedPhysics::Dot(delta, delta);
        if (!(distanceSquared <= Pulse::MAX_RANGE_M * Pulse::MAX_RANGE_M))
            return;
        targetM.y += Pulse::TARGET_HEIGHT_M;
        if (IsInsideScreen(viewProjection, ToXMFloat3(targetM)) && IsBlockedForPulse(mMapCollision.GetWorld(), eyeM, targetM))
            mDetectionTargets.push_back({id, object, distanceSquared});
    };

    if (UsesNetworkInput())
    {
        for (const auto& entry : mNetworkManager->GetObjects())
            consider(entry.first);
    }
    else
    {
        consider(LOCAL_PULSE_TARGET_ID);
    }

    std::sort(mDetectionTargets.begin(), mDetectionTargets.end(), [](const auto& a, const auto& b) {
        if (a.distanceSquared == b.distanceSquared)
            return a.objectId < b.objectId;
        return a.distanceSquared < b.distanceSquared;
    });
    if (mDetectionTargets.size() > Pulse::MAX_TARGETS)
        mDetectionTargets.resize(Pulse::MAX_TARGETS);
}

void GameScene::UpdateDetectionPulse(bool canActivate)
{
    const bool requested = mInputManager != nullptr && IsChipEquipped(ItemId::DetectionChip) &&
                           mInputManager->WasKeyPressed(InputKey::UseScanChip);
    const auto now = PulseClock::now();
    const bool disconnected = UsesNetworkInput() && (mNetworkManager == nullptr || !mNetworkManager->IsConnected());
    if (disconnected)
        mDetectionVisibleUntil = {};
    if (now >= mDetectionVisibleUntil)
        mDetectionTargets.clear();

    if (disconnected || !canActivate || !requested || now < mDetectionNextUse ||
        mGameplayCamera == nullptr || mLocalPlayer == nullptr || !mLocalPlayer->IsActive())
        return;

    // 기존에 동기화된 오브젝트만 대상으로 하는 클라이언트 발동 테스트.
    ScanDetectionPulse();
    mDetectionNextUse = now + Pulse::COOLDOWN;
    mDetectionVisibleUntil = now + Pulse::VISIBLE_DURATION;
}

float GameScene::GetDetectionPulseOpacity() const noexcept
{
    const float remaining = std::chrono::duration<float>(mDetectionVisibleUntil - PulseClock::now()).count();
    return std::clamp(remaining / PULSE_FADE_SECONDS, 0.0F, 1.0F);
}

void GameScene::CollectDetectionPulseTargets(std::vector<const GameObject*>& targets) const
{
    for (const auto& target : mDetectionTargets)
    {
        if (FindDetectionTarget(target.objectId) == target.object && target.object->IsActive())
            targets.push_back(target.object);
    }
}

void GameScene::Update(float deltaTimeSec)
{
    Update(deltaTimeSec, static_cast<double>(deltaTimeSec));
}

void GameScene::Update(float deltaTimeSec, double physicsElapsedTimeSec)
{
    if (mLocalPlayer != nullptr)
    {
        mLocalPlayer->DecayRenderCorrection(physicsElapsedTimeSec);
    }
    if (mInputManager != nullptr && mInputManager->WasKeyPressed(InputKey::ToggleColliderDebug))
    {
        mColliderDebugDraw.ToggleVisible();
    }
    mInteraction.UpdateQuickSlotSelection();

    const bool barrierEquipped = IsChipEquipped(ItemId::Chip);
    const InputState input = mInputManager != nullptr ? mInputManager->GetState() : InputState{};
    const bool barrierRequested = barrierEquipped && mInputManager != nullptr &&
                                  mInputManager->IsKeyDown(InputKey::UseBarrierChip) && mLocalPlayer != nullptr &&
                                  mLocalPlayer->IsActive();

    // 컨트롤러가 이번 프레임 이동 입력을 만들기 전에 서버 변이 속도 배율을 반영함.
    SyncLocalPlayerMoveSpeed();
    // 입력/카메라는 렌더 프레임마다 갱신하고 캐릭터 물리는 누적 시간에 따라 60Hz로 처리.
    Scene::Update(deltaTimeSec);
    UpdateGameplayCamera(deltaTimeSec);
    for (DamageNumber& damageNumber : mDamageNumbers)
    {
        damageNumber.Update(deltaTimeSec);
    }
    const int physicsSteps = mPhysicsClock.Advance(physicsElapsedTimeSec);
    if (mLocalPlayer != nullptr && mLocalPlayer->IsActive())
    {
        for (int step = 0; step < physicsSteps; ++step)
        {
            mLocalPlayer->StepMovement(SharedPhysics::FIXED_STEP_DELTA_SEC, MapSettings::LOCAL_PLAYER_COLLIDER_ID,
                                       mMapCollision.GetWorld());
        }
    }
    // 디버그 표시와 집 접촉 로그는 이동 계산 이후의 상태를 기준으로 함.
    mColliderDebugDraw.Sync(*this, mMapCollision.GetWorld(), GetLocalPlayerPositionM());

    LogLocalPlayerHouseContact();

    mBarrierField.Update(deltaTimeSec, barrierRequested);
    mBarrierTestResultRemainingSec = std::max(0.0F, mBarrierTestResultRemainingSec - deltaTimeSec);
    // 조준하지 않은 로컬 좌클릭만 시험탄에 사용합니다. 일반 사격과 F 사용은 칩 상태와 독립적입니다.
    const bool fireBarrierTestShot = !UsesNetworkInput() && barrierEquipped && input.mShootPressed &&
                                     !input.mAimDown && mLocalPlayer != nullptr && mLocalPlayer->IsActive();
    if (fireBarrierTestShot)
    {
        FireLocalBarrierTestShot();
    }

    mInteraction.HandleActions(mLocalPlayer, GetGameplayCamera(), !fireBarrierTestShot);
    RefreshLocalPlayerMutationAppearance();
    mNetworkObjects.Update();
    if (const auto* camera = GetGameplayCamera()) mEnvironment.UpdateLod(camera->GetEyeM());
}

const SharedPhysics::CollisionWorld* GameScene::GetCollisionWorld() const noexcept
{
    return &mMapCollision.GetWorld();
}

void GameScene::CollectWorldHealthBars(std::vector<WorldHealthBarView>& outHealthBars) const
{
    for (const auto& [npcId, npc] : mNetworkObjects.GetNpcs())
    {
        if (npc != nullptr && npc->IsActive())
        {
            outHealthBars.push_back({npc->GetTransform().GetPositionM(), &npc->GetHealthBar()});
        }
    }
}

std::span<const DamageNumber> GameScene::GetDamageNumbers() const noexcept
{
    return mDamageNumbers;
}

void GameScene::UpdateGameplayCamera(float deltaTimeSec) noexcept
{
    if (mInputManager == nullptr || mGameplayCamera == nullptr || mLocalPlayer == nullptr || !mLocalPlayer->IsActive())
    {
        return;
    }

    // 마우스로 궤도 회전, 우클릭으로 조준 전환 후 플레이어 머리 위 기준점을 따라감.
    const InputState inputState = mInputManager->GetState();
    mGameplayCamera->RotateYawRad(-inputState.mMouseDeltaPx.x * CameraSettings::MOUSE_ORBIT_SENSITIVITY_RAD_PER_PX);
    mGameplayCamera->RotatePitchRad(-inputState.mMouseDeltaPx.y * CameraSettings::MOUSE_ORBIT_SENSITIVITY_RAD_PER_PX);
    mGameplayCamera->SetAiming(inputState.mAimDown);
    mGameplayCamera->Update(deltaTimeSec);
    mGameplayCamera->UpdateEye(
        VectorMath::Add(mLocalPlayer->GetTransform().GetPositionM(), TestSceneSettings::PLAYER_CAMERA_TARGET_OFFSET_M));
}

void GameScene::RefreshGameplayCamera() noexcept
{
    if (mGameplayCamera != nullptr && mLocalPlayer != nullptr)
    {
        // 렌더 직전에 보간된 표시 위치 기준으로 카메라를 다시 맞춤.
        mGameplayCamera->UpdateEye(VectorMath::Add(GetLocalPlayerRenderPositionM(),
                                                  TestSceneSettings::PLAYER_CAMERA_TARGET_OFFSET_M));
    }
}

DirectX::XMFLOAT3 GameScene::GetLocalPlayerRenderPositionM() const noexcept
{
    if (mLocalPlayer == nullptr)
    {
        return TestSceneSettings::PLAYER_START_POSITION_M;
    }
    return mLocalPlayer->GetRenderPositionM(mPhysicsClock.GetInterpolationAlpha());
}

DirectX::XMFLOAT4X4 GameScene::GetRenderWorldMatrix(const GameObject& object) const noexcept
{
    if (&object != mLocalPlayer)
    {
        return Scene::GetRenderWorldMatrix(object);
    }
    Transform renderTransform = object.GetTransform();
    renderTransform.SetPositionM(GetLocalPlayerRenderPositionM());
    return renderTransform.GetWorldMatrix4x4();
}

const Camera* GameScene::GetGameplayCamera() const noexcept
{
    return mLocalPlayer != nullptr ? mGameplayCamera.get() : nullptr;
}

DirectX::XMFLOAT3 GameScene::GetCameraTargetPositionM() const noexcept
{
    if (mLocalPlayer == nullptr)
    {
        return TestSceneSettings::CAMERA_LOOK_AT_POSITION_M;
    }

    return VectorMath::Add(GetLocalPlayerRenderPositionM(), TestSceneSettings::PLAYER_CAMERA_TARGET_OFFSET_M);
}

DirectX::XMFLOAT3 GameScene::GetLocalPlayerPositionM() const noexcept
{
    if (mLocalPlayer == nullptr)
    {
        return TestSceneSettings::PLAYER_START_POSITION_M;
    }

    return mLocalPlayer->GetTransform().GetPositionM();
}

float GameScene::GetLocalPlayerYaw() const noexcept
{
    if (mLocalPlayer == nullptr)
    {
        return 0.0F;
    }

    return mLocalPlayer->GetYawRad();
}

ChipSlots GameScene::GetEquippedChips() const noexcept
{
    if (!UsesNetworkInput())
    {
        return mLocalChips;
    }
    return mNetworkManager != nullptr && mNetworkManager->IsConnected() ? mNetworkManager->GetChips() : ChipSlots{};
}

bool GameScene::IsChipEquipped(ItemId itemId) const noexcept
{
    const auto chips = GetEquippedChips();
    return itemId != ItemId::None && std::find(chips.begin(), chips.end(), itemId) != chips.end();
}

void GameScene::RequestChipEquip(const ChipEquipRequest& request)
{
    if (mPendingChipEquip)
    {
        return;
    }
    if (std::find(LOCAL_CHIPS.begin(), LOCAL_CHIPS.end(), request.itemId) == LOCAL_CHIPS.end())
    {
        return;
    }
    const auto chips = GetEquippedChips();
    if (request.slotIndex >= chips.size() || chips[request.slotIndex] != ItemId::None)
    {
        mChipEquipMessage = L"빈 칩 슬롯을 확인해 주세요";
        return;
    }

    if (!UsesNetworkInput())
    {
        if (IsChipEquipped(request.itemId))
        {
            mChipEquipMessage = L"이미 장착한 칩입니다";
            return;
        }
        mLocalChips[request.slotIndex] = request.itemId;
        mChipEquipMessage = ChipEquippedMessage(request.itemId);
        return;
    }

    if (mNetworkManager == nullptr || !mNetworkManager->IsConnected())
    {
        mChipEquipMessage = L"서버에 연결되어 있지 않습니다";
        return;
    }
    mPendingChipEquip = PendingChipEquip{request, PulseClock::now() + CHIP_EQUIP_TIMEOUT};
    mChipEquipMessage = L"서버 장착 확인 중";
    mNetworkManager->SendSetEquipped(EquipTarget::Chip, request.slotIndex, request.itemId);
}

void GameScene::UpdateChipEquip()
{
    if (!UsesNetworkInput() || mNetworkManager == nullptr)
    {
        return;
    }

    S2C_SetEquippedResult result{};
    while (mNetworkManager->GetSetEquippedResult(result))
    {
        if (mPendingChipEquip && result.target == EquipTarget::Chip &&
            result.slotIndex == mPendingChipEquip->request.slotIndex && result.itemId == mPendingChipEquip->request.itemId &&
            result.status != Kimgane::Shared::Items::EquipStatus::Success)
        {
            mChipEquipMessage = ChipEquipFailureMessage(result.status);
            mPendingChipEquip.reset();
        }
    }
    if (!mPendingChipEquip)
    {
        return;
    }

    const auto pending = *mPendingChipEquip;
    if (!mNetworkManager->IsConnected())
    {
        mChipEquipMessage = L"서버 연결이 끊겼습니다";
    }
    else if (mNetworkManager->GetChips()[pending.request.slotIndex] == pending.request.itemId)
    {
        // S2C_INVENTORY_STATE의 확정 슬롯에서만 능력을 사용할 수 있습니다.
        mChipEquipMessage = ChipEquippedMessage(pending.request.itemId);
    }
    else if (PulseClock::now() >= pending.deadline)
    {
        mChipEquipMessage = L"장착 응답이 지연됩니다. 다시 시도해 주세요";
    }
    else
    {
        return;
    }
    mPendingChipEquip.reset();
}

DirectX::XMFLOAT3 GameScene::GetBarrierForward() const noexcept
{
    const auto& cameraForward = mGameplayCamera->GetForward();
    return VectorMath::NormalizeOrFallback({cameraForward.x, 0.0F, cameraForward.z},
                                           {std::sin(GetLocalPlayerYaw()), 0.0F, std::cos(GetLocalPlayerYaw())});
}

BarrierFieldView GameScene::GetBarrierFieldView() const noexcept
{
    if (mGameplayCamera == nullptr || mLocalPlayer == nullptr || !mLocalPlayer->IsActive() ||
        (UsesNetworkInput() && (mNetworkManager == nullptr || !mNetworkManager->IsConnected())))
    {
        return {};
    }

    const auto forward = GetBarrierForward();
    auto centerM = VectorMath::Add(GetLocalPlayerRenderPositionM(),
                                   VectorMath::Scale(forward, BARRIER_FORWARD_OFFSET_M));
    centerM.y += BARRIER_HEIGHT_M;
    return mBarrierField.BuildView(centerM, std::atan2(forward.x, forward.z));
}

void GameScene::FireLocalBarrierTestShot()
{
    const auto forward = GetBarrierForward();
    auto targetM = GetLocalPlayerRenderPositionM();
    targetM.y += BARRIER_HEIGHT_M;
    Raycast::Ray ray{ToSharedVec3(VectorMath::Add(targetM, VectorMath::Scale(forward, TEST_SHOT_RANGE_M))),
                     ToSharedVec3(VectorMath::Scale(forward, -1.0F)), TEST_SHOT_RANGE_M};

    // 지형·벽이 먼저 맞으면 그 이후의 방벽은 시험탄을 막지 못합니다.
    Raycast::RaycastHit worldHit{};
    const bool worldOccluded = Raycast::RaycastClosest(ray, mMapCollision.GetWorld().GetBodies(),
                                                       MapSettings::LOCAL_PLAYER_COLLIDER_ID, worldHit);
    if (worldOccluded)
    {
        ray.maxDistanceM = worldHit.distanceM;
    }

    if (mBarrierField.TryBlock(ray, GetBarrierFieldView()))
    {
        mBarrierTestResult = L"방벽이 시험탄을 차단했습니다";
    }
    else
    {
        mBarrierTestResult = worldOccluded ? L"지형이 시험탄을 차단했습니다" : L"시험탄이 플레이어에게 도달했습니다";
    }
    mBarrierTestResultRemainingSec = TEST_SHOT_RESULT_SECONDS;
}

PlayerHudState GameScene::BuildPlayerHudState() const
{
    PlayerHudState state;

    // TODO: 서버가 플레이어 HP를 보내주면 그 값으로 교체 (현재 패킷에 없음)
    state.maxHp = PlayerHudSettings::PLACEHOLDER_MAX_HP;
    state.currentHp = PlayerHudSettings::PLACEHOLDER_CURRENT_HP;
    if (mNetworkManager != nullptr)
    {
        if (const auto* myState = mNetworkManager->FindObject(mNetworkManager->GetMyPlayerId()))
        {
            state.mutationRatio = myState->mMutation / PlayerHudSettings::MUTATION_MAX_VALUE;
        }
    }
    state.selectedQuickSlotIndex = mInteraction.GetSelectedQuickSlotIndex();

    // F키의 실제 처리 순서와 같이 선택한 소모 아이템을 발판과 상자보다 먼저 안내합니다.
    if (mInteraction.GetSelectedItemId() == ItemId::PuriSyringe)
    {
        state.interactionPrompt = PlayerHudSettings::INTERACTION_PROMPT_SYRINGE_TEXT;
    }
    else if (mInteraction.IsInPurifierRange(mLocalPlayer))
    {
        if (!mInteraction.IsPurificationRequested())
        {
            state.interactionPrompt = PlayerHudSettings::INTERACTION_PROMPT_PURIFY_TEXT;
        }
    }
    else if (mInteraction.FindNearbyItemBoxId(mLocalPlayer) >= 0)
    {
        state.interactionPrompt = PlayerHudSettings::INTERACTION_PROMPT_OPEN_ITEM_BOX_TEXT;
    }

    if (mLocalPlayer != nullptr)
    {
        state.moveSpeedMps = mLocalPlayer->GetMoveSpeedMps();
    }

    if (state.interactionPrompt == nullptr)
    {
        const bool hasBarrier = IsChipEquipped(ItemId::Chip);
        const bool hasScan = IsChipEquipped(ItemId::DetectionChip);
        const bool scanCoolingDown = PulseClock::now() < mDetectionNextUse;
        if (hasBarrier)
        {
            state.interactionPromptWidthPx = PlayerHudSettings::BARRIER_PROMPT_WIDTH_PX;
            if (!UsesNetworkInput() && mBarrierTestResultRemainingSec > 0.0F)
            {
                state.interactionPrompt = mBarrierTestResult;
            }
            else if (hasScan)
            {
                state.interactionPrompt = scanCoolingDown ? L"[E 유지] 방벽   스캔 재충전 중" : L"[E 유지] 방벽   [Q] 스캔";
            }
            else
            {
                state.interactionPrompt = UsesNetworkInput() ? L"[E 유지] 방벽" : L"[E 유지] 방벽   [좌클릭] 시험탄";
            }
        }
        else if (hasScan)
        {
            state.interactionPrompt = scanCoolingDown ? L"스캔 재충전 중" : L"[Q] 스캔";
        }
        else if (!UsesNetworkInput())
        {
            state.interactionPrompt = L"[I] 칩 장착";
        }
    }

    // 로컬 모드의 두 칩은 HUD와 인벤토리에 함께 표시합니다.
    if (!UsesNetworkInput())
    {
        for (std::size_t slot = 0; slot < LOCAL_CHIPS.size(); ++slot)
        {
            const auto itemId = LOCAL_CHIPS[slot];
            state.quickSlots[slot] = {itemId, PlayerHudSettings::GetItemIconPath(itemId), 1, IsChipEquipped(itemId)};
        }
    }
    // 온라인 퀵슬롯은 서버 인벤토리 획득 순서를 유지합니다.
    else if (mNetworkManager != nullptr)
    {
        size_t slotIndex = 0;
        for (const Kimgane::Shared::Items::ItemId itemId : mNetworkManager->GetItemAcquireOrder())
        {
            if (slotIndex >= state.quickSlots.size())
            {
                break; // 6번째 이후 아이템은 퀵슬롯에 안 보임 (인벤토리 창이 생기면 거기서 표시)
            }

            // 다 쓴 아이템은 NetworkManager가 획득 순서에서 이미 빼므로 뒤 아이템이 자동으로 앞당겨짐
            QuickSlotState& slot = state.quickSlots[slotIndex++];
            slot.itemId = itemId;
            slot.iconPath = PlayerHudSettings::GetItemIconPath(itemId);
            slot.quantity = mNetworkManager->GetItemQuantity(itemId);
            slot.chipEquipped = IsChipEquipped(itemId);
        }
    }

    return state;
}

InventoryUiState GameScene::BuildInventoryUiState() const
{
    InventoryUiState state;
    state.chips = GetEquippedChips();
    state.chipEquipPending = mPendingChipEquip.has_value();
    state.chipEquipMessage = mChipEquipMessage;
    if (!UsesNetworkInput())
    {
        for (const auto itemId : LOCAL_CHIPS)
        {
            state.items.push_back({itemId, PlayerHudSettings::GetItemIconPath(itemId), 1});
        }
        return state;
    }
    if (mNetworkManager == nullptr)
    {
        return state;
    }

    // 퀵슬롯과 같은 순서(처음 얻은 순서). 다 쓴 아이템은 NetworkManager가 목록에서 빼므로 칸이 앞당겨짐.
    for (const Kimgane::Shared::Items::ItemId itemId : mNetworkManager->GetItemAcquireOrder())
    {
        state.items.push_back(
            {itemId, PlayerHudSettings::GetItemIconPath(itemId), mNetworkManager->GetItemQuantity(itemId)});
    }
    return state;
}

std::vector<SharedPhysics::ContactInfo> GameScene::CheckLocalPlayerHouseCollision()
{
    if (mLocalPlayer == nullptr)
    {
        return {};
    }
    auto contacts = mMapCollision.GetWorld().QueryCharacterContacts(
        SharedPhysics::MakePlayerCollisionBody(MapSettings::LOCAL_PLAYER_COLLIDER_ID,
                                               mLocalPlayer->GetMovementState().positionM));
    std::erase_if(contacts, [this](const SharedPhysics::ContactInfo& contact) {
        return !mMapCollision.IsHouseCollider(contact.objectA);
    });
    return contacts;
}
void GameScene::SyncLocalPlayerMoveSpeed()
{
    if (mNetworkManager == nullptr || mLocalPlayer == nullptr)
    {
        return;
    }

    const auto* myState = mNetworkManager->FindObject(mNetworkManager->GetMyPlayerId());
    if (myState == nullptr)
    {
        return;
    }

    // 서버와 동일하게 기본 속도에 변이 배율(1.0~3.0)을 곱해 이동.
    mLocalPlayer->SetMoveSpeedMps(PlayerControllerSettings::DEFAULT_MOVE_SPEED_MPS * myState->mMoveSpeed);
}

void GameScene::RefreshLocalPlayerMutationAppearance()
{
    if (mNetworkManager == nullptr || mLocalPlayer == nullptr)
    {
        return;
    }

    if (const auto* myState = mNetworkManager->FindObject(mNetworkManager->GetMyPlayerId()))
    {
        mLocalPlayer->ApplyMutationAppearance(myState->mMutation);
    }
}

void GameScene::LogLocalPlayerHouseContact()
{
    const auto houseContacts = CheckLocalPlayerHouseCollision();
    const bool isCollidingNow = !houseContacts.empty();
    if (isCollidingNow && !mIsLocalPlayerCollidingWithHouse)
    {
        const DirectX::XMFLOAT3 playerPositionM = mLocalPlayer->GetTransform().GetPositionM();
        std::cout << "[Collision] 집과 플레이어 접촉, 플레이어 위치(" << playerPositionM.x << ", " << playerPositionM.y << ", "
                  << playerPositionM.z << "), 박스 " << houseContacts.size() << "개\n";
    }
    mIsLocalPlayerCollidingWithHouse = isCollidingNow;
}

void GameScene::UpdateNetworkPlayerPosition(int playerId, const DirectX::XMFLOAT3& positionM, float yaw)
{
    if (mNetworkManager != nullptr && playerId == mNetworkManager->GetMyPlayerId())
    {
        if (mLocalPlayer != nullptr)
        {
            mLocalPlayer->CorrectToServer(positionM, yaw, mPhysicsClock.GetInterpolationAlpha());
        }
        return;
    }

    mNetworkObjects.ApplyServerTransform(playerId, positionM, yaw);
}

void GameScene::RemoveNetworkPlayer(int playerId)
{
    mNetworkObjects.Remove(playerId);
}

void GameScene::ShowDamageNumber(int targetId, int damage, const DirectX::XMFLOAT3& targetPositionM)
{
    if (damage <= 0 || !mNetworkObjects.IsNpc(targetId))
    {
        return;
    }

    // 서버 위치보다 화면에 보이는 보간 위치를 우선. 제거 전에 호출하므로 처치 피격도 동일.
    DirectX::XMFLOAT3 displayPositionM = targetPositionM;
    if (const Npc* target = mNetworkObjects.FindNpc(targetId); target != nullptr && target->IsActive())
    {
        displayPositionM = target->GetTransform().GetPositionM();
    }

    // 끝난 숫자를 재사용하고, 없으면 한도까지 새로 만들고, 한도에 닿았으면 가장 오래된 숫자를 재사용함.
    DamageNumber* damageNumber = nullptr;
    for (DamageNumber& candidate : mDamageNumbers)
    {
        if (!candidate.IsActive())
        {
            damageNumber = &candidate;
            break;
        }
    }
    if (damageNumber == nullptr && mDamageNumbers.size() < RenderSettings::MAX_DAMAGE_NUMBER_COUNT)
    {
        damageNumber = &mDamageNumbers.emplace_back(
            TestSceneSettings::NPC_HEALTH_BAR_HEIGHT_OFFSET_M + RenderSettings::DAMAGE_NUMBER_HEIGHT_GAP_M,
            TestSceneSettings::NPC_HEALTH_BAR_VISIBILITY_HEIGHT_OFFSET_M);
    }
    if (damageNumber == nullptr)
    {
        damageNumber = &*std::max_element(mDamageNumbers.begin(), mDamageNumbers.end(),
                                          [](const DamageNumber& lhs, const DamageNumber& rhs)
                                          {
                                              return lhs.GetElapsedTimeSec() < rhs.GetElapsedTimeSec();
                                          });
    }

    const float laneCenter = static_cast<float>(RenderSettings::DAMAGE_NUMBER_LANE_COUNT - 1) * 0.5F;
    const float horizontalOffsetPx = (static_cast<float>(mNextDamageNumberLane) - laneCenter) *
                                     RenderSettings::DAMAGE_NUMBER_HORIZONTAL_SPACING_PX;
    mNextDamageNumberLane = (mNextDamageNumberLane + 1) % RenderSettings::DAMAGE_NUMBER_LANE_COUNT;
    damageNumber->Show(damage, displayPositionM, horizontalOffsetPx);
}

void GameScene::CreatePurifier(std::shared_ptr<Mesh> mesh, D3D12_GPU_DESCRIPTOR_HANDLE textureGpuHandle)
{
    const DirectX::XMFLOAT3& positionM = TestSceneSettings::PURIFIER_POSITION_M;

    GameObject& purifier = CreateObject("Purifier NR01");
    purifier.GetTransform().SetPositionM(positionM);
    purifier.SetMesh(std::move(mesh));
    Material& material = purifier.GetMaterial();
    material.SetBaseColorLinear(TestSceneSettings::PURIFIER_BASE_COLOR_LINEAR);
    material.SetSurface(0.2F, 0.5F);
    material.SetTextureGpuHandle(textureGpuHandle);

    // 이동 충돌·레이캐스트·디버그 표시(발판·설비 박스·경사로)는 mMapCollision.Load()가 Shared 값으로 등록함.
    // 서버도 같은 Load()를 쓰므로 로컬/온라인 모두 같은 충돌이 됨.
}

bool LocalGameScene::UsesNetworkInput() const noexcept
{
    return false;
}

bool OnlineGameScene::UsesNetworkInput() const noexcept
{
    return true;
}
} // namespace Kimgane::Client
