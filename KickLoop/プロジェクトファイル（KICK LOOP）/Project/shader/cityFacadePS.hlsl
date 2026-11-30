#include "cityFinish.hlsli"

Texture2D StreetEnvironment : register(t5);

// BGMの低音の強さと、建物の土台の高さ
cbuffer CityMusicBuffer : register(b7)
{
	float BassLevel;
	float FoundationY;
};

// 細いライトの端がギザギザにならないようにぼかす
float lightStrip(float distanceToCenter, float halfWidth, float aa)
{
	return min(
	    saturate((halfWidth + aa - distanceToCenter) / (2 * aa)),
	    saturate(halfWidth / aa)
	);
}

// 通り沿いのライトを低音に合わせて光らせる
float3 plinthLights(CityPixel pixel, float bass, out float3 emitter)
{
	float along = pixel.meterPosition.x + pixel.meterPosition.z;
	float distanceAlongStrip = distanceToRepeatCenter(along, 8.0f);
	float spanAA = clamp(.5f * fwidth(along), .035f, .75f);
	float segment = 1 - smoothstep(2.7f - spanAA, 2.7f + spanAA, distanceAlongStrip);
	float height = pixel.worldPosition.y - FoundationY;
	float distanceFromMainLight = abs(height - 3.1f);
	float heightAA = max(.5f * fwidth(height), .018f);
	float strip = lightStrip(distanceFromMainLight, .115f, heightAA);

	// 低音が強いときは、上の短いライトも光らせる
	float peakSegment = 1 - smoothstep(1.30f - spanAA, 1.30f + spanAA, distanceAlongStrip);
	float peakStrip = lightStrip(abs(height - 3.75f), .08f, heightAA) * peakSegment;
	float spill = exp2(-3.6f * distanceFromMainLight);
	float peakLight = .8f * peakStrip * smoothstep(.24f, .74f, bass);
	float onPlinth = smoothstep(.12f, .40f, pixel.plinthExtension);
	float roomSide = smoothstep(-.45f, .45f, pixel.worldNormal.x);
	float3 lightColor =
	    lerp(float3(.48f, .22f, .85f), float3(.10f, .72f, 1.0f), roomSide);

	// ブルームに使う光と、土台に映る光を分ける
	emitter = lightColor * onPlinth
	    * (strip * segment * bass + peakLight);
	return lightColor * onPlinth
	    * ((strip + .17f * spill) * segment * bass + peakLight);
}

// 画面に出す色とブルームに使う色
struct CityOutput
{
	float4 scene : SV_Target0;
	float4 emission : SV_Target1;
};

// 街の壁と窓を描いて、光った部分をブルームに渡す
CityOutput main(CityPixel pixel)
{
	CityFinish surface = sampleCityFinish(pixel);
	float3 N = surface.N;
	float3 V = normalize(pixel.toEye);
	float3 key = normalize(float3(-.49f, .77f, -.40f));
	float incidence = saturate(dot(N, key));
	float hemi = saturate(.5f + .5f * N.y);

	// ビルの上の方には空の光、下の方にはコースの光を当てる
	float skyAccess = lerp(.73f, 1.0f, smoothstep(1, 39, pixel.meterPosition.y));
	float3 ambient =
	    lerp(float3(.15f, .18f, .26f), float3(.32f, .37f, .49f), hemi) * skyAccess;
	float3 moon = incidence * float3(.33f, .39f, .52f);
	float courseBounce = (1 - smoothstep(1, 17, pixel.meterPosition.y)) * abs(N.x);
	float3 lighting = ambient + moon + courseBounce * float3(.035f, .065f, .10f);
	float3 color = surface.albedo * lighting;

	// 明かりのついた窓と看板を明るくする
	float value = max(surface.albedo.r, max(surface.albedo.g, surface.albedo.b));
	float lit =
	    max(surface.glass * smoothstep(.26f, .62f, value),
	        surface.accent * smoothstep(.28f, .58f, value));
	color = lerp(color, surface.albedo * float3(1.13f, 1.10f, 1.08f), lit);
	float3 H = normalize(V + key);
	float spec = pow(saturate(dot(N, H)), lerp(58, 12, surface.roughness));
	color += spec * float3(.46f, .65f, 1) * (.019f + .095f * surface.metallic)
	    * (1 - .75f * lit);

	// 見る角度に合わせて、窓に映る街の景色を変える
	float3 ray = reflect(-V, N);
	const float Pi = 3.1415927f;
	float2 envUV = float2(
	    .5f + atan2(ray.x, ray.z) / (2.0f * Pi),
	    acos(clamp(ray.y, -1, 1)) / Pi
	);
	float lod =
	    max(3.5f + 2 * surface.roughness,
	        log2(max(1, 120 * max(length(ddx(ray)), length(ddy(ray))))));
	float3 reflected = StreetEnvironment.SampleLevel(SurfaceSampler, envUV, lod).rgb;
	float fresnel = pow(1 - saturate(dot(N, V)), 4);
	color += lerp(luma(reflected), reflected, .60f) * surface.glass
	    * (.07f + .22f * fresnel) * (1 - .7f * lit);

	// 引き伸ばした窓枠が目立たないよう、ビルの土台を暗くする
	float plinth = smoothstep(.015f, .16f, pixel.plinthExtension);
	color = lerp(color, min(color, float3(.085f, .10f, .14f)), plinth);
	float bass = saturate(BassLevel);
	bass = lerp(bass, smoothstep(.06f, .62f, bass), .80f);

	// 窓の色を残しながら、低音に合わせて明るくする
	float windowBank =
	    smoothstep(.12f, .55f, value) * max(surface.glass, surface.accent);
	color += bass * windowBank * (1 - plinth) * (.12f + .49f * surface.albedo);
	float3 stripEmitter;
	color += plinthLights(pixel, bass, stripEmitter);

	// 遠くのビルを夜空の色に近づける
	float distanceInHaze = max(0, length(pixel.toEye) - 55);
	float transmission = exp2(-.0036f * distanceInHaze);
	CityOutput output;
	output.scene = float4(lerp(float3(.086f, .110f, .188f), color, transmission), 1);

	// 低音で光った窓とライトの色をブルームに渡す
	float3 windowEmitter = 1.35f * surface.albedo * bass * windowBank * (1 - plinth);
	output.emission =
	    float4(saturate((windowEmitter + stripEmitter) * transmission), 1);
	return output;
}
