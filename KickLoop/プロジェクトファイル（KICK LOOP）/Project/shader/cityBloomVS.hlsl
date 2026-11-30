// 画面いっぱいに光を重ねるための三角形を作る
float4 main(uint vertexId : SV_VertexID, out float2 uv : TEXCOORD0) : SV_Position
{
	// 右の頂点と下の頂点を画面の外まで伸ばして、右下まで覆う
	uint column = vertexId % 2;
	uint row = vertexId / 2;
	uv = float2(column, row) * 2.0f;

	return float4(uv.x * 2 - 1, 1 - uv.y * 2, 0, 1);
}
