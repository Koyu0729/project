#pragma once

#include "main.h"
#include "gameObject.h"
#include "vector3.h"

class Particle;

// ParticleEffectManagerが管理するParticleの用途。
enum class ParticleEffectType
{
	FireWork = 0,
	Float,
	Rain,
	PlayerSpark,
	PlayerLanding,

	Max
};

// 複数のParticleを用途別に保持し、ゲーム側から使いやすい発生関数を提供する。
// 実際のGPU更新と描画はParticle本体が担当する。
class ParticleEffectManager : public GameObject
{
private:
	static const int PARTICLE_EFFECT_TYPE_MAX = static_cast<int>(ParticleEffectType::Max);

private:
	// FireWork / Float / Rain / PlayerSpark / PlayerLanding 用のParticle。
	Particle* m_Particles[PARTICLE_EFFECT_TYPE_MAX]{};

	// 全Particleが生成済みになってから、用途ごとのテクスチャを設定する。
	bool m_IsParticleSetup = false;

	// 雨を降らせる範囲。幅と奥行きはプレイヤーから端までの距離
	struct RainSettings
	{
		int intervalFrames = 1;
		int particlesPerEmission = 100;
		float halfWidth = 60.0f;
		float halfDepth = 70.0f;
		float minHeightAbovePlayer = 16.0f;
		float heightRange = 10.0f;
	};

	RainSettings m_Rain;
	bool m_IsRainActive = false;
	int m_RainFramesUntilEmission = 0;

	// 床の光はプレイヤーの周りに出す。出す高さは変えない
	struct FloorFloatSettings
	{
		int intervalFrames = 4;
		int particlesPerEmission = 8;
		float halfWidth = 45.0f;
		float halfDepth = 70.0f;
		float spawnY = 0.25f;
	};

	FloorFloatSettings m_FloorFloat;
	bool m_IsFloorFloatActive = true;
	int m_FloorFloatFramesUntilEmission = 0;

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;

	void SetParticle(
		ParticleEffectType type,
		Particle* particle
	);

	void SetRainActive(bool active);

	// プレイヤーの周りに雨を降らせる。center.yで頭上のどの高さから降らせるか決める
	void SetRainArea(
		Vector3 center,
		Vector3 range
	);

	void SetRainAmount(
		int particlesPerEmission,
		int intervalFrames
	);

	void SetFloorFloatActive(bool active);

	// 床の光はプレイヤーの周りに出すのでcenterは使わない。range.xとrange.zは中心からの距離、floorYは光を出す高さ
	void SetFloorFloatArea(
		Vector3 center,
		Vector3 range,
		float floorY
	);

	void SetFloorFloatAmount(
		int particlesPerEmission,
		int intervalFrames
	);

	void EmitFireWork(
		Vector3 position,
		int count
	);

	void EmitFloat(
		Vector3 position,
		int count
	);

	void EmitSpark(
		Vector3 position,
		int count
	);

	void EmitLandingSpark(Vector3 position);
	void EmitWallSlidSpark(Vector3 position);
	void EmitWallKickSpark(Vector3 position, Vector3 wallNormal);

	void EmitRain(
		Vector3 position,
		int count
	);

private:
	float RandomRange(
		float minValue,
		float maxValue
	);

	int ToIndex(ParticleEffectType type) const;

	Particle* GetParticle(ParticleEffectType type);

	bool AreParticlesReady();
	void SetupParticles();

	void UpdateRain();
	void UpdateFloorFloat();
};
