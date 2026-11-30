#pragma once

#include "UIQuadBase.h"

// 走行速度とブーストに合わせて画面の端に速度線を出す
class SpeedLineEffect : public UIQuadBase
{
  private:
	// 実際に走る速さと、線が動く速さ
	float m_SpeedRate = 0.0f;
	float m_VisualSpeed = 0.0f;
	float m_BoostAlpha = 0.0f;
	float m_AlphaLimit = 0.70f;

	// 画面の外に向かって線が進んだ量
	float m_TravelPhase = 0.0f;
	bool m_IsActiveEffect = false;

  public:
	void Init() override;
	void Update() override;
	void Draw() override;

	void SetSpeedRate(float rate);
	void PlayBoost();
	void SetActiveEffect(bool active);
	void SetAlphaLimit(float alphaLimit);

	// 壁滑り中も通常の走行と同じ速度線を使う
	void SetWallSlideEffect(bool isWallSlide, float wallNormalX);
};
