#include "cityFacade.hlsli"

#include "cityPlacement.hlsli"

// ビルを画面に置いて、壁に模様と光をつけるための座標を渡す
CityPixel main(VS_IN vertex)
{
	CityPixel pixel;
	float3 scale =
	    float3(length(World[0].xyz), length(World[1].xyz), length(World[2].xyz));
	float4 worldPosition = mul(vertex.Position, World);

	// ビルを持ち上げても土台が浮かないように、下の頂点だけ下げる
	pixel.plinthExtension = 0.0f;
	if (vertex.Position.y < .003f)
	{
		pixel.plinthExtension = 1.0f;
	}
	worldPosition.y -= CityDistrictLift * pixel.plinthExtension;
	float4 viewPosition = mul(worldPosition, View);
	pixel.worldPosition = worldPosition.xyz;
	pixel.position = mul(viewPosition, Projection);
	pixel.atlasUV = vertex.TexCoord;

	// ビルを拡大しても窓の間隔をそろえる
	pixel.meterPosition = vertex.Position.xyz * scale;
	pixel.localNormal = normalize(vertex.Normal.xyz / scale);
	pixel.worldNormal =
	    normalize(mul(vertex.Normal.xyz / (scale * scale), (float3x3)World));
	pixel.toEye = mul(-viewPosition.xyz, transpose((float3x3)View));
	return pixel;
}
