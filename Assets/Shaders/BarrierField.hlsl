#include "LitColor.hlsl"

float4 PSBarrier(PSInput input) : SV_TARGET
{
    const float4 field = ALBEDO_TEXTURE.Sample(LINEAR_SAMPLER, input.uv);
    // 방벽 패스는 ObjectConstants의 EMISSION에 월드 피격 위치와 플래시 강도를 넣습니다.
    const float strength = EMISSION.w;
    const float distanceM = distance(input.positionW, EMISSION.xyz);
    const float radiusM = lerp(0.045F, 0.48F, 1.0F - strength);
    const float ring = saturate(1.0F - abs(distanceM - radiusM) / 0.035F);
    const float core = exp(-35.0F * distanceM * distanceM) * strength;
    const float flash = saturate((ring + core) * strength);
    const float3 color = lerp(field.rgb, float3(0.62F, 1.0F, 0.98F), flash);
    return float4(color, saturate(field.a + flash * 0.70F) * BASE_COLOR.a);
}
