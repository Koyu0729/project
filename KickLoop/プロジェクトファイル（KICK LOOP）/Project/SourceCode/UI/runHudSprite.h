#pragma once

#include "UIQuadBase.h"

// タイマーとコンボで共通のパネル、数字、記号を1枚の画像から描く。
class RunHudSprite : public UIQuadBase
{
protected:
	// 共通の画像を読み込み、表示に使う四角形を用意する。
	void InitRunHud()
	{
		CreateQuad();
		SetTexture("asset\\texture\\runHud.png");
	}

	// 画像上の範囲をUV座標に直し、指定した色と位置で描く。
	void DrawHudSprite(
		const UIRect& destination,
		const UIRect& source,
		const XMFLOAT4& tint = XMFLOAT4(1, 1, 1, 1)
	)
	{
		constexpr float width = 512.0f;
		constexpr float height = 256.0f;
		UpdateRectQuad(
			destination,
			{source.x / width,
			 source.y / height,
			 (source.x + source.width) / width,
			 (source.y + source.height) / height}
		);
		MATERIAL material{};
		material.Diffuse = tint;
		material.TextureEnable = TRUE;
		Renderer::SetMaterial(material);
		DrawQuad();
	}

	// 数字と記号を1文字ずつ切り出し、左から順に並べる。
	void DrawHudNumber(
		const char* text,
		float x,
		float y,
		float glyphWidth,
		float glyphHeight,
		const XMFLOAT4& tint = XMFLOAT4(1, 1, 1, 1)
	)
	{
		for (; *text; ++text, x += glyphWidth)
		{
			int glyph;

			// 記号を描くときは、画像の何番目にあるかを調べる。
			switch (*text)
			{
			case '+':
				glyph = 10;
				break;
			case '-':
				glyph = 11;
				break;
			case '.':
				glyph = 12;
				break;
			case 's':
				glyph = 13;
				break;
			case 'x':
				glyph = 14;
				break;
			default:
				if (*text < '0' || *text > '9')
				{
					continue;
				}
				glyph = *text - '0';
			}
			DrawHudSprite(
				{x, y, glyphWidth, glyphHeight},
				{8.0f + 32 * glyph, 168, 32, 48},
				tint
			);
		}
	}
};
