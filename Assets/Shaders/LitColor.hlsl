#include "Lighting.hlsli"

cbuffer ObjectConstants : register(b1)
{
    float4x4 WORLD;
    float4 BASE_COLOR;
    float4 SURFACE;
    float4 EMISSION;
};

Texture2D ALBEDO_TEXTURE : register(t0);
SamplerState LINEAR_SAMPLER : register(s0);

struct VSInput
{
    float3 positionM : POSITION;
    float3 normal : NORMAL;
    float4 colorLinear : COLOR;
    float2 uv : TEXCOORD;
};

struct PSInput
{
    float4 position : SV_POSITION;
    float3 positionW : TEXCOORD0;
    float3 normalW : NORMAL;
    float4 colorLinear : COLOR;
    float2 uv : TEXCOORD1;
};

PSInput VSMain(VSInput input)
{
    PSInput output;
    const float4 worldPosition = mul(WORLD, float4(input.positionM, 1.0F));
    output.position = mul(VIEW_PROJECTION, worldPosition);
    output.positionW = worldPosition.xyz;
    output.normalW = normalize(mul((float3x3)WORLD, input.normal));
    output.colorLinear = input.colorLinear;
    output.uv = input.uv;
    return output;
}

float4 PSMain(PSInput input) : SV_TARGET
{
    const float3 normalW = normalize(input.normalW);
    const float3 lightDirectionW = GetSunDirectionW();
    const float3 toCameraW = GetCameraPositionW() - input.positionW;
    const float3 viewDirectionW = normalize(toCameraW);
    const float3 halfDirectionW = normalize(lightDirectionW + viewDirectionW);

    const float diffuse = saturate(dot(normalW, lightDirectionW));
    // 정반사(반짝임): 지형과 같은 Blinn-Phong. 거친 면일수록 넓고 약하게, 매끈한 면일수록 좁고 강하게.
    // 해가 안 비추는 면(diffuse = 0)에는 반짝임이 생기지 않게 diffuse를 곱함.
    // 예전 값(흰색 × 0.45)은 빛을 세게 하면 캐릭터에 플라스틱 같은 흰 반점이 생겨서 0.08로 낮춤.
    const float roughness = clamp(SURFACE.y, 0.1F, 1.0F);
    const float specularPower = lerp(96.0F, 8.0F, roughness);
    const float specularStrength = (1.0F - roughness) * 0.08F;
    const float specular = pow(saturate(dot(normalW, halfDirectionW)), specularPower) * specularStrength * diffuse;

    const float4 textureColor = ALBEDO_TEXTURE.Sample(LINEAR_SAMPLER, input.uv);
    const float3 albedo = input.colorLinear.rgb * BASE_COLOR.rgb * textureColor.rgb;
    const float3 sunRadiance = GetSunRadiance();
    const float3 ambientColor = albedo * GetHemisphereAmbient(normalW);
    const float3 diffuseColor = albedo * sunRadiance * diffuse;
    const float3 specularColor = sunRadiance * specular;
    const float3 emissiveColor = EMISSION.rgb * EMISSION.a;
    float3 litColor = ambientColor + diffuseColor + specularColor + emissiveColor;
    litColor = ApplyDistanceHaze(litColor, length(toCameraW));
    return float4(FinishColor(litColor), input.colorLinear.a * BASE_COLOR.a * textureColor.a);
}
