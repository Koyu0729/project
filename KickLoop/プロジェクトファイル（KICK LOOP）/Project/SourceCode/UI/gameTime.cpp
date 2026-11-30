#include "main.h"
#include "gameTime.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

// 開始前のカウントと制限時間をリセットし、表示と開始音を用意する。
void Time::Init()
{
	InitRunHud();
	SetVisible(true);
	m_Time = CountdownSeconds;
	m_LimitTime = InitialLimitSeconds;
	m_TimeChange = 0.0f;
	m_ChangeTimeLeft = 0.0f;

	m_Mode = TimeMode::CountdownStart;

	m_PlayedStartSE = false;
	m_IsTimeUp = false;

	m_Player = AudioManager::CreatePlayer();

	m_Params.cueName = "start";
	m_Params.categoryId = SE;
	m_Params.is3D = false;
	m_Params.loopCount = 0;
	m_Params.volume = 0.0f;

	m_Source = criAtomEx3dSource_Create(NULL, NULL, 0);
}

// スタート音を止めて、音とタイマー表示を片付ける。
void Time::Uninit()
{
	if (m_Player)
	{
		criAtomExPlayer_Stop(m_Player);
		criAtomExPlayer_UpdateAll(m_Player);
	}

	if (m_Source)
	{
		criAtomEx3dSource_Destroy(m_Source);
		m_Source = nullptr;
	}

	if (m_Player)
	{
		AudioManager::DestroyPlayer(m_Player);
		m_Player = nullptr;
	}

	UIQuadBase::Uninit();
}

// スタート前はカウントダウンを進め、プレイ中は残り時間を減らす。
void Time::Update()
{
	if (m_Player != nullptr)
	{
		AudioManager::ApplyVolumeToPlayer(
			m_Player,
			VOICE,
			0.15f
		);
	}

	const float dt = 1.0f / GAME_FPS;
	m_ChangeTimeLeft = std::max(0.0f, m_ChangeTimeLeft - dt);

	// クリア演出中は時間を進めない。
	if (m_Mode == TimeMode::TimeStop)
	{
		return;
	}

	if (m_Mode == TimeMode::CountdownStart)
	{
		UpdateCountdown(
			dt
		);

		return;
	}

	if (m_Mode == TimeMode::CountdownTimer)
	{
		UpdateTimer(
			dt
		);

		return;
	}

	if (m_Mode == TimeMode::TimeUp)
	{
		return;
	}
}

// 右上に開始までの秒数か残り時間を表示する。
void Time::Draw()
{
	SetDraw2D();

	// 開始前とプレイ中でパネルを切り替え、残り5秒からは数字とバーの色を変える。
	const bool preparing = IsCountup();
	double seconds = m_LimitTime;
	float limit = InitialLimitSeconds;
	float panelTextureX = 8.0f;
	const char* numberFormat = "%02.0f";
	XMFLOAT4 numberColor(0.96f, 0.99f, 1, 1);
	XMFLOAT4 barColor(0.47f, 0.98f, 0.86f, 1);
	if (preparing)
	{
		seconds = m_Time;
		limit = CountdownSeconds;
		panelTextureX = 184.0f;
		numberFormat = "%.0f";
	}
	else if (seconds <= 5.0)
	{
		const XMFLOAT4 amber(1.0f, 0.62f, 0.30f, 1);
		numberColor = amber;
		barColor = amber;
	}
	const UIRect panel{float(SCREEN_WIDTH) - 186.0f, 18, 168, 72};
	DrawHudSprite(panel, {panelTextureX, 8, 168, 72});

	// 残り時間は端数を切り上げ、桁数に合わせて数字を枠の中央に置く。
	char text[48]{};
	std::snprintf(
		text,
		sizeof(text),
		numberFormat,
		std::ceil(seconds)
	);
	const float count = static_cast<float>(std::strlen(text));
	const float cell = std::min(34.0f, 83.0f / count);
	const float height = std::min(51.0f, 1.5f * cell);
	DrawHudNumber(
		text,
		panel.x + 113.5f - cell * count * 0.5f,
		panel.y + 32.0f - height * 0.5f,
		cell,
		height,
		numberColor
	);

	// 残り時間が減るほどバーを短くする。
	const float fill = static_cast<float>(std::min(1.0, seconds / limit));
	if (fill > 0.0f)
	{
		DrawHudSprite(
			{panel.x + 13, panel.y + 63, 142 * fill, 3},
			{495, 183, 1, 1},
			barColor
		);
	}
	if (!preparing && !IsTimeUp() && m_ChangeTimeLeft > 0.0f)
	{
		DrawTimeChange(panel.x + panel.width - 4, panel.y + panel.height + 3);
	}
}

// スタート音を一度だけ鳴らし、カウントが終わったらタイマーを動かす。
void Time::UpdateCountdown(float dt)
{
	m_Time -= dt;

	if (!m_PlayedStartSE)
	{
		PlayStartSE();

		m_PlayedStartSE = true;
	}

	if (m_Time <= 0.0f)
	{
		m_Time = 0.0f;

		m_Mode = TimeMode::CountdownTimer;
	}
}

// プレイ中の残り時間を減らし、0になったら時間切れを知らせる。
void Time::UpdateTimer(float dt)
{
	m_LimitTime -= dt;

	if (m_LimitTime <= 0.0f)
	{
		m_LimitTime = 0.0f;

		m_Mode = TimeMode::TimeUp;

		m_IsTimeUp = true;
	}
}

// ボーナスが続いたら秒数をまとめて表示する。ペナルティが続いたときも同じ。
void Time::ShowTimeChange(float delta)
{
	if (m_ChangeTimeLeft <= 0.0f || (delta > 0.0f) != (m_TimeChange > 0.0f))
	{
		m_TimeChange = 0.0f;
	}
	m_TimeChange += delta;
	m_ChangeTimeLeft = ChangeDuration;
}

// 増えた秒数には＋、減った秒数には－を付けてパネルの右下に出す。
void Time::DrawTimeChange(float panelRight, float y)
{
	char text[64]{};

	// 端数があるときだけ小数点以下を1桁出す。
	const char* changeFormat = "%+.1fs";
	if (std::fabs(m_TimeChange - std::round(m_TimeChange)) < 0.001f)
	{
		changeFormat = "%+.0fs";
	}
	std::snprintf(
		text,
		sizeof(text),
		changeFormat,
		m_TimeChange
	);
	const float count = static_cast<float>(std::strlen(text));
	const float cell = std::min(13.0f, 145.0f / count);

	// 表示時間の終わりに、背景と文字を一緒に薄くする。
	const float alpha = std::min(1.0f, m_ChangeTimeLeft / ChangeFade);
	const float width = count * cell + 14.0f;
	const XMFLOAT4 ink(0.05f, 0.10f, 0.15f, 0.94f * alpha);
	XMFLOAT4 color(0.47f, 0.98f, 0.86f, alpha);
	if (m_TimeChange < 0.0f)
	{
		color = XMFLOAT4(1, 0.62f, 0.30f, alpha);
	}
	DrawHudSprite({panelRight - width, y, width, 24}, {495, 183, 1, 1}, ink);
	DrawHudNumber(text, panelRight - width + 7, y + 2, cell, 20, color);
}

// プレイ中に獲得した時間を足し、増えた秒数を表示する。
void Time::AddLimitTime(float addTime)
{
	if (addTime <= 0.0f)
	{
		return;
	}

	if (m_Mode != TimeMode::CountdownTimer)
	{
		return;
	}

	m_LimitTime += addTime;

	if (m_LimitTime < 0.0f)
	{
		m_LimitTime = 0.0f;
	}

	ShowTimeChange(addTime);
}

// ペナルティの秒数を引き、残りが0秒になったら時間切れにする。
void Time::ReduceLimitTime(float reduceTime)
{
	if (reduceTime <= 0.0f)
	{
		return;
	}

	if (m_Mode != TimeMode::CountdownTimer)
	{
		return;
	}

	m_LimitTime -= reduceTime;
	ShowTimeChange(-reduceTime);

	if (m_LimitTime <= 0.0f)
	{
		m_LimitTime = 0.0f;

		m_Mode = TimeMode::TimeUp;

		m_IsTimeUp = true;
	}
}

// 残り時間を設定する。0秒を下回ったら0秒にする。
void Time::SetLimitTime(float limitTime)
{
	m_LimitTime = limitTime;

	if (m_LimitTime < 0.0f)
	{
		m_LimitTime = 0.0f;
	}
}

// クリア演出などで残り時間の更新を止める。
void Time::StopTime()
{
	if (m_Mode == TimeMode::TimeUp)
	{
		return;
	}

	m_Mode = TimeMode::TimeStop;
}

// 止めていたタイマーをまた動かす。
void Time::ResumeTime()
{
	if (m_Mode != TimeMode::TimeStop)
	{
		return;
	}

	m_Mode = TimeMode::CountdownTimer;
}

// スタート前のカウントに合わせて開始音を再生する。
void Time::PlayStartSE()
{
	if (m_Player == nullptr)
	{
		return;
	}

	m_Params.cueName = "start";
	m_Params.categoryId = VOICE;
	m_Params.volume = 0.15f;

	AudioManager::PlaySeStart(
		m_Player,
		m_Params,
		nullptr
	);
}