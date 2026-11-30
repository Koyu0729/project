#pragma once
#include <cmath>
#include <cstdint>

// 床と障害物の波紋を同じフレームで進める
namespace SurfaceRipple
{
	// 波紋が届く距離から、消えるまでの秒数を決める
	inline float Duration(float reach)
	{
		return (0.8f / 1.5f) * std::sqrt(reach / 12.0f);
	}

	// 床と障害物の波紋が同時に広がるように、同じフレーム番号を使う
	inline std::uint64_t& ActiveUpdate()
	{
		static std::uint64_t frame = 0;
		return frame;
	}

	struct SceneUpdate
	{
		// シーンの更新開始時にフレーム番号を進める
		SceneUpdate()
		{
			static std::uint64_t next = 0;
			ActiveUpdate() = ++next;
		}

		// シーンの更新が終わったら、共有しているフレーム番号を0に戻す
		~SceneUpdate()
		{
			ActiveUpdate() = 0;
		}
	};
}
