struct ParticleGpuData
{
    float4 PositionLife; // xyz: 位置、w: 残りフレーム数
    float4 VelocityMaxLife; // xyz: 速度、w: 発生時の寿命（フレーム）
    float4 ColorSize; // xyz: 色、w: 大きさ
    float4 Param; // x: 使用中なら1、y: 曲がる角度、z: 横方向に残す速さの割合、w: 重力
};

StructuredBuffer<ParticleGpuData> Particles : register(t0);

cbuffer RenderConstantBuffer : register(b5)
{
    matrix ViewProjection;
    float4 CameraRight;
    float4 CameraUp;
};

struct VS_IN
{
    float3 Position : POSITION;
    float3 Normal : NORMAL;
    float4 Diffuse : COLOR;
    float2 TexCoord : TEXCOORD0;
    uint InstanceId : SV_InstanceID;
};

struct VS_OUT
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD0;
    float4 Color : COLOR0;
    float LifeRate : TEXCOORD1;
};

// 粒が出たときと消える直前の大きさ。元のサイズにこの倍率を掛ける
static const float BIRTH_SIZE_SCALE = 1.10f;
static const float END_SIZE_SCALE = 0.35f;

// 粒が小さくなる間も、サイズを少し揺らす
static const float SIZE_PULSE_AMPLITUDE = 0.08f;
static const float SIZE_PULSE_RADIANS_PER_LIFETIME = 10.0f;

// 粒の板がいつもカメラを向くように描く
VS_OUT main(VS_IN input)
{
    VS_OUT output;

    ParticleGpuData particle = Particles[input.InstanceId];
    
    // 残り時間の割合は、粒が出た直後が1、消えるときが0
    float lifeRate = 0.0f;

    if (particle.VelocityMaxLife.w > 0.0f)
    {
        lifeRate = saturate(particle.PositionLife.w / particle.VelocityMaxLife.w);
    }

    float ageFraction = 1.0f - lifeRate;
    float sizeAnim = (1.0f - SIZE_PULSE_AMPLITUDE) +
        SIZE_PULSE_AMPLITUDE * sin(ageFraction * SIZE_PULSE_RADIANS_PER_LIFETIME);

    float size =
        particle.ColorSize.w *
        lerp(END_SIZE_SCALE, BIRTH_SIZE_SCALE, lifeRate) *
        sizeAnim;

    float3 worldPosition = particle.PositionLife.xyz;

    worldPosition += CameraRight.xyz * input.Position.x * size;
    worldPosition += CameraUp.xyz * input.Position.y * size;

    output.Position = mul(float4(worldPosition, 1.0f), ViewProjection);
    output.TexCoord = input.TexCoord;
    output.Color = float4(particle.ColorSize.xyz, 1.0f);
    output.LifeRate = lifeRate;

    return output;
}