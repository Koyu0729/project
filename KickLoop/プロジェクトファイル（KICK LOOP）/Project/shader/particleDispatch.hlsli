#ifndef PARTICLE_DISPATCH_HLSLI
#define PARTICLE_DISPATCH_HLSLI

// GPUがひと組で更新する粒の数。C++でもこの数でグループを分ける
#define PARTICLE_THREADS_PER_GROUP 256

// C++とGPUで同じ番号を使って、どの粒を出すか決める
static const unsigned int PARTICLE_MODE_FIREWORK = 0;
static const unsigned int PARTICLE_MODE_FLOAT_UP = 1;
static const unsigned int PARTICLE_MODE_SPARK = 2;
static const unsigned int PARTICLE_MODE_LANDING = 3;
static const unsigned int PARTICLE_MODE_RAIN = 4;
static const unsigned int PARTICLE_MODE_WALL_KICK = 5;

#endif
