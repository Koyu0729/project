#pragma once

#include "runHudSprite.h"
#include "kosu_s_cri.h"

enum class TimeMode
{
	CountdownStart,
	CountdownTimer,

	// ゲームオーバー
	TimeUp,

	// ゲームクリア
	TimeStop,
};

// スタートまでの秒数を数え、プレイ中は残り時間を表示する。
class Time : public RunHudSprite
{
private:
	static constexpr float CountdownSeconds = 3.0f;
	static constexpr float InitialLimitSeconds = 30.0f;

	// スタート前のカウントダウンの残り秒数。
	double m_Time = CountdownSeconds;

	// プレイ中の残り秒数。
	double m_LimitTime = InitialLimitSeconds;

	// 増減した秒数の表示時間と、最後に文字を薄くする時間。
	static constexpr float ChangeDuration = 1.2f;
	static constexpr float ChangeFade = 0.3f;
	float m_TimeChange = 0.0f;
	float m_ChangeTimeLeft = 0.0f;

	TimeMode m_Mode = TimeMode::CountdownStart;

	CriAtomExPlayerHn m_Player = nullptr;
	CriAtomEx3dSourceHn m_Source = nullptr;
	SePlayParams m_Params{};

	bool m_PlayedStartSE = false;

	// 時間切れになったか。
	// Result遷移はGameクラスが見る。
	bool m_IsTimeUp = false;

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;

	// スタート前のカウント中かを返す。
	bool IsCountup() const
	{
		return m_Mode == TimeMode::CountdownStart;
	}

	// プレイ時間を計測中かを返す。
	bool IsPlaying() const
	{
		return m_Mode == TimeMode::CountdownTimer;
	}

	// 時間切れになったかを返す。
	bool IsTimeUp() const
	{
		return m_IsTimeUp;
	}

	// 時間の更新を止めているかを返す。
	bool IsTimeStop() const
	{
		return m_Mode == TimeMode::TimeStop;
	}

	// プレイ中の残り秒数を返す。
	float GetLimitTime() const
	{
		return static_cast<float>(m_LimitTime);
	}

	void AddLimitTime(float addTime);
	void ReduceLimitTime(float reduceTime);
	void SetLimitTime(float limitTime);

	void StopTime();
	void ResumeTime();

private:
	void UpdateCountdown(float dt);
	void UpdateTimer(float dt);
	void ShowTimeChange(float delta);
	void DrawTimeChange(float panelRight, float y);

	void PlayStartSE();
};