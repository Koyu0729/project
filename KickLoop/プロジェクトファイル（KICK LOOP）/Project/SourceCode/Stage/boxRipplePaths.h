#pragma once

#include <algorithm>
#include <cmath>

// 箱の面を平らに開き、波紋が辺を回って届くまでの距離を求める
namespace BoxRipple
{
	// この面に届く経路の先頭と件数
	struct FacePaths
	{
		unsigned int offset, count, pad0, pad1;
	};

	// 面を平らに開いたときの波の中心と、波を描く範囲をシェーダーに渡す
	struct Window
	{
		float imageX, imageY, leftX, leftY, rightX, rightY, pad0, pad1;
		float entryX{}, entryY{}, entryOffset{}, reserved{};
	};

	// 1面から同じ面を2回通らずに進む経路は最大133通り
	constexpr int MaxWindows = 192;

	// 1回の波紋に使う6面分の描画データをまとめる
	struct PathSet
	{
		FacePaths faces[6];
		Window windows[MaxWindows];
	};

	static_assert(sizeof(FacePaths) == 16 && sizeof(Window) == 48, "PS b6 layout");

	// 面はX・Y・Z軸の順に並び、各軸の正側が偶数、負側が奇数。
	inline int FaceIndex(int axis, float normalComponent)
	{
		int positiveFace = axis * 2;
		if (normalComponent < 0.0f)
		{
			return positiveFace + 1;
		}
		return positiveFace;
	}

	inline float FaceSign(int face)
	{
		if (face % 2 == 0)
		{
			return 1.0f;
		}
		return -1.0f;
	}

	namespace detail
	{
		struct Point
		{
			float xyz[3];
		};

		struct Vec2
		{
			float x, y;
		};

		// 面上で波紋が通れる角度を左右の境界で表す
		struct Gate
		{
			Vec2 left{}, right{};
		};

		constexpr float Epsilon = 0.00001f;

		// 2点間の向きを、指定した面の2軸で表す
		inline Vec2 Direction(const Point& a, const Point& b, int axis)
		{
			int u = (axis + 1) % 3, v = (axis + 2) % 3;
			return {b.xyz[u] - a.xyz[u], b.xyz[v] - a.xyz[v]};
		}

		// 面上の2つのベクトルの内積を求める
		inline float Dot(Vec2 a, Vec2 b)
		{
			return a.x * b.x + a.y * b.y;
		}

		// 辺のうち、波が通れる部分だけを残す
		inline bool Clip(Vec2 normal, Vec2 a, Vec2 b, float& lo, float& hi)
		{
			float da = Dot(normal, a), db = Dot(normal, b);
			if (da < -Epsilon && db < -Epsilon)
			{
				return false;
			}
			if (da < -Epsilon)
			{
				lo = (std::max)(lo, da / (da - db));
			}
			if (db < -Epsilon)
			{
				hi = (std::min)(hi, da / (da - db));
			}
			return lo <= hi;
		}

		// 展開した波の中心から辺の両端へ線を引き、隣の面で輪を描く範囲を決める
		inline bool EntryGate(Vec2 a, Vec2 b, float edgeDistance, Gate& gate)
		{
			// 波紋が辺の上で始まるときは、そこから隣の面にも広がる
			if (edgeDistance <= Epsilon)
			{
				return Dot(a, b) <= Epsilon * Epsilon;
			}
			float cross = a.x * b.y - a.y * b.x;
			if (cross < 0.0f)
			{
				std::swap(a, b);
			}
			float la = std::sqrt(Dot(a, a)), lb = std::sqrt(Dot(b, b));
			if (la == 0.0f || lb == 0.0f)
			{
				return false;
			}
			gate.left = {-a.y / la, a.x / la};
			gate.right = {b.y / lb, -b.x / lb};
			return true;
		}

		// 箱の面を順に開きながら、波紋が通れる経路を記録する
		inline void Unfold(
			const float half[3],
			int face,
			int target,
			unsigned int visited,
			Point image,
			Gate gate,
			PathSet& paths,
			unsigned int& count
		)
		{
			int axis = face / 2;

			// 目的の面に着いたら、この経路の波の中心と境界を保存する
			if (face == target)
			{
				paths.windows[count++] = {
					image.xyz[(axis + 1) % 3],
					image.xyz[(axis + 2) % 3],
					gate.left.x,
					gate.left.y,
					gate.right.x,
					gate.right.y,
					0.0f,
					0.0f
				};
				return;
			}

			const float sign = FaceSign(face);
			for (int next = 0; next < 6; ++next)
			{
				int nextAxis = next / 2;
				if (nextAxis == axis || (visited & (1u << next)))
				{
					continue;
				}
				const float nextSign = FaceSign(next);
				float edgeDistance = half[nextAxis] - nextSign * image.xyz[nextAxis];
				if (edgeDistance < -Epsilon)
				{
					continue;
				}

				// 2つの面が接する辺のうち、前の面から波が届く部分を探す
				int edgeAxis = 3 - axis - nextAxis;
				Point a{}, b{};
				a.xyz[axis] = b.xyz[axis] = sign * half[axis];
				a.xyz[nextAxis] = b.xyz[nextAxis] = nextSign * half[nextAxis];
				a.xyz[edgeAxis] = -half[edgeAxis];
				b.xyz[edgeAxis] = half[edgeAxis];
				Vec2 da = Direction(image, a, axis), db = Direction(image, b, axis);
				float lo = 0.0f, hi = 1.0f;
				if (!Clip(gate.left, da, db, lo, hi) || !Clip(gate.right, da, db, lo, hi))
				{
					continue;
				}
				a.xyz[edgeAxis] = (2.0f * lo - 1.0f) * half[edgeAxis];
				b.xyz[edgeAxis] = (2.0f * hi - 1.0f) * half[edgeAxis];

				// 辺をまたいでも輪がつながるように、隣の面から見た波の中心を求める
				Point nextImage = image;
				nextImage.xyz[axis] = sign * (half[axis] + edgeDistance);
				nextImage.xyz[nextAxis] = nextSign * half[nextAxis];
				Gate nextGate{};
				if (EntryGate(
						Direction(nextImage, a, nextAxis),
						Direction(nextImage, b, nextAxis),
						edgeDistance,
						nextGate
					))
				{
					Unfold(
						half,
						next,
						target,
						visited | (1u << next),
						nextImage,
						nextGate,
						paths,
						count
					);
				}
			}
		}
	}

	// 触れた面の法線から面番号を選び、そこから6面への経路を作る
	inline void BuildPaths(
		PathSet& paths,
		const float center[3],
		const float normal[3],
		const float half[3]
	)
	{
		int axis = 0;
		if (std::abs(normal[1]) > std::abs(normal[0]))
		{
			axis = 1;
		}
		if (std::abs(normal[2]) > std::abs(normal[axis]))
		{
			axis = 2;
		}
		const int source = FaceIndex(axis, normal[axis]);
		detail::Point image{{center[0], center[1], center[2]}};
		unsigned int count = 0;
		for (int face = 0; face < 6; ++face)
		{
			unsigned int start = count;
			detail::Unfold(half, source, face, 1u << source, image, {}, paths, count);
			paths.faces[face] = {start, count - start, 0, 0};
		}
	}
}
