cbuffer ObjectConstants : register(b1)
{
    float4x4 WORLD;
    float4 BASE_COLOR;
    float4 SURFACE;
    float4 IMPACT_POSITION_STRENGTH;
};

Texture2D FIELD_TEXTURE : register(t0);
SamplerState FIELD_SAMPLER : register(s0);

struct FieldPixelInput
{
    float4 position : SV_POSITION;
    float3 positionW : TEXCOORD0;
    float2 uv : TEXCOORD1;
};

float4 PSMain(FieldPixelInput input) : SV_TARGET
{
    const float4 field = FIELD_TEXTURE.Sample(FIELD_SAMPLER, input.uv);
    const float strength = IMPACT_POSITION_STRENGTH.w;
    const float distanceM = distance(input.positionW, IMPACT_POSITION_STRENGTH.xyz);
    const float radiusM = lerp(0.045F, 0.48F, 1.0F - strength);
    const float ring = saturate(1.0F - abs(distanceM - radiusM) / 0.035F);
    const float core = exp(-35.0F * distanceM * distanceM) * strength;
    const float flash = saturate((ring + core) * strength);
    const float3 color = lerp(field.rgb, float3(0.62F, 1.0F, 0.98F), flash);
    return float4(color, saturate(field.a + flash * 0.70F) * BASE_COLOR.a);
}
