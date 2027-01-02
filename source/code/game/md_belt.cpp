/*
===========================================================================
Movie Duels: a saber that is switched off hangs on the belt (1 Jan 2027)

The game left the hilt in the hand of a man who switched his saber off; it only went to the belt with another weapon. He
walked about with it, and in a stance with the hands in front of him a long hilt went through his body. Now the hand puts
it on the belt when it comes by the hip after the blade is off, and the hilt is back in the hand in the frame the blade is
switched on. Only the model moves: the saber stays his weapon, every key does what it did.
2 Jan 2027: the hilt is fixed to the man (wp_saber.c G_HolsterFixed), lies beside him and not in him (MD_Belt_Clear), and hilts
that Grievous leaves behind on another model are taken off (Strays).

md_saberBelt  0 as before (the hilt stays in the hand), 1 the player (default), 2 everyone
md_holsterSwing  0 (default), 1: a holstered saber swings as before (r_holsterPhysics)
===========================================================================
*/
#include "../cgame/cg_local.h"
#include "g_local.h"
#include "b_local.h"
#include "bg_local.h"
#include "wp_saber.h"
#include "md_modern.h"
#include "md_loco.h"
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

extern bool in_camera;
extern stringID_table_t animTable[];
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

/* ---- a hilt beside the man and not in him (2 Jan 2027)
	The places of the game lie on the hip itself, half of a long hilt went into the thigh and the robe.  The renderer pushed it out, and that
	was the swinging.  Now it is looked up once where his body ends: the meshes of the model and of the hilt are read, and the hilt is
	moved outward and turned a little until it lies on him. */
namespace
{
	struct P3 { float x, y, z; };
	P3 operator-(const P3 a, const P3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
	float Dot3(const P3 a, const P3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
	P3 Cross3(const P3 a, const P3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
	struct Mesh { std::vector<P3> v; std::vector<int> t; std::string gla; bool ok = false; };

	int I4(const std::vector<char>& d, const size_t o) { int v = 0; if (o + 4 <= d.size()) memcpy(&v, &d[o], 4); return v; }
	bool File(const char* name, std::vector<char>& d, const int most)
	{
		fileHandle_t h = 0; const int len = gi.FS_FOpenFile(name, &h, FS_READ); bool ok = false;
		if (h && len > 400) { const int n = most > 0 && len > most ? most : len; d.resize(n); ok = gi.FS_Read(d.data(), n, h) == n; }
		if (h) gi.FS_FCloseFile(h); return ok;
	}
	// what can be seen of a model: of him without arms and head (g: whose surfaces are on)
	Mesh Read(const char* glm, CGhoul2Info* g)
	{
		Mesh m; std::vector<char> d; if (!File(glm, d, 0) || memcmp(d.data(), "2LGM", 4)) return m;
		m.gla = std::string(&d[72], strnlen(&d[72], 64)); const int lods = I4(d, 144), n = I4(d, 148 + 4); size_t lod = I4(d, 148); (void)lods;
		if (n < 1 || n > 1000) return m;
		std::vector<std::string> names(n);
		for (int i = 0; i < n; i++) { const size_t at = 164 + I4(d, 164 + i * 4); if (at + 68 > d.size()) return m; names[i] = std::string(&d[at], strnlen(&d[at], 64)); }
		lod += 4;                                                        // (the size of this level comes first, then where each surface lies)
		for (int i = 0; i < n; i++)
		{
			const size_t at = lod + I4(d, lod + i * 4); if (at + 40 > d.size()) return m;
			const int which = I4(d, at + 4), nv = I4(d, at + 12), ov = I4(d, at + 16), nt = I4(d, at + 20), ot = I4(d, at + 24); if (which < 0 || which >= n || nv < 0 || nt < 0) continue;
			const std::string& q = names[which]; if (q[0] == '*' || q.find("_off") != std::string::npos || q.find("_cap_") != std::string::npos) continue;
			if (g)
			{
				if (q.find("arm") != std::string::npos || q.find("hand") != std::string::npos || q.compare(0, 4, "head") == 0 || q.find("cape") != std::string::npos) continue;
				if (q.find("robe") != std::string::npos && !strstr(glm, "yoda")) continue;      // a robe over everything hangs over the hilt too
				if (gi.G2API_GetSurfaceRenderStatus(g, q.c_str()) != 0) continue;
			}
			if (at + ov + static_cast<size_t>(nv) * 32 > d.size() || at + ot + static_cast<size_t>(nt) * 12 > d.size()) continue;
			const int first = static_cast<int>(m.v.size());
			for (int k = 0; k < nv; k++) { P3 v; memcpy(&v, &d[at + ov + k * 32 + 12], 12); m.v.push_back(v); }
			for (int k = 0; k < nt * 3; k++) m.t.push_back(first + I4(d, at + ot + k * 4));
		}
		for (const int k : m.t) if (k < 0 || k >= static_cast<int>(m.v.size())) return m;
		m.ok = m.t.size() > 30; return m;
	}
	// a bone in the base pose: r[3][4]
	bool BaseOf(const std::string& gla, const char* bone, float r[3][4])
	{
		std::vector<char> d; if (!File((gla + ".gla").c_str(), d, 40000) || memcmp(d.data(), "2LGA", 4)) return false;
		const int n = I4(d, 84);
		for (int i = 0; i < n && i < 120; i++)
		{
			const size_t o = 100 + I4(d, 100 + i * 4); if (o + 120 > d.size()) return false;
			if (!Q_stricmp(&d[o], bone)) { memcpy(r, &d[o + 72], 48); for (int c = 0; c < 3; c++) { const float l = sqrtf(r[0][c] * r[0][c] + r[1][c] * r[1][c] + r[2][c] * r[2][c]); if (l > 0) for (int k = 0; k < 3; k++) r[k][c] /= l; } return true; }
		}
		return false;
	}
}
// r: where the hilt is, seen from the bone.  It is changed
void MD_Belt_Clear(gentity_t* ent, const int hilt, const char* bone, mdxaBone_t* r)
{
	const char* body = ent->ghoul2[ent->playerModel].mFileName; const char* saber = ent->ghoul2[hilt].mFileName;
	struct Kept { std::string key; mdxaBone_t in, out; }; static std::vector<Kept> kept;
	const std::string key = std::string(body) + "|" + saber + "|" + bone + "|" + std::to_string(ent->ghoul2[ent->playerModel].mSkin);
	for (const Kept& k : kept) if (k.key == key) { bool same = true; for (int i = 0; i < 12; i++) if (fabsf((&k.in.matrix[0][0])[i] - (&r->matrix[0][0])[i]) > .02f) same = false; if (same) { *r = k.out; return; } }
	const mdxaBone_t in = *r; const Mesh man = Read(body, &ent->ghoul2[ent->playerModel]), tool = Read(saber, nullptr); float b[3][4];
	if (man.ok && tool.ok && BaseOf(man.gla, bone, b))
	{
		// the hilt in the space of the man's mesh (x his left, y backward, z up)
		float m[3][4]; for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) m[i][j] = b[i][0] * r->matrix[0][j] + b[i][1] * r->matrix[1][j] + b[i][2] * r->matrix[2][j] + (j == 3 ? b[i][3] : 0);
		std::vector<P3> h; P3 mid{}; for (const P3 v : tool.v) { const P3 p{ m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3], m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3], m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] }; h.push_back(p); mid.x += p.x; mid.y += p.y; mid.z += p.z; }
		mid = { mid.x / h.size(), mid.y / h.size(), mid.z / h.size() };
		// its long axis, from the top to the bottom
		P3 a{ 0, 0, -1 }; { float best = 0; for (const P3 p : h) { const P3 d = p - mid; const float l = Dot3(d, d); if (l > best) { best = l; a = d; } } const float l = sqrtf(Dot3(a, a)); if (l > 0) a = { a.x / l, a.y / l, a.z / l }; if (a.z > 0) a = { -a.x, -a.y, -a.z }; }
		float lo = 1e9f, hi = -1e9f; for (const P3 p : h) { const float u = Dot3(p - mid, a); if (u < lo) lo = u; if (u > hi) hi = u; }
		// outward: from his middle to the hilt, level, across the hilt
		P3 o{ mid.x - b[0][3], mid.y - b[1][3], 0 }; if (fabsf(o.x) > fabsf(o.y)) o.y *= .35f; else o.x *= .35f;
		{ const float k = Dot3(o, a); o = { o.x - a.x * k, o.y - a.y * k, o.z - a.z * k }; const float l = sqrtf(Dot3(o, o)); if (l > .01f) o = { o.x / l, o.y / l, o.z / l }; else o = { 1, 0, 0 }; }
		const P3 w = Cross3(a, o); constexpr int N = 13; float need[N] = {}; bool any = false;
		for (int i = 0; i < N; i++)
		{
			const float u = lo + (hi - lo) * i / (N - 1); float in_ = 1e9f, side0 = 1e9f, side1 = -1e9f;   // how far the hilt reaches inward here, and how wide it is
			for (const P3 p : h) { const P3 d = p - mid; if (fabsf(Dot3(d, a) - u) > (hi - lo) / (N - 1)) continue; const float x = Dot3(d, o), y = Dot3(d, w); if (x < in_) in_ = x; if (y < side0) side0 = y; if (y > side1) side1 = y; }
			if (in_ > 1e8f) { need[i] = -99; continue; }
			float out = -1e9f;
			for (int s = 0; s < 3; s++)
			{
				const float y = side0 + (side1 - side0) * s * .5f; const P3 q{ mid.x + a.x * u + w.x * y, mid.y + a.y * u + w.y * y, mid.z + a.z * u + w.z * y };
				for (size_t t = 0; t + 2 < man.t.size(); t += 3)
				{// a line through this place, along o
					const P3 v0 = man.v[man.t[t]], e1 = man.v[man.t[t + 1]] - v0, e2 = man.v[man.t[t + 2]] - v0, p = Cross3(o, e2); const float det = Dot3(e1, p); if (fabsf(det) < 1e-6f) continue;
					const P3 c = q - v0; const float f = Dot3(c, p) / det; if (f < 0 || f > 1) continue; const P3 z = Cross3(c, e1); const float g = Dot3(o, z) / det; if (g < 0 || f + g > 1) continue;
					const float x = Dot3(e2, z) / det; if (x > out && x < 9) out = x;
				}
			}
			need[i] = out < -1e8f ? -99 : out + .25f - in_; if (need[i] > 0) any = true;
		}
		if (any)
		{// moved outward by A, and turned so that its lower end goes B further: as little as it takes
			float A = 99, B = 0, least = 1e9f;
			for (float t = -5; t <= 5.01f; t += .25f) { float s = -99; for (int i = 0; i < N; i++) { const float n = need[i] - t * (i / (N - 1.0f) - .5f); if (n > s) s = n; } if (s < 0) s = 0; const float cost = s + .12f * fabsf(t); if (cost < least) { least = cost; A = s; B = t; } }
			if (A > 8) A = 8;
			const float turn = atan2f(B, hi - lo), c = cosf(turn), n = sinf(turn); float rot[3][3];   // about w, a toward o
			const P3 x = w; const float v_ = 1 - c; const float sg = Dot3(Cross3(x, a), o) > 0 ? n : -n;
			rot[0][0] = c + x.x * x.x * v_; rot[0][1] = x.x * x.y * v_ - x.z * sg; rot[0][2] = x.x * x.z * v_ + x.y * sg; rot[1][0] = x.y * x.x * v_ + x.z * sg; rot[1][1] = c + x.y * x.y * v_; rot[1][2] = x.y * x.z * v_ - x.x * sg;
			rot[2][0] = x.z * x.x * v_ - x.y * sg; rot[2][1] = x.z * x.y * v_ + x.x * sg; rot[2][2] = c + x.z * x.z * v_;
			const float mc[3] = { mid.x, mid.y, mid.z }, oc[3] = { o.x, o.y, o.z }; float k[3][4];
			for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) { k[i][j] = 0; for (int q = 0; q < 3; q++) k[i][j] += rot[i][q] * (m[q][j] - (j == 3 ? mc[q] : 0)); if (j == 3) k[i][j] += mc[i] + oc[i] * A; }
			for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) { r->matrix[i][j] = 0; for (int q = 0; q < 3; q++) r->matrix[i][j] += b[q][i] * (k[q][j] - (j == 3 ? b[q][3] : 0)); }
		}
	}
	if (kept.size() > 200) kept.clear();
	kept.push_back({ key, in, *r });
}

/* Hilts that nobody owns (2 Jan 2027, the user's pictures: one in Maul's behind and one at his foot).  Grievous has two more hilts, in
	his rear hands or at the back of his belt, and only g_grievous.c knows them, by the tag they hang on.  When the player took another
	model, they stayed: on the new body the same number is another tag.  Whatever hangs on a man and is neither in his hands nor in a
	holster of his goes, also out of a saved game. */
static void Strays(gentity_t* ent)
{
	if (ent->playerModel < 0 || ent->ghoul2.size() < 2 || G_FourArmsModel(ent)) return;
	for (int i = 0; i < ent->ghoul2.size(); i++)
	{
		if (i == ent->playerModel || ent->ghoul2[i].mModelindex == -1 || i == ent->weaponModel[0] || i == ent->weaponModel[1] || i == ent->holsterModel[0] || i == ent->holsterModel[1] || i == ent->cinematicModel) continue;
		if (Q_stricmpn(ent->ghoul2[i].mFileName, "models/weapons2/", 16)) continue;
		gi.Printf("%s: took a stray %s off\n", ent->s.number ? ent->NPC_type ? ent->NPC_type : "NPC" : "player", ent->ghoul2[i].mFileName);
		gi.G2API_RemoveGhoul2Model(ent->ghoul2, i);
	}
}

// Every frame, after the clients have moved (g_main.c)
void MD_Belt_Think(gentity_t* ent)
{
	static cvar_t* on = nullptr;
	if (!on) on = gi.cvar("md_saberBelt", "1", CVAR_ARCHIVE);
	Strays(ent);
	const int num = ent->s.number;
	if (num < 0 || num >= MAX_GENTITIES || ent->playerModel < 0 || !ent->ghoul2.size()) return;
	if (ent->client->ps.pm_type == PM_NOCLIP && ent->health > 0 && MD_WeightAmount() > 0 && MD_Loco_DennisOn() && !in_camera && !G_IsRidingVehicle(ent))
	{// flying with noclip the game gave him no animation at all: he hung there with the legs of his last step
		if (!MD_Loco_Dennis(num, ent->client->ps.legsAnim) || !strstr(animTable[ent->client->ps.legsAnim].name, "INAIR1")) NPC_SetAnim(ent, SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_NORMAL, 250);
	}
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
