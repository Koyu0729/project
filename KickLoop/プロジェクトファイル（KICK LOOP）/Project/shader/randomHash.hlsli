#ifndef RANDOM_HASH_HLSLI
#define RANDOM_HASH_HLSLI

// —±‚â‘¬“xü‚Ì”Ô†‚©‚ç—”‚ðì‚é
uint HashUint(uint value)
{
	value ^= value >> 16;
	value *= 0x7feb352du;
	value ^= value >> 15;
	value *= 0x846ca68bu;
	return value ^ (value >> 16);
}

#endif
