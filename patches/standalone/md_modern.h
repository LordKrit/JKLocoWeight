// Stand-in for source trees without "Modern mode" (md_modern.cpp): the weight mode needs only these two of it.
// md_weight: 0 off, 1 as made, up to 3 heavier. Leave this file out if your tree has its own md_modern.h.
#pragma once

inline float MD_WeightAmount()
{
	static cvar_t* const weight = gi.cvar("md_weight", "1", CVAR_ARCHIVE);
	return weight->value < 0.0f ? 0.0f : weight->value > 3.0f ? 3.0f : weight->value;
}

// Cinematic Studio's clip offset: none without it
inline int CS_GlaOffset(const gentity_t*)
{
	return 0;
}
