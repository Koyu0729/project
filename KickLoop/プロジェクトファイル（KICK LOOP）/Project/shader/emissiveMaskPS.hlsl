#include "common.hlsl"
#include "KickRipple.hlsli"

Texture2D g_Texture : register(t0);
Texture2D g_EmissiveMaskTexture : register(t1);
SamplerState g_SamplerState : register(s0);

// 壁を光らせる色と強さをStageMaskBlockから受け取る
cbuffer EmissiveBuffer : register(b1)
{
	float4 EmissiveColor;
	float EmissivePower;
	float2 MaskColorRange;
	float MaskColorPadding;
	float2 MaskCoreRange;
	float2 EmissivePadding;
};

// マスクテクスチャの値に応じて壁の色を変える
float4 main(WallSurface surface) : SV_Target
{
	float4 baseColor = surface.Diffuse;
	if (Material.TextureEnable)
	{
		baseColor *= g_Texture.Sample(g_SamplerState, surface.TexCoord);
	}

	// マスクが白いところほど、指定した色に近づける
	float mask = saturate(g_EmissiveMaskTexture.Sample(g_SamplerState, surface.TexCoord).r);
	float colorMask = smoothstep(0.18f, 0.75f, mask);
	float coreMask = smoothstep(0.35f, 0.80f, mask);
	float3 targetColor = EmissiveColor.rgb * EmissivePower;
	float3 color = lerp(baseColor.rgb, targetColor, colorMask);
	color = lerp(color, targetColor, coreMask);

	// 着地できる面は四隅を薄い緑にする
	if (surface.WorldNormal.y >= 0.35f)
	{
		float3 local = abs(surface.LocalPosition);
		float edge = max(local.x, local.z);
		float corner = smoothstep(0.66f, 0.88f, min(local.x, local.z));
		float markLine = smoothstep(0.91f, 0.95f, edge) *
			(1.0f - smoothstep(0.97f, 1.0f, edge));
		float3 landingColor = float3(0.63f, 1.0f, 0.80f);
		color = lerp(color, landingColor, 0.42f * markLine * corner);
	}

	// マスクが明るいところは波紋を強く出す
	color = ApplyKickRipples(saturate(color), surface, mask);
	return float4(color, baseColor.a);
}
