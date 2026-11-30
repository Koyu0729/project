#include "UIQuadBase.h"
#include "texture.h"

#include <cstring>

// 標準のテクスチャ用シェーダーでUIの四角形を作る。
void UIQuadBase::CreateQuad()
{
	CreateQuad("shader\\unlitTexturePS.cso");
}

// 指定したピクセルシェーダーを使って、四角形の頂点と描画設定を用意する。
void UIQuadBase::CreateQuad(const char* pixelShaderPath)
{
	if (m_VertexBuffer != nullptr)
	{
		return;
	}

	VERTEX_3D vertex[4]{};

	vertex[0].Position = XMFLOAT3(0, 0, 0);
	vertex[0].Normal = XMFLOAT3(0, 0, 0);
	vertex[0].Diffuse = XMFLOAT4(1, 1, 1, 1);
	vertex[0].TexCoord = XMFLOAT2(0, 0);

	vertex[1].Position = XMFLOAT3(1, 0, 0);
	vertex[1].Normal = XMFLOAT3(0, 0, 0);
	vertex[1].Diffuse = XMFLOAT4(1, 1, 1, 1);
	vertex[1].TexCoord = XMFLOAT2(1, 0);

	vertex[2].Position = XMFLOAT3(0, 1, 0);
	vertex[2].Normal = XMFLOAT3(0, 0, 0);
	vertex[2].Diffuse = XMFLOAT4(1, 1, 1, 1);
	vertex[2].TexCoord = XMFLOAT2(0, 1);

	vertex[3].Position = XMFLOAT3(1, 1, 0);
	vertex[3].Normal = XMFLOAT3(0, 0, 0);
	vertex[3].Diffuse = XMFLOAT4(1, 1, 1, 1);
	vertex[3].TexCoord = XMFLOAT2(1, 1);

	D3D11_BUFFER_DESC bd{};
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = sizeof(VERTEX_3D) * 4;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	D3D11_SUBRESOURCE_DATA sd{};
	sd.pSysMem = vertex;

	Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_VertexBuffer);

	m_Texture = Texture::Load("asset\\texture\\kuro.png");

	Renderer::CreateVertexShader(
		&m_VertexShader,
		&m_VertexLayout,
		"shader\\unlitTextureVS.cso"
	);

	Renderer::CreatePixelShader(
		&m_PixelShader,
		pixelShaderPath
	);
}

void UIQuadBase::Uninit()
{
	m_Texture = nullptr;

	if (m_VertexBuffer)
	{
		m_VertexBuffer->Release();
		m_VertexBuffer = nullptr;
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

void UIQuadBase::SetTexture(const char* path)
{
	if (path == nullptr)
	{
		return;
	}

	m_Texture = Texture::Load(path);
}

void UIQuadBase::SetColor(float r, float g, float b, float a)
{
	m_Color = XMFLOAT4(r, g, b, a);
}

void UIQuadBase::SetAlpha(float alpha)
{
	m_Color.w = alpha;
}

void UIQuadBase::UpdateQuad(const VERTEX_3D vertex[4])
{
	if (m_VertexBuffer == nullptr)
	{
		return;
	}

	D3D11_MAPPED_SUBRESOURCE msr{};

	if (FAILED(Renderer::GetDeviceContext()->Map(
		m_VertexBuffer,
		0,
		D3D11_MAP_WRITE_DISCARD,
		0,
		&msr
	)))
	{
		return;
	}

	memcpy(msr.pData, vertex, sizeof(VERTEX_3D) * 4);

	Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);
}

// 画面のどこに画像のどの部分を描くか、四隅の頂点に書き込む。
void UIQuadBase::UpdateRectQuad(const UIRect& rect, const XMFLOAT4& uv)
{
	const float right = rect.x + rect.width;
	const float bottom = rect.y + rect.height;
	VERTEX_3D vertex[4]{};

	vertex[0].Position = XMFLOAT3(rect.x, rect.y, 0.0f);
	vertex[1].Position = XMFLOAT3(right, rect.y, 0.0f);
	vertex[2].Position = XMFLOAT3(rect.x, bottom, 0.0f);
	vertex[3].Position = XMFLOAT3(right, bottom, 0.0f);

	vertex[0].TexCoord = XMFLOAT2(uv.x, uv.y);
	vertex[1].TexCoord = XMFLOAT2(uv.z, uv.y);
	vertex[2].TexCoord = XMFLOAT2(uv.x, uv.w);
	vertex[3].TexCoord = XMFLOAT2(uv.z, uv.w);

	for (VERTEX_3D& point : vertex)
	{
		point.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	}

	UpdateQuad(vertex);
}

// 四角形の描画に使うシェーダー、色、頂点バッファ、テクスチャを設定する。
void UIQuadBase::BindQuad()
{
	ID3D11DeviceContext* context = Renderer::GetDeviceContext();
	context->IASetInputLayout(m_VertexLayout);
	context->VSSetShader(m_VertexShader, nullptr, 0);
	context->PSSetShader(m_PixelShader, nullptr, 0);

	MATERIAL material{};
	material.Diffuse = m_Color;
	material.TextureEnable = m_Texture != nullptr;
	Renderer::SetMaterial(material);

	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	context->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
	context->PSSetShaderResources(0, 1, &m_Texture);
	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
}

// 画面座標で四角形を描くための行列と描画設定をセットする。
void UIQuadBase::SetDraw2D()
{
	Renderer::SetWorldViewProjection2D();
	BindQuad();
}

// 現在の3D用の行列を使い、四角形の描画設定をセットする。
void UIQuadBase::SetDraw3D()
{
	BindQuad();
}

void UIQuadBase::DrawQuad()
{
	Renderer::GetDeviceContext()->Draw(4, 0);
}

// 2D用の描画設定で四角形を描く。
void UIQuadBase::DrawQuad2D()
{
	SetDraw2D();
	DrawQuad();
}

// 指定した色と矩形で画面上に四角形を描く。
void UIQuadBase::DrawRect2D(const UIRect& rect, const XMFLOAT4& color)
{
	m_Color = color;
	UpdateRectQuad(rect);
	DrawQuad2D();
}
