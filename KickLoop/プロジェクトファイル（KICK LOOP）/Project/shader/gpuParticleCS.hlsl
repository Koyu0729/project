#include "particleDispatch.hlsli"
#include "randomHash.hlsli"

struct ParticleGpuData
{
    float4 PositionLife; // xyz: 位置、w: 残りフレーム数
    float4 VelocityMaxLife; // xyz: 速度、w: 発生時の寿命（フレーム）
    float4 ColorSize; // xyz: 色、w: 大きさ
    float4 Param; // x: 使用中なら1、y: 曲がる角度、z: 横方向に残す速さの割合、w: 重力
};

// 粒を出す位置や数をC++から受け取る。並びはParticle::UpdateConstantBufferと同じ
cbuffer UpdateConstantBuffer : register(b0)
{
    float4 EmitPosition; // xyz: 粒を出す位置
    float4 EmitParam; // x: 出す数、y: 最初の粒の番号、z: 種類、w: バッファに入る粒の数
    float4 TimeParam; // x: 経過フレーム数、y: 今回進めるフレーム数
    float4 LifeSizeParam; // xy: 寿命の最小・最大、zw: 大きさの最小・最大
    // xyは横に飛ぶ速さ、zwは上下に飛ぶ速さの範囲。壁キックのときは壁から離れる速さと壁に沿う速さ
    float4 VelocityParam;
    float4 GravityParam; // x: 重力
    float4 EmitNormal; // xyz: 蹴った壁の法線
};

RWStructuredBuffer<ParticleGpuData> Particles : register(u0);

// 粒がどの方向にも飛ぶように、角度を一周分から選ぶ
static const float FULL_TURN_RADIANS = 6.2831853f;

// TURNは1フレームで左右に曲がる角度の上限（ラジアン）
// DRAGが1に近いほど、横に飛ぶ速さが落ちにくい
// 花火
static const float FIREWORK_MAX_TURN = 0.018f;
static const float2 FIREWORK_DRAG_RANGE = float2(0.992f, 0.998f);

// 浮き上がる粒
static const float FLOAT_UP_MAX_TURN = 0.012f;
static const float2 FLOAT_UP_DRAG_RANGE = float2(0.990f, 0.998f);

// 火花が散るように、X方向とZ方向の速さを少しずらす（距離/フレーム）
static const float SPARK_XZ_SPEED_JITTER = 0.12f;

static const float SPARK_MAX_TURN = 0.006f;
static const float2 SPARK_DRAG_RANGE = float2(0.955f, 0.985f);

// 着地で広がる粒
static const float LANDING_XZ_SPEED_JITTER = 0.08f;

static const float LANDING_MAX_TURN = 0.004f;
static const float2 LANDING_DRAG_RANGE = float2(0.960f, 0.988f);

// 壁キックの火花が壁に沿って上下に飛ぶ速さ（距離/フレーム）
static const float WALL_KICK_RISE_SPEED_MIN = -0.08f;
static const float WALL_KICK_RISE_SPEED_MAX = 0.19f;
static const float2 WALL_KICK_DRAG_RANGE = float2(0.92f, 0.97f);

// 雨粒
static const float RAIN_MAX_TURN = 0.0015f;
static const float2 RAIN_DRAG_RANGE = float2(0.998f, 1.0f);

// floatで値を区別できるように、乱数は下位24ビットだけ使う
static const uint RANDOM_BUCKET_COUNT = 1U << 24;

// 同じ枠にまた粒を出しても、出すタイミングや種類で飛び方が変わるようにする
static const uint RANDOM_INDEX_HASH = 1973U;
static const uint RANDOM_LOCAL_INDEX_HASH = 9277U;
static const uint RANDOM_EMIT_START_HASH = 26699U;
static const uint RANDOM_TIME_HASH = 911U;
static const uint RANDOM_MODE_HASH = 3571U;

// 大きい粒ばかりが長く残らないように、大きさと寿命には別の乱数を使う
static const uint RANDOM_LIFE_OFFSET = 0x0101U;
static const uint RANDOM_SIZE_OFFSET = 0x0202U;
static const uint RANDOM_COLOR_OFFSET = 0x9000U;

static const uint RANDOM_ANGLE_OFFSET = 0x0301U;
static const uint RANDOM_SPEED_OFFSET = 0x0302U;
static const uint RANDOM_Y_OFFSET = 0x0303U;
static const uint RANDOM_X_OFFSET = 0x0304U;
static const uint RANDOM_Z_OFFSET = 0x0305U;
static const uint RANDOM_SWIRL_OFFSET = 0x0306U;
static const uint RANDOM_DRAG_OFFSET = 0x0307U;

float Random01(uint seed)
{
    return float(HashUint(seed) % RANDOM_BUCKET_COUNT) / RANDOM_BUCKET_COUNT;
}

float RandomRange(uint seed, float minValue, float maxValue)
{
    return minValue + (maxValue - minValue) * Random01(seed);
}

// 色を選ぶ乱数は0以上1未満
// 花火の4色はどれも同じ確率で出す
float3 SelectFireWorkColor(float colorRoll)
{
    float3 color = float3(1.0f, 0.95f, 0.75f);
    if (colorRoll < 0.25f)
    {
        color = float3(1.0f, 0.45f, 0.15f);
    }
    else if (colorRoll < 0.50f)
    {
        color = float3(1.0f, 0.85f, 0.25f);
    }
    else if (colorRoll < 0.75f)
    {
        color = float3(0.35f, 0.90f, 1.0f);
    }
    return color;
}

// 浮き上がる粒は水色、紫、白っぽい水色から選ぶ
float3 SelectFloatUpColor(float colorRoll)
{
    float3 color = float3(0.90f, 1.0f, 1.0f);
    if (colorRoll < 0.40f)
    {
        color = float3(0.35f, 0.90f, 1.0f);
    }
    else if (colorRoll < 0.75f)
    {
        color = float3(0.75f, 0.45f, 1.0f);
    }
    return color;
}

// 火花は薄い黄色を多めにして、オレンジと白を混ぜる
float3 SelectSparkColor(float colorRoll)
{
    float3 color = float3(1.0f, 1.0f, 1.0f);
    if (colorRoll < 0.55f)
    {
        color = float3(1.0f, 0.95f, 0.65f);
    }
    else if (colorRoll < 0.85f)
    {
        color = float3(1.0f, 0.55f, 0.15f);
    }
    return color;
}

// 着地の粒は緑、水色、白っぽい緑から選ぶ
float3 SelectLandingColor(float colorRoll)
{
    float3 color = float3(0.85f, 1.00f, 0.95f);
    if (colorRoll < 0.45f)
    {
        color = float3(0.20f, 1.00f, 0.55f);
    }
    else if (colorRoll < 0.80f)
    {
        color = float3(0.20f, 0.85f, 1.00f);
    }
    return color;
}

// 雨粒は濃い水色と薄い水色を半々で出す
float3 SelectRainColor(float colorRoll)
{
    float3 color = float3(0.75f, 0.95f, 1.0f);
    if (colorRoll < 0.50f)
    {
        color = float3(0.45f, 0.80f, 1.0f);
    }
    return color;
}

// 粒を飛ばす向きと速さを決める
float3 RadialVelocity(uint seed, float horizontalJitter)
{
    float angle = RandomRange(seed ^ RANDOM_ANGLE_OFFSET, 0.0f, FULL_TURN_RADIANS);
    float speed = RandomRange(seed ^ RANDOM_SPEED_OFFSET, VelocityParam.x, VelocityParam.y);
    float3 velocity;
    velocity.y = RandomRange(seed ^ RANDOM_Y_OFFSET, VelocityParam.z, VelocityParam.w);
    if (horizontalJitter > 0.0f)
    {
        velocity.x = cos(angle) * speed + RandomRange(seed ^ RANDOM_X_OFFSET, -horizontalJitter, horizontalJitter);
        velocity.z = sin(angle) * speed + RandomRange(seed ^ RANDOM_Z_OFFSET, -horizontalJitter, horizontalJitter);
    }
    else
    {
        velocity.x = cos(angle) * speed;
        velocity.z = sin(angle) * speed;
    }
    return velocity;
}

// 粒の種類に合わせて色と飛び方を決める
ParticleGpuData SpawnParticle(uint seed, uint emitMode)
{
    float life = RandomRange(seed ^ RANDOM_LIFE_OFFSET, LifeSizeParam.x, LifeSizeParam.y);
    float size = RandomRange(seed ^ RANDOM_SIZE_OFFSET, LifeSizeParam.z, LifeSizeParam.w);
    float colorRoll = Random01(seed ^ RANDOM_COLOR_OFFSET);
    float3 color;
    float maxTurn = 0.0f;
    float3 velocity;
    float2 dragRange;

    if (emitMode == PARTICLE_MODE_FIREWORK)
    {
        color = SelectFireWorkColor(colorRoll);
        velocity = RadialVelocity(seed, 0.0f);
        maxTurn = FIREWORK_MAX_TURN;
        dragRange = FIREWORK_DRAG_RANGE;
    }
    else if (emitMode == PARTICLE_MODE_FLOAT_UP)
    {
        color = SelectFloatUpColor(colorRoll);
        velocity = RadialVelocity(seed, 0.0f);
        maxTurn = FLOAT_UP_MAX_TURN;
        dragRange = FLOAT_UP_DRAG_RANGE;
    }
    else if (emitMode == PARTICLE_MODE_SPARK)
    {
        color = SelectSparkColor(colorRoll);
        velocity = RadialVelocity(seed, SPARK_XZ_SPEED_JITTER);
        maxTurn = SPARK_MAX_TURN;
        dragRange = SPARK_DRAG_RANGE;
    }
    else if (emitMode == PARTICLE_MODE_LANDING)
    {
        color = SelectLandingColor(colorRoll);
        velocity = RadialVelocity(seed, LANDING_XZ_SPEED_JITTER);
        maxTurn = LANDING_MAX_TURN;
        dragRange = LANDING_DRAG_RANGE;
    }
    else if (emitMode == PARTICLE_MODE_WALL_KICK)
    {
        // オレンジの火花を多めにして、たまに白っぽい火花を出す
        const float3 emberOrange = float3(1.0f, 0.55f, 0.14f);
        const float3 warmWhite = float3(1.0f, 0.98f, 0.85f);
        color = lerp(emberOrange, warmWhite, colorRoll * colorRoll);
        float speed = RandomRange(seed ^ RANDOM_SPEED_OFFSET, VelocityParam.x, VelocityParam.y);
        // 火花は蹴った壁から外向きに飛ばす
        float3 normal = normalize(EmitNormal.xyz);
        float3 tangent = normalize(cross(float3(0.0f, 1.0f, 0.0f), normal));
        float3 up = cross(normal, tangent);
        float spread = RandomRange(seed ^ RANDOM_X_OFFSET, VelocityParam.z, VelocityParam.w);
        float rise = RandomRange(seed ^ RANDOM_Y_OFFSET, WALL_KICK_RISE_SPEED_MIN, WALL_KICK_RISE_SPEED_MAX);
        velocity = normal * speed + tangent * spread + up * rise;
        dragRange = WALL_KICK_DRAG_RANGE;
    }
    else
    {
        color = SelectRainColor(colorRoll);
        velocity = RadialVelocity(seed, 0.0f);
        maxTurn = RAIN_MAX_TURN;
        dragRange = RAIN_DRAG_RANGE;
    }

    float turn = RandomRange(seed ^ RANDOM_SWIRL_OFFSET, -maxTurn, maxTurn);
    float drag = RandomRange(seed ^ RANDOM_DRAG_OFFSET, dragRange.x, dragRange.y);
    ParticleGpuData particle;
    particle.PositionLife = float4(EmitPosition.xyz, life);
    particle.VelocityMaxLife = float4(velocity, life);
    particle.ColorSize = float4(color, size);
    particle.Param = float4(1.0f, turn, drag, GravityParam.x);
    return particle;
}

// 1スレッドで粒を1個更新する
[numthreads(PARTICLE_THREADS_PER_GROUP, 1, 1)]
void main(uint3 dispatchId : SV_DispatchThreadID)
{
    uint index = dispatchId.x;

    uint emitCount = (uint) EmitParam.x;
    uint emitStart = (uint) EmitParam.y;
    uint emitMode = (uint) EmitParam.z;
    uint maxCount = (uint) EmitParam.w;

    if (index >= maxCount)
    {
        return;
    }

    float deltaFrame = TimeParam.y;

    ParticleGpuData particle = Particles[index];

    // 粒の移動と寿命の更新は、1フレームに1回だけ
    if (particle.Param.x > 0.5f && deltaFrame > 0.0f)
    {
        float swirl = particle.Param.y;
        float drag = particle.Param.z;
        float gravity = particle.Param.w;

        float turnAngle = swirl * deltaFrame;
        float sine = sin(turnAngle);
        float cosine = cos(turnAngle);

        float vx = particle.VelocityMaxLife.x;
        float vz = particle.VelocityMaxLife.z;

        particle.VelocityMaxLife.x = vx * cosine - vz * sine;
        particle.VelocityMaxLife.z = vx * sine + vz * cosine;

        particle.VelocityMaxLife.x *= drag;
        particle.VelocityMaxLife.z *= drag;
        particle.VelocityMaxLife.y += gravity * deltaFrame;

        particle.PositionLife.xyz += particle.VelocityMaxLife.xyz * deltaFrame;
        particle.PositionLife.w -= deltaFrame;

        if (particle.PositionLife.w <= 0.0f)
        {
            particle.PositionLife.w = 0.0f;
            particle.Param.x = 0.0f;
        }
    }

    if (emitCount > 0)
    {
        // 粒を入れる場所が最後まで来たら先頭に戻る
        uint localEmitIndex = (index + maxCount - emitStart) % maxCount;
        if (localEmitIndex < emitCount)
        {
            uint seed = index * RANDOM_INDEX_HASH ^
                localEmitIndex * RANDOM_LOCAL_INDEX_HASH ^
                emitStart * RANDOM_EMIT_START_HASH ^
                (uint)TimeParam.x * RANDOM_TIME_HASH ^
                emitMode * RANDOM_MODE_HASH;
            particle = SpawnParticle(seed, emitMode);
        }
    }

    Particles[index] = particle;
}
