// 공용 조명 파일. LitColor.hlsl(일반 오브젝트)과 LunarTerrain.hlsl(지형)이 같이 씀.
// 같은 햇빛 아래 있는 물체들이 같은 계산으로 밝아지도록, 빛 값 읽기와 최종 출력 처리를 여기 모아 둠.
#ifndef KIMGANE_LIGHTING_HLSLI
#define KIMGANE_LIGHTING_HLSLI

// C++ SceneShaderConstants와 같은 순서 (Rendering/SceneRenderConstants.h)
cbuffer SceneConstants : register(b0)
{
    float4x4 VIEW_PROJECTION;
    float4 LIGHT_DIRECTION_INTENSITY;      // xyz: 빛이 나아가는 방향, w: 세기
    float4 LIGHT_COLOR_AMBIENT;            // rgb: 빛 색(선형), a: 주변광 세기
    float4 CAMERA_POSITION_SPECULAR_POWER; // xyz: 카메라 위치(월드), w: 정반사 지수(지금은 안 씀, 거칠기로 계산)
};

// 표면에서 해를 향하는 방향 (LIGHT_DIRECTION의 반대)
float3 GetSunDirectionW()
{
    return normalize(-LIGHT_DIRECTION_INTENSITY.xyz);
}

// 해가 정면으로 비출 때 들어오는 빛 (색 × 세기)
float3 GetSunRadiance()
{
    return LIGHT_COLOR_AMBIENT.rgb * LIGHT_DIRECTION_INTENSITY.a;
}

float GetAmbientStrength()
{
    return LIGHT_COLOR_AMBIENT.a;
}

float3 GetCameraPositionW()
{
    return CAMERA_POSITION_SPECULAR_POWER.xyz;
}

// 주변광(햇빛이 직접 안 닿는 곳의 밝기) 색. 위를 보는 면은 하늘색, 아래를 보는 면은 땅에서 튄 회색 빛을 받음.
static const float3 SKY_AMBIENT_COLOR = float3(0.56F, 0.68F, 0.94F);
static const float3 GROUND_AMBIENT_COLOR = float3(0.34F, 0.34F, 0.36F);

// 반구 주변광: 면이 위를 볼수록 하늘색, 아래를 볼수록 땅색. 그늘진 면이 한 가지 색으로 납작해 보이지 않게 함.
float3 GetHemisphereAmbient(float3 normalW)
{
    const float skyWeight = saturate(normalW.y * 0.5F + 0.5F);
    return lerp(GROUND_AMBIENT_COLOR, SKY_AMBIENT_COLOR, skyWeight) * GetAmbientStrength();
}

// 거리 안개: 100m부터 서서히, 450m에서 최대 26%까지 어두운 남색으로 섞음.
// 지형과 오브젝트가 같은 안개를 써야 멀리 있는 집이 혼자 또렷하게 떠 보이지 않음.
float3 ApplyDistanceHaze(float3 color, float distanceM)
{
    const float haze = 0.26F * smoothstep(100.0F, 450.0F, distanceM);
    return lerp(color, float3(0.12F, 0.17F, 0.26F), haze);
}

// 선형 색 → sRGB 감마 값. 모니터는 sRGB 값을 기대하는데 화면 버퍼가 B8G8R8A8_UNORM(자동 변환 없음)이라 직접 바꿈.
// 조명 계산은 선형 공간(빛 2배 = 값 2배)에서 해야 맞고, 화면에 보낼 때만 감마를 씌움.
float3 LinearToSrgb(float3 linearColor)
{
    const float3 c = saturate(linearColor);
    const float3 low = c * 12.92F;
    const float3 high = 1.055F * pow(c, 1.0F / 2.4F) - 0.055F;
    return lerp(low, high, step(0.0031308F, c));
}

// 노출: 톤매핑 전에 곱하는 전체 밝기 배율. 1보다 크면 전체가 밝아지고, 작으면 어두워짐.
// TODO: 수치가 정해지면 C++ RenderSettings로 옮겨 cbuffer로 넘기기
static const float EXPOSURE = 0.85F;

// ACES 근사 톤매핑 (Krzysztof Narkowicz). 1.0을 넘는 밝은 값을 잘라내지 않고 0~1 안으로 부드럽게 눌러 담음.
// 예) 입력 0.2 → 0.30, 0.5 → 0.62, 1.0 → 0.80, 2.0 → 0.91, 4.0 → 0.97
// 그래서 햇빛을 정면으로 받는 흰 벽도 하얗게 날아가지 않고 밝기 차이(음영)가 남음.
float3 ToneMapAces(float3 x)
{
    const float a = 2.51F;
    const float b = 0.03F;
    const float c = 2.43F;
    const float d = 0.59F;
    const float e = 0.14F;
    return saturate((x * (a * x + b)) / (x * (c * x + d) + e));
}

// 계산이 끝난 선형 색을 화면 버퍼에 쓸 값으로 바꿈. 모든 3D 셰이더의 마지막 줄에서 호출.
// 노출 → 톤매핑(0~1로 눌러 담기) → 감마(모니터용) 순서
float3 FinishColor(float3 linearColor)
{
    return LinearToSrgb(ToneMapAces(max(linearColor, 0.0F) * EXPOSURE));
}

#endif // KIMGANE_LIGHTING_HLSLI
