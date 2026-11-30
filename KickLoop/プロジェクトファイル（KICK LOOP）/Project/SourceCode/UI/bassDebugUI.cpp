#include "bassDebugUI.h"
#include "input.h"
#include "kosu_s_cri.h"

#include <algorithm>
#include <cmath>

namespace
{
	// 左上のパネル内で使うメーターの位置と、画像の切り出し範囲。
	constexpr float PanelX = 18.0f;
	constexpr float PanelY = 16.0f;
	constexpr float MeterX = 58.0f;
	constexpr float MeterY = 49.0f;
	constexpr float MeterWidth = 140.0f;
	constexpr float AtlasWidth = 512.0f;
	constexpr float AtlasHeight = 160.0f;
	const XMFLOAT4 White(1, 1, 1, 1);
	const UIRect SolidPixel{303, 7, 1, 1};
}

// 重低音の確認に使うパネルと発光用の画像を用意する。
void BassDebugUI::Init()
{
	CreateQuad();
	SetTexture("asset\\texture\\bassDebug.png");
#ifndef _DEBUG
	SetVisible(false);
#endif
}

// 重低音がしきい値に届いたら、ランプを光らせる。
void BassDebugUI::Update()
{
	// F3で表示を切り替えたら、ランプはいったん消す。
	if (Input::GetKeyTrigger(VK_F3))
	{
		SetVisible(!Visible());
		m_Glow = 0.0f;
		m_Armed = true;
	}
	if (!Visible())
	{
		return;
	}

	// Uでしきい値を上げ、Iで光を早く消す。Shiftを押しながらなら逆になる。
	int direction = 1;
	if (Input::GetKeyPress(VK_SHIFT))
	{
		direction = -1;
	}
	if (Input::GetKeyTrigger('U'))
	{
		m_ThresholdPercent =
			std::max(5, std::min(100, m_ThresholdPercent + direction * 5));
	}
	if (Input::GetKeyTrigger('I'))
	{
		m_HalfLifeMs =
			std::max(50, std::min(400, m_HalfLifeMs - direction * 25));
	}

	m_Level = AudioManager::GetBgmBassLevel();
	const float threshold = m_ThresholdPercent / 100.0f;

	// ランプの光を毎フレーム少しずつ弱める。
	m_Glow *= std::exp2(-1000.0f / (GAME_FPS * m_HalfLifeMs));

	// 同じ音で何度も光らないように、低音がいったん弱まるまで待つ。
	if (m_Level < threshold * 0.80f)
	{
		m_Armed = true;
	}
	if (m_Armed && m_Level >= threshold)
	{
		m_Glow = 1.0f;
		m_Armed = false;
	}
}

// パネル左上を基準に配置し、画像から指定した部分を切り出して描く。
void BassDebugUI::DrawSprite(
	const UIRect& destination,
	const UIRect& source,
	const XMFLOAT4& tint
)
{
	UpdateRectQuad(
		{PanelX + destination.x,
		 PanelY + destination.y,
		 destination.width,
		 destination.height},
		{source.x / AtlasWidth,
		 source.y / AtlasHeight,
		 (source.x + source.width) / AtlasWidth,
		 (source.y + source.height) / AtlasHeight}
	);
	SetColor(tint.x, tint.y, tint.z, tint.w);
	DrawQuad2D();
}

// 1の位から順に描いて、数字の右端をそろえる。
void BassDebugUI::DrawNumber(
	int value,
	float right,
	float y,
	float width,
	float height
)
{
	do
	{
		right -= width;
		DrawSprite(
			{right, y, width, height},
			{float(value % 10 * 12), 80, 12, 16},
			White
		);
		value /= 10;
	} while (value > 0);
}

// バーは今の低音の強さを示し、ランプはしきい値に達した瞬間に光って徐々に消える。
void BassDebugUI::Draw()
{
	const UIRect panel{0, 0, 216, 68};
	DrawSprite(panel, panel, White);
	DrawNumber(m_ThresholdPercent, 184, 28, 12, 16);
	DrawNumber(m_HalfLifeMs, 187, 10, 8, 13);

	// 現在の低音の強さに合わせてバーを伸ばし、白い線でしきい値を示す。
	if (m_Level > 0.0f)
	{
		DrawSprite(
			{MeterX, MeterY, MeterWidth * m_Level, 4},
			SolidPixel,
			{0.25f, 0.68f, 1, 1}
		);
	}
	const float marker = MeterX + MeterWidth * m_ThresholdPercent / 100.0f;
	DrawSprite({marker - 1, MeterY - 2, 2, 8}, SolidPixel, White);
	if (m_Glow > 0.002f)
	{
		DrawSprite({-3, 1, 64, 64}, {224, 0, 64, 64}, {1, 1, 1, m_Glow});
	}
}
