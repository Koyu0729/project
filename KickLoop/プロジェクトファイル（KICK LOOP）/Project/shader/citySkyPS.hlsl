#include "common.hlsl"

Texture2D NightSky : register(t0);
SamplerState SkySampler : register(s0);

// 夜空に星と星雲を描く
float4 main(
    PS_IN input,
    float3 localPosition : TEXCOORD2
)
    : SV_Target
{
	// 地平線に近いほど空を明るくする
	float elevation = saturate(normalize(localPosition).y);
	float horizon = exp2(-5.0f * elevation);
	float3 sky =
	    lerp(float3(.015f, .023f, .057f), float3(.086f, .110f, .188f), horizon);

	// 周りの4か所の色を混ぜて、星雲をぼかす
	uint width, height;
	NightSky.GetDimensions(width, height);
	float2 offset = 2.0f / float2(width, height);
	float2 otherDiagonal = float2(-offset.x, offset.y);
	float3 cloud = .25f
	    * (NightSky.Sample(SkySampler, input.TexCoord + offset).rgb
	       + NightSky.Sample(SkySampler, input.TexCoord - offset).rgb
	       + NightSky.Sample(SkySampler, input.TexCoord + otherDiagonal).rgb
	       + NightSky.Sample(SkySampler, input.TexCoord - otherDiagonal).rgb);

	// 星は元のテクスチャから拾い、地平線に近いほど薄くする
	float3 detail = NightSky.Sample(SkySampler, input.TexCoord).rgb;
	float cloudValue =
	    pow(saturate(1.55f * dot(cloud, float3(.18f, .35f, .47f))), .80f);
	float violet = saturate(4 * (cloud.r - cloud.g));
	float3 cloudTint =
	    lerp(float3(.105f, .14f, .32f), float3(.23f, .15f, .34f), violet);
	float star = smoothstep(.20f, .84f, dot(detail, float3(.25f, .50f, .25f)));
	float clarity = smoothstep(.015f, .38f, elevation);

	sky += cloudTint * cloudValue * (.12f + .88f * clarity);
	sky += float3(.19f, .23f, .30f) * star * clarity;
	return float4(sky, 1.0f);
}
