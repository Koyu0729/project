#include "backgroundObjectManager.h"

#include "camera.h"
#include "kosu_s_cri.h"
#include "renderer.h"
#include "stageBlockManager.h"
#include "../../shader/cityPlacement.hlsli"

#include <DirectXCollision.h>
#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace
{
	// ビルの大きさと、コースからどれだけ離して並べるか
	struct DistrictBand
	{
		float widthScale;
		float heightScale;
		float lengthScale;
		float setback;
		float spacing;
		float firstZ[2];
		float yaw[4];
	};

	constexpr float CityScale = 1.5f;

	// 低いビルを手前に、高いビルを奥に並べる。奥が見えるように左右の列をずらす
	constexpr DistrictBand Street =
	    {215, 342, 215, 9, 228, {171, 44}, {0.14f, -0.12f, 0.035f, -0.09f}};
	constexpr DistrictBand Skyline =
	    {310, 695, 310, 131 * CityScale, 355, {235, 14}, {0.19f, -0.09f, -0.16f, 0.07f}
	};
	constexpr float HeightPattern[] = {1.00f, 1.16f, 0.92f, 1.08f};
	constexpr float FullDetailDistance = 260.0f * CityScale;
	constexpr float FoundationEmbedDepth = 0.25f;
}

// ビルのライトをぼかすためのテクスチャとシェーダーを用意する
void BackgroundObjectManager::InitBloom()
{
	auto* device = Renderer::GetDevice();

	// ライトの光だけを描くテクスチャ。ぼかすときに使う小さいサイズも用意する
	D3D11_TEXTURE2D_DESC mask{};
	mask.Width = SCREEN_WIDTH;
	mask.Height = SCREEN_HEIGHT;
	mask.MipLevels = 5;
	mask.ArraySize = 1;
	mask.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	mask.SampleDesc.Count = 1;
	mask.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	mask.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
	ComPtr<ID3D11Texture2D> texture;
	if (FAILED(device->CreateTexture2D(&mask, nullptr, texture.GetAddressOf()))
	    || FAILED(device->CreateRenderTargetView(
	        texture.Get(),
	        nullptr,
	        m_EmissionTarget.GetAddressOf()
	    ))
	    || FAILED(device->CreateShaderResourceView(
	        texture.Get(),
	        nullptr,
	        m_EmissionMap.GetAddressOf()
	    )))
	{
		throw std::runtime_error("Could not create city bloom emission target.");
	}

	// 画面を覆う三角形はシェーダーが頂点番号から作るので、頂点の入力レイアウトは使わない
	std::ifstream file("shader\\cityBloomVS.cso", std::ios::binary);
	const std::vector<char> bytecode{
	    std::istreambuf_iterator<char>(file),
	    std::istreambuf_iterator<char>()
	};
	if (bytecode.empty()
	    || FAILED(device->CreateVertexShader(
	        bytecode.data(),
	        bytecode.size(),
	        nullptr,
	        m_BloomVS.GetAddressOf()
	    )))
	{
		throw std::runtime_error("Could not load shader/cityBloomVS.cso.");
	}
	Renderer::CreatePixelShader(m_BloomPS.GetAddressOf(), "shader\\cityBloomPS.cso");

	// 大きさの違う画像の色をなめらかにつなぐ。画面の端では端の色を使う
	D3D11_SAMPLER_DESC filter{};
	filter.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	filter.AddressU = filter.AddressV = filter.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	filter.ComparisonFunc = D3D11_COMPARISON_NEVER;
	filter.MaxLOD = float(mask.MipLevels - 1);
	if (FAILED(device->CreateSamplerState(&filter, m_BloomSampler.GetAddressOf())))
	{
		throw std::runtime_error("Could not create city bloom sampler.");
	}

	// 画面の透明度はそのままにして、ぼかした光の色を足す
	D3D11_BLEND_DESC blend{};
	auto& target = blend.RenderTarget[0];
	target.BlendEnable = TRUE;
	target.SrcBlend = target.DestBlend = D3D11_BLEND_ONE;
	target.BlendOp = target.BlendOpAlpha = D3D11_BLEND_OP_ADD;
	target.SrcBlendAlpha = D3D11_BLEND_ZERO;
	target.DestBlendAlpha = D3D11_BLEND_ONE;
	target.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED
	    | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
	if (FAILED(device->CreateBlendState(&blend, m_BloomBlend.GetAddressOf())))
	{
		throw std::runtime_error("Could not create city bloom blend state.");
	}
}

// ビルのライトをぼかして、街の画面に重ねる
void BackgroundObjectManager::CompositeBloom(
    ID3D11RenderTargetView* scene,
    ID3D11DepthStencilView* depth
)
{
	auto* context = Renderer::GetDeviceContext();

	// 描画先を街の画面に戻し、ライトのテクスチャを縮小する。光を重ねる間は深度を書き換えない
	context->OMSetRenderTargets(1, &scene, nullptr);
	context->GenerateMips(m_EmissionMap.Get());

	// 光を重ねたあとで戻せるように、今の描画設定を取っておく
	ComPtr<ID3D11BlendState> previousBlend;
	FLOAT blendFactor[4]{};
	UINT sampleMask = 0;
	context->OMGetBlendState(previousBlend.GetAddressOf(), blendFactor, &sampleMask);
	ComPtr<ID3D11InputLayout> previousLayout;
	ComPtr<ID3D11VertexShader> previousVS;
	ComPtr<ID3D11PixelShader> previousPS;
	D3D11_PRIMITIVE_TOPOLOGY previousTopology;
	context->IAGetInputLayout(previousLayout.GetAddressOf());
	context->IAGetPrimitiveTopology(&previousTopology);
	context->VSGetShader(previousVS.GetAddressOf(), nullptr, nullptr);
	context->PSGetShader(previousPS.GetAddressOf(), nullptr, nullptr);

	// 画面いっぱいの三角形に、ぼかしたライトの光を描く
	context->OMSetBlendState(m_BloomBlend.Get(), nullptr, 0xffffffff);
	context->IASetInputLayout(nullptr);
	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	context->VSSetShader(m_BloomVS.Get(), nullptr, 0);
	context->PSSetShader(m_BloomPS.Get(), nullptr, 0);
	context->PSSetShaderResources(6, 1, m_EmissionMap.GetAddressOf());
	context->PSSetSamplers(1, 1, m_BloomSampler.GetAddressOf());
	context->Draw(3, 0);

	// ライトのテクスチャを外して、描画設定を元に戻す
	ID3D11ShaderResourceView* noEmission = nullptr;
	ID3D11SamplerState* noSampler = nullptr;
	context->PSSetShaderResources(6, 1, &noEmission);
	context->PSSetSamplers(1, 1, &noSampler);
	context->PSSetShader(previousPS.Get(), nullptr, 0);
	context->VSSetShader(previousVS.Get(), nullptr, 0);
	context->IASetPrimitiveTopology(previousTopology);
	context->IASetInputLayout(previousLayout.Get());
	context->OMSetBlendState(previousBlend.Get(), blendFactor, sampleMask);
	context->OMSetRenderTargets(1, &scene, depth);
}

// 手前と奥のビルを読み込み、BGMの低音でライトを光らせる準備をする
void BackgroundObjectManager::Init()
{
	InitBloom();
	D3D11_BUFFER_DESC musicBuffer{};
	musicBuffer.ByteWidth = sizeof(XMFLOAT4);
	musicBuffer.Usage = D3D11_USAGE_DEFAULT;
	musicBuffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	Renderer::GetDevice()->CreateBuffer(
	    &musicBuffer,
	    nullptr,
	    m_CityMusicBuffer.ReleaseAndGetAddressOf()
	);
	m_District.InitCity();
	m_District.LoadModel("asset\\model\\cityDistrict8K\\City.obj");
	m_DistantDistrict.InitCity();
	m_DistantDistrict.LoadModel("asset\\model\\cityDistrict8K\\CityHorizon.obj");
}

// 街の描画に使ったモデル、バッファ、ブルーム用の描画設定を解放する
void BackgroundObjectManager::Uninit()
{
	m_BloomBlend.Reset();
	m_BloomSampler.Reset();
	m_BloomPS.Reset();
	m_BloomVS.Reset();
	m_EmissionMap.Reset();
	m_EmissionTarget.Reset();
	m_CityMusicBuffer.Reset();
	m_District.Uninit();
	m_DistantDistrict.Uninit();
	m_Camera = nullptr;
}

// 床の高さとコースの両端をもとに、ビルを並べる位置を決める
void BackgroundObjectManager::SetLayout(
    Camera& camera,
    StageBlockManager& stage,
    float groundSurfaceY
)
{
	m_Camera = &camera;
	m_FoundationY = groundSurfaceY - FoundationEmbedDepth;
	stage.GetWalkableXRange(0.0f, 0.0f, m_WalkMinX, m_WalkMaxX);
}

// カメラに映る街区を描き、低音に合わせてビルの光を重ねる
void BackgroundObjectManager::Draw()
{
	if (m_Camera == nullptr)
	{
		return;
	}

	BoundingFrustum viewFrustum, worldFrustum;

	// 手前と奥のビルに、同じ低音の強さを渡す
	auto* context = Renderer::GetDeviceContext();
	const float bass = AudioManager::GetBgmBassLevel();
	if (m_CityMusicBuffer)
	{
		const XMFLOAT4 music(bass, m_FoundationY, 0.0f, 0.0f);
		context->UpdateSubresource(m_CityMusicBuffer.Get(), 0, nullptr, &music, 0, 0);
	}
	context->PSSetConstantBuffers(7, 1, m_CityMusicBuffer.GetAddressOf());
	ComPtr<ID3D11RenderTargetView> scene;
	ComPtr<ID3D11DepthStencilView> depth;

	// 低音が鳴ったら、街を描きながらライトの光だけを別のテクスチャにも描く
	if (bass > 0.002f && m_CityMusicBuffer)
	{
		context->OMGetRenderTargets(1, scene.GetAddressOf(), depth.GetAddressOf());
		if (scene)
		{
			const float black[4]{};
			context->ClearRenderTargetView(m_EmissionTarget.Get(), black);
			ID3D11RenderTargetView* targets[] = {scene.Get(), m_EmissionTarget.Get()};
			context->OMSetRenderTargets(2, targets, depth.Get());
		}
	}

	// カメラから見える一番手前と一番奥のZ座標を調べる
	BoundingFrustum::CreateFromMatrix(viewFrustum, m_Camera->GetProjectionMatrix());
	viewFrustum.Transform(
	    worldFrustum,
	    XMMatrixInverse(nullptr, m_Camera->GetViewMatrix())
	);
	const float cameraZ = m_Camera->GetPosition().z;
	const float modelY = m_FoundationY + CityDistrictLift;

	XMFLOAT3 corners[BoundingFrustum::CORNER_COUNT];
	worldFrustum.GetCorners(corners);
	float minZ = corners[0].z, maxZ = minZ;
	for (const XMFLOAT3& corner : corners)
	{
		minZ = std::fmin(minZ, corner.z);
		maxZ = std::fmax(maxZ, corner.z);
	}

	// 通り沿いと奥のビル列を、左右それぞれの開始位置から並べる
	for (const DistrictBand* band : {&Street, &Skyline})
	{
		int variantOffset = 0;
		if (band == &Skyline)
		{
			variantOffset = 2;
		}
		const float widthScale = band->widthScale * CityScale;
		const float lengthScale = band->lengthScale * CityScale;
		const float spacing = band->spacing * CityScale;
		const float localWidth = 0.217f * widthScale;
		const float localLength = 0.501f * lengthScale;
		const float radius =
		    std::sqrt(localWidth * localWidth + localLength * localLength);
		for (int side = 0; side < 2; ++side)
		{
			const float originZ = band->firstZ[side] * CityScale;
			const int first =
			    static_cast<int>(std::ceil((minZ - radius - originZ) / spacing));
			const int last =
			    static_cast<int>(std::floor((maxZ + radius - originZ) / spacing));
			for (int row = first; row <= last; ++row)
			{
				const float z = originZ + row * spacing;
				const unsigned variant =
				    static_cast<unsigned>(row + side + variantOffset);
				const float angle = band->yaw[variant % 4];
				const float c = std::cos(angle), s = std::fabs(std::sin(angle));
				const float halfWidth = localWidth * c + localLength * s;
				const float halfLength = localLength * c + localWidth * s;

				// 回転したビルの角が走行レーンに出ないよう、道の外側に配置する
				float x;
				float yaw = angle;
				if (side == 0)
				{
					x = m_WalkMinX - band->setback - halfWidth;
				}
				else
				{
					x = m_WalkMaxX + band->setback + halfWidth;
					yaw = -angle;
				}
				const float heightScale =
				    band->heightScale * CityScale * HeightPattern[variant % 4];
				const float halfHeight = 0.178f * heightScale + CityDistrictLift * 0.5f;
				const BoundingBox bounds(
				    XMFLOAT3(x, m_FoundationY + halfHeight, z),
				    XMFLOAT3(halfWidth, halfHeight, halfLength)
				);
				if (!worldFrustum.Intersects(bounds))
				{
					continue;
				}

				// 近くの通りには細かく作ったモデルを使い、遠くのビルには軽いモデルを使う
				BackgroundObject* district = &m_DistantDistrict;
				if (band == &Street && std::fabs(cameraZ - z) < FullDetailDistance)
				{
					district = &m_District;
				}
				if (variant % 2 != 0)
				{
					yaw += XM_PI;
				}
				district->SetPosition(Vector3(x, modelY, z));
				district->SetScale(Vector3(widthScale, heightScale, lengthScale));
				district->SetRotation(Vector3(0.0f, yaw, 0.0f));
				district->Draw();
			}
		}
	}
	ID3D11Buffer* noMusicBuffer = nullptr;
	context->PSSetConstantBuffers(7, 1, &noMusicBuffer);

	// ライトの光を描いたときだけ、ぼかして街に重ねる
	if (scene)
	{
		CompositeBloom(scene.Get(), depth.Get());
	}
}
