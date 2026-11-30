#include "previousRunMarker.h"
#include "player.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{
	// テープと看板の画像の大きさ、絵を切り出す範囲、テープが切れてから消えるまでの時間。
	constexpr float AtlasWidth = 512.0f;
	constexpr float AtlasHeight = 256.0f;
	constexpr int BreakTicks = GAME_FPS * 2 / 5;
	constexpr float TapeHeight = 0.22f;
	constexpr float TapeDepth = 0.22f;
	const UIRect Ribbon{8, 224, 496, 24};
	const UIRect Plate{8, 56, 248, 100};
	const UIRect WhitePixel{331, 187, 1, 1};
}

// 前回の到達点に置くテープと看板を、両側から描けるように準備する。
void PreviousRunMarker::Init()
{
	SetVisible(false);
	CreateQuad();
	SetTexture("asset\\texture\\previousRunMarker.png");
	D3D11_RASTERIZER_DESC desc{};
	desc.FillMode = D3D11_FILL_SOLID;
	desc.CullMode = D3D11_CULL_NONE;
	desc.DepthClipEnable = TRUE;
	Renderer::GetDevice()->CreateRasterizerState(
		&desc,
		m_TwoSided.GetAddressOf()
	);
}

// テープ用の描画設定と四角形を解放する。
void PreviousRunMarker::Uninit()
{
	m_Player = nullptr;
	m_TwoSided.Reset();
	UIQuadBase::Uninit();
}

// スタート位置と前回の走行距離から、テープを張る位置を決める。
void PreviousRunMarker::SetLayout(
	Player& player,
	float previousDistance,
	float startZ,
	float leftX,
	float rightX,
	float groundY
)
{
	m_Player = nullptr;
	m_BreakFrame = -1;
	SetVisible(false);

	// 前回の記録があり、コースの幅が分かるときだけテープを出す。
	if (!std::isfinite(previousDistance) || previousDistance <= 0.0f ||
		!std::isfinite(startZ + previousDistance) ||
		!std::isfinite(groundY) || !std::isfinite(leftX) ||
		!std::isfinite(rightX) || rightX <= leftX)
	{
		return;
	}

	m_Player = &player;
	m_TargetZ = startZ + previousDistance;
	m_LeftX = leftX;
	m_RightX = rightX;
	m_GroundY = groundY;
	std::snprintf(
		m_DistanceText,
		sizeof(m_DistanceText),
		"%.1fm",
		previousDistance
	);
	SetVisible(true);
}

// プレイヤーが前回の到達点を越えたら、通過した位置からテープを切る。
void PreviousRunMarker::Update()
{
	if (!Visible() || !m_Player)
	{
		return;
	}

	// 切れたテープが消えるまでの時間を数える。
	if (m_BreakFrame >= 0)
	{
		if (++m_BreakFrame >= BreakTicks)
		{
			SetVisible(false);
		}
		return;
	}

	const Vector3 position = m_Player->GetPosition();
	if (position.z > m_TargetZ)
	{
		m_CrossingX = std::max(m_LeftX, std::min(position.x, m_RightX));
		m_ForwardThrow = 1.5f +
			std::max(0.0f,
					 std::min(14.0f, m_Player->GetVelocity().z * BreakTicks));
		m_BreakFrame = 0;
	}
}

// 左右の端を結んだ線から上に、テープや看板を描く。
void PreviousRunMarker::DrawSpan(
	XMFLOAT3 left,
	XMFLOAT3 right,
	float height,
	float topDepth,
	UIRect sprite,
	XMFLOAT4 tint
)
{
	VERTEX_3D v[4]{};

	// ジャンプ中でもテープが見えるように、上側をコースの奥へ少し傾ける。
	v[0].Position = XMFLOAT3(left.x, left.y + height, left.z + topDepth);
	v[1].Position = XMFLOAT3(right.x, right.y + height, right.z + topDepth);
	v[2].Position = left;
	v[3].Position = right;

	// 画像のどこを使うか、テープの四隅に合わせて決める。
	const float u0 = sprite.x / AtlasWidth,
				u1 = (sprite.x + sprite.width) / AtlasWidth;
	const float v0 = sprite.y / AtlasHeight,
				v1 = (sprite.y + sprite.height) / AtlasHeight;
	v[0].TexCoord = {u0, v0};
	v[1].TexCoord = {u1, v0};
	v[2].TexCoord = {u0, v1};
	v[3].TexCoord = {u1, v1};
	for (auto& vertex : v)
	{
		vertex.Normal = {0, 0, -1};
		vertex.Diffuse = tint;
	}
	UpdateQuad(v);
	DrawQuad();
}

// コースの幅に合わせて看板を置き、前回の到達距離を描く。
void PreviousRunMarker::DrawSign(float bottomY)
{
	const float lane = m_RightX - m_LeftX;
	const float scale = std::min(5.0f, lane * 0.36f) / Plate.width;
	const float x = m_LeftX + lane * 0.31f - Plate.width * scale * 0.5f;
	const float z = m_TargetZ + TapeDepth * 0.5f;
	DrawSpan(
		{x, bottomY, z},
		{x + Plate.width * scale, bottomY, z},
		Plate.height * scale,
		0,
		Plate
	);

	// 文字数に合わせて間隔を詰め、数字と単位を看板に収める。
	const int count = static_cast<int>(std::strlen(m_DistanceText));
	const float advance = std::min(24.0f, 214.0f / count) * scale;
	for (int i = 0; i < count; ++i)
	{
		const char c = m_DistanceText[i];
		int index = c - '0';
		if (c == '.')
		{
			index = 10;
		}
		else if (c == 'm')
		{
			index = 11;
		}
		const float left = x + 18.0f * scale + i * advance;
		const float y = bottomY + 11.0f * scale;
		DrawSpan(
			{left, y, z},
			{left + advance, y, z},
			40.0f * scale,
			0,
			{8.0f + 24.0f * index, 176, 24, 40}
		);
	}
}

// 前回の到達点にテープを描く。通り過ぎたら、切れたテープを左右に戻す。
void PreviousRunMarker::Draw()
{
	if (!m_Player || !Visible())
	{
		return;
	}
	const float ahead = m_TargetZ - m_Player->GetPosition().z;
	if (ahead >= 150.0f)
	{
		return;
	}

	// 遠くのテープは薄く描き、通り過ぎたら少しずつ消す。
	const float t = (m_BreakFrame + 1) / float(BreakTicks);
	const float remaining = 1.0f - t;
	SetColor(1, 1, 1, remaining * std::min(1.0f, (150.0f - ahead) / 30.0f));

	// テープを裏からも描けるように、今の描画設定を保存しておく。
	auto* context = Renderer::GetDeviceContext();
	Microsoft::WRL::ComPtr<ID3D11RasterizerState> savedRasterizer;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> savedDepth;
	UINT stencilRef = 0;
	context->RSGetState(savedRasterizer.GetAddressOf());
	context->OMGetDepthStencilState(savedDepth.GetAddressOf(), &stencilRef);
	context->RSSetState(m_TwoSided.Get());

	// 透明な部分は深度を書き込まず、コースの手前に見える部分だけを描く。
	Renderer::SetDepthEnable(false);
	Renderer::SetWorldMatrix(XMMatrixIdentity());
	SetDraw3D();

	const float y = m_GroundY + 1.2f;
	const XMFLOAT3 left{m_LeftX, y, m_TargetZ};
	const XMFLOAT3 right{m_RightX, y, m_TargetZ};

	// コースの両端にテープを支える柱を描く。
	for (float end : {m_LeftX, m_RightX})
	{
		DrawSpan(
			{end - 0.055f, m_GroundY, m_TargetZ},
			{end + 0.055f, m_GroundY, m_TargetZ},
			y + TapeHeight - m_GroundY,
			0,
			WhitePixel,
			{0.49f, 0.73f, 0.70f, 1}
		);
	}

	if (m_BreakFrame < 0)
	{
		DrawSpan(left, right, TapeHeight, TapeDepth, Ribbon);
		DrawSign(y + TapeHeight);
	}
	else
	{
		// 切れたテープを少し前に飛ばしながら、左右の柱に引き戻す。
		const float retract = 1.0f - remaining * remaining;
		const float tipY = y + 0.6f * std::sin(t * XM_PI) - 0.8f * t;
		const float tipZ = m_TargetZ +
			m_ForwardThrow * (1.0f - remaining * remaining * remaining);
		const float leftTip = m_CrossingX + (m_LeftX - m_CrossingX) * retract;
		const float rightTip =
			m_CrossingX + (m_RightX - m_CrossingX) * retract;

		// 模様が縮まないように、残ったテープの長さに合わせて画像を切り出す。
		const float texelsPerMetre = Ribbon.width / (m_RightX - m_LeftX);
		const float leftWidth = (leftTip - m_LeftX) * texelsPerMetre;
		const float rightWidth = (m_RightX - rightTip) * texelsPerMetre;
		DrawSpan(
			left,
			{leftTip, tipY, tipZ},
			TapeHeight,
			TapeDepth,
			{Ribbon.x, Ribbon.y, leftWidth, Ribbon.height}
		);
		DrawSpan(
			{rightTip, tipY, tipZ},
			right,
			TapeHeight,
			TapeDepth,
			{Ribbon.x + Ribbon.width - rightWidth,
			 Ribbon.y,
			 rightWidth,
			 Ribbon.height}
		);
	}

	// 次に描くものに影響しないように、深度と面の描画設定を元に戻す。
	context->OMSetDepthStencilState(savedDepth.Get(), stencilRef);
	context->RSSetState(savedRasterizer.Get());
}
