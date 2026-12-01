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
namespace Raycast = SharedPhysics::RaycastQueries;
using Kimgane::Shared::Items::ItemId;
constexpr int PLAYER_TEST_DAMAGE = 20;
constexpr int ENEMY_TEST_MAX_HP = 100;
constexpr int ENEMY_TEST_BODY_DAMAGE = 10;
constexpr int ENEMY_TEST_HEADSHOT_DAMAGE = 20;
constexpr int LOCAL_PULSE_TARGET_ID = -2;
constexpr SharedPhysics::ObjectId LOCAL_PULSE_WALL_ID = -4;

constexpr float BARRIER_DIRECTION_SEND_INTERVAL_SEC = 0.05F;
constexpr float BARRIER_DIRECTION_SEND_THRESHOLD_RAD = CameraSettings::DegreesToRadians(1.0F);
// 정면의 스캔 시험 벽은 3m에 둡니다. 방벽 시험탄은 그 벽 앞에서 시작합니다.
constexpr float TEST_SHOT_RANGE_M = 2.4F;
constexpr float TEST_SHOT_RESULT_SECONDS = 1.4F;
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
    mDetectionPulse.Reset();
    mDetectionTestTarget = nullptr;
    mEnemyHitTestTarget = nullptr;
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
    networkObjectAssets.barrierFieldMesh = barrierFieldMesh;
    networkObjectAssets.barrierFieldTexture = barrierFieldTexture;
    networkObjectAssets.itemBoxBodyMesh = std::move(itemBoxBodyMesh);
    networkObjectAssets.itemBoxLidMesh = std::move(itemBoxLidMesh);
    networkObjectAssets.itemBoxTextureGpuHandle = itemBoxTextureGpuHandle;
    networkObjectAssets.itemBoxCollisionBoxes =
        Kimgane::Shared::Geometry::CollisionBoxLoader::Load(Kimgane::Shared::Items::ItemBoxAssetSettings::COLLISION_PATH);
    if (!UsesNetworkInput())
    {
        BuildDetectionPulseTest(cubeMesh, networkObjectAssets);
        BuildEnemyHitTest(playerAppearance);
    }
    mNetworkObjects.Reset(*this, networkManager, mMapCollision.GetWorld(), std::move(networkObjectAssets));
    mInteraction.Reset(inputManager, networkManager, mMapCollision, mNetworkObjects);
    mBarrierField.Reset(std::move(barrierFieldMesh), barrierFieldTexture);
    mLastSentBarrierActive = false;
    mLastSentBarrierYawRad = 0.0F;
    mBarrierDirectionSendCooldownSec = 0.0F;
    mBarrierTestResult = nullptr;
    mBarrierTestResultRemainingSec = 0.0F;
    mLocalChips.fill(ItemId::None);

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
    mPlayerHitFeedback.Reset(localPlayer.GetHpRatio());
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

void GameScene::UpdateDetectionPulse(bool canActivate)
{
    const bool requested = mInputManager != nullptr && IsChipEquipped(ItemId::DetectionChip) &&
                           mInputManager->WasKeyPressed(InputKey::UseScanChip);
    const bool usesNetwork = UsesNetworkInput();
    const bool disconnected = usesNetwork && (mNetworkManager == nullptr || !mNetworkManager->IsConnected());
    mDetectionPulse.Update(disconnected);

    if (disconnected || !canActivate || !requested || mDetectionPulse.IsCoolingDown() ||
        mGameplayCamera == nullptr || mLocalPlayer == nullptr || !mLocalPlayer->IsActive())
    {
        return;
    }

    std::vector<DetectionPulse::Target> candidates;
    if (usesNetwork)
    {
        for (const auto& entry : mNetworkManager->GetObjects())
        {
            if (const auto* object = FindDetectionTarget(entry.first))
            {
                candidates.push_back({entry.first, object});
            }
        }
    }
    else
    {
        candidates.push_back({LOCAL_PULSE_TARGET_ID, mDetectionTestTarget});
    }

    mDetectionPulse.Activate(GetLocalPlayerPositionM(), *mGameplayCamera, candidates);
}

float GameScene::GetDetectionPulseOpacity() const noexcept
{
    return mDetectionPulse.GetOpacity();
}

void GameScene::CollectDetectionPulseTargets(std::vector<const GameObject*>& targets) const
{
    for (const auto& target : mDetectionPulse.GetTargets())
    {
        if (FindDetectionTarget(target.objectId) == target.object && target.object->IsActive())
        {
            targets.push_back(target.object);
        }
    }
}

void GameScene::Update(float deltaTimeSec)
{
    Update(deltaTimeSec, static_cast<double>(deltaTimeSec));
}

void GameScene::Update(float deltaTimeSec, double physicsElapsedTimeSec)
{
    mPlayerHitFeedback.Update(deltaTimeSec);
    if (mInputManager != nullptr && mInputManager->WasKeyPressed(InputKey::DebugDamagePlayer))
    {
        ApplyLocalPlayerDamage(PLAYER_TEST_DAMAGE);
    }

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
    const bool barrierRequested = IsBarrierRequested(barrierEquipped);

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
    UpdateEnemyHitTest();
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
    mNetworkObjects.CollectRemoteHealthBarViews(outHealthBars);
    if (mEnemyHitTestTarget != nullptr)
    {
        outHealthBars.push_back({mEnemyHitTestTarget->GetTransform().GetPositionM(),
                                 &mEnemyHitTestTarget->GetHealthBar()});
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

Chip::Slots GameScene::GetEquippedChips() const noexcept
{
    if (!UsesNetworkInput())
    {
        return mLocalChips;
    }
    return mNetworkManager != nullptr && mNetworkManager->IsConnected() ? mNetworkManager->GetChips() : Chip::Slots{};
}

bool GameScene::IsChipEquipped(ItemId itemId) const noexcept
{
    return Chip::IsEquipped(GetEquippedChips(), itemId);
}

void GameScene::ApplyLocalChipEquip(const InventoryEquipRequest& request) noexcept
{
    if (!UsesNetworkInput() && request.isChip)
    {
        Chip::SetLocalTestSlot(mLocalChips, request.slotIndex, request.itemId);
    }
}

bool GameScene::IsBarrierRequested(bool equipped) const noexcept
{
    return equipped && mInputManager != nullptr && mLocalPlayer != nullptr && mLocalPlayer->IsActive() &&
           mGameplayCamera != nullptr && mInputManager->IsKeyDown(InputKey::UseBarrierChip);
}

DirectX::XMFLOAT3 GameScene::GetBarrierForward() const noexcept
{
    const auto& cameraForward = mGameplayCamera->GetForward();
    return VectorMath::NormalizeOrFallback({cameraForward.x, 0.0F, cameraForward.z},
                                           {std::sin(GetLocalPlayerYaw()), 0.0F, std::cos(GetLocalPlayerYaw())});
}

float GameScene::GetBarrierYawRad() const noexcept
{
    const auto forward = GetBarrierForward();
    return std::atan2(forward.x, forward.z);
}

void GameScene::UpdateNetworkBarriers(float deltaTimeSec, bool canActivate)
{
    if (!UsesNetworkInput() || mNetworkManager == nullptr || !mNetworkManager->IsConnected())
    {
        mLastSentBarrierActive = false;
        mBarrierDirectionSendCooldownSec = 0.0F;
        return;
    }

    mNetworkObjects.UpdateRemoteBarriers(deltaTimeSec);
    const bool active = canActivate && IsBarrierRequested(IsChipEquipped(ItemId::Chip));
    const float yawRad = active ? GetBarrierYawRad() : mLastSentBarrierYawRad;
    mBarrierDirectionSendCooldownSec = std::max(0.0F, mBarrierDirectionSendCooldownSec - deltaTimeSec);
    const float yawDeltaRad = std::remainder(yawRad - mLastSentBarrierYawRad, 2.0F * CameraSettings::PI);
    const bool directionChanged = active && mBarrierDirectionSendCooldownSec <= 0.0F &&
                                  std::abs(yawDeltaRad) >= BARRIER_DIRECTION_SEND_THRESHOLD_RAD;

    // 전개와 해제는 즉시 보내고, 전개 중 회전만 간격을 두고 보냅니다.
    if ((active != mLastSentBarrierActive || directionChanged) && mNetworkManager->SendSetBarrierState(active, yawRad))
    {
        mLastSentBarrierActive = active;
        mLastSentBarrierYawRad = yawRad;
        mBarrierDirectionSendCooldownSec = BARRIER_DIRECTION_SEND_INTERVAL_SEC;
    }
}

void GameScene::CollectBarrierFieldViews(std::vector<BarrierFieldView>& views) const
{
    const auto localView = GetBarrierFieldView();
    if (localView.mesh != nullptr)
    {
        views.push_back(localView);
    }
    if (UsesNetworkInput() && mNetworkManager != nullptr && mNetworkManager->IsConnected())
    {
        mNetworkObjects.CollectRemoteBarrierViews(views);
    }

    if (mGameplayCamera != nullptr && views.size() > 1)
    {
        const auto& eyeM = mGameplayCamera->GetEyeM();
        const auto distanceSquared = [&eyeM](const BarrierFieldView& view)
        {
            const auto offset = VectorMath::Subtract({view.world._41, view.world._42, view.world._43}, eyeM);
            return VectorMath::Dot(offset, offset);
        };
        // 반투명 방벽이 겹칠 때 먼 방벽부터 합성합니다.
        std::sort(views.begin(), views.end(), [&](const auto& a, const auto& b)
        {
            return distanceSquared(a) > distanceSquared(b);
        });
    }
}

BarrierFieldView GameScene::GetBarrierFieldView() const noexcept
{
    if (mGameplayCamera == nullptr || mLocalPlayer == nullptr || !mLocalPlayer->IsActive() ||
        (UsesNetworkInput() && (mNetworkManager == nullptr || !mNetworkManager->IsConnected())))
    {
        return {};
    }

    return mBarrierField.BuildPlayerView(GetLocalPlayerRenderPositionM(), GetBarrierYawRad());
}

void GameScene::FireLocalBarrierTestShot()
{
    const auto forward = GetBarrierForward();
    auto targetM = GetLocalPlayerRenderPositionM();
    targetM.y += BarrierField::PLAYER_CENTER_HEIGHT_M;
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

void GameScene::ApplyLocalPlayerDamage(int damage) noexcept
{
    if (mLocalPlayer != nullptr && mLocalPlayer->IsActive() && mLocalPlayer->ApplyDamage(damage))
    {
        mPlayerHitFeedback.OnDamage(mLocalPlayer->GetHpRatio());
    }
}

PlayerHudState GameScene::BuildPlayerHudState() const
{
    PlayerHudState state;

    state.hitFeedback = mPlayerHitFeedback.GetView();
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
        state.currentHp = mLocalPlayer->GetCurrentHp();
        state.maxHp = mLocalPlayer->GetMaxHp();
        state.moveSpeedMps = mLocalPlayer->GetMoveSpeedMps();
    }

    if (state.interactionPrompt == nullptr)
    {
        const bool hasBarrier = IsChipEquipped(ItemId::Chip);
        const bool hasScan = IsChipEquipped(ItemId::DetectionChip);
        const bool scanCoolingDown = mDetectionPulse.IsCoolingDown();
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
        const auto localChips = Chip::GetLocalTestItems();
        for (std::size_t slot = 0; slot < localChips.size(); ++slot)
        {
            const auto itemId = localChips[slot];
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
    state.equipState.chips = GetEquippedChips();
    if (!UsesNetworkInput())
    {
        for (const auto itemId : Chip::GetLocalTestItems())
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
    state.equipState.equipment = mNetworkManager->GetEquipment();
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

void GameScene::BuildEnemyHitTest(const PlayerAppearance& appearance)
{
    // 로컬 테스트 벽 오른쪽에 적 플레이어 피격 표시를 확인할 대상을 둡니다.
    auto position = MapSettings::PLAYER_SPAWN_POSITION_M;
    position.x += 2.5F;
    position.z += 4.5F;
    SharedPhysics::TerrainSample sample{};
    if (mMapCollision.GetTerrainSampler().SampleHeightAtWorld(position, sample))
    {
        position.y = sample.heightM;
    }

    auto& target = CreateObject<RemotePlayer>("Enemy Hit Test Player", appearance);
    target.GetTransform().SetPositionM(ToXMFloat3(position));
    target.SetYawRad(CameraSettings::PI);
    target.GetHealthBar().SetHp(ENEMY_TEST_MAX_HP, ENEMY_TEST_MAX_HP);
    mEnemyHitTestTarget = &target;
}

void GameScene::UpdateEnemyHitTest()
{
    if (mEnemyHitTestTarget == nullptr || mInputManager == nullptr)
    {
        return;
    }

    const bool headshot = mInputManager->WasKeyPressed(InputKey::DebugHeadshotEnemy);
    if (!headshot && !mInputManager->WasKeyPressed(InputKey::DebugDamageEnemy))
    {
        return;
    }

    auto& healthBar = mEnemyHitTestTarget->GetHealthBar();
    if (healthBar.GetCurrentHp() == 0)
    {
        healthBar.SetHp(ENEMY_TEST_MAX_HP, ENEMY_TEST_MAX_HP);
    }

    const int requestedDamage = headshot ? ENEMY_TEST_HEADSHOT_DAMAGE : ENEMY_TEST_BODY_DAMAGE;
    const int damage = std::min(healthBar.GetCurrentHp(), requestedDamage);
    healthBar.SetHp(healthBar.GetCurrentHp() - damage, ENEMY_TEST_MAX_HP);
    QueueDamageNumber(damage, mEnemyHitTestTarget->GetTransform().GetPositionM(),
                      headshot ? DamageNumberKind::Headshot : DamageNumberKind::Normal);
}

void GameScene::ShowDamageNumber(int targetId, int damage, const DirectX::XMFLOAT3& targetPositionM,
                                 DamageNumberKind kind)
{
    if (damage <= 0)
    {
        return;
    }

    // 네트워크 제거 전에 표시 중인 캐릭터 위치를 구합니다. 오브젝트가 없으면 수신 위치를 사용합니다.
    const auto* target = mNetworkObjects.FindCharacter(targetId);
    const auto& positionM = target != nullptr && target->IsActive() ? target->GetTransform().GetPositionM()
                                                                     : targetPositionM;
    QueueDamageNumber(damage, positionM, kind);
}

void GameScene::QueueDamageNumber(int damage, const DirectX::XMFLOAT3& positionM, DamageNumberKind kind)
{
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
            TestSceneSettings::CHARACTER_HEALTH_BAR_HEIGHT_OFFSET_M + RenderSettings::DAMAGE_NUMBER_HEIGHT_GAP_M,
            TestSceneSettings::CHARACTER_HEALTH_BAR_VISIBILITY_HEIGHT_OFFSET_M);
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
    damageNumber->Show(damage, positionM, horizontalOffsetPx, kind);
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
