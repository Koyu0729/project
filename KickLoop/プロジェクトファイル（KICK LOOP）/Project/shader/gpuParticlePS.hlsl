Texture2D ParticleTexture : register(t0);
SamplerState Sampler : register(s0);

struct PS_IN
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD0;
    float4 Color : COLOR0;
    float LifeRate : TEXCOORD1;
};

// 残り時間が1%以下の粒と、不透明度が1%以下のところは描かない
static const float VISIBILITY_CUTOFF = 0.01f;

// 粒が消えるまで、明るさを少し揺らす
static const float BRIGHTNESS_PULSE_AMPLITUDE = 0.12f;
static const float BRIGHTNESS_PULSE_RADIANS_PER_LIFETIME = 12.0f;

// 粒が消えるまで少しずつ光を弱める
float4 main(PS_IN input) : SV_Target
{
    if (input.LifeRate <= VISIBILITY_CUTOFF)
    {
        discard;
    }

    float4 tex = ParticleTexture.Sample(Sampler, input.TexCoord);
    
    if (tex.a <= VISIBILITY_CUTOFF)
    {
        discard;
    }
    
    float ageFraction = 1.0f - input.LifeRate;
    float fadePulse = (1.0f - BRIGHTNESS_PULSE_AMPLITUDE) +
        BRIGHTNESS_PULSE_AMPLITUDE * sin(ageFraction * BRIGHTNESS_PULSE_RADIANS_PER_LIFETIME);

    float alpha = tex.a * input.LifeRate * fadePulse;
    
    // 薄いところは光も弱くする
    float3 color = tex.rgb * input.Color.rgb * alpha;

    return float4(color, alpha);
}