#include "comboCounterUI.h"
#include "manager.h"
#include "player.h"
#include "scene.h"

#include <algorithm>
#include <cstdio>

namespace
{
	// パネルに使う画像の範囲と、コンボが増えたときに数字を大きくする時間。
	const UIRect Plate{8, 88, 160, 62};
	const XMFLOAT4 MultiplyColor{1.0f, 0.62f, 0.48f, 1.0f};
	constexpr int PopTicks = 12;
}

// 最初のコンボが出るまでパネルを隠しておく。
void ComboCounterUI::Init()
{
	InitRunHud();
	m_Combo = 0;
	m_PopTicks = 0;
	SetVisible(false);
}

// プレイヤーのコンボ数に表示を合わせる。
void ComboCounterUI::Update()
{
	if (m_PopTicks > 0)
	{
		--m_PopTicks;
	}

	Player* player = Manager::GetScene()->GetGameObject<Player>();
	if (player == nullptr)
	{
		SetCombo(0);
		return;
	}
	SetCombo(player->GetCombo());
}

// コンボが増えたら数字を大きくし、0に戻ったらパネルを隠す。
void ComboCounterUI::SetCombo(int combo)
{
	combo = std::max(0, combo);
	if (combo > m_Combo)
	{
		m_PopTicks = PopTicks;
	}
	else if (combo < m_Combo)
	{
		m_PopTicks = 0;
	}

	m_Combo = combo;
	SetVisible(combo > 0);
}

// 現在表示しているコンボ数を返す。
int ComboCounterUI::GetCombo() const
{
	return m_Combo;
}

// パネルの中央Xと上端Yを設定する。
void ComboCounterUI::SetBasePosition(float x, float y)
{
	m_BaseX = x;
	m_BaseY = y;
}

// コンボ数の桁数に合わせてパネルと数字を描く。
void ComboCounterUI::Draw()
{
	if (m_Combo <= 0)
	{
		return;
	}

	SetDraw2D();
	char text[16];
	const int digits = sprintf_s(text, "%d", m_Combo);
	const float x = m_BaseX - Plate.width * 0.5f;
	const float y = m_BaseY;

	// 4桁以上なら数字のところだけ広げて、左右の縁とラベルはそのまま描く。
	const float extension = std::max(0, digits - 3) * 21.0f;
	if (extension > 0.0f)
	{
		DrawHudSprite(
			{x, y, 74, Plate.height},
			{Plate.x, Plate.y, 74, Plate.height}
		);
		DrawHudSprite(
			{x + 74, y, 66 + extension, Plate.height},
			{Plate.x + 74, Plate.y, 66, Plate.height}
		);
		DrawHudSprite(
			{x + 140 + extension, y, 20, Plate.height},
			{Plate.x + 140, Plate.y, 20, Plate.height}
		);
	}
	else
	{
		DrawHudSprite({x, y, Plate.width, Plate.height}, Plate);
	}

	// コンボが増えた直後は数字を大きくして、少しずつ元の大きさに戻す。
	const float pulse = float(m_PopTicks) / PopTicks;
	const float numberWell = 75.0f + extension;
	const float digitWidth = std::min(
		30.0f * (1.0f + 0.12f * pulse * pulse),
		(numberWell - 18.0f) / digits
	);
	const float digitHeight = digitWidth * 1.5f;
	const float centerY = y + 29.5f;
	const float startX =
		x + 74.0f + (numberWell - digits * digitWidth - 18.0f) * 0.5f;
	DrawHudNumber("x", startX, centerY - 11.0f, 14.0f, 21.0f, MultiplyColor);
	DrawHudNumber(
		text,
		startX + 18.0f,
		centerY - digitHeight * 0.5f,
		digitWidth,
		digitHeight
	);
}
