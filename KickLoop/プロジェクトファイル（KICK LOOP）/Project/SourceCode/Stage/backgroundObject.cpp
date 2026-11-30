#include "backgroundObject.h"

#include "renderer.h"
#include "modelRenderer.h"
#include "texture.h"

// 通常の背景モデルに使うシェーダーを読み込む
void BackgroundObject::Init()
{
	InitShaders("shader\\unlitTextureVS.cso", "shader\\unlitTexturePS.cso");
}

// ビルの外壁や窓、道路の反射に使うシェーダーとテクスチャを読み込む
void BackgroundObject::InitCity()
{
	InitShaders("shader\\cityFacadeVS.cso", "shader\\cityFacadePS.cso");
	m_FacadeTiles[0] =
	    Texture::Load("asset\\model\\cityDistrict8K\\CityReferencePanel.dds");
	m_FacadeTiles[1] =
	    Texture::Load("asset\\model\\cityDistrict8K\\CityReferenceWindows.dds");
	m_FacadeTiles[2] =
	    Texture::Load("asset\\model\\cityDistrict8K\\CityReferenceRelief.dds");
	m_FacadeTiles[3] =
	    Texture::Load("asset\\model\\cityDistrict8K\\CityReferenceProjection.dds");
	m_FacadeTiles[4] =
	    Texture::Load("asset\\model\\cityDistrict8K\\CityStreetReflection.dds");
}

// 背景モデルを描く準備をして、指定したシェーダーを読み込む
void BackgroundObject::InitShaders(const char* vertexShader, const char* pixelShader)
{
	if (m_ModelRenderer != nullptr)
	{
		delete m_ModelRenderer;
		m_ModelRenderer = nullptr;
	}

	m_ModelRenderer = new ModelRenderer();

	Renderer::CreateVertexShader(
		&m_VertexShader,
		&m_VertexLayout,
		vertexShader
	);

	Renderer::CreatePixelShader(
		&m_PixelShader,
		pixelShader
	);

	GameObject::SetActive(true);
	SetVisible(true);
}

void BackgroundObject::Uninit()
{
	if (m_ModelRenderer != nullptr)
	{
		delete m_ModelRenderer;
		m_ModelRenderer = nullptr;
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

	// 街区の描画に使っていたテクスチャ参照を外す
	m_FacadeTiles[0] = nullptr;
	m_FacadeTiles[1] = nullptr;
	m_FacadeTiles[2] = nullptr;
	m_FacadeTiles[3] = nullptr;
	m_FacadeTiles[4] = nullptr;
	m_ModelPath.clear();
}

void BackgroundObject::Update()
{
}

void BackgroundObject::Draw()
{
	if (!Active())
	{
		return;
	}

	if (!Visible())
	{
		return;
	}

	if (m_ModelRenderer == nullptr)
	{
		return;
	}

	if (m_ModelPath.empty())
	{
		return;
	}

	Renderer::GetDeviceContext()->IASetInputLayout(m_VertexLayout);

	Renderer::GetDeviceContext()->VSSetShader(
		m_VertexShader,
		nullptr,
		0
	);

	Renderer::GetDeviceContext()->PSSetShader(
		m_PixelShader,
		nullptr,
		0
	);

	XMMATRIX scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
	XMMATRIX rotation = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
	XMMATRIX translation = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
	XMMATRIX world = scale * rotation * translation;

	Renderer::SetWorldMatrix(world);

	// ビルを描く間だけ、外壁や窓のテクスチャも使う
	if (m_FacadeTiles[0])
	{
		Renderer::GetDeviceContext()->PSSetShaderResources(1, 5, m_FacadeTiles);
	}
	m_ModelRenderer->Draw();

	// 次のモデルにビルの模様が付かないように、ここでテクスチャを外す
	if (m_FacadeTiles[0])
	{
		ID3D11ShaderResourceView* cleared[5]{};
		Renderer::GetDeviceContext()->PSSetShaderResources(1, 5, cleared);
	}
}

void BackgroundObject::LoadModel(const char* path)
{
	if (path == nullptr)
	{
		return;
	}

	if (m_ModelRenderer == nullptr)
	{
		return;
	}

	m_ModelPath = path;

	if (m_ModelPath.empty())
	{
		return;
	}

	m_ModelRenderer->Load(m_ModelPath.c_str());
}

void BackgroundObject::LoadModel(const std::string& path)
{
	LoadModel(path.c_str());
}

void BackgroundObject::AddMoveZ(float move)
{
	m_Position.z -= move;
}

void BackgroundObject::SetActive(bool active)
{
	GameObject::SetActive(active);
}

bool BackgroundObject::IsActive() const
{
	return Active();
}

bool BackgroundObject::HasModel() const
{
	if (m_ModelRenderer == nullptr)
	{
		return false;
	}

	if (m_ModelPath.empty())
	{
		return false;
	}

	return true;
}
