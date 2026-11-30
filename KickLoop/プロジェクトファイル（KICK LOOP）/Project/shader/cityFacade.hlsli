#include "common.hlsl"

// 壁のテクスチャを貼る位置や、光を当てる面の向き
struct CityPixel
{
	float4 position : SV_POSITION;
	float2 atlasUV : TEXCOORD0;
	float3 meterPosition : TEXCOORD1;
	float3 localNormal : TEXCOORD2;
	float3 worldNormal : TEXCOORD3;
	float3 toEye : TEXCOORD4;
	float3 worldPosition : TEXCOORD5;
	float plinthExtension : TEXCOORD7;
};
