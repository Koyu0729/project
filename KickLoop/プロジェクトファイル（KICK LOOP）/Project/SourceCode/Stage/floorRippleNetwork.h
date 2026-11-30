#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <vector>

// 同じ高さで接している床を、ワールド座標のXZ平面でたどる
namespace FloorRipple
{
	struct Point
	{
		float x, z;
	};

	// 床の外周を4つの頂点で表す
	struct Tile
	{
		Point corners[4];
	};

	// 波の中心、通れる角度、中心までに進んだ距離を持つ
	struct Window
	{
		Point origin, left, right;
		float distance;
	};

	using Paths = std::vector<std::vector<Window>>;

	namespace detail
	{
		constexpr float Epsilon = 0.0001f;

		// 平面上の2つのベクトルを足す
		inline Point Add(Point a, Point b)
		{
			return {a.x + b.x, a.z + b.z};
		}

		// 平面上の2点の差を求める
		inline Point Sub(Point a, Point b)
		{
			return {a.x - b.x, a.z - b.z};
		}

		// 平面上のベクトルに倍率をかける
		inline Point Scale(Point a, float k)
		{
			return {a.x * k, a.z * k};
		}

		// 平面上の2つのベクトルの内積を求める
		inline float Dot(Point a, Point b)
		{
			return a.x * b.x + a.z * b.z;
		}

		// 2次元の外積を求める。符号で左右のどちらに曲がるかが分かる
		inline float Cross(Point a, Point b)
		{
			return a.x * b.z - a.z * b.x;
		}

		// 平面上のベクトルの長さを求める
		inline float Length(Point a)
		{
			return std::sqrt(Dot(a, a));
		}

		// ベクトルを左に90度回す
		inline Point Left(Point a)
		{
			return {-a.z, a.x};
		}

		// 波紋が広がる左右の境界の間に点があるか調べる
		inline bool Visible(const Window& w, Point p)
		{
			Point d = Sub(p, w.origin);
			return Dot(w.left, d) >= -Epsilon && Dot(w.right, d) >= -Epsilon;
		}

		// 隣の床の番号と、そこへ渡る辺の両端を持つ
		struct Portal
		{
			size_t other;
			Point a, b;
		};

		// 床の上で波が広がり始める位置と、そこまでに進んだ距離を持つ
		struct Site
		{
			size_t tile;
			Point point;
			float distance;
		};

		// 今いる床、ひとつ前の床、この経路で波が届く範囲
		struct Visit
		{
			size_t tile, from;
			Window window;
		};

		using Links = std::vector<std::vector<Portal>>;

		// 床同士が接する辺を探す。角だけが触れている床には波紋を渡さない
		inline bool SharedEdge(const Tile& t, const Tile& u, Point& a, Point& b)
		{
			for (int i = 0; i < 4; ++i)
			{
				Point start = t.corners[i], edge = Sub(t.corners[(i + 1) % 4], start);
				float length = Length(edge);
				if (length <= Epsilon)
				{
					continue;
				}
				Point unit = Scale(edge, 1.0f / length);
				for (int j = 0; j < 4; ++j)
				{
					Point c = Sub(u.corners[j], start), d = Sub(u.corners[(j + 1) % 4], start);
					if (std::abs(Cross(unit, c)) > Epsilon ||
						std::abs(Cross(unit, d)) > Epsilon)
					{
						continue;
					}

					// 2つの床が共通の辺を挟んで反対側にあるか調べる
					Point inT = Sub(t.corners[(i + 2) % 4], start),
						  inU = Sub(u.corners[(j + 2) % 4], start);
					if (Cross(unit, inT) * Cross(unit, inU) >= 0.0f)
					{
						continue;
					}
					float s = Dot(c, unit), e = Dot(d, unit);
					if (s > e)
					{
						std::swap(s, e);
					}
					s = (std::max)(s, 0.0f);
					e = (std::min)(e, length);
					if (e - s <= Epsilon)
					{
						continue;
					}
					a = Add(start, Scale(unit, s));
					b = Add(start, Scale(unit, e));

					// 今いる床が辺の左側にくるように、両端を並べる
					if (Cross(unit, inT) < 0.0f)
					{
						std::swap(a, b);
					}
					return true;
				}
			}
			return false;
		}

		// 線分のうち、境界の内側にある部分だけを残す
		inline bool Clip(Point n, Point a, Point b, float& lo, float& hi)
		{
			float da = Dot(n, a), db = Dot(n, b);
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
			return hi - lo > 0.000001f;
		}

		// 床の4つの角がすべて波紋の届く範囲に入るか調べる
		inline bool Covers(const Window& window, const Tile& tile)
		{
			for (Point corner : tile.corners)
			{
				if (!Visible(window, corner))
				{
					return false;
				}
			}
			return true;
		}

		// 波紋が届かないほど遠い床は先に外す
		inline bool NearTile(const Tile& tile, Point origin, float reach)
		{
			Point low = tile.corners[0], high = low;
			for (Point c : tile.corners)
			{
				low.x = (std::min)(low.x, c.x);
				low.z = (std::min)(low.z, c.z);
				high.x = (std::max)(high.x, c.x);
				high.z = (std::max)(high.z, c.z);
			}
			Point closest{
				(std::max)(low.x, (std::min)(origin.x, high.x)),
				(std::max)(low.z, (std::min)(origin.z, high.z))
			};
			return Length(Sub(closest, origin)) <= reach;
		}
	}

	// 着地点から床の継ぎ目をたどり、床ごとに波紋の経路を求める
	inline Paths Trace(const std::vector<Tile>& tiles, size_t source, Point impact, float reach)
	{
		using namespace detail;
		Paths paths(tiles.size());
		if (source >= tiles.size() || !(reach > 0.0f))
		{
			return paths;
		}

		// 波紋が届く範囲の床を集め、継ぎ目をどちらからでも渡れるようにつなぐ
		Links links(tiles.size());
		std::vector<size_t> nearby;
		for (size_t i = 0; i < tiles.size(); ++i)
		{
			if (NearTile(tiles[i], impact, reach))
			{
				nearby.push_back(i);
			}
		}
		for (size_t i = 0; i < nearby.size(); ++i)
		{
			for (size_t j = i + 1; j < nearby.size(); ++j)
			{
				size_t from = nearby[i], to = nearby[j];
				Point a{}, b{};
				if (!SharedEdge(tiles[from], tiles[to], a, b))
				{
					continue;
				}
				links[from].push_back({to, a, b});
				links[to].push_back({from, b, a});
			}
		}

		// 角を回るときは、角までの距離を引き継いでそこから波を広げる
		std::vector<Site> sites;
		using Item = std::pair<float, size_t>;
		std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pending;

		// 同じ角までの近道が見つかったら、そちらを先に調べる
		auto offer = [&](size_t tile, Point point, float distance)
		{
			if (distance >= reach)
			{
				return;
			}
			for (size_t i = 0; i < sites.size(); ++i)
			{
				if (sites[i].tile != tile || Length(Sub(sites[i].point, point)) > Epsilon)
				{
					continue;
				}
				if (distance + Epsilon < sites[i].distance)
				{
					sites[i].distance = distance;
					pending.push({distance, i});
				}
				return;
			}
			pending.push({distance, sites.size()});
			sites.push_back({tile, point, distance});
		};
		offer(source, impact, 0.0f);
		while (!pending.empty())
		{
			Item item = pending.top();
			pending.pop();
			Site site = sites[item.second];
			if (item.first != site.distance)
			{
				continue;
			}
			std::queue<Visit> visits;
			visits.push({site.tile, tiles.size(), {site.point, {}, {}, site.distance}});

			// 同じ位置から広がる波が、辺のどこを通ったか覚えておく
			using Interval = std::pair<float, float>;
			std::vector<std::vector<std::vector<Interval>>> seen(tiles.size());
			for (size_t n : nearby)
			{
				seen[n].resize(links[n].size());
			}
			while (!visits.empty())
			{
				Visit v = visits.front();
				visits.pop();

				// 床全体にもっと短い経路で届くなら、遠回りの経路は使わない
				auto& accepted = paths[v.tile];
				bool dominated = false;
				for (const Window& old : accepted)
				{
					if (old.distance + Length(Sub(old.origin, site.point)) <=
							site.distance + Epsilon &&
						Covers(old, tiles[v.tile]))
					{
						dominated = true;
						break;
					}
				}
				if (!dominated)
				{
					accepted.push_back(v.window);
				}

				for (size_t k = 0; k < links[v.tile].size(); ++k)
				{
					const Portal& p = links[v.tile][k];
					if (p.other == v.from)
					{
						continue;
					}
					Point edge = Sub(p.b, p.a), a = Sub(p.a, site.point),
						  b = Sub(p.b, site.point);
					float side = Cross(edge, Sub(site.point, p.a)) / Length(edge);
					if (side < -Epsilon)
					{
						continue;
					}

					// 前の継ぎ目を抜けた波が、次の辺のどこまで届くか調べる
					float lo = 0.0f, hi = 1.0f;
					if (!Clip(v.window.left, a, b, lo, hi) ||
						!Clip(v.window.right, a, b, lo, hi))
					{
						continue;
					}
					auto& intervals = seen[v.tile][k];
					bool covered = false;
					for (const Interval& span : intervals)
					{
						if (lo >= span.first - 0.000001f && hi <= span.second + 0.000001f)
						{
							covered = true;
							break;
						}
					}
					if (covered)
					{
						continue;
					}
					intervals.push_back({lo, hi});
					if (lo <= 0.000001f)
					{
						offer(p.other, p.a, site.distance + Length(a));
					}
					if (hi >= 0.999999f)
					{
						offer(p.other, p.b, site.distance + Length(b));
					}

					// 隣の床でも波の中心はそのままにして、継ぎ目を通れる向きだけを残す
					Window next{site.point, {}, {}, site.distance};
					a = Add(a, Scale(edge, lo));
					b = Sub(b, Scale(edge, 1.0f - hi));
					if (side <= Epsilon)
					{
						if (Dot(a, b) > Epsilon * Epsilon)
						{
							continue;
						}
					}
					else
					{
						if (Cross(a, b) < 0.0f)
						{
							std::swap(a, b);
						}
						next.left = Scale(Left(a), 1.0f / Length(a));
						next.right = Scale(Left(b), -1.0f / Length(b));
					}
					visits.push({p.other, v.tile, next});
				}
			}
		}
		return paths;
	}
}
