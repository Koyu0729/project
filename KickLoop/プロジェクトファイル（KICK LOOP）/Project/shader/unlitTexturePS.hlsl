#include "common.hlsl"

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

// 頂点色とテクスチャの色を掛けて、そのまま描く
float4 main(PS_IN pixel) : SV_Target
{
	float4 color = pixel.Diffuse;
	if (Material.TextureEnable)
	{
		color *= g_Texture.Sample(g_SamplerState, pixel.TexCoord);
	}
	return color;
}
