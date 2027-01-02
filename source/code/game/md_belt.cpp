/*
===========================================================================
Movie Duels: a saber that is switched off hangs on the belt (1 Jan 2027)

The game left the hilt in the hand of a man who switched his saber off; it only went to the belt with another weapon. He
walked about with it, and in a stance with the hands in front of him a long hilt went through his body. Now the hand puts
it on the belt when it comes by the hip after the blade is off, and the hilt is back in the hand in the frame the blade is
switched on. Only the model moves: the saber stays his weapon, every key does what it did.

md_saberBelt  0 as before (the hilt stays in the hand), 1 the player (default), 2 everyone
===========================================================================
*/
#include "../cgame/cg_local.h"
#include "g_local.h"
#include "b_local.h"
#include "bg_local.h"
#include "wp_saber.h"

extern bool in_camera;
extern qboolean G_FourArmsModel(const gentity_t* ent);
extern qboolean WP_SaberHasBelt(const gentity_t* ent);                   // wp_saber.c
extern void G_RemoveWeaponModels(gentity_t* ent);
extern void G_RemoveHolsterModels(gentity_t* ent);

namespace
{
	constexpr int SOONEST = 250, LATEST = 900;                          // ms after the blade is off
	constexpr float NEAR_HIP = 11.0f;
	struct { int off_at; float last; } belt[MAX_GENTITIES];

	float HandToHip(gentity_t* ent)
	{
		const int hip = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*hip_r");
		if (hip < 0 || ent->handRBolt < 0) return 0;
		mdxaBone_t a, b; const vec3_t angles{ 0, ent->client->ps.legsYaw, 0 };
		gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, hip, &a, angles, ent->currentOrigin, level.time, nullptr, ent->s.modelScale);
		gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->handRBolt, &b, angles, ent->currentOrigin, level.time, nullptr, ent->s.modelScale);
		const vec3_t d{ a.matrix[0][3] - b.matrix[0][3], a.matrix[1][3] - b.matrix[1][3], a.matrix[2][3] - b.matrix[2][3] };
		return VectorLength(d);
	}
}

// Every frame, after the clients have moved (g_main.c)
void MD_Belt_Think(gentity_t* ent)
{
	static cvar_t* on = nullptr;
	if (!on) on = gi.cvar("md_saberBelt", "1", CVAR_ARCHIVE);
	const int num = ent->s.number;
	if (num < 0 || num >= MAX_GENTITIES || ent->playerModel < 0 || !ent->ghoul2.size()) return;
	auto& b = belt[num];
	playerState_t& ps = ent->client->ps;
	if (ps.weapon != WP_SABER) { b = {}; return; }                       // another weapon: the game hangs it up itself

	const bool on_belt = ent->weaponModel[0] <= 0 && ent->holsterModel[0] > 0;
	const bool may = on->integer >= (num ? 2 : 1) && ent->health > 0 && !ps.saberInFlight && !in_camera
		&& ps.saberLockTime < level.time && !G_IsRidingVehicle(ent) && !G_FourArmsModel(ent) && WP_SaberHasBelt(ent);
	if (!may || ps.SaberActive())
	{
		b = {};
		if (on_belt && !ps.saberInFlight)
		{
			G_RemoveHolsterModels(ent);
			WP_SaberAddG2SaberModels(ent, -1);
		}
		return;
	}
	if (on_belt || ent->weaponModel[0] <= 0) return;
	if (!b.off_at || b.off_at > level.time) b = { level.time, 1e9f };    // (also after a loaded game)
	const int off = level.time - b.off_at;
	if (off < SOONEST) return;
	const float d = HandToHip(ent);
	const bool nearest = d < NEAR_HIP && d >= b.last;                    // the hand is at the hip and about to leave it
	b.last = d;
	if (!nearest && off < LATEST) return;
	G_RemoveWeaponModels(ent);
	WP_SaberAddHolsteredG2SaberModels(ent, -1);
	if (ent->holsterModel[0] <= 0) WP_SaberAddG2SaberModels(ent, -1);    // no place on this model: it stays in the hand
}
