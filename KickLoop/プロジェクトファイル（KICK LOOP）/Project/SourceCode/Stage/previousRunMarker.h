#pragma once

#include "UIQuadBase.h"
#include <wrl/client.h>

class Player;

// 前回の走行距離を、コースを横切るテープと距離看板で示す。
class PreviousRunMarker : public UIQuadBase
{
public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;
	void SetLayout(
		Player& player,
		float previousDistance,
		float startZ,
		float leftX,
		float rightX,
		float groundY
	);

private:
	void DrawSpan(
		XMFLOAT3 left,
		XMFLOAT3 right,
		float height,
		float topDepth,
		UIRect sprite,
		XMFLOAT4 tint = XMFLOAT4(1, 1, 1, 1)
	);
	void DrawSign(float bottomY);

	Microsoft::WRL::ComPtr<ID3D11RasterizerState> m_TwoSided;
	Player* m_Player = nullptr;

	// テープを張る奥行き、コースの左右の端、地面の高さ。
	float m_TargetZ = 0;
	float m_LeftX = 0;
	float m_RightX = 0;
	float m_GroundY = 0;

	// テープを切ってからのフレーム数。通過前は負の値を使う。
	int m_BreakFrame = -1;

	// テープを切った横位置と、前方へ飛ばす距離。
	float m_CrossingX = 0;
	float m_ForwardThrow = 0;
	char m_DistanceText[48]{};
};
