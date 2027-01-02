/*
===========================================================================
Movie Duels: a saber that is switched off hangs on the belt (1 Jan 2027)

The game left the hilt in the hand of a man who switched his saber off; it only went to the belt with another weapon. He
walked about with it, and in a stance with the hands in front of him a long hilt went through his body. Now the hand puts
it on the belt when it comes by the hip after the blade is off, and the hilt is back in the hand in the frame the blade is
switched on. Only the model moves: the saber stays his weapon, every key does what it did.
2 Jan 2027: the hilt hangs on his belt by its knob (MD_Hang_Make, MD_Hang_Pose; wp_saber.c G_HolsterFixed); on the back and the chest it
is fixed and lies beside him and not in him (MD_Belt_Clear); hilts that Grievous leaves behind on another model are taken off (Strays).

md_saberBelt  0 as before (the hilt stays in the hand), 1 the player (default), 2 everyone
md_hiltDangle  how much it swings on the belt: 1 a little (default), 0 not at all, up to 2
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
// What hangs on a bone is drawn as large as the bone is: in _humanoid they are all 0.64 (a tag of the model is 1).  So whatever is hung on one is made larger by that
mdxaBone_t MD_Belt_Sized(gentity_t* ent, const char* bone, mdxaBone_t r)
{
	struct Known { std::string gla, bone; float size; }; static std::vector<Known> known; const char* g = gi.G2API_GetGLAName(&ent->ghoul2[ent->playerModel]); std::string gla = g ? g : ""; float size = 0;
	if (gla.size() > 4 && !Q_stricmp(gla.c_str() + gla.size() - 4, ".gla")) gla.resize(gla.size() - 4);
	for (const Known& k : known) if (k.gla == gla && k.bone == bone) size = k.size;
	if (size <= 0)
	{
		size = 1; std::vector<char> d;
		if (File((gla + ".gla").c_str(), d, 40000) && !memcmp(d.data(), "2LGA", 4)) for (int i = 0, n = I4(d, 84); i < n && i < 200; i++)
		{
			const size_t o = 100 + I4(d, 100 + i * 4); if (o + 120 > d.size()) break; if (Q_stricmp(&d[o], bone)) continue;
			float m[3][4]; memcpy(m, &d[o + 72], 48); const float l = sqrtf(m[0][0] * m[0][0] + m[1][0] * m[1][0] + m[2][0] * m[2][0]); if (l > .05f && l < 20) size = l; break;
		}
		known.push_back({ gla, bone, size });
	}
	for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) r.matrix[i][j] /= size;
	return r;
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

/* ---- a hilt that hangs (2 Jan 2027, the user: "a proper dangling hilt like in the movies (subtle)")
	In the prequels a saber hangs by a round knob near one end in a clip of the belt.  So: the knob sits on his belt, where his body ends there as
	he stands (not in the base pose, in that the legs are spread and the hilt was pushed out into his arm), the long end hangs down by its own
	weight and lies against the hip.  It swings a little when he walks, turns or stops, his thigh pushes it, and it never goes into him. */
namespace
{
	P3 operator+(const P3 a, const P3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
	P3 operator*(const P3 a, const float k) { return { a.x * k, a.y * k, a.z * k }; }
	float Long(const P3 a) { return sqrtf(Dot3(a, a)); }
	P3 One(const P3 a) { const float l = Long(a); return l > 1e-5f ? a * (1 / l) : P3{ 0, 0, -1 }; }
	struct Mat { float r[3][3]; P3 t; };                                 // columns are where x, y and z go
	P3 Spin(const Mat& m, const P3 v) { return { m.r[0][0] * v.x + m.r[0][1] * v.y + m.r[0][2] * v.z, m.r[1][0] * v.x + m.r[1][1] * v.y + m.r[1][2] * v.z, m.r[2][0] * v.x + m.r[2][1] * v.y + m.r[2][2] * v.z }; }
	P3 Back(const Mat& m, const P3 v) { return { m.r[0][0] * v.x + m.r[1][0] * v.y + m.r[2][0] * v.z, m.r[0][1] * v.x + m.r[1][1] * v.y + m.r[2][1] * v.z, m.r[0][2] * v.x + m.r[1][2] * v.y + m.r[2][2] * v.z }; }
	P3 Put(const Mat& m, const P3 v) { return Spin(m, v) + m.t; }
	// a bolt in the space of the man: x his left, y backward, z up
	Mat Of(const mdxaBone_t& m)
	{
		Mat w; for (int j = 0; j < 3; j++) { w.r[0][j] = m.matrix[1][j]; w.r[1][j] = -m.matrix[0][j]; w.r[2][j] = m.matrix[2][j]; }
		w.t = { m.matrix[1][3], -m.matrix[0][3], m.matrix[2][3] }; return w;
	}
	bool Bolt(CGhoul2Info_v& g, const int model, const char* name, const int time, Mat* o)
	{
		const int b = gi.G2API_AddBolt(&g[model], name); if (b < 0) return false;
		mdxaBone_t m; vec3_t one = { 1, 1, 1 }; const vec3_t none = { 0, 0, 0 };
		if (!gi.G2API_GetBoltMatrix(g, model, b, &m, none, none, time, nullptr, one)) return false;
		*o = Of(m); return true;
	}
	struct Hang
	{
		bool on = false; int hilt = -1; std::string file;
		P3 at, out;                                                      // seen from the pelvis: the clip, and away from him
		P3 down;                                                         // seen from the pelvis: how it hangs while he stands
		P3 knob, c, n;                                                   // of the hilt: the knob, the way to its weight, the side that lies on him
		float len = 5, reach = 9, lift = 0, thigh = 4; bool left = false;
		// how it swings (world, without his size)
		P3 lies, sway, goes, went, was; int time = -1;
	};
	Hang hang_[MAX_GENTITIES][2];

	// the hilt with its weight hanging along d and its side n away from "out"
	Mat Hung(const Hang& h, const P3 at, const P3 d, const P3 out)
	{
		const P3 nn = One((out - d * Dot3(out, d)) * -1), e = Cross3(d, nn), n = One(h.n - h.c * Dot3(h.n, h.c)), f = Cross3(h.c, n); Mat g;
		const float to[3][3] = { { d.x, nn.x, e.x }, { d.y, nn.y, e.y }, { d.z, nn.z, e.z } }, from[3][3] = { { h.c.x, h.c.y, h.c.z }, { n.x, n.y, n.z }, { f.x, f.y, f.z } };
		for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) g.r[i][j] = to[i][0] * from[0][j] + to[i][1] * from[1][j] + to[i][2] * from[2][j];
		g.t = {}; g.t = at - Spin(g, h.knob); return g;
	}
	// seen from the pelvis, as the renderer wants it
	mdxaBone_t Seen(const Mat& pelvis, const Mat& g)
	{
		mdxaBone_t r; const P3 t = Back(pelvis, g.t - pelvis.t);
		for (int j = 0; j < 3; j++) { const P3 c = Back(pelvis, { g.r[0][j], g.r[1][j], g.r[2][j] }); r.matrix[0][j] = c.x; r.matrix[1][j] = c.y; r.matrix[2][j] = c.z; }
		r.matrix[0][3] = t.x; r.matrix[1][3] = t.y; r.matrix[2][3] = t.z; return r;
	}
	float ToLine(const P3 p, const P3 a, const P3 b, P3* away)
	{
		const P3 d = b - a; float t = Dot3(p - a, d) / (Dot3(d, d) + 1e-6f); t = t < 0 ? 0 : t > 1 ? 1 : t; *away = p - (a + d * t); return Long(*away);
	}
	/* The mesh of a man as he stands, between two heights.  body: a copy of his in BOTH_STAND1 */
	bool Standing(const char* glm, CGhoul2Info* his, CGhoul2Info_v& body, const int at, std::vector<P3>& tris)
	{
		std::vector<char> d, a; if (!File(glm, d, 0) || memcmp(d.data(), "2LGM", 4)) return false;
		if (!File((std::string(&d[72], strnlen(&d[72], 64)) + ".gla").c_str(), a, 40000) || memcmp(a.data(), "2LGA", 4)) return false;
		const int n = I4(d, 152), bones = I4(a, 84); size_t lod = I4(d, 148); if (n < 1 || n > 1000 || bones < 1 || bones > 200) return false;
		std::vector<std::string> names(n); for (int i = 0; i < n; i++) { const size_t o = 164 + I4(d, 164 + i * 4); if (o + 68 > d.size()) return false; names[i] = std::string(&d[o], strnlen(&d[o], 64)); }
		struct Bone { int known = 0; Mat m; }; std::vector<Bone> b(bones);
		const auto bone = [&](const int i) -> const Mat*
		{// base pose -> as he stands
			if (i < 0 || i >= bones) return nullptr; Bone& q = b[i];
			if (!q.known)
			{
				q.known = -1; const size_t o = 100 + I4(a, 100 + i * 4); Mat now; if (o + 120 > a.size()) return nullptr;
				float r[3][4]; memcpy(r, &a[o + 72], 48); for (int c = 0; c < 3; c++) { const float l = sqrtf(r[0][c] * r[0][c] + r[1][c] * r[1][c] + r[2][c] * r[2][c]); if (l > 0) for (int k = 0; k < 3; k++) r[k][c] /= l; }
				const std::string name(&a[o], strnlen(&a[o], 64)); if (!Bolt(body, at, name.c_str(), level.time, &now)) return nullptr;
				for (int x = 0; x < 3; x++) for (int y = 0; y < 3; y++) q.m.r[x][y] = now.r[x][0] * r[y][0] + now.r[x][1] * r[y][1] + now.r[x][2] * r[y][2];
				q.m.t = {}; q.m.t = now.t - Spin(q.m, { r[0][3], r[1][3], r[2][3] }); q.known = 1;
			}
			return q.known > 0 ? &q.m : nullptr;
		};
		lod += 4; std::vector<P3> v;
		for (int i = 0; i < n; i++)
		{
			const size_t o = lod + I4(d, lod + i * 4); if (o + 40 > d.size()) return false;
			const int which = I4(d, o + 4), nv = I4(d, o + 12), ov = I4(d, o + 16), nt = I4(d, o + 20), ot = I4(d, o + 24), nr = I4(d, o + 28), orf = I4(d, o + 32); if (which < 0 || which >= n || nv < 1 || nt < 1) continue;
			const std::string& q = names[which];
			if (q[0] == '*' || q.find("_off") != std::string::npos || q.find("_cap_") != std::string::npos || q.find("arm") != std::string::npos || q.find("hand") != std::string::npos || q.compare(0, 4, "head") == 0 || q.find("cape") != std::string::npos) continue;
			if (q.find("robe") != std::string::npos && !strstr(glm, "yoda")) continue;
			if (gi.G2API_GetSurfaceRenderStatus(his, q.c_str()) != 0) continue;
			if (o + ov + static_cast<size_t>(nv) * 40 > d.size() || o + ot + static_cast<size_t>(nt) * 12 > d.size() || o + orf + static_cast<size_t>(nr) * 4 > d.size()) continue;
			v.assign(nv, P3{});
			for (int k = 0; k < nv; k++)
			{
				const size_t w = o + ov + k * 32; P3 p; memcpy(&p, &d[w + 12], 12); const unsigned bits = static_cast<unsigned>(I4(d, w + 24)); const int num = static_cast<int>(bits >> 30) + 1; float left = 1; P3 sum{};
				for (int j = 0; j < num; j++)
				{
					float much = left; if (j < num - 1) { const int f = static_cast<unsigned char>(d[w + 28 + j]) | (static_cast<int>(bits >> (20 + j * 2) & 3) << 8); much = f / 1023.0f; left -= much; }
					const int ref = static_cast<int>(bits >> (5 * j) & 31); const Mat* m = ref < nr ? bone(I4(d, o + orf + ref * 4)) : nullptr; sum = sum + (m ? Put(*m, p) : p) * much;
				}
				v[k] = sum;
			}
			for (int k = 0; k < nt; k++)
			{
				const int x = I4(d, o + ot + k * 12), y = I4(d, o + ot + k * 12 + 4), z = I4(d, o + ot + k * 12 + 8); if (x < 0 || y < 0 || z < 0 || x >= nv || y >= nv || z >= nv) continue;
				tris.push_back(v[x]); tris.push_back(v[y]); tris.push_back(v[z]);
			}
		}
		return tris.size() > 60;
	}
	// where a line from p along o leaves him for good, -99: it does not meet him
	float Skin(const std::vector<P3>& t, const P3 p, const P3 o, const float most)
	{
		float out = -99;
		for (size_t k = 0; k + 2 < t.size(); k += 3)
		{
			const P3 e1 = t[k + 1] - t[k], e2 = t[k + 2] - t[k], h = Cross3(o, e2); const float det = Dot3(e1, h); if (fabsf(det) < 1e-6f) continue;
			const P3 s = p - t[k]; const float u = Dot3(s, h) / det; if (u < 0 || u > 1) continue; const P3 q = Cross3(s, e1); const float w = Dot3(o, q) / det; if (w < 0 || u + w > 1) continue;
			const float x = Dot3(e2, q) / det; if (x > out && x < most) out = x;
		}
		return out;
	}
}
/* Hangs a hilt on the belt.  r: where the game has it, seen from the pelvis.  body: a copy of his that stands, tag: where the place of the game is on that.
	true: r is how it hangs while he stands, and from now on MD_Hang_Pose moves it */
bool MD_Hang_Make(gentity_t* ent, const int hilt, CGhoul2Info_v& body, const int at, const mdxaBone_t& tag, mdxaBone_t* r)
{
	const int num = ent->s.number; if (num < 0 || num >= MAX_GENTITIES || G_FourArmsModel(ent)) return false;
	const int k = hilt == ent->holsterModel[1] ? 1 : 0; Hang& h = hang_[num][k]; h = Hang{};
	const char* glm = ent->ghoul2[ent->playerModel].mFileName; const char* saber = ent->ghoul2[hilt].mFileName;
	struct Kept { std::string key; P3 tag; Hang h; }; static std::vector<Kept> kept;
	const P3 tg = Of(tag).t; const std::string key = std::string(glm) + "|" + saber + "|" + std::to_string(ent->ghoul2[ent->playerModel].mSkin) + "|" + std::to_string(ent->client->clientInfo.animFileIndex);
	Mat pelvis, femur, knee; if (!Bolt(body, at, "pelvis", level.time, &pelvis)) return false;
	for (const Kept& q : kept) if (q.key == key && Long(q.tag - tg) < .05f) { h = q.h; h.hilt = hilt; break; }
	if (!h.on)
	{
		std::vector<P3> man; const Mesh tool = Read(saber, nullptr); if (!tool.ok || !Standing(glm, &ent->ghoul2[ent->playerModel], body, at, man)) return false;
		// which end is up as the game has it
		Mat g; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) g.r[i][j] = pelvis.r[i][0] * r->matrix[0][j] + pelvis.r[i][1] * r->matrix[1][j] + pelvis.r[i][2] * r->matrix[2][j];
		g.t = Put(pelvis, { r->matrix[0][3], r->matrix[1][3], r->matrix[2][3] });
		P3 mid{}; { // the middle by its surface, not by its points
			float all = 0; for (size_t t = 0; t + 2 < tool.t.size(); t += 3) { const P3 a = tool.v[tool.t[t]], b = tool.v[tool.t[t + 1]], c = tool.v[tool.t[t + 2]]; const float m = Long(Cross3(b - a, c - a)); mid = mid + (a + b + c) * (m / 3); all += m; } if (all <= 0) return false; mid = mid * (1 / all); }
		float lo = 1e9f, hi = -1e9f; for (const P3 v : tool.v) { if (v.z < lo) lo = v.z; if (v.z > hi) hi = v.z; }       // a hilt lies along z
		const float size = hi - lo; if (size < 3 || size > 60) return false;
		const bool low_up = Spin(g, { 0, 0, 1 }).z < 0;                      // the blade points down
		// outward at the belt
		P3 mitte{ 0, 0, tg.z }; { float y0 = 1e9f, y1 = -1e9f; for (const P3 v : man) if (fabsf(v.z - tg.z) < 2 && fabsf(v.x) < 4) { if (v.y < y0) y0 = v.y; if (v.y > y1) y1 = v.y; } if (y0 > y1) return false; mitte.y = (y0 + y1) * .5f; }
		h.left = tg.x > 0; float way = atan2f(-(tg.y - mitte.y), fabsf(tg.x));   // 0 beside him, up in front
		const bool staff = size > 16; if (!staff && way > -.35f && way < .45f) way = .45f;        // not under the arm: a little forward
		const auto round = [&](const float w) { return P3{ (h.left ? 1 : -1) * cosf(w), -sinf(w), 0 }; };
		const auto edge = [&](const float w) { float x = -99; for (const float z : { -.8f, 0.0f, .8f }) { const float q = Skin(man, { mitte.x, mitte.y, tg.z + z }, round(w), 14); if (q > x) x = q; } return x; };
		const float R = edge(way), R0 = edge(way - .22f), R1 = edge(way + .22f); if (R < 1) return false;
		P3 o = round(way); if (R0 > 1 && R1 > 1) { const P3 along = round(way + .22f) * R1 - round(way - .22f) * R0; P3 q = One({ along.y, -along.x, 0 }); if (Dot3(q, o) < 0) q = q * -1; if (Dot3(q, o) > .7f) o = q; }
		P3 belt = mitte + round(way) * R; 
		if (strstr(saber, "saber_dooku.")) { h.knob = { .95f, -1.72f, -6.8f }; h.n = { 1, 0, 0 }; }       // the round knob is on this one, beside the red switch
		else
		{// near the upper end, on the side that lies on him
			const float z = low_up ? lo + size * .26f : hi - size * .26f; h.n = Back(g, o * -1); h.n.z = 0; h.n = One(h.n); if (Long(h.n) < .5f || fabsf(h.n.z) > .5f) h.n = { 1, 0, 0 };
			P3 c{}; int m = 0; float in = -1e9f; for (const P3 v : tool.v) if (fabsf(v.z - z) < size * .07f) { c = c + v; m++; } if (!m) { c = mid; c.z = z; } else c = c * (1.0f / m);
			for (const P3 v : tool.v) if (fabsf(v.z - z) < size * .07f) { const float x = Dot3(v - c, h.n); if (x > in) in = x; } if (in < 0) in = .6f; if (in > 1.6f) in = 1.6f; h.knob = c + h.n * in; h.knob.z = z;
		}
		const P3 hub = h.knob - h.n * Dot3(h.knob - mid, h.n);              // it turns about the knob: its weight comes to hang below that
		h.c = One(mid - hub); h.len = Long(mid - hub); if (h.len < 1) return false;
		h.reach = 0; for (const P3 v : tool.v) { const float x = Dot3(v - hub, h.c); if (x > h.reach) h.reach = x; }
		// his skin beside it, looked up once: height below the clip, and to both sides
		constexpr int NZ = 26, NS = 9; float skin[NZ][NS]; const P3 side = Cross3({ 0, 0, 1 }, o); const float top = 4.0f, step = (top + h.reach + 1) / (NZ - 1);
		for (int i = 0; i < NZ; i++) for (int j = 0; j < NS; j++) skin[i][j] = Skin(man, belt + side * ((j - 4) * 1.0f) + P3{ 0, 0, top - i * step } - o * 8, o, 18) - 8;
		float best = 1e9f, lift = 0, off = 0;
		for (int deg = 0; deg <= 40; deg++)
		{// how far it has to lean out to lie on him, and how far the clip stands off
			const float t = DEG2RAD(static_cast<float>(deg)); const Mat q = Hung(h, belt, One(P3{ 0, 0, -cosf(t) } + o * sinf(t)), o); float need = 0;
			for (const P3 v : tool.v)
			{
				const P3 p = Put(q, v) - belt; const float i = (top - p.z) / step, j = Dot3(p, side) + 4; if (i < 0 || i > NZ - 1 || j < -.4f || j > NS - .6f) continue;
				const int a = i + 1 < NZ ? static_cast<int>(i) : NZ - 2, b = static_cast<int>(j + .5f); const float s0 = skin[a][b], s1 = skin[a + 1][b], s = s0 < -50 ? s1 : s1 < -50 ? s0 : s0 + (s1 - s0) * (i - a); if (s < -50) continue;
				const float x = s + .06f - Dot3(p, o); if (x > need) need = x;
			}
			const float cost = (need > .25f ? need - .25f : 0) * 9 + deg; if (cost < best) { best = cost; lift = t; off = need; }
		}
		if (off > 2.5f) off = 2.5f; belt = belt + o * off; h.lift = lift;
		h.at = Back(pelvis, belt - pelvis.t); h.out = Back(pelvis, o); h.down = Back(pelvis, One(P3{ 0, 0, -cosf(lift) } + o * sinf(lift)));
		h.thigh = 0; if (Bolt(body, at, h.left ? "lfemurYZ" : "rfemurYZ", level.time, &femur) && Bolt(body, at, h.left ? "ltibia" : "rtibia", level.time, &knee))
		{// how thick his thigh is for it: as it lies now
			const P3 d = One(P3{ 0, 0, -cosf(lift) } + o * sinf(lift)); float near_ = 99; P3 w; for (const float x : { .45f, .7f, 1.0f }) { const float q = ToLine(belt + d * (h.reach * x), femur.t, knee.t, &w); if (q < near_) near_ = q; } h.thigh = near_ < 9 ? near_ - .1f : 0;
		}
		h.on = true; h.hilt = hilt; h.file = saber; if (kept.size() > 200) kept.clear(); kept.push_back({ key, tg, h });
	}
	*r = Seen(pelvis, Hung(h, Put(pelvis, h.at), Spin(pelvis, h.down), Spin(pelvis, h.out))); return true;
}
// does this hilt hang, and do we know how?  (not after a loaded game: then it is hung up again)
static bool Hangs(const gentity_t* ent, const int k) { const Hang& h = hang_[ent->s.number][k]; return h.on && h.hilt == ent->holsterModel[k] && h.hilt > 0 && h.hilt < ent->ghoul2.size() && h.file == ent->ghoul2[h.hilt].mFileName; }

// While drawing, after the pose of the man is finished (cg_players.c)
void MD_Hang_Pose(centity_t* cent, const float (*axis)[3], const float* origin)
{
	static cvar_t *much = nullptr, *smooth = nullptr; if (!much) { much = gi.cvar("md_hiltDangle", "1", CVAR_ARCHIVE); smooth = gi.cvar("r_Ghoul2AnimSmooth", "0.3", 0); }
	gentity_t* e = cent ? cent->gent : nullptr; if (!e || !e->client || e->s.number < 0 || e->s.number >= MAX_GENTITIES || e->playerModel < 0 || e->playerModel >= e->ghoul2.size()) return;
	for (int k = 0; k < 2; k++)
	{
		if (!Hangs(e, k)) continue;
		Hang& h = hang_[e->s.number][k]; if (h.time == cg.time) continue;
		const float size = e->s.modelScale[2] > .05f ? e->s.modelScale[2] : 1.0f, strong = much->value < 0 ? 0 : much->value > 2 ? 2 : much->value;
		Mat pelvis, femur, knee; bool leg;
		{
			struct Plain { float keep; Plain() : keep(smooth->value) { smooth->value = 0; } ~Plain() { smooth->value = keep; } } plain;      // (as in md_feet.cpp: not while the pose is read)
			if (!Bolt(e->ghoul2, e->playerModel, "pelvis", cg.time, &pelvis)) continue;
			leg = h.thigh > 0 && Bolt(e->ghoul2, e->playerModel, h.left ? "lfemurYZ" : "rfemurYZ", cg.time, &femur) && Bolt(e->ghoul2, e->playerModel, h.left ? "ltibia" : "rtibia", cg.time, &knee);
		}
		// man -> world, without his size
		const P3 X{ axis[1][0], axis[1][1], axis[1][2] }, Y{ -axis[0][0], -axis[0][1], -axis[0][2] }, Z{ axis[2][0], axis[2][1], axis[2][2] }, org{ origin[0] / size, origin[1] / size, origin[2] / size };
		const auto world = [&](const P3 v) { return X * v.x + Y * v.y + Z * v.z; };
		const auto man = [&](const P3 v) { return P3{ Dot3(v, X), Dot3(v, Y), Dot3(v, Z) }; };
		const P3 at = Put(pelvis, h.at), out = Spin(pelvis, h.out), rest = Spin(pelvis, h.down), pin = org + world(at); const float low = sinf(h.lift);
		// where it would hang still: straight down, but on him
		const auto hold = [&](P3 d)
		{
			const float in = Dot3(d, out); if (in < low) d = One(d + out * (low - in));
			if (leg) for (int i = 0; i < 2; i++) for (const float x : { .5f, 1.0f })
			{// the thigh comes up: it lies on it
				P3 away; const float q = ToLine(at + d * (h.reach * x), femur.t, knee.t, &away); if (q < h.thigh && q > .01f) { away = away + out * .4f; d = One(d * (h.reach * x) + One(away) * ((h.thigh - q) * .7f)); }
			}
			const float c = Dot3(d, rest); if (c < .5f) { const P3 w = One(d - rest * c); d = rest * .5f + w * .866f; }         // head over heels: the clip holds it
			return d;
		};
		const P3 still = hold(One(man({ 0, 0, -1 }) * .8f + rest * .2f));
		const float dt = (cg.time - h.time) * .001f; const bool fresh = h.time < 0 || dt < 0 || dt > .25f || Long(pin - h.was) > 40; h.time = cg.time;
		if (fresh) { h.lies = still; h.sway = h.goes = h.went = {}; }
		else if (dt > .0005f)
		{
			h.lies = One(h.lies + (still - h.lies) * (1 - expf(-dt / .15f)));                         // his thigh and his hips take it along softly
			// how he starts, stops and turns swings it: a weight on a string of about 14 cm, slowed down by the clip
			const P3 v = (pin - h.was) * (1 / dt), old = h.went; h.went = h.went + (v - h.went) * (1 - expf(-dt / .07f));
			P3 a = (h.went - old) * (1 / dt); a.z = 0; const float hard = Long(a); if (hard > 900) a = a * (900 / hard);
			const int n = static_cast<int>(dt / .004f) + 1; const float t = dt / n;
			for (int i = 0; i < n; i++) { h.goes = h.goes + (h.sway * -66.0f - h.goes * 3.2f - a * .03f) * t; h.sway = h.sway + h.goes * t; }
		}
		h.was = pin;
		P3 d = h.lies; { P3 w = man(h.sway) * strong; w = w - d * Dot3(w, d); w = w - out * (Dot3(w, out) * .5f); const float l = Long(w), most = .14f * (strong > 1 ? strong : 1); if (l > 1e-4f) w = w * (most * tanhf(l / most) / l); d = One(d + w); const float in = Dot3(d, out); if (in < low) d = One(d + out * (low - in)); }
		const mdxaBone_t r = MD_Belt_Sized(e, "pelvis", Seen(pelvis, Hung(h, at, d, out))); gi.G2API_SetBoneAnglesMatrix(&e->ghoul2[h.hilt], "ModView internal default", r, BONE_ANGLES_PREMULT, nullptr, 0, 0);
	}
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
	if (!G_FourArmsModel(ent) && ent->client->ps.weapons[WP_SABER]) for (int k = 0; k < 2; k++)
	{// out of a saved game: nobody knows any more how it hung, so it is hung up again (once)
		static std::string tried[MAX_GENTITIES]; const int m = ent->holsterModel[k];
		if (m <= 0 || m >= ent->ghoul2.size() || ent->ghoul2[m].mModelindex == -1 || Hangs(ent, k) || level.time < 300) continue;
		const std::string what = std::string(ent->ghoul2[ent->playerModel].mFileName) + ent->ghoul2[m].mFileName + std::to_string(level.time / 20000); if (tried[num] == what) continue;
		tried[num] = what; G_RemoveHolsterModels(ent); WP_SaberAddHolsteredG2SaberModels(ent, -1); break;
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
