/*
===========================================================================
Movie Duels "Modern" animation and gameplay layer, Phase 1 (Krit, Dec 2026).
See md_modern.h.
===========================================================================
*/

#include "../cgame/cg_local.h"
#include "g_local.h"
#include "b_local.h"
#include "../cgame/cg_media.h"
#include "md_modern.h"

#include <cmath>

extern void BG_G2SetBoneAngles(const centity_t* cent, int boneIndex, const vec3_t angles, int flags,
	Eorientations up, Eorientations right, Eorientations forward, qhandle_t* model_list);
extern qboolean PM_InRoll(const playerState_t* ps);
extern qboolean PM_FlippingAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);

// ---------------------------------------------------------------------------
// Cvars
// ---------------------------------------------------------------------------

static cvar_t* md_animMode = nullptr;
static cvar_t* md_tauntFullBody = nullptr;
static cvar_t* md_footIK = nullptr;
static cvar_t* md_footIKDebug = nullptr;
static cvar_t* md_weight = nullptr;

static void MD_RegisterCvars()
{
	if (md_animMode)
	{
		return;
	}
	md_animMode = gi.cvar("md_animMode", "1", CVAR_ARCHIVE);       // 0 = Legacy, 1 = Modern
	md_tauntFullBody = gi.cvar("md_tauntFullBody", "1", CVAR_ARCHIVE);
	md_footIK = gi.cvar("md_footIK", "1", CVAR_ARCHIVE);
	md_footIKDebug = gi.cvar("md_footIKDebug", "0", 0);
	md_weight = gi.cvar("md_weight", "1", CVAR_ARCHIVE);
}

bool MD_Modern()
{
	MD_RegisterCvars();
	return md_animMode->integer >= 1;
}

bool MD_TauntFullBodyOn()
{
	return MD_Modern() && md_tauntFullBody->integer != 0;
}

bool MD_FootIKOn()
{
	// Upstream Movie Duels has its own foot IK since 1 Dec 2026 (cg_footIK, on by default). Running both
	// bent the legs twice and made standing idles twitch, so this older Modern-mode version only runs
	// when cg_footIK is off.
	static cvar_t* upstreamFootIK = nullptr;
	if (!upstreamFootIK)
	{
		upstreamFootIK = gi.cvar("cg_footIK", "1", CVAR_ARCHIVE);
	}
	return MD_Modern() && md_footIK->integer != 0 && !(upstreamFootIK && upstreamFootIK->integer);
}

float MD_WeightAmount()
{
	if (!MD_Modern())
	{
		return 0.0f;
	}
	const float w = md_weight->value;
	return w < 0.0f ? 0.0f : w > 3.0f ? 3.0f : w;
}

// ---------------------------------------------------------------------------
// Taunts: played on the whole body and facing where the character looks
// ---------------------------------------------------------------------------

bool MD_IsFullBodyTaunt(const int anim)
{
	switch (anim)
	{
	case BOTH_ENGAGETAUNT:
	case BOTH_ENGAGETAUNT_DOOKU:
	case BOTH_GESTURE1:
	case BOTH_DUAL_TAUNT:
	case BOTH_STAFF_TAUNT:
	case BOTH_BOW:
	case BOTH_SHOWOFF_FAST:
	case BOTH_SHOWOFF_FAST_BEN:
	case BOTH_SHOWOFF_FAST_OBI3:
	case BOTH_SHOWOFF_FAST_REN:
	case BOTH_SHOWOFF_MEDIUM:
	case BOTH_SHOWOFF_STRONG:
	case BOTH_SHOWOFF_DUAL:
	case BOTH_SHOWOFF_STAFF:
	case BOTH_VICTORY_FAST:
	case BOTH_VICTORY_MEDIUM:
	case BOTH_VICTORY_STRONG:
	case BOTH_VICTORY_DUAL:
	case BOTH_VICTORY_STAFF:
	case BOTH_TUSKENTAUNT1:
		return true;
	default:
		return false;
	}
}

void MD_TauntFullBody(gentity_t* ent)
{
	if (!ent || !ent->client || !MD_TauntFullBodyOn())
	{
		return;
	}
	playerState_t& ps = ent->client->ps;
	if (!MD_IsFullBodyTaunt(ps.torsoAnim) || ps.legsAnim == ps.torsoAnim)
	{
		return;
	}
	if (ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return; // in the air: keep the legs the game chose
	}
	const float speed = sqrtf(ps.velocity[0] * ps.velocity[0] + ps.velocity[1] * ps.velocity[1]);
	if (speed > 40.0f)
	{
		return; // moving: an upper-body taunt over the run is right here
	}
	// Same animation on the legs, started this frame like the torso, so both halves stay in sync
	// and the hips turn with the performance (BF2 taunts are full-body).
	NPC_SetAnim(ent, SETANIM_LEGS, ps.torsoAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	ps.legsAnimTimer = ps.torsoAnimTimer;
}

bool MD_TauntHoldForward(const centity_t* cent)
{
	if (!cent || !cent->gent || !cent->gent->client || !MD_TauntFullBodyOn())
	{
		return false;
	}
	const playerState_t& ps = cent->gent->client->ps;
	return MD_IsFullBodyTaunt(ps.torsoAnim) && ps.legsAnim == ps.torsoAnim;
}

// ---------------------------------------------------------------------------
// Weight / momentum
// ---------------------------------------------------------------------------

float MD_CharacterWeight(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return 1.0f;
	}
	if (ent->mass > 0.0f)
	{
		return ent->mass / 100.0f; // explicit mass wins (100 = normal human)
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_VADER:
		return 1.6f;
	case CLASS_DESANN:
	case CLASS_GALAK:
		return 1.4f;
	case CLASS_GALAKMECH:
	case CLASS_ATST:
	case CLASS_RANCOR:
	case CLASS_WAMPA:
		return 2.2f;
	case CLASS_JAWA:
	case CLASS_UGNAUGHT:
		return 0.8f;
	default:
		break;
	}
	return 1.0f;
}

static bool MD_WeightApplies(const gentity_t* ent, const bool on_ground)
{
	return on_ground && ent && ent->client && ent->client->NPC_class != CLASS_VEHICLE && ent->health > 0;
}

// Ground acceleration: everyone gets some momentum in Modern mode, heavy characters more.
float MD_AccelScale(const gentity_t* ent, const bool on_ground)
{
	const float amount = MD_WeightAmount();
	if (amount <= 0.0f || !MD_WeightApplies(ent, on_ground))
	{
		return 1.0f;
	}
	const float heavy = MD_CharacterWeight(ent) - 1.0f;
	const float s = 1.0f / (1.0f + amount * (0.25f + 0.5f * heavy));
	return s < 0.3f ? 0.3f : s > 1.5f ? 1.5f : s;
}

// Ground friction (stopping): heavy characters slide a little further before they stop.
float MD_FrictionScale(const gentity_t* ent, const bool on_ground)
{
	const float amount = MD_WeightAmount();
	if (amount <= 0.0f || !MD_WeightApplies(ent, on_ground))
	{
		return 1.0f;
	}
	const float heavy = MD_CharacterWeight(ent) - 1.0f;
	const float s = 1.0f / (1.0f + amount * (0.15f + 0.35f * heavy));
	return s < 0.4f ? 0.4f : s > 1.5f ? 1.5f : s;
}

// ---------------------------------------------------------------------------
// Foot placement
//
// For each foot: trace the ground under it, drop the pelvis to the lower foot,
// then bend the other leg (knee + hip) so its foot rests on its own ground.
// The leg bones' axes differ between skeletons, so they are found by testing:
// the bone override that moves the foot backwards is the knee bend, the one that
// moves it forwards is the hip flex (cached per model).
// ---------------------------------------------------------------------------

namespace
{
	struct LegCal
	{
		int knee_bone = -1;
		int hip_bone = -1;
		int knee_axis = -1;
		float knee_sign = 1.0f;
		int hip_axis = -1;
		float hip_sign = 1.0f;
	};

	struct FootState
	{
		int model = -1; // ghoul2 model index the calibration belongs to
		bool calibrated = false;
		bool applied = false;
		LegCal leg[2];
		float drop = 0.0f;
		float rise[2] = { 0.0f, 0.0f };
	};

	FootState g_foot[MAX_GENTITIES];

	const char* const knee_names[2] = { "ltibia", "rtibia" };
	const char* const hip_names[2] = { "lfemurYZ", "rfemurYZ" };
}

static void MD_SetBone(const centity_t* cent, const int bone, const int axis, const float degrees)
{
	if (bone < 0)
	{
		return;
	}
	vec3_t a = { 0, 0, 0 };
	if (axis >= 0 && axis < 3)
	{
		a[axis] = degrees;
	}
	BG_G2SetBoneAngles(cent, bone, a, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, cgs.model_draw);
}

static bool MD_FootPos(const centity_t* cent, const int side, const vec3_t angles, vec3_t out)
{
	gentity_t* g = cent->gent;
	const int bolt = side == 0 ? g->footLBolt : g->footRBolt;
	if (bolt < 0)
	{
		return false;
	}
	mdxaBone_t m;
	gi.G2API_GetBoltMatrix(g->ghoul2, g->playerModel, bolt, &m, angles, cent->lerpOrigin, cg.time, cgs.model_draw,
		cent->currentState.modelScale);
	vec3_t pos;
	gi.G2API_GiveMeVectorFromMatrix(m, ORIGIN, pos);
	VectorCopy(pos, out);
	return true;
}

static void MD_ResetLegs(const centity_t* cent, FootState& st)
{
	for (auto& leg : st.leg)
	{
		MD_SetBone(cent, leg.knee_bone, -1, 0);
		MD_SetBone(cent, leg.hip_bone, -1, 0);
	}
	st.applied = false;
	st.drop = 0.0f;
	st.rise[0] = st.rise[1] = 0.0f;
}

static bool MD_Calibrate(const centity_t* cent, FootState& st, const vec3_t angles)
{
	gentity_t* g = cent->gent;
	vec3_t fwd;
	const vec3_t yaw_only = { 0, angles[YAW], 0 };
	AngleVectors(yaw_only, fwd, nullptr, nullptr);

	for (int s = 0; s < 2; s++)
	{
		LegCal& leg = st.leg[s];
		leg.knee_bone = gi.G2API_GetBoneIndex(&g->ghoul2[g->playerModel], knee_names[s], qtrue);
		leg.hip_bone = gi.G2API_GetBoneIndex(&g->ghoul2[g->playerModel], hip_names[s], qtrue);
		if (leg.knee_bone < 0 || leg.hip_bone < 0)
		{
			return false;
		}
		vec3_t base;
		MD_SetBone(cent, leg.knee_bone, -1, 0);
		MD_SetBone(cent, leg.hip_bone, -1, 0);
		if (!MD_FootPos(cent, s, angles, base))
		{
			return false;
		}

		// knee: the axis that swings the foot furthest; sign = foot goes backwards (knee bends)
		float best = 0.0f;
		for (int axis = 0; axis < 3; axis++)
		{
			vec3_t p, d;
			MD_SetBone(cent, leg.knee_bone, axis, 25.0f);
			MD_FootPos(cent, s, angles, p);
			VectorSubtract(p, base, d);
			const float len = VectorLength(d);
			if (len > best)
			{
				best = len;
				leg.knee_axis = axis;
				leg.knee_sign = DotProduct(d, fwd) < 0.0f ? 1.0f : -1.0f;
			}
		}
		MD_SetBone(cent, leg.knee_bone, -1, 0);

		// hip: the axis that swings the foot furthest; sign = foot goes forwards (thigh lifts)
		best = 0.0f;
		for (int axis = 0; axis < 3; axis++)
		{
			vec3_t p, d;
			MD_SetBone(cent, leg.hip_bone, axis, 20.0f);
			MD_FootPos(cent, s, angles, p);
			VectorSubtract(p, base, d);
			const float along = fabsf(DotProduct(d, fwd)) + fabsf(d[2]);
			if (along > best)
			{
				best = along;
				leg.hip_axis = axis;
				leg.hip_sign = DotProduct(d, fwd) > 0.0f ? 1.0f : -1.0f;
			}
		}
		MD_SetBone(cent, leg.hip_bone, -1, 0);

		if (leg.knee_axis < 0 || leg.hip_axis < 0)
		{
			return false;
		}
	}
	return true;
}

// Bend one leg so its foot rises by `rise` (model units). Knee bend k, hip flex k/2 keeps the foot under the hip.
static void MD_BendLeg(const centity_t* cent, const LegCal& leg, const int side, const vec3_t angles, const float rise)
{
	if (rise < 0.25f)
	{
		MD_SetBone(cent, leg.knee_bone, -1, 0);
		MD_SetBone(cent, leg.hip_bone, -1, 0);
		return;
	}
	vec3_t base;
	MD_SetBone(cent, leg.knee_bone, -1, 0);
	MD_SetBone(cent, leg.hip_bone, -1, 0);
	MD_FootPos(cent, side, angles, base);

	// first guess from two equal links of ~20 units (scaled)
	const float scale = cent->currentState.modelScale[2] > 0.0f ? cent->currentState.modelScale[2] : 1.0f;
	const float link = 20.0f * scale;
	float c = 1.0f - rise / (2.0f * link);
	c = c < -0.5f ? -0.5f : c > 1.0f ? 1.0f : c;
	float k = 2.0f * RAD2DEG(acosf(c));

	for (int iter = 0; iter < 2; iter++)
	{
		MD_SetBone(cent, leg.knee_bone, leg.knee_axis, leg.knee_sign * k);
		MD_SetBone(cent, leg.hip_bone, leg.hip_axis, leg.hip_sign * k * 0.5f);
		if (iter == 1)
		{
			break;
		}
		vec3_t p;
		MD_FootPos(cent, side, angles, p);
		const float got = p[2] - base[2];
		if (got > 0.1f)
		{
			// rise grows ~ with k^2 for small bends
			k *= sqrtf(rise / got);
		}
		k = k > 100.0f ? 100.0f : k;
	}
}

void MD_FootPlacement(centity_t* cent, const float angles_in[3], float origin[3])
{
	if (!cent || !cent->gent || !cent->gent->client || !cent->gent->ghoul2.size())
	{
		return;
	}
	gentity_t* g = cent->gent;
	const int num = cent->currentState.number;
	if (num < 0 || num >= MAX_GENTITIES)
	{
		return;
	}
	FootState& st = g_foot[num];
	vec3_t angles = { angles_in[0], angles_in[1], angles_in[2] };

	const playerState_t& ps = g->client->ps;
	const float speed = sqrtf(ps.velocity[0] * ps.velocity[0] + ps.velocity[1] * ps.velocity[1]);
	const bool want = MD_FootIKOn()
		&& g->health > 0
		&& ps.groundEntityNum != ENTITYNUM_NONE
		&& speed < 200.0f
		&& !PM_InRoll(&ps)
		&& !PM_InKnockDown(&ps)
		&& !PM_FlippingAnim(ps.legsAnim)
		&& g->client->NPC_class != CLASS_VEHICLE
		&& g->footLBolt >= 0 && g->footRBolt >= 0
		&& DistanceSquared(cg.refdef.vieworg, cent->lerpOrigin) < 1500.0f * 1500.0f;

	if (!want)
	{
		if (st.applied)
		{
			MD_ResetLegs(cent, st);
		}
		return;
	}

	const int model = g->playerModel >= 0 ? g->ghoul2[g->playerModel].mModelindex : -1;
	if (!st.calibrated || st.model != model)
	{
		st.model = model;
		st.calibrated = MD_Calibrate(cent, st, angles);
		if (!st.calibrated)
		{
			return;
		}
	}

	// animated feet without our bends
	for (const auto& leg : st.leg)
	{
		MD_SetBone(cent, leg.knee_bone, -1, 0);
		MD_SetBone(cent, leg.hip_bone, -1, 0);
	}

	const float floor_z = cent->lerpOrigin[2] + g->mins[2];
	float offset[2];
	for (int s = 0; s < 2; s++)
	{
		vec3_t foot, start, end;
		MD_FootPos(cent, s, angles, foot);
		VectorSet(start, foot[0], foot[1], floor_z + 18.0f);
		VectorSet(end, foot[0], foot[1], floor_z - 24.0f);
		trace_t tr;
		CG_Trace(&tr, start, nullptr, nullptr, end, num, MASK_SOLID);
		if (tr.allsolid || tr.startsolid || tr.fraction >= 1.0f)
		{
			offset[s] = 0.0f;
		}
		else
		{
			offset[s] = tr.endpos[2] - floor_z; // + = this foot's ground is higher than where we stand
		}
		if (md_footIKDebug->integer)
		{
			Com_Printf("footIK %d side %d offset %.1f\n", num, s, offset[s]);
		}
	}

	float drop = offset[0] < offset[1] ? offset[0] : offset[1];
	drop = drop > 0.0f ? 0.0f : drop < -18.0f ? -18.0f : drop;

	// smooth so stepping onto a stair doesn't pop
	const float blend = cg.frametime > 0 ? 1.0f - expf(-static_cast<float>(cg.frametime) / 60.0f) : 1.0f;
	st.drop += (drop - st.drop) * blend;
	for (int s = 0; s < 2; s++)
	{
		float r = offset[s] - drop;
		r = r < 0.0f ? 0.0f : r > 18.0f ? 18.0f : r;
		st.rise[s] += (r - st.rise[s]) * blend;
	}

	for (int s = 0; s < 2; s++)
	{
		MD_BendLeg(cent, st.leg[s], s, angles, st.rise[s]);
	}
	origin[2] += st.drop;
	st.applied = true;
}
