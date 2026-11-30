#pragma once

#include <vector>

#include "main.h"
#include "gameObject.h"

#include "stageModuleManager.h"

class Scene;
class StageBlock;
class StageMaskBlock;
class Polygon3D;
class LaserWall;
class JumpPad;
class TimeCoin;

// 一定距離を越えたら削除するStageBlockの記録。
// 通常の進行削除とは別に、個別タイミングで消したい床や足場に使う。
struct DistanceDeleteStageBlock
{
	StageBlock* stageBlock = nullptr;
	float deleteDistance = 0.0f;
	bool isDeleted = false;
};

// 生成済みRoomのZ範囲。
// プレイヤーが通過したRoomを判定し、Z戻り防止用のClamp更新に使う。
struct StageRoomProgressArea
{
	float startZ = 0.0f;
	float endZ = 0.0f;
};

// 通過したブロックをプールに戻した後も、ゴール演出で同じ配置を映せるように部屋のIDと出現距離を残す。
struct StageRoomRecord
{
	int id = -1;
	float distance = 0.0f;
	bool isGoalCameraRebuilt = false;
};

// 取得済みTimeCoinの記録。
struct CollectedTimeCoinRecord
{
	Vector3 position = Vector3(0.0f, 0.0f, 0.0f);
	Vector3 size = Vector3(0.7f, 0.7f, 0.7f);

	float addTime = 0.0f;
};

// ステージ上のブロック、障害物、レーザー、ジャンプ台、TimeCoinを管理するクラス。
class StageBlockManager : public GameObject
{
private:
	// Sceneが所有するブロックのうち、衝突対象と障害物を記録する。
	std::vector<StageBlock*> m_StageBlocks;
	std::vector<StageBlock*> m_Obstacles;

	// ステージ中で頻繁に生成・削除されるオブジェクトを再利用する。
	bool m_IsPoolPreCreated = false;

	int m_InitialObstaclePoolCount = 50;
	std::vector<StageMaskBlock*> m_ObstaclePool;

	std::vector<LaserWall*> m_LaserWalls;
	std::vector<LaserWall*> m_LaserWallPool;

	std::vector<JumpPad*> m_JumpPads;
	std::vector<JumpPad*> m_JumpPadPool;

	int m_InitialTimeCoinPoolCount = 10;
	std::vector<TimeCoin*> m_TimeCoins;
	std::vector<TimeCoin*> m_TimeCoinPool;

	// 取得済みコインの記録。現在は記録のみ行う。
	std::vector<CollectedTimeCoinRecord> m_CollectedTimeCoinRecords;

	// ゴールカメラ中にブロックを再生成する区間の記録。
	std::vector<StageRoomRecord> m_RoomRecords;

	std::vector<Polygon3D*> m_CommentUIs;
	std::vector<DistanceDeleteStageBlock> m_DistanceDeleteStageBlocks;

	// Room通過判定用のZ範囲。
	// オブジェクトをRoom単位で持たず、Clamp更新タイミングだけ管理する。
	std::vector<StageRoomProgressArea> m_RoomProgressAreas;

	// Roomデータを保持し、進行距離に応じて次のRoomを生成する。
	StageModuleManager m_StageModuleManager;

	// 案内の表示距離と、区間の生成間隔。
	float m_CommentVisibleDistance = 35.0f;

	float m_NextStageModuleSpawnDistance = 40.0f;  // 次の部屋を生成するプレイヤーの進行距離
	float m_StageModuleSpawnInterval = 40.0f;

	float m_SpawnZ = 90.0f;  // 部屋の生成距離をワールドZ座標に直すためのオフセット
	float m_PlayerBaseZ = 13.0f;

	// プレイヤーが移動できるX範囲。
	float m_DefaultWalkMinX = 15.0f;
	float m_DefaultWalkMaxX = 35.0f;

	// プレイヤーが戻れない最小Z座標。
	float m_StartClampBackOffset = 10.0f;
	float m_MinClampZ = 0.0f;

	// Room終端をどれだけ越えたら、そのRoomを通過済みにするか。
	float m_RoomClampPassedOffset = 0.0f;

	// ステージの終端Z。
	float m_FinalClampZ = 0.0f;
	bool m_HasFinalClampZ = false;

	float m_StageGenerateEndDistance = 5000.0f;
	bool m_IsFinalStageModuleSpawned = false;
	bool m_IsFixedStage = false;

	// ゴール演出用、Z制限を解除。
	bool m_IsGoalZClampReleased = false;

private:
	// プレイヤーの進行距離に合わせて次の部屋を配置する
	void UpdateStageModuleSpawn();

	void AddRoomRecord(
		int id,
		float distance
	);

	float SpawnStageModule(
		const StageModuleData& module,
		bool isFinalModule,
		int moduleID
	);

	void SpawnStageModuleBlockAtDistance(
		const StageModuleObjectData& objectData,
		float spawnDistance
	);

	void SpawnStageModuleObject(const StageModuleObjectData& objectData);

	void SpawnStageModuleLaserWall(const StageModuleObjectData& objectData);
	void SpawnStageModuleJumpPad(const StageModuleObjectData& objectData);
	void SpawnStageModuleTimeCoin(const StageModuleObjectData& objectData);
	void SpawnStageModuleCommentUI(const StageModuleObjectData& objectData);

	void ClearLaserWalls();
	void ClearJumpPads();
	void ClearTimeCoins();
	void ClearCommentUIs();

	void UpdateCommentVisible();
	void UpdateDistanceDeleteStageBlocks();

	float GetProgressDistance();

	void AddRoomProgressArea(
		float roomStartZ,
		float roomEndZ
	);

	// 通過した部屋の記録を消し、後ろに戻れる範囲を更新する
	void DeletePassedRoomProgressAreas(float playerZ);

	void DestroyObjectsBehindMinClampZ();

	void PreCreateObjectPools();

	StageMaskBlock* GetObstacleFromPool();
	void ReturnObstacleToPool(StageMaskBlock* obstacle);

	LaserWall* GetLaserWallFromPool();
	void ReturnLaserWallToPool(LaserWall* laserWall);

	JumpPad* GetJumpPadFromPool();
	void ReturnJumpPadToPool(JumpPad* jumpPad);

	TimeCoin* GetTimeCoinFromPool();
	void ReturnTimeCoinToPool(TimeCoin* timeCoin);

public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;

	void AddStageBlock(StageBlock* stageBlock);

	void RemoveStageBlock(StageBlock* stageBlock);

	// 登録されたブロックが有効か確認する
	bool HasActiveStageBlock(const StageBlock* stageBlock) const;

	bool IsHitAnyStageBlock(
		Vector3 position,
		Vector3 size
	);

	StageBlock* GetHitStageBlock(
		Vector3 position,
		Vector3 size
	);

	// プレイヤーの足が乗っているブロックと、その面を探す
	StageBlock* GetSupportStageBlock(
		Vector3 playerPosition,
		Vector3 hitSize,
		Vector3& outSurfacePoint,
		Vector3& outNormal
	);

	// 着地位置から波紋を広げる
	void EmitLandingRipple(Vector3 playerPosition, Vector3 hitSize);

	// 触れた面から隣のブロックに波紋を広げる
	void EmitContactRipple(
		StageBlock* source,
		Vector3 contactPosition,
		Vector3 surfaceNormal
	);

	bool IsHitAnyObstacleExcept(
		StageBlock* ignoreBlock,
		Vector3 position,
		Vector3 size
	);

	bool IsHitAnyLaser(
		Vector3 position,
		Vector3 size
	);

	void AddDistanceDeleteStageBlock(
		StageBlock* stageBlock,
		float deleteDistance
	);

	// プレイヤーの横幅を考慮して、左右に移動できる範囲を求める
	bool GetWalkableXRange(
		float playerZ,
		float playerHalfSizeX,
		float& outMinX,
		float& outMaxX
	);

	bool GetStageZClampRange(
		float playerHalfSizeZ,
		float& outMinZ,
		float& outMaxZ
	);

	void SetStageGenerateEndDistance(float distance);
	float GetStageGenerateEndDistance() const;
	float GetStageGenerateEndWorldZ() const;

	const StageModuleManager& GetStageModules() const { return m_StageModuleManager; }
	// 指定した部屋を配置し、その出口のZ座標を返す
	float SpawnFixedRoom(const StageModuleData& module, float startZ, bool isFinalModule);
	bool IsFinalStageModuleSpawned() const;

	void ReleaseGoalZClamp();
	bool IsGoalZClampReleased() const;

	void AddCollectedTimeCoinRecord(
		Vector3 position,
		Vector3 size,
		float addTime
	);

	// ゴールカメラの近くに、通過済みの部屋のブロックを再配置する
	void RebuildPassedStageBlocks(float cameraZ);

	void UpdateGoalCameraStage(float cameraZ);

	const std::vector<StageRoomRecord>& GetRoomRecords() const
	{
		return m_RoomRecords;
	}

	const std::vector<CollectedTimeCoinRecord>& GetCollectedTimeCoinRecords() const
	{
		return m_CollectedTimeCoinRecords;
	}
};
