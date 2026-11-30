#pragma once

#include "main.h"
#include "renderer.h"
#include "gameObject.h"
#include "boxRipplePaths.h"
namespace RippleSurface
{
struct Block;
}

#include <memory>
#include <cstdint>

// ピクセルシェーダーの定数バッファに渡す波紋1個分のデータ
struct StageBlockWallKickRipple
{
	// 発生位置と経過時間。
	XMFLOAT4 centerAge = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
	// 波紋が出た面の法線と、消えるまでの時間
	XMFLOAT4 normalDuration = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
};

static_assert(sizeof(StageBlockWallKickRipple) == 32, "Wall ripple shader layout mismatch");

// 同時に描画する波紋2個とブロックの大きさ
struct StageBlockRippleConstants
{
	StageBlockWallKickRipple pulses[2]{};
	XMFLOAT4 boxHalfSize = XMFLOAT4(1.0f, 1.0f, 1.0f, 12.0f);
	XMFLOAT4 reachByPulse{};
};

static_assert(sizeof(StageBlockRippleConstants) == 96, "Surface ripple shader layout mismatch");

// ステージ上に配置する基本ブロック。
// 描画、AABB/OBB当たり判定、接触面の法線、壁アクション可否をまとめて持つ。
class StageBlock : public GameObject
{
protected:
	ID3D11Buffer* m_VertexBuffer = nullptr;
	ID3D11InputLayout* m_VertexLayout = nullptr;
	ID3D11Buffer* m_IndexBuffer = nullptr;
	ID3D11VertexShader* m_VertexShader = nullptr;
	ID3D11PixelShader* m_PixelShader = nullptr;
	ID3D11ShaderResourceView* m_Texture = nullptr;
	ID3D11Buffer* m_WallKickRippleBuffer = nullptr;
	bool m_WallKickRipplesDirty = false;

	// 波紋が出たフレームと、箱の6面をどう伝わるかを波紋ごとに覚えておく
	static constexpr int WallKickRippleCount = 2;
	StageBlockRippleConstants m_RippleData{};
	std::uint64_t m_RippleStartFrame[WallKickRippleCount]{};
	std::unique_ptr<BoxRipple::PathSet[]> m_RipplePathSets;
	ID3D11Buffer* m_RipplePathsBuffer = nullptr;
	bool m_RipplePathsDirty = false;

	Vector3 m_Size = Vector3(1.0f, 1.0f, 1.0f);
	XMFLOAT4 m_Color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);

	XMFLOAT2 m_UVScroll = XMFLOAT2(0.0f, 0.0f);
	XMFLOAT2 m_UVScrollDirection = XMFLOAT2(1.0f, 0.0f);
	XMFLOAT2 m_UVRepeat = XMFLOAT2(1.0f, 1.0f);

	bool m_IsUVFlipZ = false;
	bool m_IsUVScroll = true;

	bool m_IsRainbow = false;
	float m_RainbowSpeed = 1.0f;
	float m_Alpha = 1.0f;

	// ブロックごとに、壁キック、壁スライド、よじ登りの可否を切り替える。
	int m_WallKickGroupId = -1;
	bool m_CanAddWallKickGauge = true;

	bool m_CanWallKick = true;
	bool m_CanWallSlide = true;
	bool m_CanClimb = true;

	// 回転した足場や斜面だけOBBを使う。
	bool m_UseOBBHit = false;

	bool m_IsGoalTopBlock = false;

protected:
	void BuildVertexData(VERTEX_3D* vertex);
	void NormalizeSize();
	// 今の波紋と各面の経路をシェーダーに渡す
	void BindWallKickRipples();
	// 大きさの変更に合わせて到達距離を更新する
	void UpdateRippleHalfSize();
	// 指定した波紋が各面に届く経路を作り直す
	void RebuildRipplePaths(int rippleIndex);
	// 新しい波紋を書き込む枠を選ぶ
	int BeginRipple(float reach);

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;

	void SetTexture(const char* path);

	// 触れた面に波紋を出し、隣に伝えるために波紋の位置と面番号を返す
	int EmitSurfaceRipple(
		Vector3 contactPosition,
		Vector3 surfaceNormal,
		Vector3* worldOrigin = nullptr
	);

	// 隣のブロックと接しているか調べるために、6面の向きと広さを求める
	bool GetRippleGeometry(RippleSurface::Block& geometry) const;

	// 波紋が広がる最大の距離を返す
	float GetSurfaceRippleReach();

	// 別のブロックから受け取った経路で波紋を再生する
	void EmitSurfaceContinuation(
		const BoxRipple::PathSet& paths,
		float reach,
		Vector3 worldOrigin
	);

	// 再利用する前に残っている波紋を消す
	void ClearWallKickRipples();

	void SetUVFlipZ(bool isFlip);
	void AddUVScroll(float scroll);
	void UpdateVertexUV();

	void SetUVScrollDirection(XMFLOAT2 direction);
	void SetUVScroll(bool isScroll);
	void SetUVRepeat(XMFLOAT2 repeat);

	void SetSize(Vector3 size);
	Vector3 GetSize() const;

	Vector3 GetMin() const;
	Vector3 GetMax() const;
	// 指定した位置を、壁の法線が向いている面の上に合わせる
	Vector3 GetSurfacePoint(Vector3 position, Vector3 normal) const;
	// 足元が触れた面の位置と法線を返す
	bool GetSupportPoint(
		Vector3 footPosition,
		Vector3 playerHalfSize,
		Vector3& outSurfacePoint,
		Vector3& outNormal
	) const;

	virtual void SetColor(
		float r,
		float g,
		float b,
		float a
	);

	void SetRainbow(bool isRainbow);
	void SetRainbowSpeed(float speed);
	void SetAlpha(float alpha);
	XMFLOAT3 GetRainbowColor(float time) const;

	bool IsHit(
		Vector3 position,
		Vector3 size
	);

	bool IsHitAABB(
		Vector3 position,
		Vector3 size
	) const;

	bool IsHitOBB(
		Vector3 position,
		Vector3 size
	) const;

	bool GetHitNormal(
		Vector3 position,
		Vector3 size,
		Vector3& outNormal
	);

	bool IsHitTopFace(
		Vector3 position,
		Vector3 size,
		Vector3& outNormal
	);

	void SetUseOBBHit(bool useOBBHit);
	void SetBlockRotation(Vector3 rotation);

	// 足元にあるブロック上面の法線を求める
	bool GetSlopeRideNormal(
		Vector3 position,
		Vector3 size,
		Vector3& outNormal
	);

	// プレイヤーの足元で、斜面の高さと法線を求める
	bool GetSlopeRideSurfaceY(
		Vector3 position,
		Vector3 size,
		float& outSurfaceY,
		Vector3& outNormal
	);

	void SetWallKickGroupId(int groupId)
	{
		m_WallKickGroupId = groupId;
	}

	int GetWallKickGroupId() const
	{
		return m_WallKickGroupId;
	}

	void SetCanAddWallKickGauge(bool canAdd)
	{
		m_CanAddWallKickGauge = canAdd;
	}

	bool CanAddWallKickGauge() const
	{
		return m_CanAddWallKickGauge;
	}

	void SetCanWallKick(bool canWallKick)
	{
		m_CanWallKick = canWallKick;
	}

	bool CanWallKick() const
	{
		return m_CanWallKick;
	}

	void SetCanWallSlide(bool canWallSlide)
	{
		m_CanWallSlide = canWallSlide;
	}

	bool CanWallSlide() const
	{
		return m_CanWallSlide;
	}

	void SetCanClimb(bool canClimb)
	{
		m_CanClimb = canClimb;
	}

	bool CanClimb() const
	{
		return m_CanClimb;
	}

	void SetGoalTopBlock(bool isGoalTopBlock)
	{
		m_IsGoalTopBlock = isGoalTopBlock;
	}

	bool IsGoalTopBlock() const
	{
		return m_IsGoalTopBlock;
	}
};
