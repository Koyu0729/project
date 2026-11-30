#pragma once

#include "UIQuadBase.h"

#include <array>

class StageBlockManager;
struct GroundLoadData;

class StageOuterFloorAndWalls : public UIQuadBase
{
  public:
	// 外周の床と壁に使う色をステージに合わせて切り替える
	enum class Lighting
	{
		Default,
		NightCity
	};

  private:
	// カメラの前後で使い回す床タイルの枚数
	static constexpr int TileCount = 13;
	static constexpr float TileLength = 192.0f;
	static constexpr float FloorWidth = 2304.0f;

	// 床の模様ひとつ分の長さ
	static constexpr float TextureRepeatLength = 16.0f;
	static constexpr float WallHeight = 5.0f;

	std::array<float, TileCount> m_TileCenters{};

	// 最後に床を並べたときのカメラの区画番号
	int m_CameraTile = 0;
	bool m_HasPlacedTiles = false;

	Lighting m_Lighting = Lighting::Default;
	float m_FloorCenterX = 25.0f;
	float m_FloorY = 0.61f;
	float m_LeftWallX = 15.0f;
	float m_RightWallX = 35.0f;

	StageBlockManager* m_Stage = nullptr;
	ID3D11RasterizerState* m_TwoSidedRasterizer = nullptr;

	// カメラの前後に外周の床タイルを並べ直す
	void RecycleTiles(float cameraZ);

	// カメラの前後にある外周の床を描く
	void DrawFloor();

	// コースの両端に壁を描く
	void DrawSideWalls(float cameraX);

	// コースの片側に、ステージの長さに合わせて壁を描く
	void DrawWall(float x, float minZ, float maxZ, float cameraX);

  public:
	void Init() override;
	void Uninit() override;
	void Draw() override;

	void SetLayout(
	    const GroundLoadData& ground,
	    StageBlockManager& stage,
	    Lighting lighting = Lighting::Default
	);
};
