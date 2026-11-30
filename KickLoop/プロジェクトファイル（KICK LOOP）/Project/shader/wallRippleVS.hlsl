#include "common.hlsl"
#include "KickRipple.hlsli"

// 壁の頂点を画面上の位置に変換する
WallSurface main(VS_IN vertex)
{
	WallSurface surface;
	float4 worldPosition = mul(vertex.Position, World);
	surface.Position = mul(mul(worldPosition, View), Projection);

	// 波紋用に、ブロック内の位置と面の向きを残す
	surface.LocalPosition = vertex.Position.xyz;
	surface.LocalNormal = vertex.Normal.xyz;

	// 着地の目印を描く面は、ブロックを回転させた後の向きで決める
	surface.WorldNormal = normalize(mul(vertex.Normal.xyz, (float3x3)World));
	surface.TexCoord = vertex.TexCoord;
	surface.Diffuse = vertex.Diffuse * Material.Diffuse;

	return surface;
}
