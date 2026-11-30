// 壁や床に波紋を描くときに使う頂点データ
struct WallSurface
{
	float4 Position : SV_POSITION;
	float4 Diffuse : COLOR0;
	float2 TexCoord : TEXCOORD0;
	float3 WorldNormal : TEXCOORD2;
	float3 LocalPosition : TEXCOORD3;
	float3 LocalNormal : TEXCOORD4;
};

// 波紋が出た位置と面、消えるまでの時間
struct KickPulse
{
	// xyzはブロック中心から見た発生位置、wは発生からの秒数。
	float4 CenterAge;

	// xyzは発生面の向き。別のブロックから受け取った波紋では0を使う。
	// wは持続時間で、波紋を使っていないときは0になる。
	float4 NormalDuration;
};

// 1つのブロックに波紋を2つまで出す
cbuffer WallKickBuffer : register(b5)
{
	KickPulse Pulses[2];

	// xyzは拡大後の幅・高さ・奥行きの半分、wはこのブロックからの到達距離。
	float4 BoxHalfSize;

	// xとyには、それぞれの波紋が発生したブロックで決めた到達距離を入れる。
	float4 ReachByPulse;
};

// 波紋が面に入る位置と角度を、CPU側のBoxRipple::Windowと同じ並びで受け取る。
struct SurfaceWindow
{
	float2 image;
	float2 left;
	float2 right;
	float prefixDistance;
	float padding;
	float2 entryNormal;
	float entryOffset;
	float reserved;
};

// 面ごとに、波紋の経路が何番目から何件あるかを持つ
struct SurfacePaths
{
	uint4 faces[6];
	SurfaceWindow windows[192];
};

cbuffer SurfacePathBuffer : register(b6)
{
	SurfacePaths Paths[2];
};

// 波紋の出た場所から、ブロックの面を伝う最短距離の2乗を求める
float UnfoldedDistanceSquared(int pulseIndex, float3 position, float3 normal)
{
	// 面の向きに合わせて、距離を測る2軸を選ぶ
	int axis;
	float2 facePosition;
	if (abs(normal.x) > 0.5)
	{
		axis = 0;
		facePosition = position.yz;
	}
	else if (abs(normal.y) > 0.5)
	{
		axis = 1;
		facePosition = position.zx;
	}
	else
	{
		axis = 2;
		facePosition = position.xy;
	}

	int face = 2 * axis;
	if (normal[axis] < 0.0)
	{
		++face;
	}
	uint2 span = Paths[pulseIndex].faces[face].xy;
	float shortestDistanceSquared = 1.0e20;

	// 継ぎ目の先で、波紋が通れる範囲だけを調べる
	[loop]
	for (uint i = 0; i < span.y; ++i)
	{
		SurfaceWindow window = Paths[pulseIndex].windows[span.x + i];
		float2 delta = facePosition - window.image;

		const float edgeTolerance = 0.0001;
		bool insideWindow = min(dot(delta, window.left), dot(delta, window.right)) >= -edgeTolerance;
		bool pastEntry = dot(facePosition, window.entryNormal) >= window.entryOffset - edgeTolerance;
		if (!insideWindow || !pastEntry)
		{
			continue;
		}

		float distanceSquared = dot(delta, delta);

		// 角を回った波紋には、角まで進んだ距離も足す
		if (window.prefixDistance > 0.0)
		{
			float distanceViaCorner = window.prefixDistance + sqrt(distanceSquared);
			distanceSquared = distanceViaCorner * distanceViaCorner;
		}
		shortestDistanceSquared = min(shortestDistanceSquared, distanceSquared);
	}

	return shortestDistanceSquared;
}

// 壁を蹴った場所や着地した場所から波紋を広げる
float3 ApplyKickRipples(float3 surfaceColor, WallSurface surface, float circuitMask)
{
	float crest = 0.0;
	float afterglow = 0.0;
	float flash = 0.0;

	[unroll]
	for (int i = 0; i < 2; ++i)
	{
		KickPulse pulse = Pulses[i];
		float age = pulse.CenterAge.w;
		float duration = pulse.NormalDuration.w;

		[branch]
		if (age >= duration)
		{
			continue;
		}

		// 時間が経つほど輪を広げる
		float t = saturate(age / duration);
		float reach = BoxHalfSize.w;
		if (ReachByPulse[i] > 0.0)
		{
			reach = ReachByPulse[i];
		}
		float widthScale = sqrt(reach / 12.0);
		float radius = reach * t * (1.2 - 0.2 * t);
		float3 position = surface.LocalPosition * BoxHalfSize.xyz;

		// 直線でも光が届かない場所は、面に沿った距離を調べずに飛ばす
		float3 chord = position - pulse.CenterAge.xyz;
		float distanceSquared = dot(chord, chord);
		float limit = max(radius + 0.32 * widthScale, 0.9);

		[branch]
		if (distanceSquared > limit * limit)
		{
			continue;
		}

		// 波紋が別の面に回るときは、継ぎ目を通った距離を使う
		[branch]
		if (dot(surface.LocalNormal, pulse.NormalDuration.xyz) < 0.5)
		{
			distanceSquared = UnfoldedDistanceSquared(i, position, surface.LocalNormal);
		}

		float distanceOnWall = sqrt(distanceSquared);
		float behindFront = (radius - distanceOnWall) / widthScale;
		float fade = 1.0 - smoothstep(0.42, 1.0, t);

		// 波紋の輪とその後に残る光を出し、波紋の出始めは中心も光らせる
		float edge = 1.0 - smoothstep(0.07, 0.32, abs(behindFront));
		float wake =
			smoothstep(-0.12, 0.26, behindFront) *
			(1.0 - smoothstep(0.26, 2.1, behindFront));
		float spark =
			(1.0 - smoothstep(0.0, 0.9, distanceOnWall)) *
			(1.0 - smoothstep(0.0, 0.13, age));

		crest = max(crest, edge * fade);
		afterglow = max(afterglow, wake * fade);
		flash = max(flash, spark);
	}

	// マスクが明るいところは波紋も強く光らせる
	float trace = smoothstep(0.14, 0.75, circuitMask);
	float3 color = lerp(
		surfaceColor,
		float3(0.05, 0.68, 1.0),
		afterglow * lerp(0.11, 0.93, trace)
	);
	color = lerp(color, float3(0.58, 0.99, 1.0), crest * lerp(0.55, 1.0, trace));
	return lerp(color, float3(0.96, 1.0, 1.0), flash);
}
