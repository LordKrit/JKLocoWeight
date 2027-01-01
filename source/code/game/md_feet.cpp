/*
===========================================================================
Movie Duels weight mode, see md_feet.h (1 Jan 2027)

Spaces.  "model": the skeleton file's own, x to his left, y backward, z up, the floor at -24.  A bone's final matrix takes
the base pose to the animated pose in it, and BONE_ANGLES_POSTMULT is multiplied on its right: to turn a bone by M in model
space the override is final^-1 * M * final (the same rule as in g_limbbody.h).
===========================================================================
*/
#include "../cgame/cg_local.h"
#include "g_local.h"
#include "b_local.h"
#include "bg_local.h"
#include "../cgame/cg_media.h"
#include "md_modern.h"
#include "md_filmduel.h"
#include "md_loco.h"
#include "md_feet.h"

#include <cmath>
#include <cstring>
#include <string>
#include <vector>

extern bool in_camera;
extern stringID_table_t animTable[];
extern qboolean PM_RunningAnim(int anim);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_InRoll(const playerState_t* ps);
extern qboolean PM_InKnockDown(const playerState_t* ps);

namespace
{
	struct V { float x = 0, y = 0, z = 0; };
	V operator+(const V a, const V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
	V operator-(const V a, const V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
	V operator*(const V a, const float s) { return { a.x * s, a.y * s, a.z * s }; }
	float Dot(const V a, const V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
	V Cross(const V a, const V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
	float Len(const V a) { return sqrtf(Dot(a, a)); }
	V Unit(const V a) { const float l = Len(a); return l > 1e-6f ? a * (1 / l) : V{ 0, 0, 1 }; }
	float Clamp(const float x, const float a, const float b) { return x < a ? a : x > b ? b : x; }
	float Soft(float x) { x = Clamp(x, 0, 1); return x * x * (3 - 2 * x); }

	struct M { float r[3][3] = { { 1,0,0 }, { 0,1,0 }, { 0,0,1 } }; V t; };     // rotation and place
	V Turn(const M& m, const V v) { return { m.r[0][0] * v.x + m.r[0][1] * v.y + m.r[0][2] * v.z, m.r[1][0] * v.x + m.r[1][1] * v.y + m.r[1][2] * v.z, m.r[2][0] * v.x + m.r[2][1] * v.y + m.r[2][2] * v.z }; }
	V operator*(const M& m, const V v) { return Turn(m, v) + m.t; }
	M operator*(const M& a, const M& b)
	{
		M o; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) o.r[i][j] = a.r[i][0] * b.r[0][j] + a.r[i][1] * b.r[1][j] + a.r[i][2] * b.r[2][j];
		o.t = Turn(a, b.t) + a.t; return o;
	}
	M Inverse(const M& m)                                                // (rotations only)
	{
		M o; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) o.r[i][j] = m.r[j][i];
		o.t = Turn(o, m.t) * -1; return o;
	}
	M Axis(V a, const float rad)
	{
		a = Unit(a); const float c = cosf(rad), s = sinf(rad), k = 1 - c; M o;
		o.r[0][0] = c + a.x * a.x * k; o.r[0][1] = a.x * a.y * k - a.z * s; o.r[0][2] = a.x * a.z * k + a.y * s;
		o.r[1][0] = a.y * a.x * k + a.z * s; o.r[1][1] = c + a.y * a.y * k; o.r[1][2] = a.y * a.z * k - a.x * s;
		o.r[2][0] = a.z * a.x * k - a.y * s; o.r[2][1] = a.z * a.y * k + a.x * s; o.r[2][2] = c + a.z * a.z * k; return o;
	}
	M About(const M& rot, const V at) { M o = rot; o.t = at - Turn(rot, at); return o; }
	M From(const V a, const V b) { const V u = Unit(a), v = Unit(b), n = Cross(u, v); const float s = Len(n), c = Dot(u, v); return s < 1e-5f ? M{} : Axis(n, atan2f(s, c)); }

	// ---- the leg bones of a skeleton in its base pose
	enum { PELVIS, L_FEMUR, L_TIBIA, L_TALUS, R_FEMUR, R_TIBIA, R_TALUS, BONES };
	const char* const bone_name[BONES] = { "pelvis", "lfemurYZ", "ltibia", "ltalus", "rfemurYZ", "rtibia", "rtalus" };
	struct Rest { std::string name; bool ok = false; M base[BONES]; };
	const Rest& RestOf(CGhoul2Info* g)
	{
		static std::vector<Rest*> known;
		const char* gla = gi.G2API_GetGLAName(g);
		const std::string name = gla ? gla : "";
		for (const Rest* r : known) if (r->name == name) return *r;
		Rest* r = new Rest; r->name = name; known.push_back(r);
		fileHandle_t h = 0;
		const int len = name.empty() ? 0 : gi.FS_FOpenFile((name + ".gla").c_str(), &h, FS_READ);
		if (h && len > 20000)
		{
			std::vector<char> d(20000);
			if (gi.FS_Read(d.data(), static_cast<int>(d.size()), h) == static_cast<int>(d.size()) && !memcmp(d.data(), "2LGA", 4))
			{
				int n = 0, found = 0; memcpy(&n, &d[84], 4);
				for (int i = 0; i < n && i < 100; i++)
				{
					int o = 0; memcpy(&o, &d[100 + i * 4], 4); o += 100;
					if (o < 0 || o + 120 > static_cast<int>(d.size())) break;
					for (int b = 0; b < BONES; b++) if (!Q_stricmp(&d[o], bone_name[b]))
					{
						float m[12]; memcpy(m, &d[o + 72], 48);
						for (int c = 0; c < 3; c++)
						{
							const float l = sqrtf(m[c] * m[c] + m[4 + c] * m[4 + c] + m[8 + c] * m[8 + c]);
							for (int q = 0; q < 3; q++) r->base[b].r[q][c] = l > 0 ? m[q * 4 + c] / l : 0;
						}
						r->base[b].t = { m[3], m[7], m[11] }; found++;
					}
				}
				r->ok = found == BONES && name.find("_humanoid") != std::string::npos;
			}
		}
		if (h) gi.FS_FCloseFile(h);
		return *r;
	}

	// ---- the legs in one frame of the skeleton file, without anything the game does to them: read once from a second body nobody sees
	struct Pose { V joint[BONES]; float yaw[2] = {}; M foot[2]; bool ok = false; };
	float StepPitch(const float way, const float u) { return sinf(u * 6.2832f) * Clamp(way * .9f, 4, 22); }   // degrees, + = toes down, u 0 .. 1
	float YawOf(const V f) { return RAD2DEG(atan2f(f.x, -f.y)); }          // of a direction in model space: + to his left
	const Pose& PoseOf(CGhoul2Info* of, const Rest& rest, const int frame, const int glas)
	{
		struct Kept { const Rest* rest; int frame, glas; Pose p; };
		static std::vector<Kept*> kept;
		for (const Kept* k : kept) if (k->rest == &rest && k->frame == frame && k->glas == glas) return k->p;
		if (kept.size() > 600) { for (const Kept* k : kept) delete k; kept.clear(); }
		Kept* n = new Kept{ &rest, frame, glas, {} }; kept.push_back(n); Pose& p = n->p;
		CGhoul2Info_v body; const int at = gi.G2API_InitGhoul2Model(body, of->mFileName, 0, NULL_HANDLE, NULL_HANDLE, 0, 0);
		if (at >= 0 && body.size() > at)
		{
			CGhoul2Info* g = &body[at]; gi.G2API_SetAnimIndex(g, glas);
			bool ok = gi.G2API_SetBoneAnim(g, "model_root", frame, frame + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, static_cast<float>(frame), 0) != qfalse; vec3_t one = { 0, 0, 0 };
			for (int b = 0; ok && b < BONES; b++)
			{
				const int bolt = gi.G2API_AddBolt(g, bone_name[b]); if (bolt < 0) { ok = false; break; }
				mdxaBone_t m; gi.G2API_GetBoltMatrix(body, at, bolt, &m, vec3_origin, vec3_origin, cg.time, cgs.model_draw, one);
				p.joint[b] = { m.matrix[1][3], -m.matrix[0][3], m.matrix[2][3] };
				if (b == L_TALUS || b == R_TALUS)
				{
					M w; for (int j = 0; j < 3; j++) { w.r[0][j] = m.matrix[1][j]; w.r[1][j] = -m.matrix[0][j]; w.r[2][j] = m.matrix[2][j]; }
					M back = Inverse(rest.base[b]); w.t = back.t = {}; p.foot[b == R_TALUS] = w * back; p.yaw[b == R_TALUS] = YawOf(Turn(w * back, { 0, -1, 0 }));
				}
			}
			const float h = p.joint[PELVIS].z + 24; p.ok = ok && h > 8 && h < 70;
		}
		gi.G2API_CleanGhoul2Models(body); return p;
	}

	/* The sole (2 Jan 2027).  In the base pose of these skeletons a foot is not level (the shared one: 17 degrees of roll), so it is measured
		against the foot as it stands in BOTH_STAND1.  turn * level takes the sole of a flat foot that looks forward to where it is now. */
	struct Sole { M level[2]; float h = 4.2f, size = 1; bool ok = false; };
	Sole SoleOf(const gentity_t* e, CGhoul2Info* g, const Rest& rest, const int glas)
	{
		Sole o; const int set = e->client->clientInfo.animFileIndex; if (!ValidAnimFileIndex(set)) return o;
		const animation_t& a = level.knownAnimFileSets[set].animations[BOTH_STAND1]; if (a.numFrames <= 0 || a.glaIndex) return o;
		const Pose& p = PoseOf(g, rest, a.firstFrame, glas); if (!p.ok) return o;
		for (int k = 0; k < 2; k++) o.level[k] = Inverse(Axis({ 0, 0, 1 }, DEG2RAD(-p.yaw[k])) * p.foot[k]);
		o.h = (p.joint[L_TALUS].z + p.joint[R_TALUS].z) * .5f + 24;
		o.size = (Len(rest.base[L_TIBIA].t - rest.base[L_FEMUR].t) + Len(rest.base[L_TALUS].t - rest.base[L_TIBIA].t)) / 28.8f;
		o.ok = o.h > .8f && o.h < 10; return o;
	}
	V Ball(const Sole& s) { return { 0, -6.0f * s.size, -s.h }; }
	// how far the lowest point of the sole is below the ankle when the foot is turned like this
	float Lowest(const Sole& s, const int k, M turn)
	{
		turn.t = {}; const M m = turn * s.level[k]; float z = 1e9f; const float q = s.size;
		for (const V p : { V{ 1.6f * q, 2.0f * q, -s.h }, V{ -1.6f * q, 2.0f * q, -s.h }, V{ 2.0f * q, -6.0f * q, -s.h }, V{ -2.0f * q, -6.0f * q, -s.h }, V{ 0, -8.0f * q, .2f - s.h } }) { const float a = Turn(m, p).z; if (a < z) z = a; }
		return z;
	}

	// ---- what is remembered of a body
	struct Foot
	{ V was;
		bool held = false, steps = false; V pole; bool bent = false;      // pole: which way the knee pointed last (model)
		V at; float yaw = 0;                                             // where it stands in the world
		V off; float turn = 0;                                           // off its place in the animation now (world), and how far it is turned (degrees)
		V from; float from_turn = 0, t = 0, dur = .2f, way = 0;
		V push;                                                          // what keeps it out of the other leg (world)
	};
	struct Body
	{
		const gentity_t* who = nullptr; int time = 0; bool set = false;
		Foot f[2];
		int mode = 0, mode_at = 0; float drop = 0, pitch = 0, roll = 0, pv = 0, rv = 0;
		float yaw = 0, spin = 0; int last_foot = -1;                     // where he faces, how fast he turns (degrees a second), which foot stepped last
		V to; bool comes = false;                                        // the way his hips still have to his own stance (model)
		V v, a; int last_step = 0, calm = 0; V org; float fall = 0, dip = 0, dip_v = 0;
	};
	Body body_[MAX_GENTITIES];
	cvar_t *c_feet, *c_lean, *c_debug, *c_smooth;

	void SetBone(CGhoul2Info* g, const int b, const M& over)
	{
		mdxaBone_t m;
		for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m.matrix[i][j] = over.r[i][j];
		m.matrix[0][3] = over.t.x; m.matrix[1][3] = over.t.y; m.matrix[2][3] = over.t.z;
		gi.G2API_SetBoneAnglesMatrix(g, bone_name[b], m, BONE_ANGLES_POSTMULT, nullptr, 0, cg.time);
	}
	void Release(gentity_t* e, Body& s)
	{
		if (s.set && e->ghoul2.size() > e->playerModel && e->playerModel >= 0) for (const char* n : bone_name) gi.G2API_StopBoneAngles(&e->ghoul2[e->playerModel], n);
		s.set = false;
	}

	// a strike, a parry, the way between two: BOTH_A2_TL_BR, BOTH_T3_BR_TL, BOTH_P1_S1_T_ ...
	bool Fights(const int anim)
	{
		static std::vector<signed char> k;
		if (k.empty()) k.assign(MAX_ANIMATIONS, -1);
		if (anim < 0 || anim >= MAX_ANIMATIONS) return false;
		if (k[anim] < 0)
		{
			const char* n = animTable[anim].name; bool y = false;
			if (n && !strncmp(n, "BOTH_", 5) && strlen(n) > 9)
			{
				y = strchr("ASTRPKHBVD", n[5]) && n[6] >= '1' && n[6] <= '9' && n[7] == '_' && !strstr(n, "SPECIAL") && !strstr(n, "PROTECT") && !strstr(n, "SOULCAL") && !strstr(n, "SPIN");
				if (!strncmp(n, "BOTH_SABER", 10) && strstr(n, "STANCE") || !strncmp(n, "BOTH_STAND2", 11) && !strstr(n, "TO") || !strncmp(n, "BOTH_BLOCK", 10) && !strstr(n, "WALK")) y = true;
			}
			k[anim] = y;
		}
		return k[anim] != 0;
	}
	enum Mode { OFF, FIGHT, WALK, RUN, CLIP };                              // CLIP: a move of the weight mode has the legs, they are only kept apart
	Mode ModeOf(gentity_t* e)
	{
		if (!e->client || e->health <= 0 || in_camera || !c_feet->integer || MD_WeightAmount() <= 0) return OFF;
		const playerState_t& ps = e->client->ps;
		if (ps.groundEntityNum == ENTITYNUM_NONE || ps.pm_type != PM_NORMAL || e->s.m_iVehicleNum || ps.pm_flags & PMF_DUCKED || MD_FilmDuel_Active(e)) return OFF;
		if (ps.eFlags & (EF_FORCE_GRIPPED | EF_FORCE_DRAINED | EF_FORCE_GRASPED | EF_HELD_BY_WAMPA | EF_HELD_BY_RANCOR)) return OFF;
		if (PM_InRoll(&ps) || PM_InKnockDown(&ps) || e->client->NPC_class == CLASS_VEHICLE) return OFF;
		if (e->NPC && (e->NPC->behaviorState == BS_CINEMATIC || e->NPC->tempBehavior == BS_CINEMATIC)) return OFF;
		const int legs = ps.legsAnim;
		if (MD_Loco_OwnsLegs(e->s.number)) return CLIP;
		if (Fights(legs)) return FIGHT;
		const char* n = legs >= 0 && legs < MAX_ANIMATIONS ? animTable[legs].name : nullptr;
		if (!n) return OFF;
		if (!strncmp(n, "BOTH_RUN", 8) || !strncmp(n, "BOTH_SPRINT", 11) || !strncmp(n, "BOTH_LAND", 9)) return RUN;
		if (!strncmp(n, "BOTH_WALK", 9) && !strstr(n, "WALL") || !strncmp(n, "BOTH_STRAFE", 11)) return WALK;
		if (ps.weapon == WP_SABER && const_cast<playerState_t&>(ps).SaberActive() && (!strcmp(n, "BOTH_STAND1") || !strncmp(n, "BOTH_STAND_SABER", 16))) return FIGHT;
		return OFF;
	}
}

bool MD_Feet_Fights(const int anim) { return Fights(anim); }

void MD_Feet_Pose(centity_t* cent, const float (*axis)[3], const float* origin)
{
	gentity_t* e = cent ? cent->gent : nullptr;
	if (!e || e->s.number < 0 || e->s.number >= MAX_GENTITIES) return;
	if (!c_feet)
	{
		c_feet = gi.cvar("md_weightFeet", "1", CVAR_ARCHIVE); c_lean = gi.cvar("md_weightLean", "1", CVAR_ARCHIVE); c_debug = gi.cvar("md_weightDebug", "0", 0);
		c_smooth = gi.cvar("r_Ghoul2AnimSmooth", "0.3", 0);
	}
	Body& s = body_[e->s.number];
	if (s.who != e || cg.time < s.time || cg.time - s.time > 400) { Release(e, s); s = Body{}; s.who = e; s.time = cg.time; }
	if (!e->client || !e->ghoul2.size() || e->playerModel < 0 || e->playerModel >= e->ghoul2.size()) return;
	if (cg.time == s.time && s.set) return;                                // drawn a second time in this frame
	const float dt = Clamp((cg.time - s.time) * .001f, 0, .1f); s.time = cg.time;
	Mode mode = ModeOf(e);
	MD_Arrival way; const bool comes = (mode == CLIP || mode == OFF || mode == FIGHT) && e->client->ps.groundEntityNum != ENTITYNUM_NONE && e->health > 0 && !in_camera && c_feet->integer && !MD_FilmDuel_Active(e) && MD_Loco_Arrives(e, &way);
	if (comes && !way.on && mode == OFF && !(e->client->ps.pm_flags & PMF_DUCKED) && e->client->ps.pm_type == PM_NORMAL) mode = FIGHT;   // has just come to a stand: he may set his feet as in a fight
	if (comes && way.on && way.still && mode == CLIP && way.end >= 0) mode = FIGHT;      // he stands: where his feet are not right, he takes a small step
	const bool out_of_clip = mode == FIGHT && s.mode == CLIP;
	if (mode != s.mode) { if (mode == CLIP || s.mode == CLIP) s.f[0].held = s.f[1].held = false; s.mode = mode; s.mode_at = cg.time; }
	if (c_debug->integer == 7 && mode == OFF) gi.Printf("~f off %d %s v %.0f %.0f %.0f\n", cg.time, animTable[e->client->ps.legsAnim].name, e->client->ps.velocity[0], e->client->ps.velocity[1], e->client->ps.velocity[2]);
	const V org{ origin[0], origin[1], origin[2] };
	{
		const V d = org - s.org; s.org = org;
		if (Len(d) > 120) { s.f[0] = s.f[1] = Foot{}; }                    // somewhere else at once
	}
	if (mode == OFF) s.fall = e->client->ps.groundEntityNum == ENTITYNUM_NONE ? e->client->ps.velocity[2] : 0;
	const bool rest_left = s.drop + s.dip + Len(s.to) > .05f || fabsf(s.pitch) + fabsf(s.roll) > .15f || Len(s.f[0].off) + Len(s.f[1].off) > .15f || fabsf(s.f[0].turn) + fabsf(s.f[1].turn) > .5f || Len(s.f[0].push) + Len(s.f[1].push) > .1f;
	if (mode == OFF && !rest_left || e->health <= 0) { Release(e, s); s.f[0] = s.f[1] = Foot{}; s.drop = s.pitch = s.roll = s.pv = s.rv = s.dip = s.dip_v = 0; s.v = s.a = {}; return; }
	CGhoul2Info* g = &e->ghoul2[e->playerModel];
	const Rest& rest = RestOf(g);
	if (!rest.ok) { if (c_debug->integer == 7) gi.Printf("~f no skeleton %s\n", rest.name.c_str()); return; }

	// ---- the pose of the animation, without ours
	if (s.set) { for (int b = 0; b < BONES; b++) SetBone(g, b, M{}); }
	s.set = true;
	M fin[BONES]; V joint[BONES];
	// the renderer keeps a part of the pose drawn last in the bones (r_Ghoul2AnimSmooth), ours with it: not while the pose is read
	struct Unsmoothed { float keep; Unsmoothed() : keep(c_smooth->value) { c_smooth->value = 0; } ~Unsmoothed() { c_smooth->value = keep; } };
	const float scale = e->s.modelScale[2] > .05f ? e->s.modelScale[2] : 1.0f;
	{
	const Unsmoothed unsmoothed;
	for (int b = 0; b < BONES; b++)
	{
		const int bolt = gi.G2API_AddBolt(g, bone_name[b]);
		if (bolt < 0) { if (c_debug->integer == 7) gi.Printf("~f no bone %s\n", bone_name[b]); return; }
		mdxaBone_t m; vec3_t one = { 0, 0, 0 };
		gi.G2API_GetBoltMatrix(e->ghoul2, e->playerModel, bolt, &m, vec3_origin, vec3_origin, cg.time, cgs.model_draw, one);
		M w; for (int j = 0; j < 3; j++) { w.r[0][j] = m.matrix[1][j]; w.r[1][j] = -m.matrix[0][j]; w.r[2][j] = m.matrix[2][j]; }
		joint[b] = { m.matrix[1][3], -m.matrix[0][3], m.matrix[2][3] };
		M turned; const M back = Inverse(rest.base[b]);
		for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) turned.r[i][j] = w.r[i][0] * back.r[0][j] + w.r[i][1] * back.r[1][j] + w.r[i][2] * back.r[2][j];
		turned.t = joint[b] - Turn(turned, rest.base[b].t); fin[b] = turned;
	}
	}
	const V ax0{ axis[0][0], axis[0][1], axis[0][2] }, ax1{ axis[1][0], axis[1][1], axis[1][2] }, ax2{ axis[2][0], axis[2][1], axis[2][2] };
	auto world = [&](const V m) { return org + (ax0 * -m.y + ax1 * m.x + ax2 * m.z) * scale; };
	auto dir_m = [&](const V w) { return V{ Dot(w, ax1), -Dot(w, ax0), Dot(w, ax2) }; };

	if (c_debug->integer == 8) gi.Printf("~j %d mode %d pel %.1f %.1f %.1f  L %.1f %.1f %.1f | %.1f %.1f %.1f | %.1f %.1f %.1f   R %.1f %.1f %.1f | %.1f %.1f %.1f | %.1f %.1f %.1f\n", cg.time, mode, joint[0].x, joint[0].y, joint[0].z, joint[1].x, joint[1].y, joint[1].z, joint[2].x, joint[2].y, joint[2].z, joint[3].x, joint[3].y, joint[3].z, joint[4].x, joint[4].y, joint[4].z, joint[5].x, joint[5].y, joint[5].z, joint[6].x, joint[6].y, joint[6].z);
	// ---- how the body moves
	const playerState_t& ps = e->client->ps;
	const V vel{ ps.velocity[0], ps.velocity[1], 0 }; const float speed = Len(vel);
	if (dt > 0)
	{
		const V acc = (vel - s.v) * (1 / dt); const float k = 1 - expf(-dt / .07f);
		s.v = s.v + (vel - s.v) * 1.0f; s.a = s.a + (acc - s.a) * k;
	}
	if (speed > 12) s.calm = cg.time;
	{// how fast he turns
		const float y = RAD2DEG(atan2f(ax0.y, ax0.x)), rate = dt > 0 ? AngleSubtract(y, s.yaw) / dt : 0; s.yaw = y;
		const float can = 170;                                           // so many degrees a second he can turn in steps. What is more he swivels on the balls of his feet
		if (dt > 0) s.spin += (Clamp(rate, -can, can) - s.spin) * (1 - expf(-dt / .05f));
		const float more = (rate > can ? rate - can : rate < -can ? rate + can : 0) * dt;
		if (more != 0 && fabsf(more) < 90)
		{
			const V mid = world(joint[PELVIS]); const float c = cosf(DEG2RAD(more)), n = sinf(DEG2RAD(more));
			auto round = [&](V& p) { const V d = p - mid; p.x = mid.x + d.x * c - d.y * n; p.y = mid.y + d.x * n + d.y * c; };
			for (Foot& f : s.f) { round(f.at); round(f.from); f.yaw = AngleNormalize180(f.yaw + more); }
		}
		else if (more != 0) for (Foot& f : s.f) f = Foot{};
	}
	// he comes down from a jump: the knees take it
	if (s.fall < -150 && ps.groundEntityNum != ENTITYNUM_NONE) s.dip_v += Clamp(-s.fall * .16f, 0, 75);
	s.fall = ps.groundEntityNum == ENTITYNUM_NONE ? ps.velocity[2] : 0;
	s.dip_v += (-170 * s.dip - 20 * s.dip_v) * dt; s.dip += s.dip_v * dt; s.dip = Clamp(s.dip, 0, 6);

	const Sole sole = SoleOf(e, g, rest, CS_GlaOffset(e)); const int down = mode == CLIP ? MD_Loco_Down(e->s.number) : 0;
	V to[2]; float to_turn[2] = {}; bool go = false; s.to = {};
	V place[2] = { joint[L_TALUS], joint[R_TALUS] }; float place_turn[2] = {};   // where the feet belong: as in the animation, and at the end of a clip as in his own stance
	if (comes && mode != OFF && way.end >= 0)
	{
		const Pose &end = PoseOf(g, rest, way.end, way.glas), &own = PoseOf(g, rest, way.stand, way.glas);
		if (end.ok && own.ok)
		{
			const V h = own.joint[PELVIS] - end.joint[PELVIS]; const float w = way.on ? way.hips : way.left;
			s.to = { Clamp(h.x, -5, 5) * w, Clamp(h.y, -6, 6) * w, Clamp(h.z, -7, 7) * w };
			go = way.on && mode == CLIP;
			for (int k = 0; k < 2; k++)
			{
				V d = own.joint[k ? R_TALUS : L_TALUS] - end.joint[k ? R_TALUS : L_TALUS]; d.z = 0; const float l = Len(d); if (l > 22) d = d * (22 / l);
				float y = own.yaw[k]; y = k ? Clamp(y, -45, 25) : Clamp(y, -25, 45);   // (the hips are not turned yet: a foot that stands across comes round with them)
if (mode == FIGHT)
				{
					const float rest_ = way.on ? 1.0f : way.left; place[k] = place[k] + d * rest_; place_turn[k] = AngleSubtract(y, end.yaw[k]) * rest_;
					if (out_of_clip) { s.f[k].off = s.f[k].off - (ax0 * -d.y + ax1 * d.x) * (scale * rest_); s.f[k].turn = AngleSubtract(s.f[k].turn, place_turn[k]); }
				}
								to[k] = (ax0 * -d.y + ax1 * d.x) * (scale * way.foot[k]); to[k].z = 0; to_turn[k] = AngleSubtract(y, end.yaw[k]) * way.foot[k];
			}
			if (c_debug->integer == 9) gi.Printf("~a %d on %d end %d stand %d hips %.2f feet %.2f %.2f left %.2f : hips %.1f %.1f %.1f, feet %.1f %.1f %.0f / %.1f %.1f %.0f\n", cg.time, way.on, way.end, way.stand, way.hips, way.foot[0], way.foot[1], way.left, h.x, h.y, h.z,
				own.joint[L_TALUS].x - end.joint[L_TALUS].x, own.joint[L_TALUS].y - end.joint[L_TALUS].y, own.yaw[0] - end.yaw[0], own.joint[R_TALUS].x - end.joint[R_TALUS].x, own.joint[R_TALUS].y - end.joint[R_TALUS].y, own.yaw[1] - end.yaw[1]);
		}
	}
	// ---- the feet
	// Where the animation will have foot k in a moment: he moves on and turns while the foot is in the air (2 Jan 2027: and half a
	// step further, or each step is behind him again as soon as it stands)
	const V mid = world(joint[PELVIS]);
	auto ahead = [&](const int k, const float t, const float more)
	{
		const V a = world(place[k]), d = a - mid; const float y = DEG2RAD(Clamp(s.spin * (t + more), -55, 55)), c = cosf(y), n = sinf(y);
		V go = vel * (t + more); { const float l = Len(go), most = 24 * scale; if (l > most) go = go * (most / l); }
		V o = mid + V{ d.x * c - d.y * n, d.x * n + d.y * c, d.z } + go; return o;
	};
	// from his right to his left, across the hips (world), turned on by t seconds
	auto across = [&](const float t)
	{
		V h = joint[L_FEMUR] - joint[R_FEMUR]; h.z = 0; h = Unit(h); V w = ax0 * -h.y + ax1 * h.x; const float y = DEG2RAD(Clamp(s.spin * t, -55, 55)), c = cosf(y), n = sinf(y);
		return V{ w.x * c - w.y * n, w.x * n + w.y * c, 0 };
	};
	// foot k comes down at "to": never over or behind the other one that stands, unless the animation itself crosses the legs
	auto beside = [&](const int k, V to, const float t)
	{
		const V h = across(t); const int o = 1 - k; const V other = world(place[o]) + s.f[o].off;
		const V want = world(place[0]) - world(place[1]); const float sep = Dot(want, across(0)), least = sep < 7 * scale ? sep : 7 * scale;
		const float have = k ? Dot(other - to, h) : Dot(to - other, h);
		if (have < least) to = to + h * ((k ? -1.0f : 1.0f) * (least - have));
		return to;
	};
	// how much of him rests on the left foot in t seconds: 0 none, 1 all
	auto on_left = [&](const float t)
	{
		const V l = world(place[0]) + s.f[0].off, q = world(place[1]) + s.f[1].off; V d = l - q; d.z = 0; const float n = Dot(d, d); if (n < 1) return .5f;
		V m = mid + vel * t - q; m.z = 0; return Clamp(Dot(m, d) / n, 0, 1);
	};
	const float stand = sole.ok ? sole.h : 4.2f;                                          // the ankle of a standing foot over the floor
	for (int k = 0; k < 2; k++)
	{
		Foot& f = s.f[k]; const int b = k ? R_TALUS : L_TALUS; const V a = place[k], A = world(a);
		const V fw = Turn(fin[b], { 0, -1, 0 }); const V Fw = ax0 * -fw.y + ax1 * fw.x;
		const float yaw = RAD2DEG(atan2f(Fw.y, Fw.x)) + place_turn[k], up = a.z + 24 - stand;
		const float fade = expf(-dt / .07f);
		if (mode == CLIP)
		{// our own clip.  A foot that stands in it stands in the world, by its ball: the game speeds him up and stops him a little different from the clip
			f.steps = false; f.was = A; const V aim = go ? to[k] : V{}; const float aim_turn = go ? to_turn[k] : 0;
			M turned = fin[b]; turned.t = {}; const V ball = sole.ok ? Turn(turned * sole.level[k], Ball(sole)) : V{};
			auto at_ball = [&](const float turn) { const V v = Turn(Axis({ 0, 0, 1 }, DEG2RAD(turn)), ball); return (ax0 * -v.y + ax1 * v.x) * scale; };
			if (down >> k & 1 && up < 3.0f)
			{
				if (!f.held) { f.held = true; f.yaw = yaw + f.turn; f.at = A + f.off + at_ball(f.turn); }
				const float ease = expf(-dt / .08f);                          // what is too much goes little by little, never in one frame
				{ float t = AngleSubtract(AngleSubtract(f.yaw, yaw), aim_turn); if (t > 25) t = 25 + (t - 25) * ease; else if (t < -25) t = -25 + (t + 25) * ease; f.turn = aim_turn + t; f.yaw = yaw + f.turn; }
				V o = f.at - A - at_ball(f.turn); o.z = 0; V d = o - aim; d.z = 0; const float l = Len(d), most = 9 * scale;
				if (l > most) { o = aim + d * ((most + (l - most) * ease) / l); o.z = 0; f.at = A + o + at_ball(f.turn); }
				f.off = o;
			}
			else { f.held = false; const float q = go && way.foot[k] > 0 ? expf(-dt / .05f) : fade; f.off = aim + (f.off - aim) * q; f.off.z = 0; f.turn = aim_turn + AngleSubtract(f.turn, aim_turn) * q; }
			if (c_debug->integer == 6) gi.Printf("~c %d %d down %d held %d off %.1f %.1f turn %.0f at %.1f %.1f foot %.1f %.1f org %.1f %.1f yaw %.0f up %.1f\n", cg.time, k, down >> k & 1, f.held, f.off.x, f.off.y, f.turn, f.at.x, f.at.y, A.x, A.y, org.x, org.y, s.yaw, up);
			continue;
		}
		if (mode != FIGHT && mode != WALK) { f.held = f.steps = false; f.off = f.off * fade; f.turn *= fade; continue; }
		// a walk: the foot is down when it is low and the animation itself has (almost) stopped it over the floor
		const V slide = dt > 0 ? (A - f.was) * (1 / dt) : V{}; f.was = A; const float going = sqrtf(slide.x * slide.x + slide.y * slide.y);
		const bool lifted = mode == WALK ? up > (f.held ? 3.2f : 2.4f) || going > (f.held ? 75 : 40) * scale || cg.time - s.mode_at < 130 : up > 3.4f;
		if (f.steps)
		{
			f.t += dt;
			const float u = Clamp(f.t / f.dur, 0, 1), q = Soft(u);
			// it comes down where the animation will have the foot, beside the other one
			const float rest_t = f.dur * (1 - u); const V aim = beside(k, ahead(k, rest_t, .05f + f.dur * .45f), rest_t) - A;
			const V was = f.from - A; f.off = was * (1 - q) + aim * q; f.turn = f.from_turn * (1 - q) + Clamp(s.spin * (rest_t + .05f), -30, 30) * q;
			f.off.z = 0;
			{// on the way it goes round the leg that stands
				const V other = world(place[1 - k]) + s.f[1 - k].off; V d = A + f.off - other; d.z = 0; const float l = Len(d), room = 7.5f * scale * sinf(u * 3.1416f);
				if (l < room) { const V out = across(rest_t) * (k ? -1.0f : 1.0f); V n = (l > .5f ? d * (1 / l) : out) + out * .7f; n = Unit(n); f.off = f.off + n * (room - l); f.off.z = 0; }
			}
			if (u >= 1) { f.steps = false; f.held = true; f.at = A + f.off; f.yaw = yaw + f.turn; s.last_step = cg.time; s.last_foot = k; MD_Loco_AddStep(e, k); }
			continue;
		}
		if (lifted) { f.held = false; f.off = f.off * fade; f.turn *= fade; continue; }
		if (!f.held) { f.held = true; f.at = A + f.off; f.at.z = 0; f.yaw = yaw + f.turn; }
		f.off = f.at - A; f.off.z = 0; f.turn = AngleSubtract(f.yaw, yaw);
		if (mode == FIGHT)
		{// a foot that has to wait turns on its ball before the knee is wrung, toes in less than toes out
			const float lo = k ? -42.0f : -24.0f, hi = k ? 24.0f : 42.0f; if (f.turn < lo || f.turn > hi)
			{// (on the ball: that stays where it is, the heel goes round)
				const float was = DEG2RAD(f.yaw), ball = 6.0f * scale; f.turn = Clamp(f.turn, lo, hi); f.yaw = yaw + f.turn; const float now = DEG2RAD(f.yaw);
				f.at = f.at + V{ cosf(was) - cosf(now), sinf(was) - sinf(now), 0 } * ball; f.off = f.at - A; f.off.z = 0;
			}
		}
		if (mode == WALK)
		{// what the matching pace leaves over
			const float l = Len(f.off), most = 9 * scale; if (l > most) { f.off = f.off * (most / l); f.at = A + f.off; }
			f.turn = Clamp(f.turn, -25, 25);
		}
	}
	if (mode == FIGHT)
	{/* Who steps?  (2 Jan 2027, the user: "check where the feet is to know what he has to move next")
		Both feet are tried: where would each one come down, how well would he stand then, does it have to go past the other leg, and
		does he stand on it just now.  Until then the one further off its place went, whatever the other leg did: he stepped across his
		own feet in a turn and lifted the leg he stood on. */
		const bool free = !s.f[0].steps && !s.f[1].steps; const bool turns = fabsf(s.spin) > 35, calm = cg.time - s.calm > 90 && !turns; const float thr = (calm ? 3.0f : turns && speed < 60 ? 5.0f : 7.0f) * scale;
		const float dur = speed > 150 ? .15f : turns && fabsf(s.spin) > 90 ? .17f : calm ? .24f : .2f;
		float need[2] = {}, far_[2] = {}; V now_at[2], own[2];
		for (int k = 0; k < 2; k++)
		{
			const Foot& f = s.f[k]; now_at[k] = world(place[k]) + f.off; own[k] = ahead(k, dur, 0); own[k].z = now_at[k].z = 0;
			const float l = Len(f.off), t = f.turn * (k ? 1 : -1) > 0 ? fabsf(f.turn) / 18 : fabsf(f.turn) / 28; far_[k] = l; need[k] = l / thr > t ? l / thr : t;
		}
		{// the legs stand crossed and the animation does not: that cannot wait
			const float have = Dot(now_at[0] - now_at[1], across(0)), want = Dot(world(place[0]) - world(place[1]), across(0));
			if (have < 3 * scale && want > have + 3 * scale) for (int k = 0; k < 2; k++) if (far_[k] > 1.5f * scale && need[k] < 1) need[k] = 1;
		}
		int who = -1; float least = 1e9f; const float left = on_left(.10f);
		if (need[0] >= 1 || need[1] >= 1) for (int k = 0; k < 2; k++)
		{
			const Foot& f = s.f[k]; if (f.steps || !f.held || need[k] < .55f) continue;
			V to = beside(k, ahead(k, dur, .05f + dur * .45f), dur); to.z = 0;
			V good = ahead(k, dur, .05f + dur * .45f); good.z = 0; const float missed = Len(to - good), stays = Len(now_at[1 - k] - own[1 - k]);
			// does the way lead through the other leg
			const V d = to - now_at[k], q = now_at[1 - k] - now_at[k]; const float n = Dot(d, d), u = n > 1 ? Clamp(Dot(q, d) / n, 0, 1) : 0, gap = Len(q - d * u);
			const float round = gap < 7.5f * scale && u > .1f && u < .95f ? 7.5f * scale - gap : 0;
			const float load = k ? 1 - left : left;
			const float cost = missed * 1.4f + stays + round * 1.2f + load * load * 9 * scale + (s.last_foot == k && cg.time - s.last_step < 400 ? 4 * scale : 0) - Clamp(need[k], 0, 4) * 1.5f * scale;
			if (cost < least) { least = cost; who = k; }
		}
		// the other one may leave the floor only when this one has nearly come down, and only if he would be torn apart
		const bool late = who >= 0 && far_[who] > 24 * scale && !s.f[who].steps && s.f[1 - who].steps && s.f[1 - who].t > .7f * s.f[1 - who].dur;
		if (who >= 0 && (free && cg.time - s.last_step > (calm ? 60 : 10) || late))
		{
			Foot& f = s.f[who]; const V A = world(place[who]);
			f.steps = true; f.t = 0; f.from = A + f.off; f.from_turn = f.turn; f.held = false; f.way = Len(f.off) + speed * .2f; f.dur = dur;
			if (c_debug->integer == 1) gi.Printf("feet %d %d: %s foot steps %.0f units, speed %.0f, turns %.0f, weight on the left %.2f\n", cg.time, e->s.number, who ? "right" : "left", f.way, speed, s.spin, left);
		}
	}

	// ---- no shin goes through the other one: the foot that carries less gives way
	{
		V p[2][2]; float up[2];                                          // knee and ankle of both (world)
		for (int k = 0; k < 2; k++)
		{
			const int b = k ? R_TIBIA : L_TIBIA; p[k][0] = world(joint[b]) + (s.f[k].off + s.f[k].push) * .5f; p[k][1] = world(place[k]) + s.f[k].off + s.f[k].push;
			up[k] = joint[b + 1].z + (s.f[k].steps ? 4 : 0);
		}
		V want[2]; float gap = 1e9f; V n; float low = 1;
		for (int i = 0; i <= 6 && mode != OFF && mode != RUN; i++) for (int j = 0; j <= 6; j++)
		{
			const V d = p[0][0] + (p[0][1] - p[0][0]) * (i / 6.0f) - p[1][0] - (p[1][1] - p[1][0]) * (j / 6.0f); const float l = Len(d);
			if (l < gap) { gap = l; n = d; low = (i + j) / 12.0f; }
		}
		const float least = 5.4f * scale; float k_ = 0;
		if (gap < least)
		{
			const V h = across(0); n.z = 0; n = n * (1 / (gap > .3f ? gap : .3f)) * .5f + h; n = Unit(n); k_ = (least - gap) * (low > .5f ? 1.0f : 1.4f);
			const int who = s.f[0].steps || !s.f[1].steps && up[0] > up[1] ? 0 : 1; want[who] = s.f[who].push + n * ((who ? -1.0f : 1.0f) * k_);
			const float l = Len(want[who]), most = 10 * scale; if (l > most) want[who] = want[who] * (most / l);
			want[1 - who] = s.f[1 - who].push * .9f;
		}
		else if (gap < least + 1.2f * scale) { want[0] = s.f[0].push; want[1] = s.f[1].push; }
		for (int k = 0; k < 2; k++) s.f[k].push = s.f[k].push + (want[k] - s.f[k].push) * (1 - expf(-dt / (gap < least ? .03f : .12f)));
	}

	// ---- lean and dip: the hips go where the force comes from
	{
		const float most_p = mode == FIGHT ? 6.0f : 8.0f, most_r = 11.0f, lean = c_lean->value * (mode == OFF || mode == CLIP ? 0 : mode == WALK ? .3f : 1.0f);
		const V a = dir_m(s.a);                                          // x left, y back
		const float p = Clamp(RAD2DEG(atanf(-a.y / 800)) * .45f * lean, -most_p, most_p), r = Clamp(RAD2DEG(atanf(a.x / 800)) * .55f * lean, -most_r, most_r);
		const float w0 = 13, z = .8f;
		for (float left = dt; left > 0; left -= .01f)
		{
			const float h = left > .01f ? .01f : left;
			s.pv += (w0 * w0 * (p - s.pitch) - 2 * z * w0 * s.pv) * h; s.pitch += s.pv * h;
			s.rv += (w0 * w0 * (r - s.roll) - 2 * z * w0 * s.rv) * h; s.roll += s.rv * h;
		}
	}
	// forward lean turns about his left axis, a lean to his left about the axis forward
	M lean = Axis({ 1, 0, 0 }, DEG2RAD(s.pitch)) * Axis({ 0, 1, 0 }, DEG2RAD(s.roll));
	lean = About(lean, { 0, 0, -24 });

	M foot[2];                                                           // how each foot is turned in the end: as in the animation, and round to where it stands
	for (int k = 0; k < 2; k++)
	{
		const Foot& f = s.f[k]; foot[k] = Axis({ 0, 0, 1 }, DEG2RAD(f.turn + place_turn[k])) * fin[k ? R_TALUS : L_TALUS];
		if (f.steps) { const V side = Turn(foot[k], { 1, 0, 0 }); foot[k] = Axis(side, DEG2RAD(StepPitch(f.way, Clamp(f.t / f.dur, 0, 1)))) * foot[k]; }   // heel first off the floor, toes up before it comes down
	}
	V aim[2]; float need = 0;
	const float thigh = Len(rest.base[L_TIBIA].t - rest.base[L_FEMUR].t), shin = Len(rest.base[L_TALUS].t - rest.base[L_TIBIA].t), full = (thigh + shin) * .985f;
	for (int k = 0; k < 2; k++)
	{
		const Foot& f = s.f[k]; const int b = k ? R_FEMUR : L_FEMUR;
		aim[k] = place[k] + dir_m(f.off + f.push) * (1 / scale);
		if (f.steps) { const float u = Clamp(f.t / f.dur, 0, 1); aim[k].z += Clamp(1.6f + f.way * .11f, 1.6f, 5.0f) * 4 * u * (1 - u) * (1.15f - .3f * u); }
		if (go && !f.held && way.foot[k] > 0 && way.foot[k] < 1) { const float u = way.foot[k], l = Len(to[k]) / (scale * (u > .1f ? u : .1f)) * .15f; aim[k].z += (l > 1.6f ? 1.6f : l) * 4 * u * (1 - u); }   // on its way to another place than in the clip: a little higher
		if (sole.ok && mode != OFF && mode != RUN) { const float under = aim[k].z + Lowest(sole, k, foot[k]) + 24; if (under < 0) aim[k].z -= under; }   // no part of the foot goes into the floor, also not while one move blends into the next
		const V h = lean * (joint[b] + s.to); const float flat = sqrtf((h.x - aim[k].x) * (h.x - aim[k].x) + (h.y - aim[k].y) * (h.y - aim[k].y));
		const float own = Len(joint[b + 2] - joint[b]), reach = Clamp(own, full, (thigh + shin) * .999f);   // a leg the animation stretches may be as long
		const float high = flat < reach ? sqrtf(reach * reach - flat * flat) : 2; const float d = h.z - aim[k].z - high; if (d > need && !f.steps) need = d;
	}
	{
		float want = need > 0 ? need : 0; if (mode == FIGHT && (s.f[0].steps || s.f[1].steps)) want += .9f;
		{ const float most = mode == FIGHT ? 7.0f : mode == CLIP ? (go ? 3.0f : .6f) : 1.3f; want = want > most ? most : want; } s.drop += (want - s.drop) * (1 - expf(-dt / (want > s.drop ? .045f : .13f)));
	}
	if (c_debug->integer == 8)
	{
		const M& q = fin[PELVIS]; gi.Printf("~m fin %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f t %.1f %.1f %.1f base t %.1f %.1f %.1f  thigh %.1f shin %.1f drop %.1f\n", q.r[0][0], q.r[0][1], q.r[0][2], q.r[1][0], q.r[1][1], q.r[1][2], q.r[2][0], q.r[2][1], q.r[2][2], q.t.x, q.t.y, q.t.z, rest.base[0].t.x, rest.base[0].t.y, rest.base[0].t.z, thigh, shin, s.drop);
	}
	M shift; shift.t = s.to; M hips = lean * shift; hips.t.z -= s.drop + s.dip;
	SetBone(g, PELVIS, Inverse(fin[PELVIS]) * hips * fin[PELVIS]);
	for (int k = 0; k < 2; k++)
	{
		const int b = k ? R_FEMUR : L_FEMUR; const Foot& f = s.f[k];
		const V H = hips * joint[b], K = hips * joint[b + 1], A = hips * joint[b + 2]; V T = aim[k];
		V d = T - H; float D = Len(d); const V n = Unit(d); const float top = (thigh + shin) * .992f;
		if (D > top) { D = top; T = H + n * D; }
		// which way the knee points: as in the animation, carried along with the leg as it swings to where the foot is (2 Jan 2027: it was
		// measured against the new direction of the leg, and a foot far off its place pushed the knee out to the side), and half the way the foot is turned
		const V n0 = Unit(A - H); V pole = K - H; pole = pole - n0 * Dot(pole, n0); { V q = Turn(fin[b], { 0, -1, 0 }); q = q - n0 * Dot(q, n0); pole = pole + Unit(q) * .8f; }
		pole = Turn(From(n0, n), pole); pole = Turn(Axis({ 0, 0, 1 }, DEG2RAD((f.turn + place_turn[k]) * .5f)), pole); pole = pole - n * Dot(pole, n); pole = Unit(pole);
		// a foot far off its place: the knee swings round with it and never snaps to the other side
		Foot& w = s.f[k]; const float far_off = Clamp(Len(f.off) / 5, 0, 1) * .45f;
		if (w.bent && far_off > 0 && mode != CLIP) { V q = w.pole - n * Dot(w.pole, n); if (Len(q) > .1f) { q = Unit(q); const float u = 1 - expf(-dt / (.075f * far_off + .001f)); pole = Unit(q * (1 - u) + pole * u + Unit(Turn(fin[PELVIS], { 0, -1, 0 })) * (Dot(q, pole) < 0 ? .15f : 0)); pole = Unit(pole - n * Dot(pole, n)); } }
		w.pole = pole; w.bent = true;
		const float x = (thigh * thigh - shin * shin + D * D) / (2 * D), h2 = thigh * thigh - x * x; const V N = H + n * x + pole * (h2 > 0 ? sqrtf(h2) : 0);
		const M m1 = About(From(K - H, N - H), H) * hips;                  // everything of the leg turns with the thigh
		const M f1 = hips * fin[b]; SetBone(g, b, Inverse(f1) * (About(From(K - H, N - H), H) * f1));
		const V A1 = m1 * joint[b + 2]; const M r2 = About(From(A1 - N, T - N), N);
		const M f2 = m1 * fin[b + 1]; SetBone(g, b + 1, Inverse(f2) * (r2 * f2));
		// the foot keeps the way it stands
		const M f3 = r2 * m1 * fin[b + 2]; M want = foot[k];
		M back = Inverse(f3), r3; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r3.r[i][j] = want.r[i][0] * back.r[0][j] + want.r[i][1] * back.r[1][j] + want.r[i][2] * back.r[2][j];
		SetBone(g, b + 2, Inverse(f3) * (About(r3, r2 * A1) * f3));
	}
	if (c_debug->integer == 7) gi.Printf("~f %d %d %d v %.0f drop %.1f lean %.1f %.1f L %d%d %.1f %.1f t %.0f R %d%d %.1f %.1f t %.0f %s\n", cg.time, e->s.number, mode, speed, s.drop, s.pitch, s.roll, s.f[0].held, s.f[0].steps, s.f[0].off.x, s.f[0].off.y, s.f[0].turn,
		s.f[1].held, s.f[1].steps, s.f[1].off.x, s.f[1].off.y, s.f[1].turn, animTable[ps.legsAnim].name);
}
