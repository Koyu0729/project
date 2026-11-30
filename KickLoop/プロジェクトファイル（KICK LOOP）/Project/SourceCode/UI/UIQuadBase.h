#pragma once

#include "main.h"
#include "gameObject.h"
#include "renderer.h"

// 画面上の四角形の左上座標と、幅・高さ。
struct UIRect
{
	float x;
	float y;
	float width;
	float height;

	// 指定した点が四角形の中か、ふちの上にあるかを調べる。
	bool Contains(float pointX, float pointY) const
	{
		return pointX >= x && pointX <= x + width &&
			pointY >= y && pointY <= y + height;
	}
};

class UIQuadBase : public GameObject
{
private:
	ID3D11Buffer* m_VertexBuffer = nullptr;
	ID3D11InputLayout* m_VertexLayout = nullptr;
	ID3D11VertexShader* m_VertexShader = nullptr;
	ID3D11PixelShader* m_PixelShader = nullptr;
	ID3D11ShaderResourceView* m_Texture = nullptr;

	void BindQuad();

protected:
	XMFLOAT4 m_Color = XMFLOAT4(1, 1, 1, 1);

public:
	void Uninit() override;

	void SetTexture(const char* path);
	void SetColor(float r, float g, float b, float a);
	void SetAlpha(float alpha);
	float GetAlpha() const { return m_Color.w; }

protected:
	void CreateQuad();
	void CreateQuad(const char* pixelShaderPath);
	void UpdateQuad(const VERTEX_3D vertex[4]);

	void SetDraw2D();
	void SetDraw3D();

	void DrawQuad();
	void DrawQuad2D();
	void UpdateRectQuad(
		const UIRect& rect,
		const XMFLOAT4& uv = XMFLOAT4(0.0f, 0.0f, 1.0f, 1.0f)
	);
	void DrawRect2D(const UIRect& rect, const XMFLOAT4& color);
};
