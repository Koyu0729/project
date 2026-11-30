#pragma once

#include <algorithm>
#include <cmath>
#include <limits>

// ブロックの面同士がどこで接しているか、線分で求める
namespace RippleSurface
{
	struct Vec3
	{
		float x, y, z;
	};

	// 面の中心と法線、シェーダーで使う縦横の単位ベクトルと中心から端までの長さ
	struct Face
	{
		Vec3 center, u, v, normal;
		float halfU, halfV;
	};

	// 2つのベクトルを足す
	inline Vec3 Add(Vec3 a, Vec3 b)
	{
		return {a.x + b.x, a.y + b.y, a.z + b.z};
	}

	// bからaに向かうベクトルを求める
	inline Vec3 Sub(Vec3 a, Vec3 b)
	{
		return {a.x - b.x, a.y - b.y, a.z - b.z};
	}

	// ベクトルに倍率をかける
	inline Vec3 Mul(Vec3 a, float k)
	{
		return {a.x * k, a.y * k, a.z * k};
	}

	// 2つのベクトルの内積を求める
	inline float Dot(Vec3 a, Vec3 b)
	{
		return a.x * b.x + a.y * b.y + a.z * b.z;
	}

	// 2つのベクトルの外積を求める
	inline Vec3 Cross(Vec3 a, Vec3 b)
	{
		return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
	}

	// ベクトルの長さを求める
	inline float Length(Vec3 a)
	{
		return std::sqrt(Dot(a, a));
	}

	namespace contact_detail
	{
		constexpr float Epsilon = 0.0001f;

		// 0.1だけ重ねて置いた壁パネルにも波紋を渡す
		constexpr float PanelOverlap = 0.11f;
		constexpr float ParallelEpsilon = 0.00001f;

		// 面の幅か高さに合わせて、はみ出した分だけ直線を切る
		inline bool ClipAxis(
			float position,
			float direction,
			float half,
			float& low,
			float& high
		)
		{
			if (std::abs(direction) <= ParallelEpsilon)
			{
				return std::abs(position) <= half + Epsilon;
			}
			float from = (-half - position) / direction;
			float to = (half - position) / direction;
			if (from > to)
			{
				std::swap(from, to);
			}
			low = (std::max)(low, from);
			high = (std::min)(high, to);
			return high - low > Epsilon;
		}

		// 直線が面のどこからどこまでを通るか、縦と横で調べる
		inline bool ClipFace(
			const Face& face,
			Vec3 relativeOrigin,
			Vec3 direction,
			float& low,
			float& high
		)
		{
			return ClipAxis(
					   Dot(relativeOrigin, face.u),
					   Dot(direction, face.u),
					   face.halfU,
					   low,
					   high
				   ) &&
				ClipAxis(
					   Dot(relativeOrigin, face.v),
					   Dot(direction, face.v),
					   face.halfV,
					   low,
					   high
				);
		}

		// 横に並んだ床や壁パネルの間で、波紋が渡れる継ぎ目を探す
		inline bool FindCoplanarSeam(
			const Face& a,
			const Face& b,
			Vec3 delta,
			Vec3& start,
			Vec3& end
		)
		{
			if (Dot(a.normal, b.normal) < 0.0f || std::abs(Dot(delta, a.normal)) > Epsilon)
			{
				return false;
			}

			// 両方の面で平行な軸を探し、その軸上で辺の間隔を調べる
			const Vec3 axisA[] = {a.u, a.v};
			const Vec3 axisB[] = {b.u, b.v};
			const float halfA[] = {a.halfU, a.halfV};
			const float halfB[] = {b.halfU, b.halfV};
			float longest = Epsilon;
			for (int i = 0; i < 2; ++i)
			{
				for (int j = 0; j < 2; ++j)
				{
					if (Length(Cross(axisA[i], axisB[j])) > ParallelEpsilon)
					{
						continue;
					}
					const float offset = Dot(delta, axisA[i]);
					const float separation = std::abs(offset) - halfA[i] - halfB[j];
					if (separation > Epsilon || separation < -PanelOverlap)
					{
						continue;
					}

					// 片方がもう片方に収まっている場合は継ぎ目にしない
					if (std::abs(offset) <= std::abs(halfA[i] - halfB[j]) + Epsilon)
					{
						continue;
					}

					// 辺に沿って両方の面が重なる区間を求める
					const Vec3 tangent = axisA[1 - i];
					const float along = Dot(delta, tangent);
					const float low = (std::max)(-halfA[1 - i], along - halfB[1 - j]);
					const float high = (std::min)(halfA[1 - i], along + halfB[1 - j]);
					if (high - low <= longest)
					{
						continue;
					}

					// 少し重なった壁では、重なりの真ん中を継ぎ目にする
					const float across = std::copysign(halfA[i] + separation * 0.5f, offset);
					const Vec3 edge = Add(a.center, Mul(axisA[i], across));
					start = Add(edge, Mul(tangent, low));
					end = Add(edge, Mul(tangent, high));
					longest = high - low;
				}
			}
			return longest > Epsilon;
		}
	}

	// 継ぎ目が見つかったら、両端をワールド座標で返す
	inline bool FindSeam(const Face& a, const Face& b, Vec3& start, Vec3& end)
	{
		using namespace contact_detail;
		const Vec3 delta = Sub(b.center, a.center);
		const Vec3 intersection = Cross(a.normal, b.normal);
		const float sine = Length(intersection);
		if (sine <= ParallelEpsilon)
		{
			return FindCoplanarSeam(a, b, delta, start, end);
		}

		// 床に壁が食い込んでいても、床の表面と壁の側面が交わる部分を継ぎ目にする
		const Vec3 dir = Mul(intersection, 1.0f / sine);
		const Vec3 origin = Mul(Cross(dir, a.normal), Dot(delta, b.normal) / sine);
		float low = -(std::numeric_limits<float>::max)();
		float high = (std::numeric_limits<float>::max)();
		if (!ClipFace(a, origin, dir, low, high) ||
			!ClipFace(b, Sub(origin, delta), dir, low, high))
		{
			return false;
		}

		start = Add(a.center, Add(origin, Mul(dir, low)));
		end = Add(a.center, Add(origin, Mul(dir, high)));
		return true;
	}
}
