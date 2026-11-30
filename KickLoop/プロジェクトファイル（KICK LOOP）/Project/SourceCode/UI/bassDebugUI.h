#pragma once

#include "UIQuadBase.h"

// BGMの重低音を画面左上で確認するデバッグ表示。
class BassDebugUI : public UIQuadBase
{
public:
	void Init() override;
	void Update() override;
	void Draw() override;

private:
	// どれだけ低音が強いと光るかと、光が半分になるまでの時間。
	int m_ThresholdPercent = 70;
	int m_HalfLifeMs = 150;

	// 現在の低音の強さと、ランプに残っている明るさ。
	float m_Level = 0.0f;
	float m_Glow = 0.0f;

	// 次の低音でランプを光らせていいか。
	bool m_Armed = true;

	void DrawSprite(
		const UIRect& destination,
		const UIRect& source,
		const XMFLOAT4& tint
	);
	void DrawNumber(
		int value,
		float right,
		float y,
		float width,
		float height
	);
};
