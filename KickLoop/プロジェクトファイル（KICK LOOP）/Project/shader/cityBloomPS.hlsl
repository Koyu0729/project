Texture2D<float4> CityEmission : register(t6);
SamplerState LinearClamp : register(s1);

// 周りの4か所の色を平均して光をぼかす
float3 blurredLevel(float2 uv, float2 texel, float lod)
{
	// 小さいテクスチャを使うほど、広い範囲をぼかす
	float2 offset = texel * (0.5f * exp2(lod));
	float2 diagonal = float2(offset.x, -offset.y);
	return .25f
	    * (CityEmission.SampleLevel(LinearClamp, uv - offset, lod).rgb
	       + CityEmission.SampleLevel(LinearClamp, uv + offset, lod).rgb
	       + CityEmission.SampleLevel(LinearClamp, uv - diagonal, lod).rgb
	       + CityEmission.SampleLevel(LinearClamp, uv + diagonal, lod).rgb);
}

// ぼかしの強さを変えて、街の光を広げる
float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target
{
	uint width, height;
	CityEmission.GetDimensions(width, height);
	float2 texel = 1.0f / float2(width, height);
	float3 halo = .58f * blurredLevel(uv, texel, 1)
	    + .74f * blurredLevel(uv, texel, 3)
	    + .40f * blurredLevel(uv, texel, 4);

	// 窓やネオンが白くつぶれないよう、光の中心は弱める
	float3 core = CityEmission.Load(int3(int2(position.xy), 0)).rgb;
	float corePeak = max(core.r, max(core.g, core.b));
	return float4(halo * (1 - .90f * smoothstep(.04f, .65f, corePeak)), 0);
}
