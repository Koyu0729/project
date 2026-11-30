#include "common.hlsl"

// 頂点を画面に映す。街の空に色を付けるときはドーム上の位置も使う
void main(in VS_IN vertex, out PS_IN pixel, out float3 localPosition : TEXCOORD2)
{
	matrix worldView = mul(World, View);
	matrix worldViewProjection = mul(worldView, Projection);
	pixel.Position = mul(vertex.Position, worldViewProjection);
	pixel.TexCoord = vertex.TexCoord;
	pixel.Diffuse = vertex.Diffuse * Material.Diffuse;
	localPosition = vertex.Position.xyz;
}
