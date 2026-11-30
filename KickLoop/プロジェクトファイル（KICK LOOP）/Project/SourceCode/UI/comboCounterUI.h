#pragma once

#include "runHudSprite.h"

// 壁キックのコンボ数を左上のパネルに表示する。
class ComboCounterUI : public RunHudSprite
{
public:
	void Init() override;
	void Update() override;
	void Draw() override;

	void SetCombo(int combo);
	int GetCombo() const;
	void SetBasePosition(float x, float y);

private:
	int m_Combo = 0;

	// 数字を大きく表示する残りフレーム数。
	int m_PopTicks = 0;

	// パネルの中央Xと上端Y。
	float m_BaseX = 98.0f;
	float m_BaseY = 104.0f;
};
