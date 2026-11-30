#pragma once

#include "gameObject.h"
#include "vector3.h"
#include "../../shader/particleDispatch.hlsli"

#include <vector>

// GPU上のStructuredBufferで粒子情報を保持し、ComputeShaderで更新するパーティクル。
// 描画時は粒子バッファをVertexShaderへ渡し、インスタンシングでビルボードとして描画する。
class Particle : public GameObject
{
private:
	// どの粒を出すか、C++とシェーダーで同じ番号を使う
	enum class EmitMode
	{
		FireWork = PARTICLE_MODE_FIREWORK,
		FloatUp = PARTICLE_MODE_FLOAT_UP,
		Spark = PARTICLE_MODE_SPARK,
		Landing = PARTICLE_MODE_LANDING,
		Rain = PARTICLE_MODE_RAIN,
		WallKick = PARTICLE_MODE_WALL_KICK,
	};

	// StructuredBufferに格納する1粒子分の情報。
	struct ParticleGpuData
	{
		XMFLOAT4 PositionLife;       // xyz = position, w = life
		XMFLOAT4 VelocityMaxLife;    // xyz = velocity, w = maxLife
		XMFLOAT4 ColorSize;          // xyz = color, w = size
		XMFLOAT4 Param;              // x = active, y = swirl, z = drag, w = gravity
	};

	// 粒を出すときに、大きさや速さをこの範囲からランダムに選ぶ
	struct SpawnRange
	{
		float Min;
		float Max;
	};

	// gpuParticleCS.hlslが読み取る順に並べる
	struct UpdateConstantBuffer
	{
		XMFLOAT4 EmitPosition;       // xyz = emit position
		XMFLOAT4 EmitParam;          // x = count, y = start index, z = mode, w = max count
		XMFLOAT4 TimeParam;          // x = time, y = delta frame
		SpawnRange LifeFrames;       // 残るフレーム数
		SpawnRange BaseHalfSize;     // 粒の中心から端までの長さ
		SpawnRange OutwardSpeed;     // 1フレームで外に飛ぶ距離。壁キックでは壁から離れる向き
		SpawnRange UpOrWallTangentSpeed;    // 通常は上下方向、壁キックでは壁に沿う横方向
		XMFLOAT4 GravityParam;       // xは1フレームごとに上下の速度に足す値
		XMFLOAT4 EmitNormal;         // xyz = wall kick normal
	};

	static_assert(sizeof(SpawnRange) == sizeof(XMFLOAT2), "GPU spawn range must contain two floats");
	static_assert(sizeof(UpdateConstantBuffer) == 7 * sizeof(XMFLOAT4), "GPU update buffer must fit seven shader registers");

	// ビルボード描画用に、カメラ行列とカメラのRight / Upを渡す。
	struct RenderConstantBuffer
	{
		XMMATRIX ViewProjection;
		XMFLOAT4 CameraRight;
		XMFLOAT4 CameraUp;
	};

	// 1フレーム中に発生した粒子発生要求。
	struct EmitRequest
	{
		Vector3 Position;
		int Count = 0;
		EmitMode Mode = EmitMode::FireWork;
		Vector3 Normal = Vector3(0.0f, 0.0f, 0.0f);
	};

private:
	ID3D11Buffer* m_VertexBuffer = nullptr;

	ID3D11InputLayout* m_VertexLayout = nullptr;
	ID3D11VertexShader* m_VertexShader = nullptr;
	ID3D11PixelShader* m_PixelShader = nullptr;

	// 粒子に貼るテクスチャ。
	ID3D11ShaderResourceView* m_Texture = nullptr;

	// 粒子の位置・速度・寿命をGPU上で更新するComputeShader。
	ID3D11ComputeShader* m_ComputeShader = nullptr;

	// 全粒子の位置・速度・寿命・色・サイズを保持するBuffer。
	ID3D11Buffer* m_ParticleBuffer = nullptr;

	// 描画時にVertexShaderから粒子データを読み込むためのSRV（入力）。
	ID3D11ShaderResourceView* m_ParticleSRV = nullptr;

	// 更新時にComputeShaderから粒子データを書き込むためのUAV（出力）。
	ID3D11UnorderedAccessView* m_ParticleUAV = nullptr;

	// ComputeShaderへ、粒子更新用のパラメータを渡す。
	ID3D11Buffer* m_UpdateConstantBuffer = nullptr;

	// VertexShaderへ、ViewProjection行列とビルボード用のCameraRight / CameraUpを渡す。
	ID3D11Buffer* m_RenderConstantBuffer = nullptr;

	// EmitCursorでリングバッファのように粒子発生位置を進める。
	int m_EmitCursor = 0;
	int m_DrawFramesRemaining = 0;  // 最後に粒を出してから、あと何フレーム描くか

	float m_Time = 0.0f;  // シェーダーに渡す経過フレーム数

	std::vector<EmitRequest> m_EmitRequests;

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;

	bool IsReady() const;

	void Clear();

#ifdef _DEBUG
	void DebugPrintParticleCount();
#endif

	void SetTexture(const char* fileName);

	void EmitFireWork(Vector3 position, int count);
	void EmitFloatUp(Vector3 position, int count);

	void EmitSpark(Vector3 position, int count);
	void EmitLanding(Vector3 position, int count);
	void EmitWallKick(Vector3 position, Vector3 wallNormal, int count);

	void EmitRain(Vector3 position, int count);

private:
	void ReleaseResource();

	// GPUで粒を動かし、必要なら新しい粒を出す
	void DispatchUpdate(
		float deltaFrame,
		const EmitRequest* emitRequest
	);

	void DrawParticles();

	void AddParticleRequest(
		Vector3 position,
		int count,
		EmitMode mode,
		Vector3 normal = Vector3(0.0f, 0.0f, 0.0f)
	);


};
