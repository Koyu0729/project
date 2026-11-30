#include "cityFacade.hlsli"

Texture2D CityAtlas : register(t0);
Texture2D PaintPanels : register(t1);
Texture2D WindowBays : register(t2);
Texture2D NativeSurface : register(t3);
Texture2D ReferenceProjection : register(t4);
SamplerState SurfaceSampler : register(s0);

// 壁の色や光り方
struct CityFinish
{
	float3 albedo;
	float3 N;
	float roughness;
	float metallic;
	float glass;
	float accent;
};

// RGBから明るさを出す
float luma(float3 rgb)
{
	return dot(rgb, float3(.2126f, .7152f, .0722f));
}

// 一番近い模様の中心までの距離。座標がマイナスでも同じ間隔で並ぶ
float distanceToRepeatCenter(float position, float period)
{
	float centeredFraction = frac(position / period + .5f) - .5f;
	return abs(centeredFraction) * period;
}

// 窓や線の端までの距離。内側はプラス、外側はマイナス
float distanceInsideRepeatedSpan(float position, float period, float span, float start)
{
	float halfSpan = .5f * span;
	float positionFromCenter = position - start - halfSpan;
	return halfSpan - distanceToRepeatCenter(positionFromCenter, period);
}

// 壁に重ねる窓の色と、窓や線を描く場所
struct FacadeBay
{
	float4 color;
	float opening;
	float marker;
};

// 壁の位置に合わせて窓と線を並べる
FacadeBay sampleFacade(float along, float depth, float height)
{
	float plane = floor(depth / 6.7f + .17f);
	float variant = frac(sin(plane * 14.179f + 11.17f) * 4537.17f);
	float bay = 2.35f, storey = 3.65f;
	float offset = (1 + floor(variant * 3)) * bay;
	float span;
	if (variant < .23f)
	{
		span = 0;
	}
	else if (variant < .72f)
	{
		span = 4 * bay;
	}
	else
	{
		span = 6 * bay;
	}
	float face = distanceInsideRepeatedSpan(along, 8 * bay, span, offset);
	float course = distanceInsideRepeatedSpan(height, 6 * storey, 3 * storey, storey);
	float aa = clamp(max(fwidth(along), fwidth(height)) * .42f, .015f, .68f);
	FacadeBay f;
	f.opening = 0;
	if (span > 0)
	{
		f.opening = smoothstep(-aa, aa, min(min(face, course), height - 3));
	}
	float2 glassUV = float2((along - offset) / bay, -height / storey) / 8;
	f.color =
	    WindowBays.Sample(SurfaceSampler, glassUV + float2(floor(variant * 5) / 8, 0));

	// 窓の横に細い線を引き、階ごとに切れ目を入れる
	float strip = distanceInsideRepeatedSpan(along, 16 * bay, .18f, offset - .56f);
	float ends = distanceInsideRepeatedSpan(
	    height + floor(variant * 3) * storey,
	    7 * storey,
	    3.1f,
	    1.1f * storey
	);
	float width = clamp(fwidth(along) * .4f, .018f, .65f);
	float coverage = saturate(.18f / (2 * width));
	f.marker = coverage * smoothstep(-width, width, strip)
	    * smoothstep(-aa, aa, min(ends, height - 2));
	return f;
}

// テクスチャの凹凸に合わせて壁の法線を変える
float3 materialNormal(CityPixel pixel, float2 normalXY)
{
	float3 N = normalize(pixel.worldNormal);
	float3 dx = ddx(pixel.worldPosition), dy = ddy(pixel.worldPosition);
	float2 ux = ddx(pixel.atlasUV), uy = ddy(pixel.atlasUV);
	float orientation = 1;
	if (ux.x * uy.y - ux.y * uy.x < 0)
	{
		orientation = -1;
	}
	float3 t = (dx * uy.y - dy * ux.y) * orientation;
	float3 rawB = (dy * ux.x - dx * uy.x) * orientation;
	t -= N * dot(t, N);
	t /= max(length(t), 1e-10f);
	float3 b = cross(N, t);
	if (dot(b, rawB) < 0)
	{
		b = -b;
	}
	return normalize(
	    N * sqrt(saturate(1 - dot(normalXY, normalXY))) + t * normalXY.x
	    + b * normalXY.y
	);
}

// ビルのテクスチャに窓と壁のパネルを重ねる
CityFinish sampleCityFinish(CityPixel pixel)
{
	float3 p = pixel.meterPosition;
	float3 n = normalize(pixel.localNormal);

	// 面の傾きに合わせて3方向のパネル模様を混ぜる
	float3 w = pow(abs(n), 8);
	w /= max(.0001f, w.x + w.y + w.z);
	float4 atlas = CityAtlas.Sample(SurfaceSampler, pixel.atlasUV);
	float4 relief = NativeSurface.Sample(SurfaceSampler, pixel.atlasUV);
	float4 panel = w.x * PaintPanels.Sample(SurfaceSampler, float2(p.z, -p.y) / 15)
	    + w.y * PaintPanels.Sample(SurfaceSampler, p.xz / 15)
	    + w.z * PaintPanels.Sample(SurfaceSampler, float2(p.x, -p.y) / 15);
	float3 basePanelColor = float3(104, 107, 111) / 255;
	float3 nativePaint =
	    atlas.rgb * lerp(1, panel.rgb / basePanelColor, .72f * (1 - atlas.a));
	float nativeLuma = luma(nativePaint);
	float chromaRange = max(nativePaint.r, max(nativePaint.g, nativePaint.b))
	    - min(nativePaint.r, min(nativePaint.g, nativePaint.b));

	// 灰色の壁や配管を少し暗くして、明るい窓や金具を目立たせる
	float paint = (1 - smoothstep(.055f, .15f, chromaRange)) * (1 - atlas.a);
	float midtone =
	    smoothstep(.17f, .51f, nativeLuma) * (1 - smoothstep(.68f, .88f, nativeLuma));
	nativePaint *= 1 - paint * (.048f + .092f * midtone);
	float upperFace = smoothstep(.48f, .88f, n.y);
	nativePaint *= 1 - paint * upperFace * (.09f + .12f * midtone);

	// 暗いガラスの青緑を抑える
	float cyan =
	    smoothstep(.025f, .14f, min(nativePaint.g, nativePaint.b) - nativePaint.r);
	float darkGlass = 1 - smoothstep(.35f, .68f, nativeLuma);
	nativePaint = lerp(nativePaint, luma(nativePaint) * .86f, cyan * darkGlass * .62f);
	FacadeBay x = sampleFacade(p.z, p.x, p.y);
	FacadeBay z = sampleFacade(p.x, p.z, p.y);
	float flat = smoothstep(.91f, .984f, max(abs(n.x), abs(n.z)));
	float vertical = 1 - smoothstep(.25f, .55f, abs(n.y));
	float3 tint = atlas.rgb - luma(atlas.rgb);
	float existingDetail = smoothstep(.023f, .10f, max(abs(tint.r), abs(tint.g)));

	// 配管や手すりに重ならないよう、模様の少ない平らな壁に窓を足す
	float blank =
	    smoothstep(.21f, .33f, luma(atlas.rgb)) * (1 - max(atlas.a, existingDetail));
	float opening = flat * vertical * blank * (x.opening * w.x + z.opening * w.z);
	float4 bay = (x.color * w.x + z.color * w.z) / max(.001f, w.x + w.z);
	float glass = vertical * atlas.a;

	// 窓が並ぶ場所を探して、枠を残したままガラスの色を変える
	float closeBank = CityAtlas.SampleLevel(SurfaceSampler, pixel.atlasUV, 5.1f).a;
	float broadBank = CityAtlas.SampleLevel(SurfaceSampler, pixel.atlasUV, 6.3f).a;
	float nearby = smoothstep(.055f, .28f, max(closeBank, .75f * broadBank));
	float coolBias = min(atlas.g, atlas.b) - atlas.r;
	float darkPane =
	    (1 - smoothstep(.34f, .50f, nativeLuma)) * smoothstep(-.002f, .034f, coolBias);
	float cyanPane =
	    smoothstep(.023f, .105f, coolBias) * smoothstep(.08f, .45f, atlas.a);
	float amberPatch = smoothstep(.20f, .40f, atlas.r - atlas.b)
	    * smoothstep(.07f, .16f, atlas.g - atlas.b);
	float warmStrip =
	    smoothstep(.06f, .17f, atlas.r - atlas.b) * smoothstep(.43f, .62f, nativeLuma);
	float brightStrip = smoothstep(.50f, .70f, nativeLuma);
	float nativeBank = (1 - smoothstep(.36f, .66f, abs(n.y)))
	    * max(nearby * darkPane, max(cyanPane, amberPatch))
	    * (1 - max(warmStrip, brightStrip));
	nativePaint = lerp(nativePaint, bay.rgb, nativeBank);
	float marker = flat * vertical * (1 - glass) * (x.marker * w.x + z.marker * w.z);

	// 壁に窓の色とピンクの線を重ねる
	CityFinish s;
	s.albedo = lerp(nativePaint, bay.rgb, opening);
	s.albedo = lerp(s.albedo, float3(.94f, .35f, .69f), marker);
	s.glass = saturate(
	    glass + max(opening, nativeBank) * (1 - smoothstep(.27f, .52f, bay.a))
	);
	float chroma = max(s.albedo.r, max(s.albedo.g, s.albedo.b))
	    - min(s.albedo.r, min(s.albedo.g, s.albedo.b));
	s.accent =
	    max(marker,
	        smoothstep(.075f, .22f, chroma) * smoothstep(.29f, .53f, luma(s.albedo)));

	// 元のUVで参考画像を読み、透明度に合わせて壁に重ねる
	float4 photo = ReferenceProjection.Sample(SurfaceSampler, pixel.atlasUV);
	float photoLuma = luma(photo.rgb);
	float teal = photo.g - photo.r - .72f * max(0, photo.b - photo.g);
	float photoCool = smoothstep(.006f, .038f, teal)
	    * smoothstep(.009f, .044f, min(photo.g, photo.b) - photo.r);
	float photoAmber = smoothstep(.025f, .12f, photo.r - photo.b)
	    * smoothstep(.025f, .095f, photo.g - photo.b);
	float photoPink = smoothstep(.045f, .19f, min(photo.r, photo.b) - photo.g);
	float elevation = 1 - smoothstep(.38f, .67f, abs(n.y));

	// 暗い窓の部分にガラスの反射を残す
	float dimPane = s.glass * (1 - smoothstep(.20f, .31f, photoLuma)) * .46f;
	float photoGlass = elevation
	    * max(dimPane, max(photoCool, photoAmber * smoothstep(.24f, .45f, photoLuma)));
	float photoAccent = elevation
	    * max(photoPink,
	          max(photoCool, photoAmber) * smoothstep(.36f, .62f, photoLuma));
	s.albedo = lerp(s.albedo, photo.rgb, photo.a);
	s.glass = lerp(s.glass, photoGlass, photo.a);
	s.accent = lerp(s.accent, photoAccent, photo.a);

	// ガラスと塗装で、光の反射と凹凸の強さを変える
	float paintRough = clamp(.43f + .22f * relief.b + .13f * panel.a, .45f, .76f);
	s.roughness = lerp(paintRough, .23f, s.glass);
	s.metallic = lerp(.15f + .32f * relief.a, .055f, s.glass);
	float normalStrength =
	    lerp(.60f - .40f * opening, .45f - .31f * photoGlass, photo.a);
	s.N = materialNormal(pixel, (2 * relief.rg - 1) * normalStrength);
	return s;
}
