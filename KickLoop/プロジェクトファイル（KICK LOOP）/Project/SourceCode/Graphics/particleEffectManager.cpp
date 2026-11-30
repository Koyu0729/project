#include "particleEffectManager.h"

#include "particle.h"

#include "manager.h"
#include "scene.h"
#include "player.h"

#include <cstdlib>

namespace
{
	// 着地や壁滑りの火花は、床や壁に触れた位置より少し上から出す
	constexpr float LandingSparkHeightOffset = 0.15f;
	constexpr float WallSlideSparkHeightOffset = 0.08f;

	constexpr int SparksPerLanding = 180;
	constexpr int SparksPerWallSlideEmission = 18;
	constexpr int SparksPerWallKick = 72;

	// ステージ開始時に雨が降る割合。3ならおよそ3回に1回。
	constexpr int RainChanceDenominator = 3;
}

void ParticleEffectManager::Init()
{
	for (int i = 0; i < PARTICLE_EFFECT_TYPE_MAX; i++)
	{
		m_Particles[i] = nullptr;
	}

	m_IsParticleSetup = false;

	m_Rain = {};
	m_IsRainActive = rand() % RainChanceDenominator == 0;
	m_RainFramesUntilEmission = 0;

	m_FloorFloat = {};
	m_IsFloorFloatActive = true;
	m_FloorFloatFramesUntilEmission = 0;
}

void ParticleEffectManager::Uninit()
{
	for (int i = 0; i < PARTICLE_EFFECT_TYPE_MAX; i++)
	{
		m_Particles[i] = nullptr;
	}

	m_IsParticleSetup = false;
}

void ParticleEffectManager::Update()
{
	if (!m_IsParticleSetup)
	{
		SetupParticles();
	}

	if (!m_IsParticleSetup)
	{
		return;
	}

	UpdateRain();
	UpdateFloorFloat();
}

void ParticleEffectManager::Draw()
{
}

void ParticleEffectManager::SetParticle(
	ParticleEffectType type,
	Particle* particle
)
{
	int index = ToIndex(type);

	if (index < 0 || index >= PARTICLE_EFFECT_TYPE_MAX)
	{
		return;
	}

	m_Particles[index] = particle;
	m_IsParticleSetup = false;
}

// エフェクトの種類を配列番号に変換する
int ParticleEffectManager::ToIndex(ParticleEffectType type) const
{
	return static_cast<int>(type);
}

Particle* ParticleEffectManager::GetParticle(ParticleEffectType type)
{
	int index = ToIndex(type);

	if (index < 0 || index >= PARTICLE_EFFECT_TYPE_MAX)
	{
		return nullptr;
	}

	return m_Particles[index];
}

bool ParticleEffectManager::AreParticlesReady()
{
	for (int i = 0; i < PARTICLE_EFFECT_TYPE_MAX; i++)
	{
		if (m_Particles[i] == nullptr)
		{
			return false;
		}

		if (!m_Particles[i]->IsReady())
		{
			return false;
		}
	}

	return true;
}

void ParticleEffectManager::SetupParticles()
{
	if (!AreParticlesReady())
	{
		return;
	}

	Particle* fireWorkParticle = GetParticle(ParticleEffectType::FireWork);
	Particle* floatParticle = GetParticle(ParticleEffectType::Float);
	Particle* rainParticle = GetParticle(ParticleEffectType::Rain);
	Particle* playerSparkParticle = GetParticle(ParticleEffectType::PlayerSpark);
	Particle* playerLandingParticle = GetParticle(ParticleEffectType::PlayerLanding);

	if (fireWorkParticle != nullptr)
	{
		fireWorkParticle->SetTexture("asset\\texture\\particle.png");
	}

	if (floatParticle != nullptr)
	{
		floatParticle->SetTexture("asset\\texture\\particle.png");
	}

	if (rainParticle != nullptr)
	{
		rainParticle->SetTexture("asset\\texture\\drop.png");
	}

	if (playerSparkParticle != nullptr)
	{
		playerSparkParticle->SetTexture("asset\\texture\\spark.png");
	}

	if (playerLandingParticle != nullptr)
	{
		playerLandingParticle->SetTexture("asset\\texture\\spark.png");
	}

	m_IsParticleSetup = true;
}

// 指定範囲の乱数を返す
float ParticleEffectManager::RandomRange(
	float minValue,
	float maxValue
)
{
	float rate = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
	return minValue + (maxValue - minValue) * rate;
}

// 指定範囲に雨の粒子を出す
void ParticleEffectManager::UpdateRain()
{
	if (!m_IsRainActive)
	{
		return;
	}

	Particle* rainParticle = GetParticle(ParticleEffectType::Rain);

	if (rainParticle == nullptr)
	{
		return;
	}

	Scene* scene = Manager::GetScene();

	if (scene == nullptr)
	{
		return;
	}

	Player* player = scene->GetGameObject<Player>();

	if (player == nullptr)
	{
		return;
	}

	Vector3 playerPosition = player->GetPosition();

	m_RainFramesUntilEmission--;

	if (m_RainFramesUntilEmission > 0)
	{
		return;
	}

	m_RainFramesUntilEmission = m_Rain.intervalFrames;

	for (int i = 0; i < m_Rain.particlesPerEmission; i++)
	{
		Vector3 position;

		position.x = playerPosition.x + RandomRange(-m_Rain.halfWidth, m_Rain.halfWidth);
		position.y = playerPosition.y + m_Rain.minHeightAbovePlayer + RandomRange(0.0f, m_Rain.heightRange);
		position.z = playerPosition.z + RandomRange(-m_Rain.halfDepth, m_Rain.halfDepth);

		rainParticle->EmitRain(
			position,
			1
		);
	}
}

// 床の近くに上昇する粒子を出す
void ParticleEffectManager::UpdateFloorFloat()
{
	if (!m_IsFloorFloatActive)
	{
		return;
	}

	Particle* floatParticle = GetParticle(ParticleEffectType::Float);

	if (floatParticle == nullptr)
	{
		return;
	}

	Scene* scene = Manager::GetScene();

	if (scene == nullptr)
	{
		return;
	}

	Player* player = scene->GetGameObject<Player>();

	if (player == nullptr)
	{
		return;
	}

	Vector3 playerPosition = player->GetPosition();

	m_FloorFloatFramesUntilEmission--;

	if (m_FloorFloatFramesUntilEmission > 0)
	{
		return;
	}

	m_FloorFloatFramesUntilEmission = m_FloorFloat.intervalFrames;

	for (int i = 0; i < m_FloorFloat.particlesPerEmission; i++)
	{
		Vector3 position;

		position.x = playerPosition.x + RandomRange(-m_FloorFloat.halfWidth, m_FloorFloat.halfWidth);
		position.y = m_FloorFloat.spawnY;
		position.z = playerPosition.z + RandomRange(-m_FloorFloat.halfDepth, m_FloorFloat.halfDepth);

		floatParticle->EmitFloatUp(
			position,
			1
		);
	}
}

void ParticleEffectManager::SetRainActive(bool active)
{
	m_IsRainActive = active;
}

void ParticleEffectManager::SetRainArea(
	Vector3 center,
	Vector3 range
)
{
	m_Rain.minHeightAbovePlayer = center.y;
	m_Rain.halfWidth = range.x;
	m_Rain.heightRange = range.y;
	m_Rain.halfDepth = range.z;
}

void ParticleEffectManager::SetRainAmount(
	int particlesPerEmission,
	int intervalFrames
)
{
	m_Rain.particlesPerEmission = particlesPerEmission;
	m_Rain.intervalFrames = intervalFrames;

	if (m_Rain.particlesPerEmission < 0)
	{
		m_Rain.particlesPerEmission = 0;
	}

	if (m_Rain.intervalFrames < 1)
	{
		m_Rain.intervalFrames = 1;
	}
}

void ParticleEffectManager::SetFloorFloatActive(bool active)
{
	m_IsFloorFloatActive = active;
}

void ParticleEffectManager::SetFloorFloatArea(
	Vector3,
	Vector3 range,
	float floorY
)
{
	m_FloorFloat.halfWidth = range.x;
	m_FloorFloat.halfDepth = range.z;
	m_FloorFloat.spawnY = floorY;
}

void ParticleEffectManager::SetFloorFloatAmount(
	int particlesPerEmission,
	int intervalFrames
)
{
	m_FloorFloat.particlesPerEmission = particlesPerEmission;
	m_FloorFloat.intervalFrames = intervalFrames;

	if (m_FloorFloat.particlesPerEmission < 0)
	{
		m_FloorFloat.particlesPerEmission = 0;
	}

	if (m_FloorFloat.intervalFrames < 1)
	{
		m_FloorFloat.intervalFrames = 1;
	}
}

// 花火用の粒子を出す
void ParticleEffectManager::EmitFireWork(
	Vector3 position,
	int count
)
{
	if (!m_IsParticleSetup)
	{
		return;
	}

	Particle* particle = GetParticle(ParticleEffectType::FireWork);

	if (particle == nullptr)
	{
		return;
	}

	particle->EmitFireWork(
		position,
		count
	);
}

void ParticleEffectManager::EmitFloat(
	Vector3 position,
	int count
)
{
	if (!m_IsParticleSetup)
	{
		return;
	}

	Particle* particle = GetParticle(ParticleEffectType::Float);

	if (particle == nullptr)
	{
		return;
	}

	particle->EmitFloatUp(
		position,
		count
	);
}

void ParticleEffectManager::EmitSpark(
	Vector3 position,
	int count
)
{
	if (!m_IsParticleSetup)
	{
		return;
	}

	Particle* particle = GetParticle(ParticleEffectType::PlayerSpark);

	if (particle == nullptr)
	{
		return;
	}

	particle->EmitSpark(
		position,
		count
	);
}

void ParticleEffectManager::EmitLandingSpark(Vector3 position)
{
	if (!m_IsParticleSetup)
	{
		return;
	}

	Particle* particle = GetParticle(ParticleEffectType::PlayerLanding);

	if (particle == nullptr)
	{
		return;
	}

	position.y += LandingSparkHeightOffset;

	particle->EmitLanding(
		position,
		SparksPerLanding
	);
}

void ParticleEffectManager::EmitWallSlidSpark(Vector3 position)
{
	if (!m_IsParticleSetup)
	{
		return;
	}

	Particle* particle = GetParticle(ParticleEffectType::PlayerSpark);

	if (particle == nullptr)
	{
		return;
	}

	position.y += WallSlideSparkHeightOffset;

	particle->EmitSpark(
		position,
		SparksPerWallSlideEmission
	);
}

void ParticleEffectManager::EmitWallKickSpark(Vector3 position, Vector3 wallNormal)
{
	if (!m_IsParticleSetup)
	{
		return;
	}

	Particle* particle = GetParticle(ParticleEffectType::PlayerLanding);

	if (particle == nullptr)
	{
		return;
	}

	particle->EmitWallKick(position, wallNormal, SparksPerWallKick);
}

void ParticleEffectManager::EmitRain(
	Vector3 position,
	int count
)
{
	if (!m_IsParticleSetup)
	{
		return;
	}

	Particle* particle = GetParticle(ParticleEffectType::Rain);

	if (particle == nullptr)
	{
		return;
	}

	particle->EmitRain(
		position,
		count
	);
}
