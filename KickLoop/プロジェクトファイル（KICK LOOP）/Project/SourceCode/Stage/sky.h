#pragma once

#include "gameObject.h"

class Sky : public GameObject
{
private:

	ID3D11InputLayout* m_VertexLayout = nullptr;
	ID3D11VertexShader* m_VertexShader = nullptr;
	ID3D11PixelShader* m_PixelShader = nullptr;

	class ModelRenderer* m_ModelRenderer = nullptr;

  protected:
	// ステージに合わせたシェーダーで空のモデルを初期化する
	void InitWithPixelShader(const char* path);

  public:
	void Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;
};

// 街の背景に夜空を描く
class CitySky final : public Sky
{
  public:
	void Init() override;
};
