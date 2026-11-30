#include "main.h"
#include "renderer.h"
#include "texture.h"
#include "stageBlock.h"
#include "SurfaceRippleTiming.h"
#include "surfaceRippleNetwork.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <new>

constexpr int NUM_VERTICES = 24;

// 波紋の経路データがピクセルシェーダーと同じサイズか確認する
static_assert(sizeof(BoxRipple::FacePaths) == 16, "Ripple face-path layout mismatch");
static_assert(sizeof(BoxRipple::Window) == 48, "Ripple window layout mismatch");
static_assert(sizeof(BoxRipple::PathSet) == 9312, "Ripple path-set layout mismatch");

// 六面分の頂点を作る
void StageBlock::BuildVertexData(
	VERTEX_3D* vertex
)
{
	vertex[0].Position = XMFLOAT3(-1.0f, 1.0f, -1.0f);
	vertex[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[0].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);

	vertex[1].Position = XMFLOAT3(1.0f, 1.0f, -1.0f);
	vertex[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[1].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);

	vertex[2].Position = XMFLOAT3(-1.0f, 1.0f, 1.0f);
	vertex[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[2].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);

	vertex[3].Position = XMFLOAT3(1.0f, 1.0f, 1.0f);
	vertex[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[3].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);

	if (!m_IsUVFlipZ)
	{
		vertex[0].TexCoord = XMFLOAT2(0.0f, 0.0f);
		vertex[1].TexCoord = XMFLOAT2(1.0f, 0.0f);
		vertex[2].TexCoord = XMFLOAT2(0.0f, 1.0f);
		vertex[3].TexCoord = XMFLOAT2(1.0f, 1.0f);
	}
	else
	{
		vertex[0].TexCoord = XMFLOAT2(0.0f, 1.0f);
		vertex[1].TexCoord = XMFLOAT2(1.0f, 1.0f);
		vertex[2].TexCoord = XMFLOAT2(0.0f, 0.0f);
		vertex[3].TexCoord = XMFLOAT2(1.0f, 0.0f);
	}

	vertex[4].Position = XMFLOAT3(-1.0f, -1.0f, 1.0f);
	vertex[4].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[4].TexCoord = XMFLOAT2(0.0f, 0.0f);
	vertex[4].Normal = XMFLOAT3(0.0f, -1.0f, 0.0f);

	vertex[5].Position = XMFLOAT3(1.0f, -1.0f, 1.0f);
	vertex[5].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[5].TexCoord = XMFLOAT2(1.0f, 0.0f);
	vertex[5].Normal = XMFLOAT3(0.0f, -1.0f, 0.0f);

	vertex[6].Position = XMFLOAT3(-1.0f, -1.0f, -1.0f);
	vertex[6].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[6].TexCoord = XMFLOAT2(0.0f, 1.0f);
	vertex[6].Normal = XMFLOAT3(0.0f, -1.0f, 0.0f);

	vertex[7].Position = XMFLOAT3(1.0f, -1.0f, -1.0f);
	vertex[7].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[7].TexCoord = XMFLOAT2(1.0f, 1.0f);
	vertex[7].Normal = XMFLOAT3(0.0f, -1.0f, 0.0f);

	vertex[8].Position = XMFLOAT3(-1.0f, 1.0f, -1.0f);
	vertex[8].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[8].TexCoord = XMFLOAT2(0.0f, 0.0f);
	vertex[8].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

	vertex[9].Position = XMFLOAT3(1.0f, 1.0f, -1.0f);
	vertex[9].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[9].TexCoord = XMFLOAT2(1.0f, 0.0f);
	vertex[9].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

	vertex[10].Position = XMFLOAT3(-1.0f, -1.0f, -1.0f);
	vertex[10].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[10].TexCoord = XMFLOAT2(0.0f, 1.0f);
	vertex[10].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

	vertex[11].Position = XMFLOAT3(1.0f, -1.0f, -1.0f);
	vertex[11].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[11].TexCoord = XMFLOAT2(1.0f, 1.0f);
	vertex[11].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

	vertex[12].Position = XMFLOAT3(1.0f, 1.0f, 1.0f);
	vertex[12].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[12].TexCoord = XMFLOAT2(0.0f, 0.0f);
	vertex[12].Normal = XMFLOAT3(0.0f, 0.0f, 1.0f);

	vertex[13].Position = XMFLOAT3(-1.0f, 1.0f, 1.0f);
	vertex[13].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[13].TexCoord = XMFLOAT2(1.0f, 0.0f);
	vertex[13].Normal = XMFLOAT3(0.0f, 0.0f, 1.0f);

	vertex[14].Position = XMFLOAT3(1.0f, -1.0f, 1.0f);
	vertex[14].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[14].TexCoord = XMFLOAT2(0.0f, 1.0f);
	vertex[14].Normal = XMFLOAT3(0.0f, 0.0f, 1.0f);

	vertex[15].Position = XMFLOAT3(-1.0f, -1.0f, 1.0f);
	vertex[15].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[15].TexCoord = XMFLOAT2(1.0f, 1.0f);
	vertex[15].Normal = XMFLOAT3(0.0f, 0.0f, 1.0f);

	vertex[16].Position = XMFLOAT3(1.0f, 1.0f, -1.0f);
	vertex[16].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[16].TexCoord = XMFLOAT2(0.0f, 0.0f);
	vertex[16].Normal = XMFLOAT3(1.0f, 0.0f, 0.0f);

	vertex[17].Position = XMFLOAT3(1.0f, 1.0f, 1.0f);
	vertex[17].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[17].TexCoord = XMFLOAT2(1.0f, 0.0f);
	vertex[17].Normal = XMFLOAT3(1.0f, 0.0f, 0.0f);

	vertex[18].Position = XMFLOAT3(1.0f, -1.0f, -1.0f);
	vertex[18].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[18].TexCoord = XMFLOAT2(0.0f, 1.0f);
	vertex[18].Normal = XMFLOAT3(1.0f, 0.0f, 0.0f);

	vertex[19].Position = XMFLOAT3(1.0f, -1.0f, 1.0f);
	vertex[19].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[19].TexCoord = XMFLOAT2(1.0f, 1.0f);
	vertex[19].Normal = XMFLOAT3(1.0f, 0.0f, 0.0f);

	vertex[20].Position = XMFLOAT3(-1.0f, 1.0f, 1.0f);
	vertex[20].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[20].TexCoord = XMFLOAT2(0.0f, 0.0f);
	vertex[20].Normal = XMFLOAT3(-1.0f, 0.0f, 0.0f);

	vertex[21].Position = XMFLOAT3(-1.0f, 1.0f, -1.0f);
	vertex[21].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[21].TexCoord = XMFLOAT2(1.0f, 0.0f);
	vertex[21].Normal = XMFLOAT3(-1.0f, 0.0f, 0.0f);

	vertex[22].Position = XMFLOAT3(-1.0f, -1.0f, 1.0f);
	vertex[22].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[22].TexCoord = XMFLOAT2(0.0f, 1.0f);
	vertex[22].Normal = XMFLOAT3(-1.0f, 0.0f, 0.0f);

	vertex[23].Position = XMFLOAT3(-1.0f, -1.0f, -1.0f);
	vertex[23].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	vertex[23].TexCoord = XMFLOAT2(1.0f, 1.0f);
	vertex[23].Normal = XMFLOAT3(-1.0f, 0.0f, 0.0f);

	for (int i = 0; i < NUM_VERTICES; i++)
	{
		vertex[i].TexCoord.x = vertex[i].TexCoord.x * m_UVRepeat.x + m_UVScroll.x;

		vertex[i].TexCoord.y = vertex[i].TexCoord.y * m_UVRepeat.y + m_UVScroll.y;
	}
}

void StageBlock::NormalizeSize()
{
	if (m_Size.x <= 0.001f)
	{
		m_Size.x = 0.001f;
	}

	if (m_Size.y <= 0.001f)
	{
		m_Size.y = 0.001f;
	}

	if (m_Size.z <= 0.001f)
	{
		m_Size.z = 0.001f;
	}
}

void StageBlock::Init()
{
	VERTEX_3D vertex[NUM_VERTICES];

	BuildVertexData(
		vertex
	);

	{
		D3D11_BUFFER_DESC bd{};
		bd.Usage = D3D11_USAGE_DYNAMIC;
		bd.ByteWidth = sizeof(VERTEX_3D) * NUM_VERTICES;
		bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
		bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

		D3D11_SUBRESOURCE_DATA sd{};
		sd.pSysMem = vertex;

		Renderer::GetDevice()->CreateBuffer(
			&bd,
			&sd,
			&m_VertexBuffer
		);
	}

	unsigned int index[36] =
	{
		0, 1, 2,
		1, 3, 2,

		4, 5, 6,
		5, 7, 6,

		8, 9, 10,
		9, 11, 10,

		12, 13, 14,
		13, 15, 14,

		16, 17, 18,
		17, 19, 18,

		20, 21, 22,
		21, 23, 22
	};

	{
		D3D11_BUFFER_DESC bd{};
		bd.Usage = D3D11_USAGE_DEFAULT;
		bd.ByteWidth = sizeof(unsigned int) * 36;
		bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
		bd.CPUAccessFlags = 0;

		D3D11_SUBRESOURCE_DATA sd{};
		sd.pSysMem = index;

		Renderer::GetDevice()->CreateBuffer(
			&bd,
			&sd,
			&m_IndexBuffer
		);
	}

	m_Texture = Texture::Load("asset\\texture\\frameBoxR.png");

	// ブロック表面に波紋を描くシェーダーを読み込む
	Renderer::CreateVertexShader(
		&m_VertexShader,
		&m_VertexLayout,
		"shader\\wallRippleVS.cso"
	);

	Renderer::CreatePixelShader(
		&m_PixelShader,
		"shader\\wallRipplePS.cso"
	);

	// 波紋の初期値を設定し、描画用の定数バッファを作る
	ClearWallKickRipples();
	UpdateRippleHalfSize();
	D3D11_BUFFER_DESC rippleBufferDesc{};
	rippleBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	rippleBufferDesc.ByteWidth = sizeof(m_RippleData);
	rippleBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

	D3D11_SUBRESOURCE_DATA rippleData{};
	rippleData.pSysMem = &m_RippleData;
	const HRESULT rippleResult = Renderer::GetDevice()->CreateBuffer(
		&rippleBufferDesc,
		&rippleData,
		&m_WallKickRippleBuffer
	);
	m_WallKickRipplesDirty = false;
	if (FAILED(rippleResult))
	{
		OutputDebugStringA("Failed to create wall kick ripple constant buffer.\n");
	}
}

void StageBlock::Uninit()
{
	m_Texture = nullptr;
	// 波紋の発生位置と面ごとの経路に使ったメモリを解放する
	ClearWallKickRipples();
	m_RipplePathSets.reset();

	if (m_RipplePathsBuffer)
	{
		m_RipplePathsBuffer->Release();
		m_RipplePathsBuffer = nullptr;
	}

	if (m_WallKickRippleBuffer)
	{
		m_WallKickRippleBuffer->Release();
		m_WallKickRippleBuffer = nullptr;
	}

	if (m_VertexBuffer)
	{
		m_VertexBuffer->Release();
		m_VertexBuffer = nullptr;
	}

	if (m_IndexBuffer)
	{
		m_IndexBuffer->Release();
		m_IndexBuffer = nullptr;
	}

	if (m_VertexLayout)
	{
		m_VertexLayout->Release();
		m_VertexLayout = nullptr;
	}

	if (m_VertexShader)
	{
		m_VertexShader->Release();
		m_VertexShader = nullptr;
	}

	if (m_PixelShader)
	{
		m_PixelShader->Release();
		m_PixelShader = nullptr;
	}
}

// 波紋が出てからの時間を進め、寿命を過ぎたら消す
void StageBlock::Update()
{
	if (!Active())
	{
		return;
	}

	for (int i = 0; i < WallKickRippleCount; ++i)
	{
		StageBlockWallKickRipple& ripple = m_RippleData.pulses[i];

		// 隣のブロックと波がずれないように、波紋を出したフレームは時間を進めない
		const auto frame = SurfaceRipple::ActiveUpdate();
		if (ripple.normalDuration.w <= 0.0f ||
			(frame != 0 && m_RippleStartFrame[i] == frame))
		{
			continue;
		}

		// ゲームの更新に合わせて時間を進める。
		m_WallKickRipplesDirty = true;
		ripple.centerAge.w += 1.0f / GAME_FPS;
		if (ripple.centerAge.w >= ripple.normalDuration.w)
		{
			ripple = {};
		}
	}
}

// 接触した面を波紋の出発点にして、その面の番号を返す
int StageBlock::EmitSurfaceRipple(
	Vector3 contactPosition,
	Vector3 surfaceNormal,
	Vector3* worldOrigin
)
{
	if (!Active())
	{
		return -1;
	}

	const XMVECTOR normalVector =
		XMVectorSet(surfaceNormal.x, surfaceNormal.y, surfaceNormal.z, 0.0f);
	const float normalLengthSquared = XMVectorGetX(XMVector3LengthSq(normalVector));
	if (!std::isfinite(normalLengthSquared) || normalLengthSquared <= 0.000001f ||
		!std::isfinite(contactPosition.x) || !std::isfinite(contactPosition.y) ||
		!std::isfinite(contactPosition.z))
	{
		return -1;
	}

	// 触れた位置と法線を、ブロックから見た座標に直す
	const Vector3 surfacePoint = GetSurfacePoint(contactPosition, surfaceNormal);
	const XMMATRIX rotation =
		XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
	const XMMATRIX inverseRotation = XMMatrixTranspose(rotation);
	XMFLOAT3 localContact;
	XMStoreFloat3(
		&localContact,
		XMVector3TransformNormal(
			XMVectorSet(
				surfacePoint.x - m_Position.x,
				surfacePoint.y - m_Position.y,
				surfacePoint.z - m_Position.z,
				0.0f
			),
			inverseRotation
		)
	);

	XMFLOAT3 localNormal;
	XMStoreFloat3(
		&localNormal,
		XMVector3TransformNormal(normalVector, inverseRotation)
	);

	// 法線のX・Y・Z成分のうち、絶対値が一番大きい軸から触れた面を決める
	XMFLOAT3 faceNormal(0.0f, 0.0f, 0.0f);
	int sourceFace;
	if (fabsf(localNormal.x) >= fabsf(localNormal.y) &&
		fabsf(localNormal.x) >= fabsf(localNormal.z))
	{
		faceNormal.x = copysignf(1.0f, localNormal.x);
		sourceFace = BoxRipple::FaceIndex(0, faceNormal.x);
	}
	else if (fabsf(localNormal.y) >= fabsf(localNormal.z))
	{
		faceNormal.y = copysignf(1.0f, localNormal.y);
		sourceFace = BoxRipple::FaceIndex(1, faceNormal.y);
	}
	else
	{
		faceNormal.z = copysignf(1.0f, localNormal.z);
		sourceFace = BoxRipple::FaceIndex(2, faceNormal.z);
	}

	// 触れた位置が面からはみ出したら端に寄せ、法線方向の座標を表面に合わせる
	UpdateRippleHalfSize();
	const XMFLOAT4& halfSize = m_RippleData.boxHalfSize;
	localContact.x = std::max(-halfSize.x, std::min(localContact.x, halfSize.x));
	localContact.y = std::max(-halfSize.y, std::min(localContact.y, halfSize.y));
	localContact.z = std::max(-halfSize.z, std::min(localContact.z, halfSize.z));
	if (faceNormal.x != 0.0f)
	{
		localContact.x = faceNormal.x * halfSize.x;
	}
	else if (faceNormal.y != 0.0f)
	{
		localContact.y = faceNormal.y * halfSize.y;
	}
	else
	{
		localContact.z = faceNormal.z * halfSize.z;
	}

	// 発生位置と寿命を記録し、この箱の各面に届く経路を作る。
	const float reach = halfSize.w;
	const int rippleIndex = BeginRipple(reach);
	if (rippleIndex < 0)
	{
		return -1;
	}
	StageBlockWallKickRipple& ripple = m_RippleData.pulses[rippleIndex];
	ripple.centerAge = XMFLOAT4(localContact.x, localContact.y, localContact.z, 0.0f);
	ripple.normalDuration = XMFLOAT4(
		faceNormal.x,
		faceNormal.y,
		faceNormal.z,
		SurfaceRipple::Duration(reach)
	);
	RebuildRipplePaths(rippleIndex);

	// 隣のブロックでも同じ位置から波を広げるため、面に合わせた位置を返す
	if (worldOrigin)
	{
		const XMVECTOR offset =
			XMVector3TransformNormal(XMLoadFloat3(&localContact), rotation);
		*worldOrigin = m_Position +
			Vector3(XMVectorGetX(offset), XMVectorGetY(offset), XMVectorGetZ(offset));
	}
	return sourceFace;
}

// 新しい波紋を入れる枠を選び、波紋を出したフレームと届く距離を記録する
int StageBlock::BeginRipple(float reach)
{
	if (!m_RipplePathSets)
	{
		m_RipplePathSets.reset(new (std::nothrow)
								   BoxRipple::PathSet[WallKickRippleCount]{});
		if (!m_RipplePathSets)
		{
			return -1;
		}
	}

	// 2枠とも使っていたら、古い方を新しい波紋に使う
	int rippleIndex = 0;
	for (int i = 0; i < WallKickRippleCount; ++i)
	{
		if (m_RippleData.pulses[i].normalDuration.w <= 0.0f)
		{
			rippleIndex = i;
			break;
		}
		if (m_RippleData.pulses[i].centerAge.w >
			m_RippleData.pulses[rippleIndex].centerAge.w)
		{
			rippleIndex = i;
		}
	}

	m_WallKickRipplesDirty = true;
	m_RipplePathsDirty = true;
	m_RippleStartFrame[rippleIndex] = SurfaceRipple::ActiveUpdate();
	if (rippleIndex == 0)
	{
		m_RippleData.reachByPulse.x = reach;
	}
	else
	{
		m_RippleData.reachByPulse.y = reach;
	}
	return rippleIndex;
}

// ブロックの回転と大きさから、波紋が通る六つの面を作る
bool StageBlock::GetRippleGeometry(RippleSurface::Block& geometry) const
{
	using namespace RippleSurface;
	if (!Active() || !Visible() || Destroy() || !(m_Alpha > 0.0f))
	{
		return false;
	}

	// どれかの辺がほぼ0なら、このブロックには波紋を渡さない
	const float half[] = {
		fabsf(m_Scale.x * m_Size.x),
		fabsf(m_Scale.y * m_Size.y),
		fabsf(m_Scale.z * m_Size.z)
	};
	for (float extent : half)
	{
		if (!std::isfinite(extent) || extent <= 0.0001f)
		{
			return false;
		}
	}

	const XMMATRIX rotation =
		XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
	const Vec3 center{m_Position.x, m_Position.y, m_Position.z};
	Vec3 axes[3];
	for (int i = 0; i < 3; ++i)
	{
		axes[i] = {
			XMVectorGetX(rotation.r[i]),
			XMVectorGetY(rotation.r[i]),
			XMVectorGetZ(rotation.r[i])
		};
	}

	// 各面の中心と外向きの法線、縦横の向きと中心から端までの長さを求める
	for (int face = 0; face < 6; ++face)
	{
		const int axis = face / 2, u = (axis + 1) % 3, v = (axis + 2) % 3;
		const Vec3 normal = Mul(axes[axis], BoxRipple::FaceSign(face));
		geometry.faces[face] = {
			Add(center, Mul(normal, half[axis])),
			axes[u],
			axes[v],
			normal,
			half[u],
			half[v]
		};
	}
	return true;
}

// 今のブロックの大きさで波紋がどこまで届くか返す
float StageBlock::GetSurfaceRippleReach()
{
	UpdateRippleHalfSize();
	return m_RippleData.boxHalfSize.w;
}

// 隣のブロックから届いた波紋を、元の波紋と同じタイミングで広げる
void StageBlock::EmitSurfaceContinuation(
	const BoxRipple::PathSet& paths,
	float reach,
	Vector3 worldOrigin
)
{
	// どの面にも経路が届いていなければ、このブロックには波紋を出さない。
	if (!Active() ||
		!std::any_of(
			std::begin(paths.faces),
			std::end(paths.faces),
			[](const BoxRipple::FacePaths& face)
			{
				return face.count > 0;
			}
		))
	{
		return;
	}

	UpdateRippleHalfSize();
	const int slot = BeginRipple(reach);
	if (slot < 0)
	{
		return;
	}

	// 波が出た位置をこの箱から見た座標に直し、隣から届いた経路と一緒に保存する
	m_RipplePathSets[slot] = paths;
	auto& pulse = m_RippleData.pulses[slot];
	const XMMATRIX inverse = XMMatrixTranspose(
		XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z)
	);
	const Vector3 delta = worldOrigin - m_Position;
	const XMVECTOR localOrigin =
		XMVector3TransformNormal(XMVectorSet(delta.x, delta.y, delta.z, 0), inverse);
	XMStoreFloat4(&pulse.centerAge, XMVectorSetW(localOrigin, 0));
	pulse.normalDuration = XMFLOAT4(0, 0, 0, SurfaceRipple::Duration(reach));
}

// 表示中の波紋をすべて消す
void StageBlock::ClearWallKickRipples()
{
	m_WallKickRipplesDirty = true;
	m_RipplePathsDirty = false;
	for (StageBlockWallKickRipple& ripple : m_RippleData.pulses)
	{
		ripple = {};
	}
}

// ブロックの大きさを変えたら、波の中心座標にも同じ倍率をかける
static float ResizeRippleCoordinate(float coordinate, float oldHalfSize, float newHalfSize)
{
	if (oldHalfSize > 0.0f)
	{
		return coordinate * newHalfSize / oldHalfSize;
	}
	return 0.0f;
}

// ブロックの大きさに合わせて到達距離と再生中の波紋を更新する
void StageBlock::UpdateRippleHalfSize()
{
	XMFLOAT4 halfSize(
		fabsf(m_Scale.x * m_Size.x),
		fabsf(m_Scale.y * m_Size.y),
		fabsf(m_Scale.z * m_Size.z),
		0.0f
	);
	const XMFLOAT4 oldHalfSize = m_RippleData.boxHalfSize;
	if (halfSize.x != oldHalfSize.x || halfSize.y != oldHalfSize.y ||
		halfSize.z != oldHalfSize.z)
	{
		// 箱を平らに開き、長い2辺を足した長さと残りの辺から対角線の長さを求める
		float fullExtents[] =
			{halfSize.x * 2.0f, halfSize.y * 2.0f, halfSize.z * 2.0f};
		std::sort(fullExtents, fullExtents + 3);
		const float upperBound =
			std::hypot(fullExtents[2] + fullExtents[1], fullExtents[0]);
		halfSize.w = std::max(12.0f, 1.35f * upperBound + 0.5f);
		m_RippleData.boxHalfSize = halfSize;
		m_WallKickRipplesDirty = true;
		for (int i = 0; i < WallKickRippleCount; ++i)
		{
			StageBlockWallKickRipple& ripple = m_RippleData.pulses[i];
			if (ripple.normalDuration.w > 0.0f)
			{
				// 箱の大きさが変わると継ぎ目がずれるので、隣から来た波紋は消す
				if (ripple.normalDuration.x == 0 && ripple.normalDuration.y == 0 &&
					ripple.normalDuration.z == 0)
				{
					ripple = {};
					continue;
				}

				// この箱で出た波紋は、広がり具合を保って中心と経路を新しい大きさに合わせる
				const float progress = ripple.centerAge.w / ripple.normalDuration.w;
				if (i == 0)
				{
					m_RippleData.reachByPulse.x = halfSize.w;
				}
				else
				{
					m_RippleData.reachByPulse.y = halfSize.w;
				}
				ripple.normalDuration.w = SurfaceRipple::Duration(halfSize.w);
				ripple.centerAge.w = progress * ripple.normalDuration.w;
				ripple.centerAge.x = ResizeRippleCoordinate(ripple.centerAge.x, oldHalfSize.x, halfSize.x);
				ripple.centerAge.y = ResizeRippleCoordinate(ripple.centerAge.y, oldHalfSize.y, halfSize.y);
				ripple.centerAge.z = ResizeRippleCoordinate(ripple.centerAge.z, oldHalfSize.z, halfSize.z);
				RebuildRipplePaths(i);
			}
		}
	}
}

// 波紋が出た面から箱を平らに開いて、各面までの経路を作り直す
void StageBlock::RebuildRipplePaths(int rippleIndex)
{
	if (!m_RipplePathSets)
	{
		return;
	}
	const StageBlockWallKickRipple& ripple = m_RippleData.pulses[rippleIndex];
	const float center[] =
		{ripple.centerAge.x, ripple.centerAge.y, ripple.centerAge.z};
	const float normal[] =
		{ripple.normalDuration.x, ripple.normalDuration.y, ripple.normalDuration.z};
	const float half[] = {
		m_RippleData.boxHalfSize.x,
		m_RippleData.boxHalfSize.y,
		m_RippleData.boxHalfSize.z
	};
	BoxRipple::BuildPaths(m_RipplePathSets[rippleIndex], center, normal, half);
	m_RipplePathsDirty = true;
}

// このブロックの波紋と面ごとの経路を描画用のバッファに渡す
void StageBlock::BindWallKickRipples()
{
	UpdateRippleHalfSize();
	if (m_WallKickRipplesDirty && m_WallKickRippleBuffer)
	{
		Renderer::GetDeviceContext()->UpdateSubresource(
			m_WallKickRippleBuffer,
			0,
			nullptr,
			&m_RippleData,
			0,
			0
		);
		m_WallKickRipplesDirty = false;
	}
	Renderer::GetDeviceContext()->PSSetConstantBuffers(5, 1, &m_WallKickRippleBuffer);

	const bool hasActiveRipple = m_RippleData.pulses[0].normalDuration.w > 0.0f ||
		m_RippleData.pulses[1].normalDuration.w > 0.0f;

	// 波紋が初めて届いたときにバッファを作る。中身を送るのは経路が変わったときだけ
	if (hasActiveRipple && m_RipplePathSets)
	{
		if (!m_RipplePathsBuffer)
		{
			D3D11_BUFFER_DESC description{};
			description.Usage = D3D11_USAGE_DEFAULT;
			description.ByteWidth = sizeof(BoxRipple::PathSet) * WallKickRippleCount;
			description.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
			D3D11_SUBRESOURCE_DATA initialData{};
			initialData.pSysMem = m_RipplePathSets.get();
			const HRESULT result = Renderer::GetDevice()->CreateBuffer(
				&description,
				&initialData,
				&m_RipplePathsBuffer
			);
			if (SUCCEEDED(result))
			{
				m_RipplePathsDirty = false;
			}
		}
		else if (m_RipplePathsDirty)
		{
			Renderer::GetDeviceContext()->UpdateSubresource(
				m_RipplePathsBuffer,
				0,
				nullptr,
				m_RipplePathSets.get(),
				0,
				0
			);
			m_RipplePathsDirty = false;
		}
	}
	ID3D11Buffer* pathBuffer = nullptr;
	if (hasActiveRipple)
	{
		pathBuffer = m_RipplePathsBuffer;
	}
	Renderer::GetDeviceContext()->PSSetConstantBuffers(6, 1, &pathBuffer);
}

void StageBlock::Draw()
{
	if (!Active())
	{
		return;
	}

	if (m_Alpha <= 0.0f)
	{
		return;
	}

	Renderer::GetDeviceContext()->IASetInputLayout(
		m_VertexLayout
	);

	Renderer::GetDeviceContext()->VSSetShader(
		m_VertexShader,
		NULL,
		0
	);

	Renderer::GetDeviceContext()->PSSetShader(
		m_PixelShader,
		NULL,
		0
	);

	MATERIAL material{};

	if (m_IsRainbow)
	{
		float time = (float)GetTickCount64() * 0.001f * m_RainbowSpeed;

		XMFLOAT3 rainbowColor = GetRainbowColor(time);

		material.Diffuse = XMFLOAT4(rainbowColor.x, rainbowColor.y, rainbowColor.z, m_Alpha);
	}
	else
	{
		material.Diffuse = m_Color;

		material.Diffuse.w = m_Alpha;
	}

	material.TextureEnable = true;

	Renderer::SetMaterial(
		material
	);
	// このブロックに届いた波紋を描画に反映する。
	BindWallKickRipples();

	if (m_Texture)
	{
		Renderer::GetDeviceContext()->PSSetShaderResources(
			0,
			1,
			&m_Texture
		);
	}

	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;

	Renderer::GetDeviceContext()->IASetVertexBuffers(
		0,
		1,
		&m_VertexBuffer,
		&stride,
		&offset
	);

	Renderer::GetDeviceContext()->IASetIndexBuffer(
		m_IndexBuffer,
		DXGI_FORMAT_R32_UINT,
		0
	);

	Renderer::GetDeviceContext()->IASetPrimitiveTopology(
		D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
	);

	XMMATRIX scale = XMMatrixScaling(m_Scale.x * m_Size.x, m_Scale.y * m_Size.y, m_Scale.z * m_Size.z);

	XMMATRIX rotation = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);

	XMMATRIX translation = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);

	XMMATRIX world = scale * rotation * translation;

	Renderer::SetWorldMatrix(
		world
	);

	D3D11_RASTERIZER_DESC rasterizerDesc{};
	rasterizerDesc.FillMode = D3D11_FILL_SOLID;
	rasterizerDesc.CullMode = D3D11_CULL_NONE;
	rasterizerDesc.FrontCounterClockwise = false;
	rasterizerDesc.DepthClipEnable = true;

	ID3D11RasterizerState* rasterizerState = nullptr;

	Renderer::GetDevice()->CreateRasterizerState(
		&rasterizerDesc,
		&rasterizerState
	);

	Renderer::GetDeviceContext()->RSSetState(
		rasterizerState
	);

	if (rasterizerState)
	{
		rasterizerState->Release();
		rasterizerState = nullptr;
	}

	Renderer::GetDeviceContext()->DrawIndexed(
		36,
		0,
		0
	);
}

void StageBlock::SetTexture(const char* path)
{
	if (path == nullptr)
	{
		return;
	}

	m_Texture = Texture::Load(path);
}

void StageBlock::SetUVFlipZ(bool isFlip)
{
	m_IsUVFlipZ = isFlip;

	UpdateVertexUV();
}

void StageBlock::SetSize(Vector3 size)
{
	m_Size = size;

	NormalizeSize();
}

Vector3 StageBlock::GetSize() const
{
	return m_Size;
}

Vector3 StageBlock::GetMin() const
{
	Vector3 halfSize;

	halfSize.x = m_Scale.x * m_Size.x;

	halfSize.y = m_Scale.y * m_Size.y;

	halfSize.z = m_Scale.z * m_Size.z;

	return Vector3(
		m_Position.x - halfSize.x,
		m_Position.y - halfSize.y,
		m_Position.z - halfSize.z
	);
}

// 触れた位置を、法線が向いている面の上に合わせる
Vector3 StageBlock::GetSurfacePoint(Vector3 position, Vector3 normal) const
{
	XMMATRIX rotation = XMMatrixIdentity();
	if (m_UseOBBHit)
	{
		rotation =
			XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
	}

	XMMATRIX inverseRotation = XMMatrixTranspose(rotation);
	Vector3 delta = position - m_Position;
	XMVECTOR localPoint = XMVector3TransformNormal(
		XMVectorSet(delta.x, delta.y, delta.z, 0.0f),
		inverseRotation
	);
	XMVECTOR localNormal = XMVector3TransformNormal(
		XMVectorSet(normal.x, normal.y, normal.z, 0.0f),
		inverseRotation
	);
	XMVECTOR halfSize = XMVectorSet(
		m_Scale.x * m_Size.x,
		m_Scale.y * m_Size.y,
		m_Scale.z * m_Size.z,
		0.0f
	);
	localPoint = XMVectorClamp(localPoint, XMVectorNegate(halfSize), halfSize);

	// 法線が向いている軸だけを面の端に合わせる。
	XMVECTOR absNormal = XMVectorAbs(localNormal);
	float x = XMVectorGetX(absNormal);
	float y = XMVectorGetY(absNormal);
	float z = XMVectorGetZ(absNormal);
	if (x >= y && x >= z)
	{
		localPoint = XMVectorSetX(
			localPoint,
			copysignf(XMVectorGetX(halfSize), XMVectorGetX(localNormal))
		);
	}
	else if (y >= z)
	{
		localPoint = XMVectorSetY(
			localPoint,
			copysignf(XMVectorGetY(halfSize), XMVectorGetY(localNormal))
		);
	}
	else
	{
		localPoint = XMVectorSetZ(
			localPoint,
			copysignf(XMVectorGetZ(halfSize), XMVectorGetZ(localNormal))
		);
	}

	XMVECTOR surfacePoint = XMVector3TransformNormal(localPoint, rotation);
	return m_Position +
		Vector3(
			   XMVectorGetX(surfacePoint),
			   XMVectorGetY(surfacePoint),
			   XMVectorGetZ(surfacePoint)
		);
}

// 足元から最も近い着地面を探し、接触位置と法線を返す
bool StageBlock::GetSupportPoint(
	Vector3 footPosition,
	Vector3 playerHalfSize,
	Vector3& outSurfacePoint,
	Vector3& outNormal
) const
{
	outSurfacePoint = footPosition;
	outNormal = Vector3(0.0f, 1.0f, 0.0f);
	if (!Active())
	{
		return false;
	}

	XMMATRIX rotation = XMMatrixIdentity();
	if (m_UseOBBHit)
	{
		rotation =
			XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
	}
	const XMMATRIX inverseRotation = XMMatrixTranspose(rotation);
	const XMVECTOR halfSize = XMVectorSet(
		fabsf(m_Scale.x * m_Size.x),
		fabsf(m_Scale.y * m_Size.y),
		fabsf(m_Scale.z * m_Size.z),
		0.0f
	);
	const XMVECTOR feet = XMVectorSet(
		footPosition.x - m_Position.x,
		footPosition.y - m_Position.y,
		footPosition.z - m_Position.z,
		0.0f
	);
	const XMVECTOR localFeet = XMVector3TransformNormal(feet, inverseRotation);
	const XMVECTOR localUp = XMVector3TransformNormal(
		XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f),
		inverseRotation
	);
	const XMFLOAT3 faceNormals[] = {
		XMFLOAT3(1.0f, 0.0f, 0.0f),
		XMFLOAT3(-1.0f, 0.0f, 0.0f),
		XMFLOAT3(0.0f, 1.0f, 0.0f),
		XMFLOAT3(0.0f, -1.0f, 0.0f),
		XMFLOAT3(0.0f, 0.0f, 1.0f),
		XMFLOAT3(0.0f, 0.0f, -1.0f)
	};

	// 上向きの面に足元を投影し、足の当たり判定が届く面を探す
	bool found = false;
	float nearestDistanceSquared = 0.0f;
	for (const XMFLOAT3& face : faceNormals)
	{
		const XMVECTOR localNormal = XMLoadFloat3(&face);
		const XMVECTOR normal = XMVector3TransformNormal(localNormal, rotation);
		if (XMVectorGetY(normal) < 0.001f)
		{
			continue;
		}

		const float extent =
			XMVectorGetX(XMVector3Dot(XMVectorAbs(localNormal), halfSize));
		const float verticalOffset =
			(extent - XMVectorGetX(XMVector3Dot(localFeet, localNormal))) /
			XMVectorGetY(normal);
		if (fabsf(verticalOffset) > 0.2f)
		{
			continue;
		}
		const XMVECTOR projectedPoint = XMVectorMultiplyAdd(
			localUp,
			XMVectorReplicate(verticalOffset),
			localFeet
		);
		const XMVECTOR closestBoxPoint =
			XMVectorClamp(projectedPoint, XMVectorNegate(halfSize), halfSize);
		const float distance =
			extent - XMVectorGetX(XMVector3Dot(closestBoxPoint, localNormal));
		const XMVECTOR localPoint = XMVectorMultiplyAdd(
			localNormal,
			XMVectorReplicate(distance),
			closestBoxPoint
		);
		const XMVECTOR worldPoint = XMVector3TransformNormal(localPoint, rotation);
		const Vector3 point(
			m_Position.x + XMVectorGetX(worldPoint),
			m_Position.y + XMVectorGetY(worldPoint),
			m_Position.z + XMVectorGetZ(worldPoint)
		);
		const float heightDifference = fabsf(point.y - footPosition.y);
		if (heightDifference > 0.2f ||
			fabsf(point.x - footPosition.x) > playerHalfSize.x + 0.001f ||
			fabsf(point.z - footPosition.z) > playerHalfSize.z + 0.001f)
		{
			continue;
		}

		// 着地できる面がいくつかあれば、足元に一番近い面を選ぶ
		const Vector3 delta = point - footPosition;
		const float distanceSquared =
			delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
		if (found && distanceSquared >= nearestDistanceSquared)
		{
			continue;
		}
		found = true;
		nearestDistanceSquared = distanceSquared;
		outSurfacePoint = point;
		outNormal =
			Vector3(XMVectorGetX(normal), XMVectorGetY(normal), XMVectorGetZ(normal));
	}
	return found;
}

Vector3 StageBlock::GetMax() const
{
	Vector3 halfSize;

	halfSize.x = m_Scale.x * m_Size.x;

	halfSize.y = m_Scale.y * m_Size.y;

	halfSize.z = m_Scale.z * m_Size.z;

	return Vector3(
		m_Position.x + halfSize.x,
		m_Position.y + halfSize.y,
		m_Position.z + halfSize.z
	);
}

// ブロックと対象の接触を調べる
bool StageBlock::IsHitAABB(
	Vector3 position,
	Vector3 size
) const
{
	if (!Active())
	{
		return false;
	}

	Vector3 min = GetMin();

	Vector3 max = GetMax();

	Vector3 otherMin = Vector3(position.x - size.x, position.y - size.y, position.z - size.z);

	Vector3 otherMax = Vector3(position.x + size.x, position.y + size.y, position.z + size.z);

	if (max.x <= otherMin.x)
	{
		return false;
	}

	if (min.x >= otherMax.x)
	{
		return false;
	}

	if (max.y <= otherMin.y)
	{
		return false;
	}

	if (min.y >= otherMax.y)
	{
		return false;
	}

	if (max.z <= otherMin.z)
	{
		return false;
	}

	if (min.z >= otherMax.z)
	{
		return false;
	}

	return true;
}

bool StageBlock::IsHit(
	Vector3 position,
	Vector3 size
)
{
	if (m_UseOBBHit)
	{
		return IsHitOBB(
			position,
			size
		);
	}

	return IsHitAABB(
		position,
		size
	);
}

bool StageBlock::IsHitOBB(
	Vector3 position,
	Vector3 size
) const
{
	if (!Active())
	{
		return false;
	}

	Vector3 blockHalfSize;

	blockHalfSize.x = m_Scale.x * m_Size.x;

	blockHalfSize.y = m_Scale.y * m_Size.y;

	blockHalfSize.z = m_Scale.z * m_Size.z;

	XMMATRIX blockRotation = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);

	XMVECTOR blockAxis[3];

	blockAxis[0] =
		XMVector3Normalize(
			XMVector3TransformNormal(
				XMVectorSet(
					1.0f,
					0.0f,
					0.0f,
					0.0f
				),
				blockRotation
			)
		);

	blockAxis[1] =
		XMVector3Normalize(
			XMVector3TransformNormal(
				XMVectorSet(
					0.0f,
					1.0f,
					0.0f,
					0.0f
				),
				blockRotation
			)
		);

	blockAxis[2] =
		XMVector3Normalize(
			XMVector3TransformNormal(
				XMVectorSet(
					0.0f,
					0.0f,
					1.0f,
					0.0f
				),
				blockRotation
			)
		);

	XMVECTOR otherAxis[3];

	otherAxis[0] = XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);

	otherAxis[1] = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

	otherAxis[2] = XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);

	float blockHalf[3] =
	{
		blockHalfSize.x,
		blockHalfSize.y,
		blockHalfSize.z
	};

	float otherHalf[3] =
	{
		size.x,
		size.y,
		size.z
	};

	XMVECTOR blockCenter = XMVectorSet(m_Position.x, m_Position.y, m_Position.z, 0.0f);

	XMVECTOR otherCenter = XMVectorSet(position.x, position.y, position.z, 0.0f);

	XMVECTOR centerDiff = XMVectorSubtract(otherCenter, blockCenter);

	XMVECTOR checkAxis[15];

	checkAxis[0] = blockAxis[0];
	checkAxis[1] = blockAxis[1];
	checkAxis[2] = blockAxis[2];

	checkAxis[3] = otherAxis[0];
	checkAxis[4] = otherAxis[1];
	checkAxis[5] = otherAxis[2];

	checkAxis[6] = XMVector3Cross(blockAxis[0], otherAxis[0]);
	checkAxis[7] = XMVector3Cross(blockAxis[0], otherAxis[1]);
	checkAxis[8] = XMVector3Cross(blockAxis[0], otherAxis[2]);

	checkAxis[9] = XMVector3Cross(blockAxis[1], otherAxis[0]);
	checkAxis[10] = XMVector3Cross(blockAxis[1], otherAxis[1]);
	checkAxis[11] = XMVector3Cross(blockAxis[1], otherAxis[2]);

	checkAxis[12] = XMVector3Cross(blockAxis[2], otherAxis[0]);
	checkAxis[13] = XMVector3Cross(blockAxis[2], otherAxis[1]);
	checkAxis[14] = XMVector3Cross(blockAxis[2], otherAxis[2]);

	for (int i = 0; i < 15; i++)
	{
		float axisLengthSq = XMVectorGetX(XMVector3LengthSq(checkAxis[i]));

		if (axisLengthSq <= 0.000001f)
		{
			continue;
		}

		XMVECTOR axis = XMVector3Normalize(checkAxis[i]);

		float distance = XMVectorGetX(XMVector3Dot(centerDiff, axis));

		if (distance < 0.0f)
		{
			distance = -distance;
		}

		float blockRadius = 0.0f;

		for (int blockAxisIndex = 0; blockAxisIndex < 3; blockAxisIndex++)
		{
			float dot = XMVectorGetX(XMVector3Dot(blockAxis[blockAxisIndex], axis));

			if (dot < 0.0f)
			{
				dot = -dot;
			}

			blockRadius += blockHalf[blockAxisIndex] * dot;
		}

		float otherRadius = 0.0f;

		for (int otherAxisIndex = 0; otherAxisIndex < 3; otherAxisIndex++)
		{
			float dot = XMVectorGetX(XMVector3Dot(otherAxis[otherAxisIndex], axis));

			if (dot < 0.0f)
			{
				dot = -dot;
			}

			otherRadius += otherHalf[otherAxisIndex] * dot;
		}

		if (distance > blockRadius + otherRadius)
		{
			return false;
		}
	}

	return true;
}

// 斜面の高さと法線を求める
bool StageBlock::GetSlopeRideSurfaceY(
	Vector3 position,
	Vector3 size,
	float& outSurfaceY,
	Vector3& outNormal
)
{
	outSurfaceY = 0.0f;
	outNormal = Vector3(0.0f, 1.0f, 0.0f);

	XMMATRIX rotation = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);

	XMMATRIX inverseRotation = XMMatrixInverse(nullptr, rotation);

	XMVECTOR localPoint =
		XMVector3TransformCoord(
			XMVectorSet(
				position.x - m_Position.x,
				position.y - m_Position.y,
				position.z - m_Position.z,
				1.0f
			),
			inverseRotation
		);

	float localX = XMVectorGetX(localPoint);

	float localZ = XMVectorGetZ(localPoint);

	Vector3 halfSize = Vector3(m_Scale.x * m_Size.x, m_Scale.y * m_Size.y, m_Scale.z * m_Size.z);

	if (localX < -halfSize.x || localX > halfSize.x)
	{
		return false;
	}

	if (localZ < -halfSize.z || localZ > halfSize.z)
	{
		return false;
	}

	XMVECTOR worldTopCenter =
		XMVector3TransformCoord(
			XMVectorSet(
				0.0f,
				halfSize.y,
				0.0f,
				1.0f
			),
			rotation
		);

	worldTopCenter =
		XMVectorAdd(
			worldTopCenter,
			XMVectorSet(
				m_Position.x,
				m_Position.y,
				m_Position.z,
				0.0f
			)
		);

	XMVECTOR worldNormalVector =
		XMVector3Normalize(
			XMVector3TransformNormal(
				XMVectorSet(
					0.0f,
					1.0f,
					0.0f,
					0.0f
				),
				rotation
			)
		);

	Vector3 normal =
		Vector3(
			XMVectorGetX(worldNormalVector),
			XMVectorGetY(worldNormalVector),
			XMVectorGetZ(worldNormalVector)
		);

	if (fabsf(normal.y) < 0.001f)
	{
		return false;
	}

	float topCenterX = XMVectorGetX(worldTopCenter);

	float topCenterY = XMVectorGetY(worldTopCenter);

	float topCenterZ = XMVectorGetZ(worldTopCenter);

	float surfaceY =
		topCenterY -
		normal.x * (position.x - topCenterX) / normal.y -
		normal.z * (position.z - topCenterZ) / normal.y;

	float playerBottomY = position.y - size.y;

	float distance = playerBottomY - surfaceY;

	if (distance < 0.0f)
	{
		distance = -distance;
	}

	if (distance > 1.20f)
	{
		return false;
	}

	outSurfaceY = surfaceY;

	outNormal = normal;

	return true;
}

bool StageBlock::GetSlopeRideNormal(
	Vector3 position,
	Vector3 size,
	Vector3& outNormal
)
{
	float surfaceY = 0.0f;

	return GetSlopeRideSurfaceY(
		position,
		size,
		surfaceY,
		outNormal
	);
}

bool StageBlock::GetHitNormal(
	Vector3 position,
	Vector3 size,
	Vector3& outNormal
)
{
	outNormal = Vector3(0.0f, 0.0f, 0.0f);

	if (!IsHit(
		position,
		size
	))
	{
		return false;
	}

	Vector3 halfSize = Vector3(m_Scale.x * m_Size.x, m_Scale.y * m_Size.y, m_Scale.z * m_Size.z);

	XMMATRIX rotation = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);

	XMMATRIX inverseRotation = XMMatrixInverse(nullptr, rotation);

	XMVECTOR localPoint =
		XMVector3TransformCoord(
			XMVectorSet(
				position.x - m_Position.x,
				position.y - m_Position.y,
				position.z - m_Position.z,
				1.0f
			),
			inverseRotation
		);

	float localX = XMVectorGetX(localPoint);

	float localY = XMVectorGetY(localPoint);

	float localZ = XMVectorGetZ(localPoint);

	float penetrationX = halfSize.x + size.x - fabsf(localX);

	float penetrationY = halfSize.y + size.y - fabsf(localY);

	float penetrationZ = halfSize.z + size.z - fabsf(localZ);

	Vector3 localNormal = Vector3(0.0f, 0.0f, 0.0f);

	if (penetrationX <= penetrationY && penetrationX <= penetrationZ)
	{
		if (localX >= 0.0f)
		{
			localNormal.x = 1.0f;
		}
		else
		{
			localNormal.x = -1.0f;
		}
	}
	else if (penetrationY <= penetrationX && penetrationY <= penetrationZ)
	{
		if (localY >= 0.0f)
		{
			localNormal.y = 1.0f;
		}
		else
		{
			localNormal.y = -1.0f;
		}
	}
	else
	{
		if (localZ >= 0.0f)
		{
			localNormal.z = 1.0f;
		}
		else
		{
			localNormal.z = -1.0f;
		}
	}

	XMVECTOR worldNormalVector =
		XMVector3Normalize(
			XMVector3TransformNormal(
				XMVectorSet(
					localNormal.x,
					localNormal.y,
					localNormal.z,
					0.0f
				),
				rotation
			)
		);

	outNormal =
		Vector3(
			XMVectorGetX(worldNormalVector),
			XMVectorGetY(worldNormalVector),
			XMVectorGetZ(worldNormalVector)
		);

	return true;
}

bool StageBlock::IsHitTopFace(
	Vector3 position,
	Vector3 size,
	Vector3& outNormal
)
{
	outNormal = Vector3(0.0f, 1.0f, 0.0f);

	if (!GetHitNormal(
		position,
		size,
		outNormal
	))
	{
		return false;
	}

	if (outNormal.y >= 0.35f)
	{
		return true;
	}

	return false;
}

void StageBlock::SetUseOBBHit(bool useOBBHit)
{
	m_UseOBBHit = useOBBHit;
}

void StageBlock::SetBlockRotation(Vector3 rotation)
{
	m_Rotation = rotation;
}

void StageBlock::AddUVScroll(float scroll)
{
	if (!m_IsUVScroll)
	{
		return;
	}

	m_UVScroll.x += scroll * m_UVScrollDirection.x;

	m_UVScroll.y += scroll * m_UVScrollDirection.y;

	UpdateVertexUV();
}

void StageBlock::UpdateVertexUV()
{
	if (m_VertexBuffer == nullptr)
	{
		return;
	}

	VERTEX_3D vertex[NUM_VERTICES];

	BuildVertexData(
		vertex
	);

	D3D11_MAPPED_SUBRESOURCE msr{};

	Renderer::GetDeviceContext()->Map(
		m_VertexBuffer,
		0,
		D3D11_MAP_WRITE_DISCARD,
		0,
		&msr
	);

	VERTEX_3D* mappedVertex = (VERTEX_3D*)msr.pData;

	for (int i = 0; i < NUM_VERTICES; i++)
	{
		mappedVertex[i] = vertex[i];
	}

	Renderer::GetDeviceContext()->Unmap(
		m_VertexBuffer,
		0
	);
}

void StageBlock::SetUVScrollDirection(XMFLOAT2 direction)
{
	m_UVScrollDirection = direction;
}

void StageBlock::SetUVScroll(bool isScroll)
{
	m_IsUVScroll = isScroll;
}

void StageBlock::SetUVRepeat(XMFLOAT2 repeat)
{
	if (repeat.x <= 0.0f)
	{
		repeat.x = 1.0f;
	}

	if (repeat.y <= 0.0f)
	{
		repeat.y = 1.0f;
	}

	m_UVRepeat = repeat;

	UpdateVertexUV();
}

void StageBlock::SetRainbow(bool isRainbow)
{
	m_IsRainbow = isRainbow;
}

void StageBlock::SetRainbowSpeed(float speed)
{
	if (speed <= 0.0f)
	{
		speed = 1.0f;
	}

	m_RainbowSpeed = speed;
}

void StageBlock::SetAlpha(float alpha)
{
	if (alpha < 0.0f)
	{
		alpha = 0.0f;
	}

	if (alpha > 1.0f)
	{
		alpha = 1.0f;
	}

	m_Alpha = alpha;
}

XMFLOAT3 StageBlock::GetRainbowColor(float time) const
{
	float r = sinf(time + 0.0f) * 0.5f + 0.5f;

	float g = sinf(time + 2.094f) * 0.5f + 0.5f;

	float b = sinf(time + 4.188f) * 0.5f + 0.5f;

	return XMFLOAT3(
		r,
		g,
		b
	);
}

void StageBlock::SetColor(
	float r,
	float g,
	float b,
	float a
)
{
	if (a < 0.0f)
	{
		a = 0.0f;
	}

	if (a > 1.0f)
	{
		a = 1.0f;
	}

	m_Color = XMFLOAT4(r, g, b, a);

	m_Alpha = a;
}