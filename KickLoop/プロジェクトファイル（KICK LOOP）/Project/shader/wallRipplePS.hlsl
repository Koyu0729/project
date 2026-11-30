#include "common.hlsl"
#include "KickRipple.hlsli"

Texture2D WallTexture : register(t0);
SamplerState WallSampler : register(s0);

// è∞Ç‚ï«Ç…îgñ‰Çï`Ç≠
float4 main(WallSurface surface) : SV_Target
{
	float4 color = surface.Diffuse;

	if (Material.TextureEnable)
	{
		color *= WallTexture.Sample(WallSampler, surface.TexCoord);
	}

	color.rgb = ApplyKickRipples(color.rgb, surface, 0.0);
	return color;
}
