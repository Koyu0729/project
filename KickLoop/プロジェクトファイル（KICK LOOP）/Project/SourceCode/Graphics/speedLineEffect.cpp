#include "speedLineEffect.h"

#include <algorithm>

namespace
{
	// 走る速さやブーストに合わせて、線の濃さを変えるための値
	constexpr float AppearSpeedRate = 0.08f;
	constexpr float MaxRunAlpha = 0.25f;
	constexpr float MinRunAlpha = 0.10f;
	constexpr float MaxBoostAlpha = 0.40f;
	constexpr float BoostPulse = 0.45f;
	constexpr float BoostDecayPerTick = 0.06f;
	constexpr float AlphaResponsePerTick = 0.08f;
	constexpr float SlowdownResponsePerTick = 1.0f / 7.0f;
	constexpr float MaxAlphaLimit = 0.70f;
}

// 画面全体に速度線を描くための板を用意し、最初は非表示にする
void SpeedLineEffect::Init()
{
	CreateQuad("shader\\speedLinePS.cso");
	UpdateRectQuad({0, 0, float(SCREEN_WIDTH), float(SCREEN_HEIGHT)});

	m_SpeedRate = 0.0f;
	m_VisualSpeed = 0.0f;
	m_BoostAlpha = 0.0f;
	m_AlphaLimit = MaxAlphaLimit;
	m_TravelPhase = 0.0f;
	m_IsActiveEffect = false;
	SetColor(0, 0, 0, 0);
	SetVisible(false);
}

// 走る速さとブーストに合わせて、線の速さと濃さを変える
void SpeedLineEffect::Update()
{
	if (!m_IsActiveEffect)
	{
		m_SpeedRate = 0.0f;
		m_BoostAlpha = 0.0f;
	}

	// ブースト中は、ふだん走っているときより線を濃くする
	float targetAlpha = 0.0f;
	if (m_SpeedRate > AppearSpeedRate || m_BoostAlpha > 0.0f)
	{
		float runAlpha = std::max(MinRunAlpha, MaxRunAlpha * m_SpeedRate);
		targetAlpha = std::min(MaxBoostAlpha, runAlpha + m_BoostAlpha);
	}

	// 線の濃さは少しずつ変える。ほとんど見えなくなったら消す
	targetAlpha = std::min(targetAlpha, m_AlphaLimit);
	float alpha = std::min(
	    m_AlphaLimit,
	    GetAlpha() + (targetAlpha - GetAlpha()) * AlphaResponsePerTick
	);
	if (targetAlpha == 0.0f && alpha < 0.01f)
	{
		alpha = 0.0f;
	}

	// 減速しても線がすぐに短くならないように、少しずつ遅くする
	if (alpha > 0.0f && m_SpeedRate < m_VisualSpeed)
	{
		m_VisualSpeed += (m_SpeedRate - m_VisualSpeed) * SlowdownResponsePerTick;
	}
	else
	{
		m_VisualSpeed = m_SpeedRate;
	}

	float boostStrength = m_BoostAlpha / BoostPulse;
	m_BoostAlpha = std::max(0.0f, m_BoostAlpha - BoostDecayPerTick);
	if (alpha > 0.0f)
	{
		// 速さが変わっても線が飛ばないように、毎フレーム少しずつ進める
		float cyclesPerSecond = 0.35f + 1.85f * m_VisualSpeed + 2.0f * boostStrength;
		m_TravelPhase += cyclesPerSecond / GAME_FPS;
		if (m_TravelPhase >= 1024.0f)
		{
			m_TravelPhase -= 1024.0f;
		}
	}

	// 頂点色のRGBAに、線の進み具合、速さ、ブーストの強さ、濃さを入れる
	SetColor(m_TravelPhase, m_VisualSpeed, boostStrength, alpha);
	SetVisible(alpha > 0.0f);
}

// 画面に速度線を重ねる
void SpeedLineEffect::Draw()
{
	DrawQuad2D();
}

// 速度線に使う速さを0～1の範囲に収める
void SpeedLineEffect::SetSpeedRate(float rate)
{
	m_SpeedRate = std::min(std::max(0.0f, rate), 1.0f);
}

// ブースト開始時に速度線を濃くする
void SpeedLineEffect::PlayBoost()
{
	m_BoostAlpha = BoostPulse;
}

// 速度線を出すか切り替える
void SpeedLineEffect::SetActiveEffect(bool active)
{
	m_IsActiveEffect = active;
}

// 速度線が濃くなりすぎないよう透明度の上限を設定する
void SpeedLineEffect::SetAlphaLimit(float alphaLimit)
{
	m_AlphaLimit = std::min(std::max(0.0f, alphaLimit), MaxAlphaLimit);
}

// 壁滑り中も、ふだん走っているときと同じ速度線を使う
void SpeedLineEffect::SetWallSlideEffect(bool, float)
{
}
