#pragma once

#include "main.h"
#include "gameObject.h"

#include <string>

class ModelRenderer;

// 背景用のOBJモデルを描画する基本クラス。
class BackgroundObject : public GameObject
{
  private:
	// 背景の種類に合わせて、使うシェーダーを読み込む
	void InitShaders(const char* vertexShader, const char* pixelShader);

	// 街の外壁や窓の模様と、道路の反射に使うテクスチャ
	ID3D11ShaderResourceView* m_FacadeTiles[5]{};

  protected:
	ID3D11InputLayout* m_VertexLayout = nullptr;
	ID3D11VertexShader* m_VertexShader = nullptr;
	ID3D11PixelShader* m_PixelShader = nullptr;

	ModelRenderer* m_ModelRenderer = nullptr;

	// 現在読み込んでいるOBJモデルのパス。
	std::string m_ModelPath = "";

public:
	void Init() override;

	// ビルの外壁や窓を描く準備をする
	void InitCity();
	void Uninit() override;
	void Update() override;
	void Draw() override;

	void LoadModel(const char* path);
	void LoadModel(const std::string& path);

	void AddMoveZ(float move);

	void SetActive(bool active);
	bool IsActive() const;

	bool HasModel() const;
};
