#pragma once

#include "boxRipplePaths.h"
#include "floorRippleNetwork.h"
#include "surfaceRippleContact.h"
#include <array>
#include <queue>

// 着地した床や蹴った壁から、隣のブロックに波紋が届く経路を探す
namespace RippleSurface
{
	struct Block
	{
		std::array<Face, 6> faces;
	};

	namespace routing
	{
		// 面の縦横にはシェーダーと同じ軸を使う（YZ、ZX、XYの順）
		using Point = FloorRipple::Point;

		// 各面で使う波の中心、そこまで進んだ距離、波が広がる範囲
		struct Window
		{
			Point origin, left, right;
			float distance;

			// 床の途中に壁が立つ場合は、継ぎ目を越えた側だけを描く
			Point entry{};
			float entryOffset = 0;
		};
		namespace flat = FloorRipple::detail;
		constexpr float Eps = 0.0001f;

		// ワールド座標を、面の中心から見た横と縦の距離に直す
		inline Point Chart(const Face& face, Vec3 world)
		{
			const Vec3 d = Sub(world, face.center);
			return {Dot(d, face.u), Dot(d, face.v)};
		}

		// 継ぎ目の長さと向きを両側の面の座標で持つ
		struct Edge
		{
			size_t target;
			Point a, tangent, inward, nextA, nextTangent, nextInward;
			float length;
		};

		// 箱同士の接触判定に使う中心、軸、各軸の半分の長さを持つ
		struct Bounds
		{
			Vec3 center, axis[3];
			float half[3];
		};

		// 向かい合う面から、箱の中心と回転後の各軸を求める
		inline Bounds BoxBounds(const Block& block)
		{
			Bounds b{};
			b.center = Mul(Add(block.faces[0].center, block.faces[1].center), 0.5f);
			for (int i = 0; i < 3; ++i)
			{
				b.axis[i] = block.faces[i * 2].normal;
				b.half[i] = Dot(Sub(block.faces[i * 2].center, b.center), b.axis[i]);
			}
			return b;
		}

		// 指定した軸に箱を投影したときの半分の長さを求める
		inline float ProjectRadius(const Bounds& b, Vec3 axis)
		{
			return b.half[0] * std::abs(Dot(b.axis[0], axis)) +
				b.half[1] * std::abs(Dot(b.axis[1], axis)) +
				b.half[2] * std::abs(Dot(b.axis[2], axis));
		}

		// 2つの箱が波紋を渡せる広さで触れているか調べる
		inline bool Touch(const Bounds& a, const Bounds& b)
		{
			const Vec3 delta = Sub(b.center, a.center);
			Vec3 contactNormal{};

			// 箱の重なりを軸ごとに調べる。辺や角だけで触れている箱には波紋を渡さない
			auto overlaps = [&](Vec3 axis)
			{
				const float len = Length(axis);
				if (len < Eps)
				{
					return true;
				}
				axis = Mul(axis, 1.0f / len);
				const float depth = ProjectRadius(a, axis) + ProjectRadius(b, axis) -
					std::abs(Dot(delta, axis));
				if (depth < -Eps)
				{
					return false;
				}
				if (depth <= Eps)
				{
					if (Length(Cross(axis, contactNormal)) > 0.001f)
					{
						return false;
					}
					contactNormal = axis;
				}
				return true;
			};

			// それぞれの箱の3軸と、両方から1軸ずつ選んで外積を取った軸を調べる
			for (int i = 0; i < 3; ++i)
			{
				if (!overlaps(a.axis[i]) || !overlaps(b.axis[i]))
				{
					return false;
				}
			}
			for (auto u : a.axis)
			{
				for (auto v : b.axis)
				{
					if (!overlaps(Cross(u, v)))
					{
						return false;
					}
				}
			}
			return true;
		}

		// 点が回転した箱の内側にあるか調べる
		inline bool Inside(Vec3 point, const Bounds& b)
		{
			const Vec3 d = Sub(point, b.center);
			for (int i = 0; i < 3; ++i)
			{
				if (std::abs(Dot(d, b.axis[i])) >= b.half[i] - Eps)
				{
					return false;
				}
			}
			return true;
		}

		// 継ぎ目から次の面に入る向きを決める
		inline Point Inward(const Face& face, const Face& other, Point middle, Point tangent)
		{
			Point dir = flat::Left(tangent);

			// 辺を渡った波は隣の面の内側に進む。壁の根元では床に潜らない向きを選ぶ
			const bool onEdge = std::abs(middle.x) >= face.halfU - Eps ||
				std::abs(middle.z) >= face.halfV - Eps;
			const Point outside{Dot(other.normal, face.u), Dot(other.normal, face.v)};
			Point reference = outside;
			if (onEdge || flat::Length(outside) < Eps)
			{
				reference = flat::Scale(middle, -1.0f);
			}
			if (flat::Dot(dir, reference) < 0)
			{
				dir = flat::Scale(dir, -1.0f);
			}
			return dir;
		}

		// 波紋が通れる継ぎ目を探し、両側の面をつなぐ
		inline std::vector<std::vector<Edge>> Edges(
			const std::vector<Block>& blocks,
			Vec3 impact,
			float reach
		)
		{
			std::vector<std::vector<Edge>> links(blocks.size() * 6);
			std::vector<Bounds> bounds;
			for (const Block& b : blocks)
			{
				bounds.push_back(BoxBounds(b));
			}

			// 別のブロックにすっぽり埋まった面には波紋を通さない
			std::vector<bool> hidden(links.size());
			for (size_t i = 0; i < blocks.size(); ++i)
			{
				for (size_t f = 0; f < 6; ++f)
				{
					const Face& face = blocks[i].faces[f];
					const Vec3 outside = Add(face.center, Mul(face.normal, 0.002f));
					for (size_t j = 0; j < bounds.size(); ++j)
					{
						if (i == j || !Inside(outside, bounds[j]))
						{
							continue;
						}
						const Vec3 delta = Sub(face.center, bounds[j].center);
						bool covered = true;
						for (int k = 0; k < 3; ++k)
						{
							const Vec3 axis = bounds[j].axis[k];

							// 面を相手の箱の各軸に投影し、面の端まで収まるか調べる
							const float extent = std::abs(Dot(delta, axis)) +
								face.halfU * std::abs(Dot(face.u, axis)) +
								face.halfV * std::abs(Dot(face.v, axis));
							if (extent > bounds[j].half[k] + Eps)
							{
								covered = false;
								break;
							}
						}
						if (covered)
						{
							hidden[i * 6 + f] = true;
							break;
						}
					}
				}
			}

			// 隣り合う箱の面と、同じ箱で辺がつながる面を調べる
			for (size_t i = 0; i < blocks.size(); ++i)
			{
				for (size_t j = i; j < blocks.size(); ++j)
				{
					if (i != j && !Touch(bounds[i], bounds[j]))
					{
						continue;
					}
					for (size_t f = 0; f < 6; ++f)
					{
						size_t firstFace = 0;
						if (i == j)
						{
							// 同じ箱の面は、順番を入れ替えて二度調べない
							firstFace = f + 1;
						}
						for (size_t g = firstFace; g < 6; ++g)
						{
							if (hidden[i * 6 + f] || hidden[j * 6 + g])
							{
								continue;
							}
							Vec3 a{}, b{};
							const Face& from = blocks[i].faces[f];
							const Face& to = blocks[j].faces[g];
							if (!FindSeam(from, to, a, b))
							{
								continue;
							}
							const float length = Length(Sub(b, a));
							const Vec3 direction = Mul(Sub(b, a), 1.0f / length);

							// 継ぎ目の一番近いところにも波が届かないなら、次の組を調べる
							const float nearest = (std::max)(
								0.0f,
								(std::min)(length, Dot(Sub(impact, a), direction))
							);
							if (Length(Sub(Add(a, Mul(direction, nearest)), impact)) > reach)
							{
								continue;
							}

							const Vec3 middle = Mul(Add(a, b), 0.5f);
							const Point ta{Dot(direction, from.u), Dot(direction, from.v)};
							const Point tb{Dot(direction, to.u), Dot(direction, to.v)};
							const Point inA = Inward(from, to, Chart(from, middle), ta);
							const Point inB = Inward(to, from, Chart(to, middle), tb);
							if (i != j)
							{
								// 継ぎ目を越えた先が隣の箱に埋まっていたら、波を渡さない
								auto buried =
									[&](const Face& face, Point inward, const Bounds& other)
								{
									const Vec3 step =
										Add(Mul(face.u, inward.x), Mul(face.v, inward.z));
									return Inside(
										Add(middle,
											Add(Mul(step, 0.003f), Mul(face.normal, 0.001f))),
										other
									);
								};
								if (buried(from, inA, bounds[j]) || buried(to, inB, bounds[i]))
								{
									continue;
								}
							}

							// 波紋が床から壁へも、壁から床へも渡れるようにする
							const Point pa = Chart(from, a), pb = Chart(to, a);
							links[i * 6 + f].push_back(
								{j * 6 + g, pa, ta, inA, pb, tb, inB, length}
							);
							links[j * 6 + g].push_back(
								{i * 6 + f, pb, tb, inB, pa, ta, inA, length}
							);
						}
					}
				}
			}
			return links;
		}

		// 波が継ぎ目のどこを通れるか、そこまでどれだけ進むか
		struct Front
		{
			float lo, hi, along, height, prefix;

			// これまでの距離に、展開した波の中心から継ぎ目上の点までの距離を足す
			float At(float s) const
			{
				return prefix + std::hypot(s - along, height);
			}
		};

		// 継ぎ目の一部にでも、これまでより短い距離で波紋が届くか調べる
		inline bool Improves(const Front& front, std::vector<Front>& prior)
		{
			// 継ぎ目の同じ位置まで、どの経路がいちばん短いか比べる
			auto betterAt = [&](float s)
			{
				const float d = front.At(s);
				for (const Front& old : prior)
				{
					if (s >= old.lo - Eps && s <= old.hi + Eps && old.At(s) <= d + Eps)
					{
						return false;
					}
				}
				return true;
			};

			// 継ぎ目の中央と端では先に届く経路が変わるので、複数の位置で距離を比べる
			bool better = betterAt((std::max)(front.lo, (std::min)(front.hi, front.along)));
			for (int i = 0; i <= 8 && !better; ++i)
			{
				better = betterAt(front.lo + (front.hi - front.lo) * i / 8.0f);
			}
			if (better)
			{
				prior.push_back(front);
			}
			return better;
		}

		// 四隅すべてに届けば、この経路だけで面全体を覆える
		inline bool CoversFace(const Window& w, const Face& face)
		{
			for (float u : {-face.halfU, face.halfU})
			{
				for (float v : {-face.halfV, face.halfV})
				{
					const Point p{u, v}, d = flat::Sub(p, w.origin);
					if (flat::Dot(w.entry, p) < w.entryOffset - Eps ||
						flat::Dot(w.left, d) < -Eps || flat::Dot(w.right, d) < -Eps)
					{
						return false;
					}
				}
			}
			return true;
		}

		// 次に波紋が届く面と、そこまでの経路
		struct Arrival
		{
			size_t face, from;
			Window wave;
			float nearest;
		};

		struct Earlier
		{
			// 短い距離で波が届く面から順に調べる
			bool operator()(const Arrival& a, const Arrival& b) const
			{
				return a.nearest > b.nearest;
			}
		};

		// 波の中心と広がる範囲を、シェーダーが読む順に並べる
		inline BoxRipple::Window Pack(const Window& w)
		{
			return {
				w.origin.x,
				w.origin.z,
				w.left.x,
				w.left.z,
				w.right.x,
				w.right.z,
				w.distance,
				0.0f,
				w.entry.x,
				w.entry.z,
				w.entryOffset,
				0.0f
			};
		}

		// 波が早く届く面から調べるため、面のいちばん近いところまでの距離を求める
		inline float ClosestDistance(const Window& w, const Face& face)
		{
			return w.distance +
				std::hypot(
					   (std::max)(0.0f, std::abs(w.origin.x) - face.halfU),
					   (std::max)(0.0f, std::abs(w.origin.z) - face.halfV)
				);
		}
	}

	// 着地した面や蹴った壁から継ぎ目をたどり、どの面まで波が届くか調べる
	inline std::vector<BoxRipple::PathSet> Trace(
		const std::vector<Block>& blocks,
		int sourceFace,
		Vec3 impact,
		float reach
	)
	{
		using namespace routing;
		std::vector<BoxRipple::PathSet> out(blocks.size());
		if (blocks.size() < 2 || sourceFace < 0 || sourceFace >= 6 || !(reach > 0))
		{
			return out;
		}

		// 面をつなぐ継ぎ目と、継ぎ目を通過した経路の記録を用意する
		const auto links = Edges(blocks, impact, reach);
		std::vector<std::vector<std::vector<Front>>> passed(links.size());
		for (size_t i = 0; i < links.size(); ++i)
		{
			passed[i].resize(links[i].size());
		}
		std::vector<std::vector<Window>> arrivals(links.size());
		std::priority_queue<Arrival, std::vector<Arrival>, Earlier> pending;

		// 波が届く距離にある面だけを次に調べる
		auto push = [&](size_t id, size_t from, const Window& w, float distance)
		{
			if (distance <= reach)
			{
				pending.push({id, from, w, distance});
			}
		};
		push(
			sourceFace,
			links.size(),
			{Chart(blocks[0].faces[sourceFace], impact), {}, {}, 0},
			0
		);
		while (!pending.empty())
		{
			const Arrival visit = pending.top();
			pending.pop();
			const Face& face = blocks[visit.face / 6].faces[visit.face % 6];
			auto& facePaths = arrivals[visit.face];
			const Window& w = visit.wave;

			// 同じ範囲にもっと早く波が届くなら、遠回りの経路は使わない
			bool dominated = false;
			for (const Window& old : facePaths)
			{
				if (old.distance + flat::Length(flat::Sub(old.origin, w.origin)) <=
						w.distance + Eps &&
					(CoversFace(old, face) ||
					 (flat::Length(flat::Sub(old.origin, w.origin)) < Eps &&
					  flat::Length(flat::Sub(old.left, w.left)) < Eps &&
					  flat::Length(flat::Sub(old.right, w.right)) < Eps &&
					  flat::Length(flat::Sub(old.entry, w.entry)) < Eps &&
					  std::abs(old.entryOffset - w.entryOffset) < Eps)))
				{
					dominated = true;
					break;
				}
			}
			if (dominated)
			{
				continue;
			}
			facePaths.push_back(w);
			for (size_t n = 0; n < links[visit.face].size(); ++n)
			{
				const Edge& edge = links[visit.face][n];
				if (edge.target == visit.from)
				{
					continue;
				}

				// 継ぎ目に沿う距離と垂直距離から、波が入口の手前にあるか調べる
				const Point rel = flat::Sub(w.origin, edge.a);
				const float height = flat::Dot(rel, edge.inward);
				if (height < -Eps)
				{
					continue;
				}
				const float along = flat::Dot(rel, edge.tangent);
				Point a = flat::Scale(rel, -1);
				Point b = flat::Add(a, flat::Scale(edge.tangent, edge.length));
				float lo = 0, hi = 1;
				if (!flat::Clip(w.left, a, b, lo, hi) || !flat::Clip(w.right, a, b, lo, hi))
				{
					continue;
				}

				// 壁キックで床が先に光らないように、直前の継ぎ目を越えた部分だけを残す
				const Point fromEntry = flat::Sub(edge.a, flat::Scale(w.entry, w.entryOffset));
				if (!flat::Clip(
						w.entry,
						fromEntry,
						flat::Add(fromEntry, flat::Scale(edge.tangent, edge.length)),
						lo,
						hi
					))
				{
					continue;
				}
				const Front front{
					lo * edge.length,
					hi * edge.length,
					along,
					(std::max)(0.0f, height),
					w.distance
				};
				const float nearest =
					front.At((std::max)(front.lo, (std::min)(front.hi, along)));
				if (nearest > reach || !Improves(front, passed[visit.face][n]))
				{
					continue;
				}

				// 継ぎ目に沿った距離を、次の面の座標に変換する
				auto nextPoint = [&](float s)
				{
					return flat::Add(edge.nextA, flat::Scale(edge.nextTangent, s));
				};
				const float entryOffset = flat::Dot(edge.nextInward, edge.nextA);

				// 角を回っても輪がつながるように、そこまで進んだ距離を次の面に引き継ぐ
				if (front.lo <= Eps)
				{
					push(
						edge.target,
						visit.face,
						{edge.nextA, {}, {}, front.At(0), edge.nextInward, entryOffset},
						front.At(0)
					);
				}
				if (edge.length - front.hi <= Eps)
				{
					push(
						edge.target,
						visit.face,
						{nextPoint(edge.length),
						 {},
						 {},
						 front.At(edge.length),
						 edge.nextInward,
						 entryOffset},
						front.At(edge.length)
					);
				}

				// 2枚の面を平らに開いて波の中心を移し、継ぎ目を通って届く範囲を求める
				Window next{
					flat::Sub(nextPoint(along), flat::Scale(edge.nextInward, front.height)),
					{},
					{},
					w.distance,
					edge.nextInward,
					entryOffset
				};
				if (front.height <= Eps)
				{
					if (along < front.lo - Eps || along > front.hi + Eps)
					{
						continue;
					}
					next.left = edge.nextInward;
				}
				else
				{
					a = flat::Sub(nextPoint(front.lo), next.origin);
					b = flat::Sub(nextPoint(front.hi), next.origin);
					if (flat::Cross(a, b) < 0)
					{
						std::swap(a, b);
					}
					next.left = flat::Scale(flat::Left(a), 1.0f / flat::Length(a));
					next.right = flat::Scale(flat::Left(b), -1.0f / flat::Length(b));
				}
				push(edge.target, visit.face, next, nearest);
			}
		}

		// ブロックごとに、各面へ波が届く順に描画用の経路を選ぶ
		for (size_t i = 1; i < blocks.size(); ++i)
		{
			std::array<unsigned, 6> counts{};
			for (size_t f = 0; f < 6; ++f)
			{
				auto& ws = arrivals[i * 6 + f];
				const Face& face = blocks[i].faces[f];
				std::stable_sort(
					ws.begin(),
					ws.end(),
					[&](const Window& a, const Window& b)
					{
						return ClosestDistance(a, face) < ClosestDistance(b, face);
					}
				);
			}

			// ひとつの面でバッファが埋まらないように、各面から1件ずつ選ぶ
			unsigned used = 0;
			for (unsigned layer = 0; used < BoxRipple::MaxWindows; ++layer)
			{
				const unsigned before = used;
				for (size_t f = 0; f < 6 && used < BoxRipple::MaxWindows; ++f)
				{
					if (arrivals[i * 6 + f].size() > layer)
					{
						++counts[f];
						++used;
					}
				}
				if (used == before)
				{
					break;
				}
			}

			// 面ごとの経路をまとめ、シェーダーが参照する先頭位置と件数を記録する
			unsigned offset = 0;
			for (size_t f = 0; f < 6; ++f)
			{
				out[i].faces[f] = {offset, counts[f], 0, 0};
				for (unsigned j = 0; j < counts[f]; ++j)
				{
					out[i].windows[offset++] = Pack(arrivals[i * 6 + f][j]);
				}
			}
		}
		return out;
	}
}
