#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// BGMの低音を先に測っておき、今鳴っているところの強さを返す。
class BgmBassMeter
{
public:
	// 曲が変わったら前の記録を消し、新しい曲に合わせてフィルターを作り直す。
	void Reset(int rate)
	{
		*this = BgmBassMeter{};
		SetRate(rate);
	}

	// 曲のサンプリング周波数に合わせて、フィルターとメーターの反応を調整する。
	void SetRate(int rate)
	{
		if (rate == m_Rate || rate < 1000)
		{
			return;
		}
		m_Rate = rate;

		// 32～125Hzの低音を測るため、その範囲の外の音を弱める。
		m_HighPass = MakeFilter(32.0f, rate, true);
		m_LowPass = MakeFilter(125.0f, rate, false);

		// 1ブロックの長さに合わせて、メーターが上がる速さと下がる速さを決める。
		const float blockTime = float(BlockSize) / rate;
		m_PeakDecay = std::exp(-blockTime / 3.0f);
		m_BedResponse = 1.0f - std::exp(-blockTime / 0.28f);
		m_Attack = 1.0f - std::exp(-blockTime / 0.012f);
		m_Release = 1.0f - std::exp(-blockTime / 0.095f);
	}

	// 左右の音から低音を取り出し、1ブロックずつ強さを記録する。
	template <typename Sample>
	void Measure(void* const* pcm, int channelCount, int frames, float toUnit)
	{
		const int channels = (std::min)(channelCount, 2);
		if (channels < 1)
		{
			return;
		}
		for (int i = 0; i < frames; ++i)
		{
			// 左右を別々にフィルターに通し、低音の二乗値を平均する。
			float energy = 0.0f;
			for (int ch = 0; ch < channels; ++ch)
			{
				const float input =
					static_cast<const Sample*>(pcm[ch])[i] * toUnit;
				const float bass = m_LowPassHistory[ch].Step(
					m_HighPassHistory[ch].Step(input, m_HighPass),
					m_LowPass
				);
				energy += bass * bass;
			}
			m_Energy += energy / channels;
			if (++m_Frames == BlockSize)
			{
				FinishBlock();
			}
		}
	}

	// 今の再生位置の低音を記録から取り出す。
	float AtSample(std::int64_t played) const
	{
		if (played <= 0 || m_Written == 0)
		{
			return 0.0f;
		}
		const auto block =
			(std::min)((played - 1) / BlockSize, m_Written - 1);
		if (m_Written - block > HistorySize)
		{
			return 0.0f;
		}
		return m_History[block % HistorySize];
	}

private:
	// 何サンプルずつ低音を測るかと、何回分の記録を残すか。
	static constexpr int BlockSize = 256;
	static constexpr int HistorySize = 512;

	// 2次フィルターの入力側と出力側の係数。
	struct Coefficients
	{
		float b0, b1, b2, a1, a2;
	};

	// 左右の音を別々に計算するため、それぞれの前回の値を覚えておく。
	struct FilterHistory
	{
		float z1 = 0.0f, z2 = 0.0f;

		// 音を1サンプルだけフィルターに通し、次の計算に使う値を残す。
		float Step(float x, const Coefficients& c)
		{
			const float y = c.b0 * x + z1;
			z1 = c.b1 * x - c.a1 * y + z2;
			z2 = c.b2 * x - c.a2 * y;
			return y;
		}
	};

	// 指定した周波数より上か下の音を弱めるフィルターを作る。
	static Coefficients MakeFilter(float hz, int rate, bool highPass)
	{
		const float k = std::tan(3.14159265f * hz / rate);
		const float norm = 1.0f / (1.0f + 1.41421356f * k + k * k);
		float gain;
		float middleTap;
		if (highPass)
		{
			gain = norm;
			middleTap = -2.0f * gain;
		}
		else
		{
			gain = k * k * norm;
			middleTap = 2.0f * gain;
		}
		return {
			gain,
			middleTap,
			gain,
			2.0f * (k * k - 1.0f) * norm,
			(1.0f - 1.41421356f * k + k * k) * norm
		};
	}

	// 測った低音に合わせて、画面をどれだけ光らせるか決めておく。
	void FinishBlock()
	{
		// ブロックの実効値を求め、直近のピークを基準に音の強さをそろえる。
		const float rms = std::sqrt(m_Energy / BlockSize);
		m_Peak = (std::max)(rms, m_Peak * m_PeakDecay);
		const float reference = (std::max)(0.14f, m_Peak);

		// キックに合わせて光るように、低音が急に強くなった分を大きく拾う。
		const float body =
			(std::min)(1.0f, (std::max)(0.0f, rms - .009f) / reference);
		const float onset = (std::min)(
			1.0f,
			(std::max)(0.0f, rms - .92f * m_Bed - .009f) / (.48f * reference)
		);
		const float target = .32f * body + .68f * onset;
		float response = m_Release;
		if (target > m_Level)
		{
			response = m_Attack;
		}
		m_Level += (target - m_Level) * response;
		m_Bed += (rms - m_Bed) * m_BedResponse;

		// 一番古い記録を上書きし、次のブロックを測り始める。
		m_History[m_Written++ % HistorySize] = m_Level;
		m_Frames = 0;
		m_Energy = 0.0f;
	}

	// 低音を取り出す2つのフィルターと、左右のチャンネルごとの状態。
	Coefficients m_HighPass{}, m_LowPass{};
	FilterHistory m_HighPassHistory[2]{}, m_LowPassHistory[2]{};

	// 現在のサンプリング周波数、集計中のサンプル数、低音の強さの計算に使う値。
	int m_Rate = 0, m_Frames = 0;
	float m_Energy = 0, m_Bed = 0, m_Peak = 0, m_Level = 0;
	float m_PeakDecay = 0, m_BedResponse = 0, m_Attack = 0, m_Release = 0;

	// これまでに測ったブロック数と、ブロックごとの低音の強さ。
	std::int64_t m_Written = 0;
	float m_History[HistorySize]{};
};
