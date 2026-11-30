#pragma once

#include "backgroundObject.h"
#include <wrl/client.h>

class Camera;
class StageBlockManager;

// コースの両側にビルを並べ、ライトを光らせる
class BackgroundObjectManager : public GameObject
{
  private:
	// 近くで見るビルと、遠くに見えるビルのモデル
	BackgroundObject m_District;
	BackgroundObject m_DistantDistrict;

	// 低音の強さと街区の基準の高さをシェーダーへ渡すバッファ
	Microsoft::WRL::ComPtr<ID3D11Buffer> m_CityMusicBuffer;

	// ビルのライトをぼかして画面に重ねるための設定
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_EmissionTarget;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_EmissionMap;
	Microsoft::WRL::ComPtr<ID3D11VertexShader> m_BloomVS;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> m_BloomPS;
	Microsoft::WRL::ComPtr<ID3D11SamplerState> m_BloomSampler;
	Microsoft::WRL::ComPtr<ID3D11BlendState> m_BloomBlend;

	// 街区の配置に使うカメラとコースの範囲
	Camera* m_Camera = nullptr;
	float m_FoundationY = 0.0f;
	float m_WalkMinX = 15.0f;
	float m_WalkMaxX = 35.0f;

	void InitBloom();
	void CompositeBloom(ID3D11RenderTargetView* scene, ID3D11DepthStencilView* depth);

  public:
	void Init() override;
	void Uninit() override;
	void Draw() override;
	void SetLayout(Camera& camera, StageBlockManager& stage, float groundSurfaceY);
};
