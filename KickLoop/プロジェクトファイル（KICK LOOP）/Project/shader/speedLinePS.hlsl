#include "common.hlsl"
#include "randomHash.hlsli"

// 乱数を1バイトずつ取り出して、線の太さや色を変える
float normalizedByte(uint bits, uint byteIndex)
{
	uint byteValue = (bits >> (8u * byteIndex)) & 0xffu;
	return float(byteValue) / 255.0f;
}

// 1ピクセルのうち、どれだけ線がかかっているかを調べる
float lineCoverage(float distance, float halfWidth, float pixelWidth)
{
	return min(
	    saturate(.5f + (halfWidth - distance) / pixelWidth),
	    saturate(2 * halfWidth / pixelWidth)
	);
}

// 走行速度とブーストに合わせて、画面の中心から外へ流れる線を描く
float4 main(PS_IN input) : SV_TARGET
{
	// 線の進み具合と強さは頂点色に入っている
	float travel = input.Diffuse.x;
	float strength = saturate(input.Diffuse.y + .65f * input.Diffuse.z);
	float2 p = 2 * input.TexCoord - 1;
	float radius = max(abs(p.x), abs(p.y));
	float2 pixelSize = fwidth(p);

	// コースが見やすいよう、画面の中心には線を出さない
	if (radius < .48f)
	{
		return 0;
	}

	// 線がいっせいに出ないように、出るタイミングをずらす
	const float tau = 6.2831853f;
	const uint laneCount = 67;
	float sector = frac(atan2(p.y, p.x) / tau + .5f) * laneCount;
	uint lane = (uint)sector;
	uint laneSeed = HashUint(lane + 1);
	float flight = travel + normalizedByte(laneSeed, 0);
	float progress = frac(flight);

	// 線が画面の外に出たら、次の線の位置を変える。1024回で最初の並びに戻る
	uint cycle = (uint)floor(flight) % 1024u;
	uint seed = HashUint(lane + laneCount * cycle);
	float offset = lerp(.17f, .83f, normalizedByte(seed, 0));
	float angle = (frac(sector) - offset) * (tau / laneCount);
	float anglePerPixel = max(dot(abs(p.yx), pixelSize) / dot(p, p), .00001f);

	// 線の先端を外に向かって動かし、後ろに尾を引くように描く
	float head = lerp(.43f, 1.58f, progress * (.65f + .35f * progress));
	float streakLength =
	    lerp(.14f, .36f, strength) * lerp(.68f, 1.20f, normalizedByte(seed, 1));
	float along = 1 - (head - radius) / streakLength;
	float profile = smoothstep(0, .80f, along) * (1 - smoothstep(.91f, 1, along));
	float halfWidth =
	    lerp(.0012f, .0032f, normalizedByte(seed, 2)) * lerp(.40f, 1, saturate(along));
	float coverage = lineCoverage(abs(angle), halfWidth, anglePerPixel);

	// 高速時は一部の線の隣に短い線を足して、2本一組で流す
	float pair = smoothstep(.70f, .91f, normalizedByte(laneSeed, 2))
	    * smoothstep(.40f, .92f, strength);
	float companion = lineCoverage(abs(angle - .009f), .60f * halfWidth, anglePerPixel);
	coverage = max(coverage, pair * companion * smoothstep(.16f, .52f, along) * .68f);

	// 画面端に向かって線を表示し、速度が高いほど本数を増やす
	float edgeFade =
	    smoothstep(lerp(.75f, .48f, strength), lerp(.97f, .81f, strength), radius);
	float density = lerp(.36f, .95f, strength);
	float active =
	    1 - smoothstep(density - .08f, density + .08f, normalizedByte(laneSeed, 1));
	float alpha = coverage * profile * edgeFade * active * input.Diffuse.a;
	float3 tint =
	    lerp(float3(.54f, .78f, 1), float3(.89f, .88f, 1), normalizedByte(seed, 3));
	return float4(tint, alpha);
}
