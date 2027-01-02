/*
===========================================================================
Movie Duels weight mode, see md_loco.h (31 Dec 2026)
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

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

extern qboolean PM_RunningAnim(int anim);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_StrafeAnim(int anim);
extern qboolean PM_InRoll(const playerState_t* ps);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInTransition(int move);
extern qboolean PM_SaberInAttackPure(int move);
extern qboolean PM_SaberInParry(int move);
extern qboolean PM_SaberInKnockaway(int move);
extern qboolean PM_SaberInBrokenParry(int move);
extern qboolean PM_SaberInBounce(int move);
extern qboolean PM_SaberInDeflect(int move);
extern bool in_camera;
extern void PM_KeepBlend(int ent_num, int part, int until);          // bg_panimate.c
extern stringID_table_t animTable[];

namespace
{
	constexpr float FPS = 30.0f;
	constexpr float TURN_OF_CLIP = 178.0f;

	struct Frame { float fw, sd, yaw, foot[2][3]; int down; };           // travel, feet (forward, left, up), standing feet
	struct Clip { bool loop = false; int way = 0; int first = 0, n = 0, m[4] = {}; const Frame* f = nullptr; };
	enum { RUN, FAST, START, STOP_A, STOP_B, HARD_A, HARD_B, WSTOP_A, WSTOP_B, PIV_A, PIV_B, TURN_L, TURN_R, C_DOWN, C_UP, JUMP, LEAP,
		SGO_L, SGO_R, SSTOP_LA, SSTOP_LB, SSTOP_RA, SSTOP_RB, SREV_L, SREV_R, BGO, BSTOP_A, BSTOP_B, WGO, HJUMP, HLAND, HDEEP, C_ROLL, CLIPS };
	const char* const clip_names[CLIPS] = { "run", "fast", "start", "stopa", "stopb", "harda", "hardb", "wstopa", "wstopb", "piva", "pivb",
		"turnl", "turnr", "cdown", "cup", "jump", "leap",
		"sstartl", "sstartr", "sstopla", "sstoplb", "sstopra", "sstoprb", "srevl", "srevr", "bstart", "bstopa", "bstopb", "wstart",
		"hjump", "hland", "hdeep", "roll" };
	constexpr int clip_way[CLIPS] = { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 1,2,1,1,2,2,1,2,3,3,3,0, 0,0,0,0 };    // forward, to his left, right, backward
	struct Set { char name[16] = {}; Clip c[CLIPS]; float heavy = 1, cap = 1.45f, top = 0;
		bool legs = false;                                               // only the legs are ours: the arms hold a gun
		bool rolls = true; };                                            // rolls off a deep fall when he runs on

	std::vector<Frame> frames;
	// the game's own runs, walks and sprints: where the feet are in every frame (* 64)
	struct Gait { int first = 0, n = 0, at = 0; float pace = 0; };        // pace: units he gets on in a frame while the foot stands
	std::vector<Gait> gaits;
	std::vector<short> gaitfeet;
	std::vector<Set> sets;
	int base_frame = 0, total_frames = 0;
	bool tried = false;

	struct Other;
	enum State { NONE, S_RUN, S_START, S_STOP, S_PIVOT, S_AIR, S_LAND, S_CROUCH, S_TURN, S_GO, S_REV, S_ROLL, S_WEND };   // S_WEND: the end of a walk, in the walk's own animation.  S_GO: first steps to the side or back, S_REV: from one side to the other, S_ROLL: a roll, asked for or out of a deep fall
	struct Loco
	{
		const gentity_t* who = nullptr;
		int time = 0;
		const Set* set = nullptr;
		State state = NONE;
		int clip = 0;
		int brake_at = 0, brake_t = 0; float hop_v = 0, hop_yaw = 0, air_x = 0, air_y = 0, air_z = 0; int air_at = 0; float f = 0, rate = 1, aim = 1; bool tumble = false; bool legs = false, rolls = true; float size = 1; const Other* other = nullptr; int off_at = 0, rolled = 0, touch_at = 0, ground_at = 0, shift = 0; float touch_z = 0; bool roll_anim = false;
		bool own[2] = {};                                                // legs, upper body
		int blend[2] = {};                                               // until then Ghoul2 blends, the anim is not set again
		int shown[2] = { -1, -1 };
		int back_until[2] = {}, back_anim[2] = { -1, -1 };               // the game's animation fades in until then: set a second time it would jump there at once
		int walk = -1; float walk_to = 0, walk_all = 1, walk_at = 0, walk_own = 0;   // S_WEND: the walk, how many frames are left and were in all, where it is, what its steps are made for
		float yaw = 0;                                                   // heading of a stop or of the run after a turn
		float v0 = 0;
		float turn_from = 0, turn_total = 0, turn_base = 0;
		int turn_dir = 0;
		float foot[2][3] = {}, foot_v[2][3] = {}; int foot_time = 0; float foot_yaw = 0; bool feet = false;
		int down = 3, steps = 0;
		int ducked = 0;
		float in_f = 0; int over_at = 0, over_t = 0, over_end = 0, stand = -1;   // where he came into the clip; when the last one that ends in a stand was over; the stance of the game he takes
		float past_yaw = 0, past_v = 0; int past = 0;                    // the last steady run: a turn round starts out of it
		int run_since = 0;                                               // since when his legs run
		int still = 0;                                                   // the last time he stood
		int quiet = 0;                                                   // no new stop before this time
		// a step into a strike or back out of one
		int lunge_at = 0, move = -1, blocked = 0; float lunge_t = 0, lunge_len = 0, lunge_x = 0, lunge_y = 0;
		bool air = false; int jump = -1;
		// what the last look at the character said
		float wish = 0; int wish_at = 0;                                 // how fast he wants to go
		int set_model = -2, set_anims = -2; bool set_armed = false; int set_weapon = -1; const char* set_type = nullptr; const Set* found = nullptr;
	};
	Loco st_[MAX_GENTITIES];

	cvar_t *c_stop, *c_moves, *c_debug, *c_film, *c_runs, *c_off, *c_pace, *c_step, *c_dennis;
	void Cvars()
	{
		if (c_stop) return;
		c_stop = gi.cvar("md_weightStop", "0", CVAR_ARCHIVE);
		c_moves = gi.cvar("md_weightMoves", "1", CVAR_ARCHIVE);
		c_debug = gi.cvar("md_weightDebug", "0", 0);
		c_runs = gi.cvar("md_weightRuns", "0", CVAR_ARCHIVE);             // 0: the runs are the game's own, 1: captured ones
		c_pace = gi.cvar("md_weightPace", "1", CVAR_ARCHIVE);             // steps as fast as he goes: 0 no, 1 walks, side and back steps, 2 runs as well
		c_step = gi.cvar("md_weightStep", "1", CVAR_ARCHIVE);             // how long the step into a strike and out of a parry is (0 none)
		c_off = gi.cvar("md_weightOff", "", CVAR_ARCHIVE);               // moves the game does itself: start stop pivot side back turn jump high roll crouch walk swing defense hop land
		c_dennis = gi.cvar("md_weightDennis", "1", CVAR_ARCHIVE);         // 1: walks and jumps are Dennis's animations as he made them, nothing is changed on them
		c_film = gi.cvar("rmd_film", "0", 0);
	}

	bool Dennis() { return !c_dennis || c_dennis->integer != 0; }
	bool own_gait_ = false;                                              // the one who is looked at now has steps of his own (Grievous, md_feet.cpp): no clips for his starts and stops
	bool Off(const char* move)
	{
		if (own_gait_) for (const char* q : { "start", "stop", "pivot", "side", "back", "walk", "turn" }) if (!strcmp(move, q)) return true;
		return c_off && c_off->string[0] && Q_stristr(c_off->string, move);
	}

	bool ReadGait(const std::vector<char>& d, size_t& o, std::vector<Gait>& into)
	{
		Gait g; memcpy(&g.first, &d[o], 4); memcpy(&g.n, &d[o + 4], 4); o += 8; g.at = static_cast<int>(gaitfeet.size());
		if (g.n < 2 || g.n > 200 || o + static_cast<size_t>(g.n) * 12 > d.size()) return false;
		gaitfeet.resize(gaitfeet.size() + g.n * 6); memcpy(&gaitfeet[g.at], &d[o], g.n * 12); o += g.n * 12;
		std::vector<float> w; short low = 32000; const short* f = &gaitfeet[g.at];
		for (int i = 0; i < g.n * 2; i++) if (f[i * 3 + 2] < low) low = f[i * 3 + 2];
		for (int i = 0; i < g.n; i++) for (int q = 0; q < 2; q++)
		{
			const short *x = f + (i * 2 + q) * 3, *y = f + ((i + 1) % g.n * 2 + q) * 3;
			const short* other = f + (i * 2 + 1 - q) * 3;                  // of two feet near the floor the lower one carries him, the other swings past
			if (x[2] < low + 96 && y[2] < low + 96 && x[2] <= other[2]) w.push_back(sqrtf(static_cast<float>((x[0] - y[0]) * (x[0] - y[0]) + (x[1] - y[1]) * (x[1] - y[1]))) / 64.0f);
		}
		if (w.size() > 3) { std::sort(w.begin(), w.end()); g.pace = w[w.size() / 2]; }
		into.push_back(g);
		return true;
	}

	void Load()
	{
		if (tried) return;
		tried = true;
		fileHandle_t h = 0;
		const int len = gi.FS_FOpenFile("ext_data/md_loco.bin", &h, FS_READ);
		if (len < 32 || !h) { if (h) gi.FS_FCloseFile(h); return; }
		std::vector<char> d(len);
		const bool ok = gi.FS_Read(d.data(), len, h) == len;
		gi.FS_FCloseFile(h);
		size_t o = 0;
		auto need = [&](const size_t k) { return o + k <= d.size(); };
		auto i4 = [&] { int v = 0; if (need(4)) memcpy(&v, &d[o], 4); o += 4; return v; };
		if (!ok || memcmp(d.data(), "MDL4", 4)) { gi.Printf(S_COLOR_YELLOW "md_loco.bin is not of this build, no weight clips\n"); return; }
		o = 4;
		base_frame = i4(); total_frames = base_frame + i4();
		const int ns = i4(), nc = i4();
		if (ns < 1 || ns > 64 || nc < 1 || nc > 64) return;
		frames.reserve(total_frames - base_frame);
		std::vector<Set> in(ns);
		for (Set& s : in)
		{
			if (!need(16)) return;
			memcpy(s.name, &d[o], 15); o += 16;
			for (int k = 0; k < nc; k++)
			{
				if (!need(16)) return;
				char nm[16] = {}; memcpy(nm, &d[o], 15); o += 16;
				Clip c; c.loop = i4() != 0; c.first = base_frame + i4(); c.n = i4();
				for (int& m : c.m) m = i4();
				if (c.n < 2 || c.n > 4000 || !need(static_cast<size_t>(c.n) * 40)) return;
				const size_t at = frames.size();
				for (int i = 0; i < c.n; i++) { Frame f; memcpy(&f, &d[o], 40); o += 40; frames.push_back(f); }
				c.f = reinterpret_cast<const Frame*>(at + 1);                 // a place for now, the vector may still move
				for (int q = 0; q < CLIPS; q++) if (!strcmp(nm, clip_names[q])) { c.way = clip_way[q]; s.c[q] = c; }
			}
		}
		for (int k = i4(); k > 0 && need(8); k--) if (!ReadGait(d, o, gaits)) break;
		struct Nature { const char* n; float heavy, cap; bool legs = false, rolls = true; };
		static const Nature nature[] = { { "obi", 1.0f, 1.45f }, { "ani", 1.05f, 1.45f }, { "mace", 1.15f, 1.4f }, { "vader", 1.5f, 1.3f, false, false }, { "sid1", 1.3f, 1.5f, false, false },
			{ "sid3", .95f, 1.45f }, { "yoda", .8f, 2.0f }, { "maul", .9f, 1.45f }, { "plag", 1.3f, 1.4f, false, false },
			{ "jedi", 1.0f, 1.45f }, { "qui", 1.1f, 1.4f }, { "doo", 1.2f, 1.4f, false, false }, { "luke", 1.0f, 1.45f }, { "ben", 1.3f, 1.5f, false, false }, { "gal", 1.1f, 1.45f },
			{ "ahs", .82f, 1.5f }, { "cal", .95f, 1.45f }, { "ren", 1.2f, 1.45f }, { "rey", .88f, 1.5f }, { "gri", 1.3f, 1.45f, false, false }, { "gun", 1.08f, 1.45f, true, true }, { "bd", .95f, 1.45f, true, false } };
		for (Set& s : in)
		{
			for (Clip& c : s.c)
			{
				if (!c.f) { gi.Printf(S_COLOR_YELLOW "md_loco.bin: %s is not complete\n", s.name); frames.clear(); return; }
				c.f = frames.data() + (reinterpret_cast<size_t>(c.f) - 1);
			}
			for (const Nature& q : nature) if (!strncmp(s.name, q.n, strlen(q.n))) s.heavy = q.heavy, s.cap = q.cap, s.legs = q.legs, s.rolls = q.rolls;
		}
		sets = in;
		gi.Printf("weight mode: %d characters, %d frames\n", ns, total_frames - base_frame);
	}

	float WayAt(const Clip& c, const int i) { const Frame& f = c.f[i]; return c.way == 1 ? f.sd : c.way == 2 ? -f.sd : c.way == 3 ? -f.fw : f.fw; }
	float SpeedAt(const Clip& c, const float f)                          // units a second, along the way the clip goes
	{
		if (c.loop) return (c.f[c.n - 1].fw - c.f[0].fw) * FPS / static_cast<float>(c.n - 1);
		int i = static_cast<int>(f); i = i < 1 ? 1 : i > c.n - 2 ? c.n - 2 : i;
		return (WayAt(c, i + 1) - WayAt(c, i - 1)) * .5f * FPS;
	}
	void Travel(const Clip& c, const float f, float& fw, float& sd)
	{
		const float x = f < 0 ? 0 : f > c.n - 1.001f ? c.n - 1.001f : f;
		const int i = static_cast<int>(x); const float t = x - i;
		fw = c.f[i].fw + (c.f[i + 1].fw - c.f[i].fw) * t; sd = c.f[i].sd + (c.f[i + 1].sd - c.f[i].sd) * t;
	}
	float CurveAt(const Clip& c, const float f)
	{
		const float x = f < 0 ? 0 : f > c.n - 1.001f ? c.n - 1.001f : f;
		const int i = static_cast<int>(x);
		return c.f[i].yaw + (c.f[i + 1].yaw - c.f[i].yaw) * (x - i);
	}

	float Scale(const gentity_t* e)                                        // units of his to one of the clips
	{
		const float s = e->s.modelScale[2], own = e->s.number >= 0 && e->s.number < MAX_GENTITIES && st_[e->s.number].found ? st_[e->s.number].size : 1.0f;
		return (s > 0.05f ? s : 1.0f) * own;
	}	// one of Dennis's walks: forward, back, and to the side at a walk
	bool Walks(const gentity_t* e, const int anim)
	{
		const char* w = anim >= 0 && anim < MAX_ANIMATIONS ? animTable[anim].name : nullptr; if (!w) return false;
		if (!strncmp(w, "BOTH_WALK", 9)) return !strstr(w, "WALL");
		if (strncmp(w, "BOTH_STRAFE_", 12) || !e || !e->client) return false;
		const float* u = e->client->ps.velocity; return sqrtf(u[0] * u[0] + u[1] * u[1]) < 150.0f * Scale(e);
	}

	bool Has(const char* s, const char* w) { return s && Q_stristr(s, w); }

	// how many frames the skeleton file of a model holds
	int FramesOf(const gentity_t* e)
	{
		struct Known { std::string name; int frames; };
		static std::vector<Known> known;
		const char* gla = gi.G2API_GetGLAName(&const_cast<gentity_t*>(e)->ghoul2[e->playerModel]);
		if (!gla || !gla[0]) return 0;
		for (const Known& k : known) if (k.name == gla) return k.frames;
		int head[20] = {}, n = 0; fileHandle_t h = 0;
		if (gi.FS_FOpenFile(va("%s.gla", gla), &h, FS_READ) > 80 && h && gi.FS_Read(head, sizeof head, h) == static_cast<int>(sizeof head)) n = head[19];
		if (h) gi.FS_FCloseFile(h);
		known.push_back({ gla, n });
		return n;
	}

	// Skeletons that are not the shared one, or have our frames at another place: ext_data/md_loco_more.bin
	struct Other { std::string name; int base = 0; char set[16] = {}; int flags = 0; float size = 1; bool same = false; std::vector<Gait> gaits; };   // set: the only one in it; flags 1: only the legs are ours, 2: no roll; same: the shared animations are in it
	const Other* OtherOf(const char* gla)
	{
		static std::vector<Other> other; static bool read = false;
		if (!read)
		{
			read = true; fileHandle_t h = 0; const int len = gi.FS_FOpenFile("ext_data/md_loco_more.bin", &h, FS_READ);
			std::vector<char> d(h && len > 8 && len < 20000000 ? len : 0); if (!d.empty() && gi.FS_Read(d.data(), len, h) != len) d.clear();
			if (h) gi.FS_FCloseFile(h);
			if (d.size() > 8 && !memcmp(d.data(), "MDM1", 4))
			{
				size_t o = 8; int n = 0; memcpy(&n, &d[4], 4);
				for (; n > 0 && o + 96 <= d.size(); n--)
				{
					Other q; char s[65] = {}; memcpy(s, &d[o], 64); q.name = s; memcpy(&q.base, &d[o + 64], 4); memcpy(q.set, &d[o + 68], 15); memcpy(&q.flags, &d[o + 84], 4); memcpy(&q.size, &d[o + 88], 4);
					int k = 0; memcpy(&k, &d[o + 92], 4); o += 96; q.same = k < 0;
					for (; k > 0 && o + 8 <= d.size(); k--) if (!ReadGait(d, o, q.gaits)) break;
					if (q.size < .2f || q.size > 5 || q.base < 1) break;
					other.push_back(q);
				}
			}
		}
		if (gla) for (const Other& o : other) if (!Q_stricmp(o.name.c_str(), gla)) return &o;
		return nullptr;
	}

	const Set* SetNamed(const char* n) { for (const Set& s : sets) if (!strcmp(s.name, n)) return &s; return nullptr; }

	// whose way of moving: the character himself, else the one whose style he plays, else anybody's with what he carries
	struct Known { const char* in; const char* set; };
	const char* Named(const char* w)
	{
		static const Known who[] = { { "vader", "vader" }, { "yoda", "yoda" }, { "plagueis", "plag" }, { "maul", "maul" }, { "windu", "mace" }, { "mace", "mace" }, { "anakin", "ani" },
			{ "obiwan_ot", "ben" }, { "obiwan_anh", "ben" }, { "obiwan_old", "ben" }, { "benkenobi", "ben" }, { "ben_kenobi", "ben" }, { "obi", "obi" }, { "quigon", "qui" }, { "qui_gon", "qui" }, { "qui-gon", "qui" }, { "dooku", "doo" }, { "tyranus", "doo" },
			{ "starkiller", "gal" }, { "galen", "gal" }, { "ahsoka", "ahs" }, { "cal_kestis", "cal" }, { "calkestis", "cal" }, { "kylo", "ren" }, { "grievous", "gri" }, { "luke", "luke" },
			{ "ventress", "rey" }, { "shaak", "rey" }, { "aayla", "rey" }, { "luminara", "rey" }, { "barriss", "rey" }, { "padme", "rey" }, { "leia", "rey" }, { "stass", "rey" }, { "adi_gallia", "rey" }, { "jaina", "rey" }, { "mara", "rey" },
			{ "jan_ors", "rey" }, { "sabe", "rey" }, { "handmaiden", "rey" }, { "zam", "rey" }, { "female", "rey" }, { "jyn", "rey" } };
		if (!w || !w[0]) return nullptr;
		for (const Known& k : who)
		{
			const char* at = Q_stristr(w, k.in); if (!at) continue;
			if (!strcmp(k.in, "sabe") && at[4] == 'r') continue;         // (a saber is not Sabe, Zam not zambo, Mara not a marauder)
			if (!strcmp(k.in, "zam") && isalpha(static_cast<unsigned char>(at[3])) || !strcmp(k.in, "mara") && !Q_stricmpn(at, "marau", 5)) continue;
			return k.set;
		}
		return nullptr;
	}
	const char* Nature(const gentity_t* e)
	{
		const char* type = e->s.number ? e->NPC_type : "";
		const char* glm = e->ghoul2[e->playerModel].mFileName;
		const int set = e->client->clientInfo.animFileIndex, w = e->client->ps.weapon;
		const char* style = set >= 0 && set < level.numKnownAnimFileSets ? strchr(level.knownAnimFileSets[set].filename, '@') : nullptr;
		const bool droid = Has(style, "BDROID") || Has(glm, "battledroid") || Has(glm, "battle_droid") || Has(type, "battledroid") || Has(glm, "commandodroid") || Has(glm, "magnaguard") && w != WP_SABER;
		if (w != WP_SABER && w != WP_MELEE && w != WP_NONE)
		{// something in his hands that is no lightsaber: his legs, its arms. Not what he stands behind or what is built into him
			if (w == WP_EMPLACED_GUN || w == WP_TURRET || w == WP_ATST_MAIN || w == WP_ATST_SIDE || w == WP_BOT_LASER || w == WP_DROIDEKA || w == WP_TIE_FIGHTER || e->client->ps.eFlags & EF_LOCKED_TO_WEAPON) return nullptr;
			return droid ? "bd" : "gun";
		}
		if (droid && !(w == WP_SABER && e->client->ps.SaberActive())) return "bd";   // (with a saber on his belt or nothing at all too)
		for (const char* q : { glm, type })
		{
			if (Has(q, "sidious") || Has(q, "palpatine") || Has(q, "emperor")) return e->client->ps.SaberActive() ? "sid3" : "sid1";
			const char* n = Named(q);
			if (n) return !strcmp(n, "obi") && Has(style, "BEN") ? "ben" : n;
		}
		if (style)
		{
			static const Known s[] = { { "VADER", "vader" }, { "YODA", "yoda" }, { "MAUL", "maul" }, { "PAL", "sid3" }, { "MACE", "mace" }, { "DOOKU", "doo" }, { "AHSOKA", "ahs" }, { "GALEN", "gal" }, { "LUKE", "luke" },
				{ "BEN", "ben" }, { "CAL", "cal" }, { "REN", "ren" }, { "REY", "rey" }, { "GRIEV", "gri" }, { "GON", "qui" }, { "OBI", "obi" }, { "ANI", "ani" } };
			for (const Known& k : s) if (Has(style, k.in)) return k.set;
		}
		return w == WP_SABER && e->client->ps.saberAnimLevel == SS_STAFF ? "maul" : "jedi";
	}
	const char* Bare(const char* n)                                       // bare hands: these move as
	{
		static const Known s[] = { { "qui", "jedi_u" }, { "luke", "jedi_u" }, { "cal", "jedi_u" }, { "gal", "ani_u" }, { "ren", "ani_u" }, { "ahs", "rey_u" } };
		for (const Known& k : s) if (!strcmp(n, k.in)) return k.set;
		return va("%s_u", n);
	}

	const Set* FindSet(gentity_t* e, Loco& s)
	{
		const bool armed = e->client->ps.weapon == WP_SABER && e->client->ps.SaberActive();
		const int model = e->ghoul2[e->playerModel].mModelindex, anims = e->client->clientInfo.animFileIndex;
		if (s.set_model == model && s.set_anims == anims && s.set_armed == armed && s.set_weapon == e->client->ps.weapon && s.set_type == e->NPC_type) return s.found;
		s.set_model = model; s.set_anims = anims; s.set_armed = armed; s.set_type = e->NPC_type; s.found = nullptr;
		s.set_weapon = e->client->ps.weapon;
		const char* n = Nature(e); const char* gla = gi.G2API_GetGLAName(&e->ghoul2[e->playerModel]);
		s.other = OtherOf(gla); s.size = 1; s.legs = false; s.rolls = true; s.shift = 0;
		if (s.other && s.other->set[0]) n = s.other->set;
		if (c_debug->integer) gi.Printf("weight %d: %s, skeleton %s with %d frames (%d needed), moves as %s\n", e->s.number, e->ghoul2[e->playerModel].mFileName,
			gi.G2API_GetGLAName(&e->ghoul2[e->playerModel]), FramesOf(e), total_frames, n ? n : "before");
		// ours are in it and keep their numbers, whatever clips somebody puts behind them later. (Skeletons of other packs and the ones of the Film Duels have them elsewhere: OtherOf)
		if (sets.empty() || !n) return nullptr;
		if (s.other && s.other->set[0])
		{// a skeleton of his own with one set of steps in it
			const Set* q = SetNamed(n); if (!q) return nullptr;
			int a = 1 << 30, b = 0; for (const Clip& c : q->c) { if (c.first < a) a = c.first; if (c.first + c.n > b) b = c.first + c.n; }
			if (FramesOf(e) < s.other->base + b - a) return nullptr;
			s.shift = s.other->base - a; s.size = s.other->size; s.legs = (s.other->flags & 1) != 0; s.rolls = !(s.other->flags & 2); s.found = q; return q;
		}
		if (s.other) { if (FramesOf(e) < s.other->base + total_frames - base_frame) return nullptr; s.shift = s.other->base - base_frame; }
		else if (FramesOf(e) < total_frames || FramesOf(e) >= 500000) return nullptr;
		if (!armed) if (const Set* u = SetNamed(Bare(n))) s.found = u;
		if (!s.found) s.found = SetNamed(n);
		if (s.found) s.legs = s.found->legs;
		return s.found;
	}

	// ---- the game's animations
	enum { A_RUN = 1, A_WALK = 2, A_STAND = 4, A_AIR = 8, A_LAND = 16, A_DUCK = 32, A_UP = 64, A_GAIT = 128, A_SIDE = 256, A_BACK = 512, A_HIGH = 1024, A_ROLL = 2048 };
	int Kind(const int anim)
	{
		static std::vector<unsigned short> k;
		if (k.empty())
		{
			k.assign(MAX_ANIMATIONS, 0);
			for (int i = 0; i < MAX_ANIMATIONS; i++)
			{
				const char* n = animTable[i].name;
				if (!n) continue;
				const bool run = PM_RunningAnim(i) != qfalse, walk = PM_WalkingAnim(i) != qfalse;
				const bool other = strstr(n, "BACK") || strstr(n, "STRAFE") || strstr(n, "LEFT") || strstr(n, "RIGHT") || strstr(n, "START") || strstr(n, "STOP")
					|| strstr(n, "TALK") || PM_StrafeAnim(i);
				int v = 0;
				if (run || walk) v |= A_GAIT;
				if (!strncmp(n, "BOTH_RUNSTRAFE_", 15) || !strncmp(n, "BOTH_STRAFE_", 12)) v |= A_SIDE | A_GAIT;
				if (run && !strncmp(n, "BOTH_RUNBACK", 12) || walk && !strncmp(n, "BOTH_WALKBACK", 13)) v |= A_BACK;
				if (!strncmp(n, "BOTH_LANDLEFT1", 14) || !strncmp(n, "BOTH_LANDRIGHT1", 15)) v |= A_SIDE | A_GAIT;
				if (!strncmp(n, "BOTH_LANDBACK1", 14)) v |= A_BACK | A_GAIT;
				if (run && !other) v |= A_RUN;
				if (walk && !other) v |= A_WALK;
				if (!run && !walk && !strstr(n, "BLOCK") && !strstr(n, "TO") && !strstr(n, "UP") && !strstr(n, "TAUNT")
					&& (!strncmp(n, "BOTH_STAND", 10) || !strncmp(n, "BOTH_SABER", 10) && strstr(n, "STANCE"))) v |= A_STAND;
				if (!strncmp(n, "BOTH_STANCE_", 12) || !strcmp(n, "BOTH_MD_CIN_1")) v |= A_STAND;        // with a gun; and how he stands with the saber on his belt
				// (a character's own version of it has his name behind: BOTH_JUMP1_VADER)
				auto is = [&](const char* w) { const size_t l = strlen(w); return !strncmp(n, w, l) && (!n[l] || n[l] == '_'); };
				if (is("BOTH_JUMP1") || is("BOTH_INAIR1")) v |= A_AIR;
				if (is("BOTH_LAND1") || is("BOTH_LAND2")) v |= A_LAND;
				if (is("BOTH_FORCEJUMP1") || is("BOTH_FORCEINAIR1") || is("BOTH_FORCELAND1")) v |= A_HIGH;      // (the game plays its landing while he still falls)
				if (is("BOTH_ROLL_F") || is("BOTH_ROLL_F1") || is("BOTH_ROLL_F2")) v |= A_ROLL;
				if (is("BOTH_CROUCH1") || is("BOTH_CROUCH1IDLE")) v |= A_DUCK;
				if (is("BOTH_UNCROUCH1") || is("BOTH_UNCROUCH3")) v |= A_UP;
				k[i] = static_cast<unsigned short>(v);
			}
		}
		return anim >= 0 && anim < MAX_ANIMATIONS ? k[anim] : 0;
	}

	bool Top(const Loco& s, const int torso) { return s.legs ? torso & A_ROLL : torso != 0; }   // the upper body is ours as well
	bool Calm(const Loco& s, const int torso) { return torso || s.legs; }                    // nothing above forbids it

	Loco* Of(const gentity_t* e)
	{
		if (!e || e->s.number < 0 || e->s.number >= MAX_GENTITIES) return nullptr;
		return &st_[e->s.number];
	}
	void Forget(Loco& s) { const Loco fresh; s = fresh; }

	bool Able(gentity_t* e)                                              // somebody the weight mode is for, now
	{
		if (!e || !e->client || e->health <= 0 || in_camera || MD_WeightAmount() <= 0.0f) return false;
		if (!e->ghoul2.size() || e->playerModel < 0 || e->playerModel >= e->ghoul2.size() || e->rootBone < 0 || e->lowerLumbarBone < 0) return false;
		const playerState_t& ps = e->client->ps;
		if (e->client->NPC_class == CLASS_VEHICLE || e->flags & FL_NO_ANGLES || e->s.m_iVehicleNum || ps.pm_type != PM_NORMAL) return false;
		if (ps.stasisTime > level.time || ps.stasisJediTime > level.time || MD_FilmDuel_Active(e)) return false;
		if (ps.eFlags & (EF_FORCE_GRIPPED | EF_FORCE_DRAINED | EF_FORCE_GRASPED | EF_HELD_BY_WAMPA | EF_HELD_BY_RANCOR)) return false;
		if (e->NPC && (e->NPC->behaviorState == BS_CINEMATIC || e->NPC->tempBehavior == BS_CINEMATIC)) return false;
		return true;
	}

	int Now() { return cg.time ? cg.time : level.time; }

	void Show(gentity_t* e, Loco& s, const int part, const int blend)
	{
		CGhoul2Info* g = &e->ghoul2[e->playerModel];
		const Clip& c = s.set->c[s.clip];
		const int now = Now(), first = c.first + s.shift, last = first + c.n;
		const bool anew = s.shown[part] != s.clip;
		if (!anew && now < s.blend[part]) return;
		float at = first + s.f;
		if (at < first) at = static_cast<float>(first);
		if (at > last - 1.001f && !c.loop) at = last - 1.001f;
		if (at >= last - .001f) at = static_cast<float>(first);
		int flags = c.loop ? BONE_ANIM_OVERRIDE_LOOP : BONE_ANIM_OVERRIDE_FREEZE;
		if (anew && blend > 0) { flags |= BONE_ANIM_BLEND | BONE_ANIM_BLEND_RUNNING; s.blend[part] = now + blend; }
		const float speed = s.rate * FPS / 20.0f;
		gi.G2API_SetAnimIndex(g, CS_GlaOffset(e));
		if (!part) gi.G2API_SetBoneAnimIndex(g, e->rootBone, first, last, flags, speed, now, at, blend);
		else
		{
			gi.G2API_SetBoneAnimIndex(g, e->lowerLumbarBone, first, last, flags, speed, now, at, blend);
			if (e->motionBone != -1) gi.G2API_SetBoneAnimIndex(g, e->motionBone, first, last, flags, speed, now, at, blend);
		}
		if (!part && e->hipsBone != -1 && anew) gi.G2API_StopBoneAnimIndex(g, e->hipsBone);
		s.shown[part] = s.clip;
	}

	const std::vector<Gait>& GaitsOf(const Loco& s) { return s.other && !s.other->same ? s.other->gaits : gaits; }

	// gives a half of the body back to the game: its own animation goes on
	// the frame of a run of the game in which the feet are where they are now
	int InStep(const Loco& s, const animation_t& a)
	{
		if (!s.feet || a.frameLerp <= 0) return -1;
		const Gait* g = nullptr;
		for (const Gait& k : GaitsOf(s)) if (k.first == a.firstFrame && k.n >= a.numFrames) { g = &k; break; }
		if (!g) return -1;
		const float dt = 2 * a.frameLerp * .001f; float m = 1e9f; int at = -1; const int n = a.numFrames;
		for (int i = 0; i < n; i++)
		{
			const short *f = &gaitfeet[g->at + i * 6], *x = &gaitfeet[g->at + (i + 1) % n * 6], *y = &gaitfeet[g->at + (i + n - 1) % n * 6]; float d = 0;
			for (int q = 0; q < 6; q++)
			{
				const float u = s.foot[q / 3][q % 3] - f[q] / 64.0f, w = (s.foot_v[q / 3][q % 3] - (x[q] - y[q]) / 64.0f / dt) * .05f;
				d += u * u + w * w;
			}
			if (d < m) { m = d; at = i; }
		}
		return at;
	}
	void GiveBack(gentity_t* e, Loco& s, const int part, const int blend, const bool instep = false)
	{
		if (!s.own[part]) return;
		s.own[part] = false; s.shown[part] = -1; s.blend[part] = 0;
		const playerState_t& ps = e->client->ps;
		const int set = e->client->clientInfo.animFileIndex, anim = part ? ps.torsoAnim : ps.legsAnim;
		if (!ValidAnimFileIndex(set) || anim < 0 || anim >= MAX_ANIMATIONS) return;
		const animation_t& a = level.knownAnimFileSets[set].animations[anim];
		if (a.numFrames <= 0 || !a.frameLerp) return;
		CGhoul2Info* g = &e->ghoul2[e->playerModel];
		const int now = Now(), timer = part ? ps.torsoAnimTimer : ps.legsAnimTimer;
		float speed = 50.0f / a.frameLerp;
		int from = a.firstFrame, to = a.firstFrame + a.numFrames;
		float at = -1;
		if (speed < 0) { const int t = from; from = to; to = t; }
		else if (a.loopFrames == -1)
		{// one that plays once is where its timer says
			const float left = timer > 0 ? timer / static_cast<float>(abs(a.frameLerp)) : 0.0f;
			at = to - 1 - left;
			if (at < from) at = static_cast<float>(from);
			if (at > to - 1.001f) at = a.numFrames > 1 ? to - 1.001f : static_cast<float>(from);
			// Ghoul2 stops fading in the moment an animation that plays once reaches its last frame: it must not get there before the fade is over
			const float need = blend / 50.0f * speed + 1.5f; if (speed > 0 && blend > 0 && to - 1 - at < need) { at = to - 1 - need; if (at < from) { at = static_cast<float>(from); speed *= ((to - 1 - from - .5f) / need > .02f ? (to - 1 - from - .5f) / need : .02f); } }
		}
		else if (instep && (!part || ps.torsoAnim == ps.legsAnim || Kind(anim) & A_GAIT)) {
			const int k = InStep(s, a);
			if (k >= 0) at = static_cast<float>(from + k); if (k >= 0 && !part && c_debug->integer) gi.Printf("weight %d %d: into %s at %d\n", now, e->s.number, animTable[anim].name, k);
		}
		const int flags = (a.loopFrames != -1 ? BONE_ANIM_OVERRIDE_LOOP : BONE_ANIM_OVERRIDE_FREEZE) | (blend > 0 ? BONE_ANIM_BLEND : 0);
		gi.G2API_SetAnimIndex(g, G_AnimGLAOffset(set, a.glaIndex) + CS_GlaOffset(e));
		gi.G2API_SetBoneAnimIndex(g, part ? e->lowerLumbarBone : e->rootBone, from, to, flags, speed, now, at, blend);
		if (part && e->motionBone != -1) gi.G2API_SetBoneAnimIndex(g, e->motionBone, from, to, flags, speed, now, at, blend);
		s.back_until[part] = now + blend; s.back_anim[part] = anim;
		PM_KeepBlend(e->s.number, part, now + blend);                     // (a new speed of the run would set it again and cut the blend off)
	}
	// where the feet are, seen from the body: forward, left, up, in the clips' units
	void LookAtFeet(gentity_t* e, Loco& s)
	{
		static const char* const bone[2] = { "ltalus", "rtalus" };
		const int now = Now(); const float sc = Scale(e);
		float p[2][3];
		for (int k = 0; k < 2; k++)
		{
			const int bolt = gi.G2API_AddBolt(&e->ghoul2[e->playerModel], bone[k]);
			if (bolt < 0) { s.feet = false; return; }
			mdxaBone_t m; vec3_t o;
			gi.G2API_GetBoltMatrix(e->ghoul2, e->playerModel, bolt, &m, vec3_origin, vec3_origin, now, nullptr, e->s.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(m, ORIGIN, o);
			p[k][0] = o[0] / sc; p[k][1] = o[1] / sc; p[k][2] = o[2] / sc + 24.0f;
		}
		const int dt = now - s.foot_time;
		for (int k = 0; k < 2; k++) for (int q = 0; q < 3; q++)
		{
			s.foot_v[k][q] = s.feet && dt > 0 && dt < 200 ? (p[k][q] - s.foot[k][q]) * 1000.0f / dt : dt == 0 ? s.foot_v[k][q] : 0.0f;
			s.foot[k][q] = p[k][q];
		}
		s.feet = true; s.foot_time = now;
	}

	// a move that ends in a stand, and its last frame that is shown
	bool Stands(const Loco& s) { return s.set && s.clip >= 0 && (s.state == S_STOP || s.state == S_LAND && s.clip != LEAP); }
	int EndFrame(const Loco& s)
	{
		const Clip& c = s.set->c[s.clip]; int f = s.state == S_LAND ? s.clip == JUMP ? c.m[1] + 17 : c.m[2] : c.m[1] + 19;
		if (f > c.n - 3) f = c.n - 3; return f < 0 ? 0 : f;
	}
	int EndOf(const Loco& s) { return s.set->c[s.clip].first + s.shift + EndFrame(s); }

	void End(gentity_t* e, Loco& s, const int blend, const char* why, const bool instep = false)
	{
		if (s.state == NONE) return;
		if (c_debug->integer) gi.Printf("weight %d %d: over (%s) legs %s torso %s\n", Now(), e->s.number, why, animTable[e->client->ps.legsAnim].name, animTable[e->client->ps.torsoAnim].name);
		if (instep) LookAtFeet(e, s);
		if (Stands(s) && s.own[0]) { s.over_at = Now(); s.over_t = blend; s.over_end = EndOf(s); }
		else if (s.own[0] && (s.state == S_GO || s.state == S_START) && Kind(e->client->ps.legsAnim) & A_STAND) { s.over_at = Now(); s.over_t = blend; s.over_end = -1; }   // stops in his first steps: only his feet are looked after
		s.state = NONE;
		GiveBack(e, s, 0, blend, instep); GiveBack(e, s, 1, blend, instep);
		s.down = 3;
	}

	// how badly frame i of a clip follows on the feet as they are.  turned: he looks this much further left now than the clip's end
	float Misfit(const Loco& s, const Clip& c, const int i, const float turned, const float rate)
	{
		if (!s.feet) return 0;
		const float cs = cosf(DEG2RAD(turned)), sn = sinf(DEG2RAD(turned));
		const int j = c.loop ? (i + 1) % c.n : i + 1 < c.n ? i + 1 : i, h = c.loop ? (i + c.n - 1) % c.n : i ? i - 1 : 0;
		const float dt = 2.0f / FPS / rate; float m = 0;
		for (int k = 0; k < 2; k++)
		{
			float a[3] = { s.foot[k][0] * cs - s.foot[k][1] * sn, s.foot[k][0] * sn + s.foot[k][1] * cs, s.foot[k][2] };
			float v[3] = { s.foot_v[k][0] * cs - s.foot_v[k][1] * sn, s.foot_v[k][0] * sn + s.foot_v[k][1] * cs, s.foot_v[k][2] };
			for (int q = 0; q < 3; q++)
			{
				const float d = a[q] - c.f[i].foot[k][q], w = (v[q] - (c.f[j].foot[k][q] - c.f[h].foot[k][q]) / dt) * .05f;
				m += d * d + w * w;
			}
		}
		return sqrtf(m / 2);
	}
	float Best(const Loco& s, const Clip& c, const int a, const int b, const float turned = 0, const float rate = 1)
	{
		float m = 1e9f; int at = a;
		for (int i = a; i <= b && i < c.n; i++) { const float d = Misfit(s, c, i, turned, rate); if (d < m) { m = d; at = i; } }
		return static_cast<float>(at);
	}

	void Go(gentity_t* e, Loco& s, const State state, const int clip, const float f, const float rate, const int blend)
	{
		s.state = state; s.clip = clip; s.f = f; s.in_f = f; s.rate = rate;
		s.shown[0] = s.shown[1] = -1;                                    // the same clip from another place is a new one
		s.own[0] = true;
		if (c_debug->integer) gi.Printf("weight %d %d: %s %s %.0f rate %.2f\n", Now(), e->s.number, s.set->name, clip_names[clip], f, rate);
		Show(e, s, 0, blend);
		if (Top(s, Kind(e->client->ps.torsoAnim))) { s.own[1] = true; Show(e, s, 1, blend); } else s.own[1] = false;
	}

	void Ahead(Loco& s, const float dt)
	{
		const Clip& c = s.set->c[s.clip];
		s.f += s.rate * FPS * dt;
		if (c.loop) { while (s.f >= c.n) s.f -= c.n; }
		else if (s.f > c.n - 1.002f) s.f = c.n - 1.002f;
	}

	bool FloorAhead(const gentity_t* e, const float* dir, const float way)
	{
		for (int i = 1; i <= 3; i++)
		{
			vec3_t a, b; VectorMA(e->client->ps.origin, way * i / 3.0f, dir, a);
			trace_t t; gi.trace(&t, e->client->ps.origin, e->mins, e->maxs, a, e->s.number, MASK_PLAYERSOLID, G2_NOCOLLIDE, 0);
			if (t.fraction < 1.0f) return true;                          // a wall holds him
			VectorCopy(a, b); b[2] += e->mins[2] - 44.0f;
			gi.trace(&t, a, nullptr, nullptr, b, e->s.number, MASK_PLAYERSOLID, G2_NOCOLLIDE, 0);
			if (t.fraction >= 1.0f && !t.startsolid) return false;
		}
		return true;
	}

	const Gait* GaitOf(const gentity_t* e, const int anim)
	{
		const int set = e->client->clientInfo.animFileIndex;
		if (!ValidAnimFileIndex(set) || anim < 0 || anim >= MAX_ANIMATIONS) return nullptr;
		const animation_t& a = level.knownAnimFileSets[set].animations[anim];
		for (const Gait& k : GaitsOf(st_[e->s.number])) if (k.first == a.firstFrame && k.n >= a.numFrames) return &k;
		return nullptr;
	}
	float Natural(const gentity_t* e, const int anim)                    // how fast this walk goes over the ground at its own pace
	{
		const Gait* g = GaitOf(e, anim); if (!g) return 0;
		const int l = abs(level.knownAnimFileSets[e->client->clientInfo.animFileIndex].animations[anim].frameLerp);
		return l > 0 ? g->pace * 1000.0f / l : 0;
	}

	// the nearest man in front of him
	/* The end of a walk (2 January 2027: "walk stop should transition into whatever walk animation is being used", "hands down should be hands down
		before resuming into the stance").  No clip: the walk he is in goes on, slower and slower, to the next moment his feet pass each other,
		and from there he stands.  So every character ends his walk in his own walk, with his arms where they were. */
	bool WalkEnds(gentity_t* e, Loco& s)
	{
		const playerState_t& ps = e->client->ps; const Gait* g = GaitOf(e, ps.legsAnim); if (!g || g->n < 8) return false;
		float cur = 0, sp = 0; int a = 0, b = 0, fl = 0;
		if (!gi.G2API_GetBoneAnimIndex(&e->ghoul2[e->playerModel], e->rootBone, Now(), &cur, &a, &b, &fl, &sp, nullptr) || b - a < 8 || sp <= 0) return false;
		const animation_t& an = level.knownAnimFileSets[e->client->clientInfo.animFileIndex].animations[ps.legsAnim];
		if (a != an.firstFrame + CS_GlaOffset(e) && a != an.firstFrame) return false;
		const int n = an.numFrames; const float at = cur - a; if (n > g->n) return false;
		auto apart = [&](const int i) { const short* f = &gaitfeet[g->at + (i % n + n) % n * 6]; return static_cast<float>(f[0] - f[3]); };   // left before right
		const float fps = sp * 20.0f; int best = -1; const int from = static_cast<int>(at) + static_cast<int>(ceilf(.13f * fps));
		for (int i = from; i < from + n; i++) if (apart(i) * apart(i + 1) <= 0) { best = i + 1; break; }
		if (best < 0) return false;
		s.walk = ps.legsAnim; s.walk_at = at; s.walk_all = s.walk_to = best - at; s.walk_own = Natural(e, ps.legsAnim); s.rate = 1; s.clip = -1; s.state = S_WEND;
		s.own[0] = true; s.own[1] = ps.torsoAnim == ps.legsAnim; s.shown[0] = s.shown[1] = -1; s.blend[0] = s.blend[1] = 0; return true;
	}
	void LetWalk(Loco& s) { s.state = NONE; s.own[0] = s.own[1] = false; s.shown[0] = s.shown[1] = -1; }
	void WalkOn(gentity_t* e, Loco& s, const float step)
	{
		const int set = e->client->clientInfo.animFileIndex; const animation_t& a = level.knownAnimFileSets[set].animations[s.walk];
		const float speed = 50.0f / abs(a.frameLerp), u = 1 - s.walk_to / s.walk_all; s.rate = 1 - .42f * u;
		const float f = step * speed * 20.0f * s.rate; s.walk_at += f; s.walk_to -= f; if (s.walk_at >= a.numFrames) s.walk_at -= a.numFrames;
		CGhoul2Info* g = &e->ghoul2[e->playerModel]; const int first = a.firstFrame, last = first + a.numFrames, now = Now(); const float at = first + s.walk_at;
		gi.G2API_SetAnimIndex(g, G_AnimGLAOffset(set, a.glaIndex) + CS_GlaOffset(e));
		gi.G2API_SetBoneAnimIndex(g, e->rootBone, first, last, BONE_ANIM_OVERRIDE_LOOP, speed * s.rate, now, at, 0);
		if (s.own[1]) { gi.G2API_SetBoneAnimIndex(g, e->lowerLumbarBone, first, last, BONE_ANIM_OVERRIDE_LOOP, speed * s.rate, now, at, 0); if (e->motionBone != -1) gi.G2API_SetBoneAnimIndex(g, e->motionBone, first, last, BONE_ANIM_OVERRIDE_LOOP, speed * s.rate, now, at, 0); }
	}

	const gentity_t* Opponent(const gentity_t* e)
	{
		auto fits = [&](const gentity_t* o) { return o && o != e && o->inuse && o->client && o->health > 0 && fabsf(o->currentOrigin[2] - e->currentOrigin[2]) < 50; };
		if (e->NPC && fits(e->enemy)) return e->enemy;
		const gentity_t* best = nullptr; float m = 230; const float y = DEG2RAD(e->client->ps.viewangles[YAW]);
		for (int i = 0; i < globals.num_entities; i++)
		{
			const gentity_t* o = &g_entities[i]; if (!fits(o) || o->client->NPC_class == CLASS_VEHICLE) continue;
			const float dx = o->currentOrigin[0] - e->currentOrigin[0], dy = o->currentOrigin[1] - e->currentOrigin[1], d = sqrtf(dx * dx + dy * dy);
			if (d < m && d > 1 && (dx * cosf(y) + dy * sinf(y)) / d > .6f) { m = d; best = o; }
		}
		return best;
	}
	// kind 1: into a strike.  -1 a parry, -2 his guard was beaten aside, -3 his own strike bounced
	void Lunge(gentity_t* e, Loco& s, const int kind)
	{
		const playerState_t& ps = e->client->ps; const float sc = Scale(e), step = c_step->value;
		if (step <= 0 || !s.found) return;
		const gentity_t* o = Opponent(e); float yaw = DEG2RAD(ps.viewangles[YAW]), dist = 1000;
		if (o)
		{
			const float dx = o->currentOrigin[0] - e->currentOrigin[0], dy = o->currentOrigin[1] - e->currentOrigin[1];
			dist = sqrtf(dx * dx + dy * dy); yaw = atan2f(dy, dx);
		}
		float len, t;
		if (kind > 0)
		{
			len = 18; t = .32f;
			switch (ps.saberAnimLevel)
			{
			case SS_FAST: len = 13; t = .26f; break;
			case SS_TAVION: len = 15; t = .28f; break;
			case SS_STRONG: case SS_DESANN: len = 25; t = .42f; break;
			default: break;
			}
			len *= step * sc; if (o) { const float room = dist - 46 * sc; if (len > room) len = room < 0 ? (room < -10 ? -10 : room) : room; }
			if (fabsf(len) < 3) return;
			// not always straight on: a little to the side the strike comes from
			const int q = saberMoveData[ps.saberMove].startQuad; yaw += DEG2RAD(q == Q_R || q == Q_TR || q == Q_BR ? -14.0f : q == Q_L || q == Q_TL || q == Q_BL ? 14.0f : 0.0f);
		}
		else { len = (kind == -2 ? -22.0f : kind == -3 ? -7.0f : -11.0f) * step * sc / s.found->heavy; t = kind == -2 ? .36f : .24f; }
		s.lunge_x = cosf(yaw) * (len < 0 ? -1 : 1); s.lunge_y = sinf(yaw) * (len < 0 ? -1 : 1); s.lunge_len = fabsf(len); s.lunge_t = t;
		const float dir[3] = { s.lunge_x, s.lunge_y, 0 };
		if (!FloorAhead(e, dir, s.lunge_len + 14)) return;
		s.lunge_at = Now();
		if (c_debug->integer) gi.Printf("weight %d %d: %s %.0f units, other man %.0f\n", Now(), e->s.number, kind > 0 ? "steps into the strike" : "gives way", len, dist);
	}

	bool Full() { return c_stop->integer == 2 || c_stop->integer == 0 && c_film && c_film->integer > 0; }

	float twist_[MAX_GENTITIES]; int twist_at_[MAX_GENTITIES], body_at_[MAX_GENTITIES];   // how the trunk was turned against the legs when a turn began: it lets go in a moment
	float yawspeed_[MAX_GENTITIES]; float lastview_[MAX_GENTITIES]; int lastviewtime_[MAX_GENTITIES];

	// a deep fall with speed and the key for more of it: he takes it over the shoulder
	bool RollsOff(const gentity_t* e, const Loco& s, const float v)
	{
		return s.found && s.found->rolls && s.rolls && s.air_z < -610.0f && v > 95.0f * Scale(e) && pm && pm->gent == e && pm->cmd.forwardmove > 0 && !pm->cmd.rightmove && !Off("roll")
			&& (s.air_x * cosf(DEG2RAD(e->client->ps.viewangles[YAW])) + s.air_y * sinf(DEG2RAD(e->client->ps.viewangles[YAW]))) > .8f * v;
	}

	bool ours_ = false;                                                  // this step of Pmove
}

const char* MD_Loco_Nature(gentity_t* e)
{
	if (!e || !e->client || !e->ghoul2.size() || e->playerModel < 0 || e->playerModel >= e->ghoul2.size()) return nullptr;
	return Nature(e);
}

bool MD_Loco_Arrives(gentity_t* e, MD_Arrival* a)
{
	Loco* p = Of(e); if (!p || p->who != e || !e->client) return false;
	Loco& s = *p; const playerState_t& ps = e->client->ps; const int set = e->client->clientInfo.animFileIndex, now = Now();
	if (!ValidAnimFileIndex(set)) return false;
	const bool on = s.state != NONE && s.own[0] && Stands(s);
	if (!on && (s.state != NONE || !s.over_at || now - s.over_at > 900 || now < s.over_at)) return false;
	// the stance: what the game has him stand in. While he still comes down from a jump, the one he had before
	const int legs = ps.legsAnim; if (Kind(legs) & A_STAND) s.stand = legs; else if (!on || s.state == S_STOP) return false;
	if (s.stand < 0 || !(Kind(s.stand) & A_STAND)) return false;
	const animation_t& an = level.knownAnimFileSets[set].animations[s.stand]; if (an.numFrames <= 0 || an.glaIndex) return false;
	a->on = on; a->stand = an.firstFrame; a->glas = CS_GlaOffset(e); a->end = on ? EndOf(s) : s.over_end; a->hips = a->foot[0] = a->foot[1] = 1; a->left = 0;
	if (!on && a->end < 0) return true;
	if (!on) { a->left = s.over_t > 0 ? 1 - (now - s.over_at) / static_cast<float>(s.over_t) : 0; if (a->left < 0) a->left = 0; return true; }
	const Clip& c = s.set->c[s.clip]; const int last = EndFrame(s);
	const float h0 = s.state == S_LAND ? static_cast<float>(c.m[1]) : s.in_f, h1 = s.state == S_LAND ? static_cast<float>(last) : static_cast<float>(c.m[1] + 4);
	float u = h1 > h0 + 1 ? (s.f - h0) / (h1 - h0) : 1; u = u < 0 ? 0 : u > 1 ? 1 : u; a->hips = u * u * (3 - 2 * u);
	a->still = s.f >= h1; for (int i = static_cast<int>(s.f); i <= last && a->still; i++) if (i >= 0 && c.f[i].down != 3) a->still = false;
	for (int k = 0; k < 2; k++)
	{// a foot goes there while it is in the air: who stands on it stays where he stands
		float all = 0, made = 0;
		for (int i = static_cast<int>(s.in_f); i <= last; i++) if (i >= 0 && !(c.f[i].down >> k & 1)) { all += 1; made += s.f >= i + 1 ? 1 : s.f > i ? s.f - i : 0; }
		u = all >= 4 ? made / all : 0; a->foot[k] = u * u * (3 - 2 * u);
	}
	return true;
}
int MD_Loco_Down(const int n) { return MD_Loco_OwnsLegs(n) && st_[n].state != S_AIR ? st_[n].down : 0; }
bool MD_Loco_Fades(const int n) { return n >= 0 && n < MAX_GENTITIES && st_[n].state == NONE && st_[n].back_until[0] > Now() && st_[n].back_until[0] - Now() < 500; }
int MD_Loco_Clip(const int n) { return MD_Loco_OwnsLegs(n) ? st_[n].clip + 1 : 0; }
float MD_Loco_Lag(const int n)
{/* A clip plays at most about twice as fast. Who goes faster than that has to take longer steps, or his feet drag over the floor (1 January 2027;
	what Unreal calls stride warping).  md_feet.cpp sets the foot that is in the air down further ahead. */
	if (!MD_Loco_OwnsLegs(n) || st_[n].clip < 0 || !st_[n].set || !g_entities[n].client) return 0;
	const Loco& s = st_[n]; if (s.state != S_GO && s.state != S_START && s.state != S_STOP && s.state != S_REV) return 0;
	const playerState_t& ps = g_entities[n].client->ps; const float sc = Scale(&g_entities[n]), v = sqrtf(ps.velocity[0] * ps.velocity[0] + ps.velocity[1] * ps.velocity[1]);
	const float d = v - SpeedAt(s.set->c[s.clip], s.f) * sc * s.rate; return v < 50 * sc || d < 0 ? 0 : d;
}
bool MD_Loco_DennisOn() { Cvars(); return Dennis(); }
bool MD_Loco_Dennis(const int n, const int anim)
{// one of Dennis's walks or jumps has him: nobody changes anything on it (md_feet.cpp)
	if (!Dennis()) return false;
	if (n >= 0 && n < MAX_GENTITIES && st_[n].state == S_WEND) return true;
	if (n >= 0 && n < MAX_GENTITIES && st_[n].state != NONE && st_[n].own[0] || anim < 0 || anim >= MAX_ANIMATIONS || !animTable[anim].name) return false;
	return n >= 0 && n < MAX_GENTITIES && Walks(&g_entities[n], anim) || Kind(anim) & (A_AIR | A_LAND | A_HIGH);
}
bool MD_Loco_OwnsLegs(const int n) { return n >= 0 && n < MAX_GENTITIES && st_[n].state != NONE && st_[n].own[0]; }

// ---------------------------------------------------------------------------
// Movement
// ---------------------------------------------------------------------------
bool MD_Loco_Ground()
{
	ours_ = false;
	gentity_t* e = pm ? pm->gent : nullptr;
	Cvars(); Load(); own_gait_ = MD_Feet_Grievous(e);
	if (!Able(e) || !pml.walking || pm->waterlevel > 0) return false;
	const playerState_t& ps = *pm->ps;
	const bool rolls = Of(e) && Of(e)->state == S_ROLL && Of(e)->own[0] && c_moves->integer;       // a roll goes as far as its clip
	if (ps.pm_flags & ((rolls ? 0 : PMF_DUCKED) | PMF_TIME_KNOCKBACK | PMF_TIME_NOFRICTION | PMF_TIME_WATERJUMP) || pml.groundTrace.surfaceFlags & SURF_SLICK || ps.gravity <= 0) return false;
	if (ps.groundEntityNum == ENTITYNUM_NONE || ps.groundEntityNum < MAX_CLIENTS || g_entities[ps.groundEntityNum].client) return false;
	if (PM_InRoll(pm->ps) && !rolls || PM_InKnockDown(pm->ps) || ps.velocity[2] > 60.0f) return false;
	const bool fight = MD_Feet_Fights(ps.legsAnim) && !pm->cmd.forwardmove && !pm->cmd.rightmove;       // stands and strikes
	if (!fight && !(Kind(ps.legsAnim) & (A_RUN | A_WALK | A_STAND | A_LAND | A_AIR | A_GAIT | A_HIGH | A_ROLL)) && !rolls) return false;      // leaps, katas, kicks move as they did
	Loco& s = *Of(e);
	if (!FindSet(e, s)) return false;
	// the game stops him dead at every landing (PM_CrashLand); his weight goes on: most of the speed stays, less after a deep fall
	if (s.air_at && Now() - s.air_at < 120 && e->s.number < MAX_CLIENTS && c_moves->integer && !Off("land"))
	{
		const float was = sqrtf(s.air_x * s.air_x + s.air_y * s.air_y), have = sqrtf(ps.velocity[0] * ps.velocity[0] + ps.velocity[1] * ps.velocity[1]);
		const float keep = (RollsOff(e, s, was) ? .88f : s.air_z < -420 ? .45f : s.air_z < -300 ? .65f : .82f) * was;
		if (was > 60 && have < keep)
		{
			pm->ps->velocity[0] = s.air_x / was * keep; pm->ps->velocity[1] = s.air_y / was * keep;
			if (c_debug->integer) gi.Printf("weight %d %d: lands at %.0f, %.0f stays\n", Now(), e->s.number, was, keep);
			if (keep > 90 * Scale(e))
			{// the other key now: he pushes off to the other side
				s.past = Now(); s.past_v = keep < 115 * Scale(e) ? 115 * Scale(e) : keep; s.past_yaw = RAD2DEG(atan2f(s.air_y, s.air_x)); LookAtFeet(e, s); s.foot_yaw = e->client->renderInfo.legsYaw;
			}
			if (s.state == S_LAND && !pm->cmd.forwardmove && !pm->cmd.rightmove) s.quiet = Now() + 70;   // no key: out of the landing into the stop
		}
		s.air_at = 0;
	}
	return ours_ = true;
}

void MD_Loco_Move(const float* wishdir, float wish)
{
	gentity_t* e = pm->gent; Loco& s = *Of(e); playerState_t& ps = *pm->ps; own_gait_ = MD_Feet_Grievous(e);
	const Set* set = FindSet(e, s);
	if (!set) return;
	s.wish = wish; s.wish_at = level.time;
	const float dt = pml.frametime, sc = Scale(e), amount = MD_WeightAmount();
	const float heavy = set->heavy * (.5f + .5f * amount);
	float vx = ps.velocity[0], vy = ps.velocity[1]; const float v = sqrtf(vx * vx + vy * vy);
	const bool moves = c_moves->integer != 0;
	if (moves && !strncmp(set->name, "vader", 5))
	{// he never runs: a fast walk is all he does
		const float most = SpeedAt(set->c[FAST], 0) * sc * set->cap;
		if (wish > most) wish = most;
	}
	if (moves && !Dennis() && !Off("walk") && !strstr(animTable[ps.legsAnim].name, "RUN") && !strstr(animTable[ps.legsAnim].name, "SPRINT") && !strstr(animTable[ps.legsAnim].name, "LAND") && Kind(ps.legsAnim) & A_GAIT)
	{// no walk is faster than its steps
		const float own = Natural(e, ps.legsAnim) * sc;
		if (own > 15 && wish > own * 1.5f) wish = own * 1.5f;
	}
	if (moves && s.brake_at && Now() >= s.brake_at && Now() - s.brake_at < s.brake_t) wish *= .4f;
	float wx = wishdir[0], wy = wishdir[1]; { const float l = sqrtf(wx * wx + wy * wy); if (l > .01f) { wx /= l; wy /= l; } else wish = 0; }
	const float face = ps.viewangles[YAW], fx = cosf(DEG2RAD(face)), fy = sinf(DEG2RAD(face));

	if (c_debug->integer > 2) gi.Printf("   move %d: wish %.0f v %.0f state %d legs %s torso %s\n", Now(), wish, v, s.state, animTable[ps.legsAnim].name, animTable[ps.torsoAnim].name);
	// ---- a step into a strike, or back
	if (s.lunge_at && moves)
	{
		const float t = (Now() - s.lunge_at) * .001f;
		if (wish > 1.0f || t < 0 || t >= s.lunge_t) s.lunge_at = 0;
		else
		{
			const float u = t / s.lunge_t, k = s.lunge_len / s.lunge_t * 6 * u * (1 - u), soft = 1.0f - expf(-dt / .03f);
			float nx = s.lunge_x * k, ny = s.lunge_y * k; const float dir[3] = { s.lunge_x, s.lunge_y, 0 };
			if (!FloorAhead(e, dir, 12.0f)) { nx = ny = 0; s.lunge_at = 0; }
			ps.velocity[0] = vx + (nx - vx) * soft; ps.velocity[1] = vy + (ny - vy) * soft;
			return;
		}
	}
	// ---- the clip moves him
	if (moves && s.state == S_REV && (wish < 1.0f || fabsf(-wx * fy + wy * fx) < .6f || (-wx * fy + wy * fx > 0) != (s.clip == SREV_L))) { s.state = S_RUN; s.clip = -1; }
	if (moves && s.state == S_STOP && wish > 1.0f) { s.state = S_RUN; s.clip = -1; s.quiet = Now() + 120; }                     // a key: he runs on at once
	if (moves && s.state == S_PIVOT && (wish < 1.0f || wx * cosf(DEG2RAD(s.yaw)) + wy * sinf(DEG2RAD(s.yaw)) < .5f)) { s.state = S_RUN; s.clip = -1; }
	if (moves && s.state == S_WEND)
	{
		if (wish > 1.0f) LetWalk(s);                                       // the key again: the same walk goes on where it is
		else
		{// he goes as far as these last steps carry him, and comes to rest with them
			const float u = s.walk_all > 1 ? 1 - s.walk_to / s.walk_all : 1, h = atan2f(vy, vx), soft = 1.0f - expf(-dt / .09f);
			const float k = s.walk_own * s.rate * sc * (u < .55f ? 1.0f : 1 - (u - .55f) / .45f * .75f), go = v < 1 ? 0 : k;
			ps.velocity[0] = vx + (cosf(h) * go - vx) * soft; ps.velocity[1] = vy + (sinf(h) * go - vy) * soft;
			return;
		}
	}
	if (moves && s.state == S_ROLL && s.own[0])
	{// the dive keeps his speed, and when the feet are under him again the clip says how fast they go
		const Clip& c = set->c[C_ROLL]; const float h = DEG2RAD(s.tumble ? s.yaw : face), f = SpeedAt(c, s.f) * s.rate * sc;
		float u = (s.f - c.m[0]) / static_cast<float>(c.m[1] - c.m[0] + 3); u = u < 0 ? 0 : u > 1 ? 1 : u;
		const float out = e->client->usercmd.forwardmove > 0 && f < 150.0f * sc ? 150.0f * sc : f;
		const float fast = s.v0 * .92f > out ? s.v0 * .92f : out, k = fast + (out - fast) * u * u, soft = 1.0f - expf(-dt / .05f);
		ps.velocity[0] = vx + (cosf(h) * k - vx) * soft; ps.velocity[1] = vy + (sinf(h) * k - vy) * soft;
		return;
	}
	if (moves && s.state == S_LAND && (s.clip == HLAND || s.clip == HDEEP))
	{
		const Clip& c = set->c[s.clip];
		if (wish < 1.0f)
		{// what the landing leaves him goes into the step of the clip
			const float h = DEG2RAD(s.yaw), f = SpeedAt(c, s.f) * s.rate * sc, soft = 1.0f - expf(-dt / .09f);
			ps.velocity[0] = vx + (cosf(h) * f - vx) * soft; ps.velocity[1] = vy + (sinf(h) * f - vy) * soft;
			return;
		}
		if (s.clip == HDEEP && s.f < c.m[1] + 4) wish *= .3f;                 // he has to come up first
	}
	// which way he goes, seen from where he looks: 0 forward, 1 his left, 2 his right, 3 backward
	const int lk = Kind(ps.legsAnim); int way = -1;
	if (v > 30.0f * sc)
	{
		const float fwd = (vx * fx + vy * fy) / v, lat = (-vx * fy + vy * fx) / v;
		if ((lk & (A_RUN | A_WALK | A_LAND) || Now() - s.rolled < 120 && Now() >= s.rolled) && fwd > .6f) way = 0;
		else if (lk & A_SIDE && fabsf(lat) > .7f) way = lat > 0 ? 1 : 2;
		else if (lk & A_BACK && fwd < -.6f) way = 3;
	}
	if (moves && wish < 1.0f && way >= 0 && v > (Dennis() && Walks(e, ps.legsAnim) ? 28.0f : way ? 45.0f : 80.0f) * sc && Now() >= s.quiet && s.state != S_STOP && s.state != S_WEND && s.state != S_TURN && s.state != S_CROUCH && s.state != S_AIR
		&& Calm(s, Kind(ps.torsoAnim)) && !Off("stop") && !(way == 3 && Off("back")) && !((way == 1 || way == 2) && Off("side")))
	{
		bool may = true;
		if (e->NPC)
		{// an NPC who is sent somewhere stops on the spot, one who fights as well
			if (Q3_TaskIDPending(e, TID_MOVE_NAV)) may = false;
			if (e->enemy && e->enemy->client && DistanceSquared(e->enemy->currentOrigin, e->currentOrigin) < 220.0f * 220.0f) may = false;
		}
		const float dir[3] = { vx / v, vy / v, 0 }; const float yaw = AngleNormalize180(RAD2DEG(atan2f(vy, vx)) - (way == 1 ? 90.0f : way == 2 ? -90.0f : way == 3 ? 180.0f : 0.0f));
		if (Dennis() && Walks(e, ps.legsAnim))
		{
			if (!may || !WalkEnds(e, s)) s.quiet = Now() + 150;
			else if (c_debug->integer) gi.Printf("weight %d %d: %s comes to its end, %.0f frames\n", Now(), e->s.number, animTable[s.walk].name, s.walk_to);
			may = false; if (s.state == S_WEND) { s.yaw = yaw; s.v0 = v; }
		}
		const bool walk = (Kind(ps.legsAnim) & A_WALK) != 0 && !(Kind(ps.legsAnim) & A_RUN) && v < 145.0f * sc;
		const int from = way == 1 ? SSTOP_LA : way == 2 ? SSTOP_RA : way == 3 ? BSTOP_A : walk ? WSTOP_A : Full() ? STOP_A : HARD_A;
		float best = 1e9f, rate = 1; int clip = from, at = 0;
		if (may) for (int k = from; k < from + 2; k++)
		{
			const Clip& c = set->c[k];
			for (int i = 0; i < c.m[1] - 2; i++)
			{
				const float vc = SpeedAt(c, static_cast<float>(i)) * sc;
				if (vc < 20.0f * sc) continue;
				const float r = v / vc, rr = r < .85f ? .85f : r > 1.7f ? 1.7f : r;
				const float late = (i < c.m[0] ? c.m[0] - i : 0) / FPS / rr;
				const float m = Misfit(s, c, i, AngleSubtract(s.foot_yaw, yaw), rr) + fabsf(v - vc * rr) * .12f + late * (Full() ? 14.0f : 65.0f);
				if (m < best) { best = m; clip = k; at = i; rate = rr; }
			}
		}
		if (may && best < 1e8f)
		{
			const Clip& c = set->c[clip];
			const float len = (WayAt(c, c.m[1]) - WayAt(c, at)) * sc;
			if (FloorAhead(e, dir, len + 24.0f))
			{
				s.yaw = yaw; s.v0 = v; s.aim = way ? (Full() ? 1.1f : 1.3f) : Full() ? 1.0f : 1.45f;
				if (c_debug->integer) gi.Printf("weight %d %d: stop from %.0f, misfit %.1f, way %.0f\n", Now(), e->s.number, v, best, len);
				Go(e, s, S_STOP, clip, static_cast<float>(at), rate, 130);
				s.f = static_cast<float>(at);
			}
			else { s.quiet = Now() + 300; if (c_debug->integer) gi.Printf("weight %d %d: no floor for a stop of %.0f\n", Now(), e->s.number, len); }
		}
		else if (s.state != S_WEND) s.quiet = Now() + 150;
	}
	if (wish > 50.0f && v > 100.0f * sc && (vx * wx + vy * wy) / v > .9f) { s.past = Now(); s.past_v = v; s.past_yaw = RAD2DEG(atan2f(vy, vx)); }
	if (moves && wish > 100.0f && v > 60.0f * sc && Now() - s.past < 320 && s.past <= Now() && s.past_v > 110.0f * sc && s.state != S_PIVOT && s.state != S_AIR && s.feet
		&& Kind(ps.legsAnim) & A_GAIT && fabsf(AngleSubtract(RAD2DEG(atan2f(wy, wx)), s.past_yaw)) > 130.0f && wx * fx + wy * fy > .75f && Now() >= s.quiet && !Off("pivot"))
	{// he wants to go back where he came from
		const float yaw = RAD2DEG(atan2f(wy, wx)); float best = 1e9f, rate = 1; int clip = PIV_A, at = 0;
		for (int k = PIV_A; k <= PIV_B; k++)
		{
			const Clip& c = set->c[k];
			for (int i = 1; i < 16; i++)
			{
				const float vc = -SpeedAt(c, static_cast<float>(i)) * sc;
				if (vc < 40.0f * sc) continue;
				const float r = v / vc, rr = r < .9f ? .9f : r > 1.7f ? 1.7f : r;
				const float m = Misfit(s, c, i, 0, rr) + fabsf(v - vc * rr) * .1f + (16 - i) * .3f;
				if (m < best) { best = m; clip = k; at = i; rate = rr; }
			}
		}
		if (best < 1e8f) { s.yaw = yaw; s.v0 = s.past_v; s.turn_from = e->client->renderInfo.legsYaw; s.turn_dir = set->c[clip].f[set->c[clip].n - 1].yaw > 0 ? 1 : -1; s.turn_base = set->c[clip].f[at].yaw;
			s.turn_total = AngleSubtract(face, s.turn_from) * s.turn_dir; if (s.turn_total < 20.0f) s.turn_total += 360.0f; s.aim = Full() ? 1.2f : 1.6f; s.past = 0; if (c_debug->integer) gi.Printf("weight %d %d: turns round at %.0f, misfit %.1f\n", Now(), e->s.number, v, best); Go(e, s, S_PIVOT, clip, static_cast<float>(at), rate, 150); }
	}
	if (moves && wish > 100.0f && v > 50.0f * sc && Now() - s.past < 320 && s.past <= Now() && s.past_v > 90.0f * sc && s.state != S_REV && s.state != S_PIVOT && s.state != S_AIR && s.feet
		&& lk & A_SIDE && Calm(s, Kind(ps.torsoAnim)) && fabsf(AngleSubtract(RAD2DEG(atan2f(wy, wx)), s.past_yaw)) > 130.0f && fabsf(-wx * fy + wy * fx) > .8f && Now() >= s.quiet && !Off("side"))
	{// from one side to the other: he brakes on the outer foot and pushes off it
		const int clip = -wx * fy + wy * fx > 0 ? SREV_L : SREV_R; const Clip& c = set->c[clip]; float best = 1e9f, rate = 1; int at = 1;
		for (int i = 1; i < c.m[0] - 2; i++)
		{
			const float vc = -SpeedAt(c, static_cast<float>(i)) * sc;
			if (vc < 20.0f * sc) continue;
			const float rr = v / vc < .9f ? .9f : v / vc > 1.7f ? 1.7f : v / vc, m = Misfit(s, c, i, 0, rr) + fabsf(v - vc * rr) * .1f + (c.m[0] - i) * .8f;
			if (m < best) { best = m; at = i; rate = rr; }
		}
		if (best < 1e8f) { s.yaw = face; s.v0 = s.past_v; s.aim = Full() ? 1.25f : 1.55f; s.past = 0; if (c_debug->integer) gi.Printf("weight %d %d: other side at %.0f, misfit %.1f\n", Now(), e->s.number, v, best); Go(e, s, S_REV, clip, static_cast<float>(at), rate, 130); }
	}
	if (s.state == S_REV) s.yaw = face;
	if (moves && (s.state == S_STOP || s.state == S_PIVOT || s.state == S_REV))
	{
		const Clip& c = set->c[s.clip]; float a, b, x, y;
		Travel(c, s.f, a, b); Ahead(s, dt); Travel(c, s.f, x, y);
		// in the slow middle of a turn he wastes no time in a fight
		const float hurry = s.state == S_PIVOT && !Full() && fabsf(SpeedAt(c, s.f)) < 45.0f && s.f > 6 ? 1.45f : 1.0f;
		s.rate += (s.aim * hurry - s.rate) * (1.0f - expf(-dt / (s.state == S_PIVOT ? .12f : .3f)));
		const float vf = dt > 0 ? (x - a) * sc / dt : 0, vs = dt > 0 ? (y - b) * sc / dt : 0, h = DEG2RAD(s.yaw);
		float nx = cosf(h) * vf - sinf(h) * vs, ny = sinf(h) * vf + cosf(h) * vs;
		const float n = sqrtf(nx * nx + ny * ny);
		// never faster than he was; and the first moments blend from the speed he had
		const float most = s.v0 * 1.15f + 20.0f;
		if (n > most) { nx *= most / n; ny *= most / n; }
		if (s.state == S_STOP && n > 30.0f) { const float dir[3] = { nx / n, ny / n, 0 }; if (!FloorAhead(e, dir, 14.0f)) { nx = ny = 0; s.aim = 1.6f; } }
		const float soft = 1.0f - expf(-dt / .05f);
		ps.velocity[0] = vx + (nx - vx) * soft; ps.velocity[1] = vy + (ny - vy) * soft;
		if (wish < 1.0f && n < 1.0f && s.f > c.m[1]) ps.velocity[0] = nx, ps.velocity[1] = ny;
		return;
	}

	// ---- momentum: speeding up, turning and slowing down take time, more for a heavy man
	const bool fight = e->enemy && e->NPC;
	const bool slowly = moves && !Dennis() && !Off("walk") && lk & A_WALK && !fight;
	const float up = (fight ? 1400.0f : slowly ? 420.0f : 900.0f) / heavy, side = 1700.0f / sqrtf(heavy), down = (moves && s.state == S_LAND ? 350.0f : own_gait_ && moves ? 620.0f : 1150.0f) / heavy;
	const float tx = wx * wish, ty = wy * wish;
	float dx = tx - vx, dy = ty - vy;
	if (v < 1.0f) { const float d = sqrtf(dx * dx + dy * dy), k = d > up * dt ? up * dt / d : 1.0f; vx += dx * k; vy += dy * k; }
	else
	{
		const float ux = vx / v, uy = vy / v, along = dx * ux + dy * uy; float cx = dx - along * ux, cy = dy - along * uy; const float cross = sqrtf(cx * cx + cy * cy);
		const float la = (along > 0 ? up : down) * dt, lc = side * dt;
		const float ka = fabsf(along) > la ? (along > 0 ? la : -la) : along, kc = cross > lc ? lc / cross : 1.0f;
		vx += ux * ka + cx * kc; vy += uy * ka + cy * kc;
	}
	ps.velocity[0] = vx; ps.velocity[1] = vy;
}

// ---------------------------------------------------------------------------
// Animation
// ---------------------------------------------------------------------------
bool MD_Loco_Keeps(gentity_t* e, const int part, const int anim)
{
	Loco* s = Of(e);
	if (s && s->who == e && !s->own[part] && e->client && e->health > 0 && anim == s->back_anim[part] && Now() < s->back_until[part] && s->back_until[part] - Now() < 500)
	{
		const playerState_t& ps = e->client->ps; if ((part ? ps.torsoAnim : ps.legsAnim) == anim) return true;      // it runs already, and softly
	}
	if (s && !s->own[part]) s->back_anim[part] = -1;
	if (!s || s->who != e || s->state == NONE || !s->own[part]) return false;
	if (Kind(anim) && level.time - s->time < 300 && e->health > 0) return true;
	s->own[part] = false; s->shown[part] = -1; s->blend[part] = 0;       // a strike, a block, a hit: his own animation, blended from where he is
	return false;
}

static void Dump(gentity_t* e, const Loco& s)
{// every bone as it is drawn, for pictures of the real model
	const int now = Now(); const playerState_t& ps = e->client->ps;
	static const char* const bones[] = { "model_root", "pelvis", "Motion", "lfemurYZ", "lfemurX", "ltibia", "ltalus", "rfemurYZ", "rfemurX", "rtibia", "rtalus", "lower_lumbar", "upper_lumbar", "thoracic", "cervical", "cranium",
		"rclavical", "rhumerus", "rhumerusX", "rradius", "rradiusX", "rhand", "r_d1_j1", "r_d1_j2", "r_d2_j1", "r_d2_j2", "r_d4_j1", "r_d4_j2", "lclavical", "lhumerus", "lhumerusX", "lradius", "lradiusX", "lhand",
		"l_d4_j1", "l_d4_j2", "l_d2_j1", "l_d2_j2", "l_d1_j1", "l_d1_j2", "ltail", "rtail" };
	gi.Printf("@@ %d %d %s %.1f %s %.1f %.1f\n", now, e->s.number, s.state != NONE && s.clip >= 0 ? clip_names[s.clip] : "-", s.f, animTable[ps.legsAnim].name, ps.origin[0], ps.origin[1]);
	for (const char* n : bones)
	{
		const int bolt = gi.G2API_AddBolt(&e->ghoul2[e->playerModel], n); if (bolt < 0) continue;
		mdxaBone_t m; gi.G2API_GetBoltMatrix(e->ghoul2, e->playerModel, bolt, &m, vec3_origin, vec3_origin, now, nullptr, vec3_origin);
		gi.Printf("@b %s %.4f %.4f %.4f %.3f %.4f %.4f %.4f %.3f %.4f %.4f %.4f %.3f\n", n, m.matrix[0][0], m.matrix[0][1], m.matrix[0][2], m.matrix[0][3], m.matrix[1][0], m.matrix[1][1], m.matrix[1][2], m.matrix[1][3], m.matrix[2][0], m.matrix[2][1], m.matrix[2][2], m.matrix[2][3]);
	}
}

void MD_Loco_Update(gentity_t* e)
{
	Loco* p = Of(e);
	if (!p || !e->client) return;
	Loco& s = *p; own_gait_ = MD_Feet_Grievous(e);
	Cvars(); Load();
	if (s.who != e || s.time > level.time || level.time - s.time > 1000)
	{
		Forget(s); s.who = e; s.time = level.time;
	}
	const float dt = (level.time - s.time) * .001f; s.time = level.time;
	(void)dt;
	if (!c_moves->integer || !Able(e) || !FindSet(e, s)) { End(e, s, 150, "not now"); if (c_debug->integer == 6) Dump(e, s); return; }
	const playerState_t& ps = e->client->ps;
	const int legs = Kind(ps.legsAnim), torso = Kind(ps.torsoAnim), now = Now();
	const float sc = Scale(e), v = sqrtf(ps.velocity[0] * ps.velocity[0] + ps.velocity[1] * ps.velocity[1]);
	const bool ground = ps.groundEntityNum != ENTITYNUM_NONE;
	if (s.state != NONE && s.set != s.found && (legs || s.state == S_TURN))   // (not when another move takes the legs now: what is seen of the clip is the old one)
	{// blade on or off: the same clip in the other arms
		s.set = s.found; s.shown[0] = s.shown[1] = -1;
		const Clip& c = s.set->c[s.clip < 0 ? 0 : s.clip]; if (s.f > c.n - 1.01f) s.f = c.n - 1.01f;
	}
	if (s.state != NONE && !legs && s.state != S_TURN) { s.own[0] = false; End(e, s, 150, "another move"); }
	if (s.state != NONE && !s.own[0] && s.state != S_TURN) End(e, s, 150, "legs gone");
	s.set = s.found;

	// ---- strikes and parries
	{
		const int m = ps.saberMove; const bool keys = pm && pm->gent == e && (pm->cmd.forwardmove || pm->cmd.rightmove);
		if (c_debug->integer == 2 && m != s.move) gi.Printf("~s %d %d %s keys %d v %.0f blocked %d other %.0f\n", now, e->s.number, saberMoveData[m < 0 ? 0 : m].name, keys, v, ps.saberBlocked, Opponent(e) ? sqrtf(DistanceSquared(Opponent(e)->currentOrigin, e->currentOrigin)) : 0);
		const bool hit = ps.saberBlocked >= BLOCKED_BOUNCE_MOVE && ps.saberBlocked <= BLOCKED_TOP && !s.blocked;
		if (ground && (keys || v >= 90.0f * sc) && m != s.move && s.move >= 0 && ps.weapon == WP_SABER && const_cast<playerState_t&>(ps).SaberActive() && !Off("defense") && c_step->value > 0)
		{// on his way: what he catches takes the speed off him for a moment
			const int t = PM_SaberInBrokenParry(m) ? 380 : PM_SaberInParry(m) || PM_SaberInKnockaway(m) ? 220 : PM_SaberInBounce(m) ? 160 : 0;
			if (t) { s.brake_at = now; s.brake_t = static_cast<int>(t / sqrtf(s.found->heavy)); if (c_debug->integer) gi.Printf("weight %d %d: caught on his way, brakes for %d\n", now, e->s.number, s.brake_t); }
		}
		if (ground && !keys && v < 90.0f * sc && ps.weapon == WP_SABER && const_cast<playerState_t&>(ps).SaberActive() && s.move >= 0)
		{
			if (m != s.move)
			{
				if ((PM_SaberInStart(m) || PM_SaberInTransition(m) || PM_SaberInAttackPure(m) && now - s.lunge_at > 380) && !Off("swing")) Lunge(e, s, 1);
				else if (!Off("defense"))
				{
					if (PM_SaberInBrokenParry(m)) Lunge(e, s, -2);
					else if (PM_SaberInParry(m) || PM_SaberInKnockaway(m)) Lunge(e, s, -1);
					else if (PM_SaberInBounce(m) || PM_SaberInDeflect(m)) Lunge(e, s, -3);
				}
			}
			else if (hit && !Off("defense") && now - s.lunge_at > 200) Lunge(e, s, ps.saberBlocked == BLOCKED_BOUNCE_MOVE ? -3 : -1);
		}
		s.move = m; s.blocked = ps.saberBlocked;
	}
	const bool touched = ground && s.air;                                  // comes down now
	if (touched) { s.touch_at = now; s.touch_z = s.air_z; }
	if (ground) s.ground_at = now; else if (!s.air) s.off_at = now;
	// ---- a jump to the side or back carries him there, and out of the landing he can push off to the other side
	{
		const char* n = animTable[ps.legsAnim].name;
		const int hop = ground ? -1 : !strncmp(n, "BOTH_JUMPLEFT1", 14) ? 1 : !strncmp(n, "BOTH_JUMPRIGHT1", 15) ? 2 : !strncmp(n, "BOTH_JUMPBACK1", 14) ? 3 : -1;
		if (hop > 0 && s.jump != hop && !Off("hop") && e->s.number < MAX_CLIENTS)
		{
			const float y = DEG2RAD(ps.viewangles[YAW] + (hop == 1 ? 90.0f : hop == 2 ? -90.0f : 180.0f)), most = (hop == 3 ? 165.0f : 200.0f) * sc / sqrtf(s.found->heavy);
			const float have = ps.velocity[0] * cosf(y) + ps.velocity[1] * sinf(y);
			if (have < most) { e->client->ps.velocity[0] += cosf(y) * (most - have); e->client->ps.velocity[1] += sinf(y) * (most - have); }
			s.hop_v = most; s.hop_yaw = RAD2DEG(y);
			if (c_debug->integer) gi.Printf("weight %d %d: hop %d, %.0f more\n", now, e->s.number, hop, most - have);
		}
		if (hop > 0 && s.jump == hop && s.hop_v > 0)
		{// on the way the key for the other side does not brake him in the air: it is for the landing. A wall does
			const float y = DEG2RAD(s.hop_yaw), have = ps.velocity[0] * cosf(y) + ps.velocity[1] * sinf(y);
			if (have < s.hop_v - 70) s.hop_v = 0;
			else if (have < s.hop_v) { e->client->ps.velocity[0] += cosf(y) * (s.hop_v - have); e->client->ps.velocity[1] += sinf(y) * (s.hop_v - have); }
		}
		if (hop > 0 || ground) s.jump = hop;
		if (ground && s.air && v > 90.0f * sc) { s.past = now; s.past_v = v; s.past_yaw = RAD2DEG(atan2f(ps.velocity[1], ps.velocity[0])); LookAtFeet(e, s); s.foot_yaw = e->client->renderInfo.legsYaw; }
		s.air = !ground;
		if (s.air) { s.air_x = ps.velocity[0]; s.air_y = ps.velocity[1]; s.air_z = ps.velocity[2]; s.air_at = now; }
	}

	// how far along: what the legs really show while Ghoul2 blends
	auto sync = [&]
	{
		if (s.clip < 0 || now >= s.blend[0] || s.shown[0] != s.clip) return;
		float cur = 0, sp = 0; int a = 0, b = 0, fl = 0;
		if (gi.G2API_GetBoneAnimIndex(&e->ghoul2[e->playerModel], e->rootBone, now, &cur, &a, &b, &fl, &sp, nullptr) && a == s.set->c[s.clip].first + s.shift) s.f = cur - a;
	};
	static int last_time[MAX_GENTITIES];
	const int lt = last_time[e->s.number]; last_time[e->s.number] = now;
	const float step = lt && now > lt && now - lt < 300 ? (now - lt) * .001f : 0.0f;

	const bool keyed = pm && pm->gent == e && (pm->cmd.forwardmove || pm->cmd.rightmove);
	const float slow = s.state == S_RUN && s.clip < 0 || s.state == S_START || s.state == S_GO ? 5.0f : 30.0f;                              // a key in the last part of a stop: on at once
	const bool wants = v > slow * sc && legs & A_RUN;
	const float look = DEG2RAD(ps.viewangles[YAW]), fwd = v > 1 ? (ps.velocity[0] * cosf(look) + ps.velocity[1] * sinf(look)) / v : 0, lat = v > 1 ? (-ps.velocity[0] * sinf(look) + ps.velocity[1] * cosf(look)) / v : 0;
	const int aside = v <= slow * sc || Dennis() && Walks(e, ps.legsAnim) ? -1 : legs & A_SIDE && fabsf(lat) > .7f ? (lat > 0 ? SGO_L : SGO_R) : legs & A_BACK && fwd < -.6f ? BGO : legs & A_WALK && fwd > .6f && !Dennis() && !Off("walk") ? WGO : -1;   // the first steps that fit
	if (v < (s.state == S_STOP || s.state == S_RUN && s.clip < 0 ? 50.0f : 20.0f) * sc) s.still = now;
	if (!(legs & A_RUN)) s.run_since = 0; else if (!s.run_since) s.run_since = now;
	switch (s.state)
	{
	case S_STOP:
	{
		const Clip& c = s.set->c[s.clip];
		if (legs & (A_AIR | A_DUCK | A_HIGH | A_ROLL)) { s.state = S_RUN; break; }
		if (s.f >= c.n - 2.5f || s.f > c.m[1] + 19 || s.f > c.m[1] + 6 && !Calm(s, torso)) End(e, s, 320, "stands");
		break;
	}
	case S_WEND:
		if (!(legs & (A_STAND | A_GAIT)) || !ground) { const bool on = legs != 0; s.state = S_RUN; s.clip = -1; if (on) End(e, s, 150, "no walk"); break; }
		WalkOn(e, s, step);
		if (s.walk_to <= .5f)
		{// the feet are side by side: the one in the air comes down beside the other, the arms take their time
			if (c_debug->integer) gi.Printf("weight %d %d: the walk is over, %s\n", now, e->s.number, animTable[ps.legsAnim].name);
			s.state = NONE; s.over_at = now; s.over_t = 300; s.over_end = -1; s.quiet = now + 200; GiveBack(e, s, 0, 300); GiveBack(e, s, 1, 480); s.down = 3;
		}
		break;
	case S_PIVOT:
		if (s.f >= s.set->c[s.clip].n - 3.5f || s.f > s.set->c[s.clip].n * .55f && SpeedAt(s.set->c[s.clip], s.f) > .85f * SpeedAt(s.set->c[RUN], 0))
		{
			LookAtFeet(e, s); s.foot_yaw = s.yaw;
			if (!c_runs->integer) { End(e, s, 160, "round", true); break; }
			const int k = v / sc > SpeedAt(s.set->c[RUN], 0) * .5f + SpeedAt(s.set->c[FAST], 0) * .5f ? FAST : RUN;
			Go(e, s, S_RUN, k, Best(s, s.set->c[k], 0, s.set->c[k].n - 1), 1, 120);
		}
		break;
	case S_REV:
		if (s.f >= s.set->c[s.clip].n - 3.5f || s.f >= s.set->c[s.clip].m[1] - 4) End(e, s, 160, "on the other side", true);
		break;
	case S_GO:
		if (aside != s.clip) { End(e, s, 150, "another way", true); break; }
		{
			const Clip& c = s.set->c[s.clip]; sync(); if (now >= s.blend[0]) Ahead(s, step);
			const float vc = SpeedAt(c, s.f) * sc, q = vc > 12 * sc ? v / vc : 1.5f; s.rate = q < .65f ? .65f : q > 1.9f ? 1.9f : q;
			if (s.f >= c.n - 3.0f || (s.clip == WGO ? v > SpeedAt(s.set->c[WGO], static_cast<float>(c.n - 4)) * sc * 1.7f : s.f > c.m[0]) && now >= s.blend[0]) End(e, s, 170, "on his way", true);
		}
		break;
	default: break;
	}
	if ((s.state == NONE || s.state == S_RUN && s.clip < 0) && ground && aside >= 0 && now - s.still < 260 && !Off(aside == BGO ? "back" : aside == WGO ? "walk" : "side"))
	{// out of the stand to the side or back
		const Clip& c = s.set->c[aside];
		if (!s.feet || s.foot_time < now - 200) LookAtFeet(e, s);
		float m = 1e9f, rate = 1; int at = 0;
		for (int i = 0; i < (aside == WGO ? c.n / 3 : c.m[0]); i++)
		{
			const float vc = SpeedAt(c, static_cast<float>(i)) * sc; float q = vc > 8 ? v / vc : 1.5f; q = q < .65f ? .65f : q > 1.8f ? 1.8f : q;
			const float d = Misfit(s, c, i, 0, q) + fabsf(v - vc * q) * .15f + i * .1f;
			if (d < m) { m = d; at = i; rate = q; }
		}
		s.still = 0; Go(e, s, S_GO, aside, static_cast<float>(at), rate, 120);
	}

	// comes down: how deep he goes depends on the fall, where to on his speed
	auto land = [&](const int from)
	{
		const float fall = -s.touch_z, was = sqrtf(s.air_x * s.air_x + s.air_y * s.air_y); const bool on = (v > was * .6f ? v : was * .6f) > 110.0f * sc;   // (the game has just stopped him)
		s.steps |= 3; s.quiet = now + 120; s.yaw = ps.viewangles[YAW]; s.tumble = false;
		if (c_debug->integer) gi.Printf("weight %d %d: comes down with %.0f, goes on with %.0f\n", now, e->s.number, fall, was);
		if (RollsOff(e, s, was))
		{
			s.tumble = true; s.v0 = was * .88f; s.yaw = RAD2DEG(atan2f(s.air_y, s.air_x)); s.roll_anim = true;
			Go(e, s, S_ROLL, C_ROLL, 2, 1.3f, 90); return;
		}
		const int k = on ? LEAP : fall > 560 ? HDEEP : fall > 310 ? HLAND : JUMP; const Clip& c = s.set->c[k];
		if (from == k)
		{
			s.f = s.in_f = static_cast<float>(c.m[1]); s.state = S_LAND; s.rate = 1.15f; s.blend[0] = s.blend[1] = 0;
			s.shown[0] = s.shown[1] = -1; Show(e, s, 0, 60); if (s.own[1]) Show(e, s, 1, 60);
		}
		else Go(e, s, S_LAND, k, static_cast<float>(k == HLAND || k == HDEEP ? c.m[0] : c.m[1]), 1.15f, from < 0 ? 110 : 80);
	};
	// held: the Force carries him, he rises faster than a jump does
	const float aloft = (now - s.off_at) * .001f, pulled = (ps.gravity > 0 ? ps.gravity : 800) * aloft;
	const bool high = (legs & A_HIGH) != 0 || legs & A_AIR && (ps.velocity[2] < -380.0f || s.state == S_AIR && (s.clip == HJUMP || aloft > .11f && ps.velocity[2] > 150.0f && ps.velocity[2] > s.v0 - pulled * .5f));
	constexpr int RISE = 16;                                                // frames after the feet are down: on the front leg
	const bool going = e->client->usercmd.forwardmove > 0;
	if (legs & A_ROLL && !s.roll_anim && ground && s.rolls && !Off("roll"))
	{// rolls: the captured one, as long as the game's own
		const Clip& c = s.set->c[C_ROLL];
		if (!s.feet || s.foot_time < now - 200) LookAtFeet(e, s);
		const float at = v > 90.0f * sc ? Best(s, c, 0, c.m[0], 0, 1.3f) : 2.0f, t = ps.legsAnimTimer > 200 ? ps.legsAnimTimer * .001f : 1.0f;
		float q = ((going ? c.m[1] + RISE : c.m[2]) - at) / FPS / t; q = q < .9f ? .9f : q > 1.9f ? 1.9f : q;
		s.v0 = v > 190.0f * sc ? v : 190.0f * sc; s.tumble = false; s.yaw = ps.viewangles[YAW];
		Go(e, s, S_ROLL, C_ROLL, at, q, 90);
	}
	else if (s.state == S_ROLL)
	{
		const Clip& c = s.set->c[C_ROLL]; sync(); if (now >= s.blend[0]) Ahead(s, step);
		const float end = static_cast<float>(going ? c.m[1] + RISE : c.m[2]);   // the key held: he runs out of it, else he comes up and stands
		if (!s.tumble && legs & A_ROLL && ps.legsAnimTimer > 60)
		{
			float q = (end - s.f) / FPS / (ps.legsAnimTimer * .001f); q = q < .85f ? .85f : q > 1.9f ? 1.9f : q;
			s.rate += (q - s.rate) * (1 - expf(-step / .08f));
		}
		if (now - s.ground_at > 250) End(e, s, 160, "no floor to roll on");
		else if (s.tumble ? s.f >= end || !legs : !(legs & A_ROLL) || s.f >= c.n - 3.0f)
		{
			s.rolled = now; if (v > 90.0f * sc) { s.past = now; s.past_v = v; s.past_yaw = RAD2DEG(atan2f(ps.velocity[1], ps.velocity[0])); }
			if (going && (wants || v > 60.0f * sc)) { s.still = 0; End(e, s, 290, "runs out of the roll", true); } else { LookAtFeet(e, s); s.foot_yaw = e->client->renderInfo.legsYaw; s.quiet = v > 130.0f * sc ? 0 : now + 250; End(e, s, 260, "rolled"); }
		}
	}
	else if (!Dennis() && !ground && legs & (A_AIR | A_HIGH) && !Off(high ? "high" : "jump"))
	{
		if (s.state != S_AIR || high && s.clip != HJUMP)
		{
			const bool rise = ps.velocity[2] > 50, was = s.state == S_AIR;
			if (!was) { s.v0 = ps.velocity[2]; s.yaw = ps.viewangles[YAW]; }
			if (high) { const Clip& c = s.set->c[HJUMP]; Go(e, s, S_AIR, HJUMP, static_cast<float>(rise ? c.m[0] + (was ? 4 : 0) : c.m[1]), rise ? .9f : .3f, rise ? (was ? 160 : 90) : 240); }
			else
			{
				const bool fwd = v > 120.0f * sc && (ps.velocity[0] * cosf(DEG2RAD(ps.viewangles[YAW])) + ps.velocity[1] * sinf(DEG2RAD(ps.viewangles[YAW]))) / v > .6f;
				const int k = fwd ? LEAP : JUMP; const Clip& c = s.set->c[k];
				Go(e, s, S_AIR, k, s.v0 > 50 ? static_cast<float>(c.m[0]) : c.m[0] + (c.m[1] - c.m[0]) * .55f, .6f, s.v0 > 50 ? 90 : 200);
			}
		}
		const Clip& c = s.set->c[s.clip]; const float up = s.v0 > 50 ? s.v0 : 200.0f, g = ps.gravity > 0 ? static_cast<float>(ps.gravity) : 800.0f;
		if (ps.velocity[2] > s.v0) s.v0 = ps.velocity[2];
		if (s.clip == HJUMP)
		{// up: the body follows the push, then the speed. Down: he hangs, and reaches for the floor when it comes
			const float vz = ps.velocity[2], rise = static_cast<float>(c.m[1] - c.m[0]), down = static_cast<float>(c.m[2] - c.m[1]); float f;
			if (vz > 0)
			{
				const float t = (now - s.off_at) * .001f * FPS * .9f, q = (up - vz) / up;
				f = c.m[0] + rise * .6f * (1 - expf(-t / 8.0f)); if (c.m[0] + rise * q > f) f = c.m[0] + rise * q;
			}
			else
			{
				trace_t tr; vec3_t to; VectorCopy(ps.origin, to); to[2] -= 420.0f;
				gi.trace(&tr, ps.origin, e->mins, e->maxs, to, e->s.number, MASK_PLAYERSOLID, G2_NOCOLLIDE, 0);
				const float h = 420.0f * tr.fraction, t = tr.fraction >= 1 ? 9.0f : (vz + sqrtf(vz * vz + 2 * g * h)) / g;
				const float close = 1 - t / .4f, drift = .3f * (1 - expf(vz / 260.0f));
				f = c.m[1] + down * (close > drift ? close : drift);
			}
			if (now >= s.blend[0]) { const float most = step * 50.0f; if (f > s.f) s.f = f - s.f > most ? s.f + most : f; }
			s.rate = .02f;
		}
		else
		{
			const float len = static_cast<float>(c.m[1] - c.m[0]);
			float q = (up - ps.velocity[2]) / (2 * up); q = q < 0 ? 0 : q > .92f ? .92f : q;
			const float f = c.m[0] + len * q;
			if (f > s.f) s.f = f;
			s.rate = q >= .92f ? .02f : len * g / (2 * up) / FPS;
		}
		Show(e, s, 0, 0);
	}
	else if (s.state == S_AIR)
	{
		if (!ground) End(e, s, 150, "another jump");
		else land(s.clip);
	}
	else if (!Dennis() && now - s.touch_at < 90 && ground && s.state == NONE && legs & (A_LAND | A_HIGH | A_GAIT | A_STAND) && s.touch_z < -310.0f && !Off("land")) { s.touch_at = 0; land(-1); }     // out of a somersault, off a push
	else if (s.state == S_LAND && !(legs & A_DUCK))
	{
		sync(); if (now >= s.blend[0]) Ahead(s, step);
		const Clip& c = s.set->c[s.clip]; bool over;
		if (s.clip == LEAP && v > 40.0f * sc) { const float vc = SpeedAt(c, s.f) * sc; float r = vc > 20 ? v / vc : 1; s.rate = r < .8f ? .8f : r > 1.6f ? 1.6f : r; }
		if (s.clip == LEAP) over = s.f >= c.n - 3.0f || v < 30.0f * sc && s.f > c.m[1] + 5;
		else if (s.clip == HLAND || s.clip == HDEEP)
		{
			s.rate = keyed && s.f > c.m[1] - 2 ? 1.7f : 1.15f;                // somebody waits for him: up at once
			over = s.f >= c.n - 3.0f || s.f >= c.m[2] || (wants || keyed) && s.f > c.m[1] + (s.clip == HDEEP ? 8 : 3);
		}
		else over = s.f >= c.n - 3.0f || s.f > c.m[1] + 17 || wants && s.f > c.m[1] + 4;
		if (over) { if (wants) { s.state = S_RUN; s.clip = -1; } else End(e, s, 260, "landed"); }
	}
	else if (ground && legs & A_DUCK && v < 25.0f * sc && !Off("crouch"))
	{
		const Clip& c = s.set->c[C_DOWN];
		if (s.state != S_CROUCH) { Go(e, s, S_CROUCH, C_DOWN, 2, 1.7f, 110); s.ducked = 1; }
		else { sync(); if (now >= s.blend[0]) Ahead(s, step); if (s.clip == C_DOWN && s.f >= c.m[0]) { s.f = static_cast<float>(c.m[0]); s.rate = .01f; } }
	}
	else if (s.state == S_CROUCH)
	{
		if (v > 25.0f * sc || !(legs & (A_UP | A_STAND | A_DUCK))) { if (wants) { s.state = S_RUN; s.clip = -1; } else End(e, s, 160, "crouch over"); }
		else if (s.clip == C_DOWN) Go(e, s, S_CROUCH, C_UP, 2, 1.6f, 110);
		else { sync(); if (now >= s.blend[0]) Ahead(s, step); if (s.f >= s.set->c[C_UP].n - 6) End(e, s, 260, "up"); }
	}

	if (s.state == S_TURN)
	{
		if (wants || !ground) { s.state = S_RUN; s.clip = -1; }
	}
	// the run
	const bool own_runs = c_runs->integer != 0;
	if (!own_runs && s.state == S_RUN && ground && !(wants && now - s.still < 260 && !Off("start"))) End(e, s, 170, "run", true);                       // the runs are the game's own
	if ((s.state == NONE || s.state == S_RUN || s.state == S_START) && ground)
	{
		if (!wants || !(legs & A_RUN)) { if (s.state != NONE) End(e, s, 180, "no run", true); }
		else if (!own_runs && s.state == NONE && (now - s.still >= 260 || Off("start"))) {}
		else if (s.state == NONE && now - s.still >= 260 && now - s.run_since < 140) {}       // a step between side steps: the game's own gait blends better
		else
		{
			const float vr = SpeedAt(s.set->c[RUN], 0) * sc, vq = SpeedAt(s.set->c[FAST], 0) * sc;
			if ((s.state == NONE || s.state == S_RUN && s.clip < 0) && now - s.still < 260)
			{// out of the stand
				const Clip& c = s.set->c[START];
				if (!s.feet || s.foot_time < now - 200) LookAtFeet(e, s);
				float m = 1e9f, rate = 1; int at = 0;
				for (int i = 0; i < c.m[0]; i++)
				{
					const float vc = SpeedAt(c, static_cast<float>(i)) * sc; float r = vc > 8 ? v / vc : 1.5f; r = r < .9f ? .9f : r > 1.8f ? 1.8f : r;
					const float d = Misfit(s, c, i, 0, r) + fabsf(v - vc * r) * .15f + i * .1f;
					if (d < m) { m = d; at = i; rate = r; }
				}
				s.still = 0; s.v0 = static_cast<float>(at); Go(e, s, S_START, START, static_cast<float>(at), rate, 150);
			}
			else if (s.state == S_START)
			{
				sync(); if (now >= s.blend[0]) Ahead(s, step);
				const Clip& c = s.set->c[START]; const float vc = SpeedAt(c, s.f) * sc; float r = vc > 15 * sc ? v / vc : 1.6f;
				s.rate = r < .9f ? .9f : r > 2.0f ? 2.0f : r;
				if (s.f >= c.n - 3.0f || s.f > c.m[0] && now >= s.blend[0] || !own_runs && s.f > s.v0 + 12.0f && v > 190.0f * sc && now >= s.blend[0]) { s.state = S_RUN; s.clip = -1; }   // (the first two steps are mine, then his own run)
				if (!own_runs && s.state == S_RUN) End(e, s, 170, "runs", true);
			}
			if (own_runs && (s.state == NONE || s.state == S_RUN))
			{
				int k = s.clip == FAST ? (v < vr * .9f + vq * .1f ? RUN : FAST) : (v > vr * .4f + vq * .6f ? FAST : RUN);
				const Clip& c = s.set->c[k];
				float r = v / (k == FAST ? vq : vr); r = r < .55f ? .55f : r > s.set->cap ? s.set->cap : r;
				if (s.state == NONE || s.clip != k)
				{
					LookAtFeet(e, s);
					const int ms = s.state == NONE ? 200 : 160;
					Go(e, s, S_RUN, k, Best(s, c, 0, c.n - 1, 0, r), r, ms);
				}
				else { sync(); if (now >= s.blend[0]) Ahead(s, step); s.rate = r; }
			}
		}
	}

	s.roll_anim = (legs & A_ROLL) != 0;
	if (s.state != NONE && s.state != S_TURN && s.clip >= 0)
	{
		if (!s.own[1] && Top(s, torso) && s.state != S_AIR) { s.own[1] = true; s.shown[1] = -1; Show(e, s, 1, 180); }
		if (s.own[1] && !Top(s, torso)) { s.own[1] = false; s.shown[1] = -1; }
		if (s.own[0]) Show(e, s, 0, 120);
		if (s.own[1]) Show(e, s, 1, 120);
		const Clip& c = s.set->c[s.clip]; const int i = static_cast<int>(s.f); const int d = c.f[i < 0 ? 0 : i >= c.n ? c.n - 1 : i].down;
		if (s.state != S_AIR) s.steps |= d & ~s.down;
		s.down = s.state == S_AIR ? 0 : d;
	}
	if (v > 50.0f * sc && ground && legs & (A_RUN | A_WALK | A_SIDE | A_BACK) || s.state == S_START || s.state == S_GO)
	{
		if (s.foot_time != now) LookAtFeet(e, s);
		s.foot_yaw = RAD2DEG(atan2f(ps.velocity[1], ps.velocity[0]));
		{ const float d = AngleSubtract(s.foot_yaw, ps.viewangles[YAW]); if (fabsf(d) > 75.0f || legs & (A_SIDE | A_BACK)) s.foot_yaw = e->client->renderInfo.legsYaw; }
	}
	else if (s.state == NONE) s.feet = false;
	if (c_debug->integer == 6) Dump(e, s);
	if (c_debug->integer == 5)
	{// the whole skeleton, for pictures of it
		static const char* const names[] = { "pelvis", "lfemurYZ", "ltibia", "ltalus", "rfemurYZ", "rtibia", "rtalus", "thoracic", "cranium", "rhumerus", "rradius", "rhand", "lhumerus", "lradius", "lhand" };
		std::string line = va("@%d %d %s", now, e->s.number, s.state != NONE && s.clip >= 0 ? clip_names[s.clip] : animTable[ps.legsAnim].name);
		const vec3_t ang = { 0, e->client->renderInfo.legsYaw, 0 };
		for (const char* n : names)
		{
			const int bolt = gi.G2API_AddBolt(&e->ghoul2[e->playerModel], n); mdxaBone_t m; vec3_t o = {};
			if (bolt >= 0) { gi.G2API_GetBoltMatrix(e->ghoul2, e->playerModel, bolt, &m, ang, ps.origin, now, nullptr, e->s.modelScale); gi.G2API_GiveMeVectorFromMatrix(m, ORIGIN, o); }
			line += va(" %.1f %.1f %.1f", o[0], o[1], o[2]);
		}
		gi.Printf("%s\n", line.c_str());
	}
	if (c_debug->integer > 1)
	{// for the measuring: where the feet are in the world
		if (s.foot_time != now) LookAtFeet(e, s);
		const float y = DEG2RAD(e->client->renderInfo.legsYaw), c = cosf(y), n = sinf(y); float w[2][2];
		for (int k = 0; k < 2; k++) { w[k][0] = ps.origin[0] + sc * (s.foot[k][0] * c - s.foot[k][1] * n); w[k][1] = ps.origin[1] + sc * (s.foot[k][0] * n + s.foot[k][1] * c); }
		gi.Printf("#%d %d %d %s %.1f %.2f v %.0f own %d%d down %d L %.1f %.1f %.1f R %.1f %.1f %.1f yaw %.0f %.0f\n", now, e->s.number, s.state, s.state != NONE && s.clip >= 0 ? clip_names[s.clip] : animTable[ps.legsAnim].name,
			s.f, s.rate, v, s.own[0], s.own[1], s.state != NONE ? s.down : 0, w[0][0], w[0][1], s.foot[0][2], w[1][0], w[1][1], s.foot[1][2], e->client->renderInfo.legsYaw, ps.viewangles[YAW]);
	}
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------
bool MD_Loco_LegsYaw(const centity_t* cent, float* yaw)
{
	const Loco* s = cent ? Of(cent->gent) : nullptr;
	if (!s || s->state != S_STOP || !s->own[0]) return false;
	float d = AngleSubtract(s->yaw, cent->lerpAngles[YAW]);
	d = d > 75 ? 75 : d < -75 ? -75 : d;
	*yaw = AngleNormalize360(cent->lerpAngles[YAW] + d);
	return true;
}

void MD_Loco_AddStep(gentity_t* e, const int foot) { if (Loco* s = Of(e)) s->steps |= 1 << foot; }

float MD_Loco_FirstStep(gentity_t* e, const int from, const int anim)
{// 2 Jan 2027. Every cycle began with the left foot, whichever stood in front: after a strike he dragged one leg through the other
	if (!Able(e) || !c_moves || !c_moves->integer || anim < 0 || anim >= MAX_ANIMATIONS || !(Kind(anim) & A_GAIT) || from >= 0 && from < MAX_ANIMATIONS && Kind(from) & A_GAIT) return -1;
	if (e->client->ps.groundEntityNum == ENTITYNUM_NONE || e->client->ps.pm_flags & PMF_DUCKED) return -1;
	Loco& s = *Of(e); if (s.state != NONE || !ValidAnimFileIndex(e->client->clientInfo.animFileIndex)) return -1;
	const animation_t& a = level.knownAnimFileSets[e->client->clientInfo.animFileIndex].animations[anim];
	if (!s.feet || s.foot_time != Now()) LookAtFeet(e, s);
	const int k = InStep(s, a);
	if (k >= 0 && c_debug->integer) gi.Printf("weight %d %d: %s goes on from his feet at %d of %d\n", Now(), e->s.number, animTable[anim].name, k, a.numFrames);
	return static_cast<float>(k);
}

float MD_Loco_Pace(gentity_t* e, const int anim, const float speed)
{
	Cvars(); Load();
	if (!e || !e->client || !c_pace->integer || speed <= 0 || in_camera || MD_WeightAmount() <= 0 || e->client->ps.pm_flags & PMF_DUCKED) return speed;
	if (e->s.number < 0 || e->s.number >= MAX_GENTITIES || !st_[e->s.number].found) return speed;                         // a skeleton we do not know
	const int k = Kind(anim);
	if (k & A_GAIT && MD_Feet_Grievous(e))
	{// as fast as his steps (md_feet.cpp)
		const Gait* g = GaitOf(e, anim); if (!g) return speed;
		int n = 0; for (int i = 0; i < g->n; i++) { const short *a = &gaitfeet[g->at + i * 6], *b = &gaitfeet[g->at + (i + 1) % g->n * 6]; const int q = k & A_SIDE ? 1 : 0; if (a[q] - a[q + 3] <= 0 && b[q] - b[q + 3] > 0) n++; }
		return MD_Feet_GrievousPace(e, speed, (n ? n : 1) * speed * 20.0f / g->n);
	}
	if (!(k & A_GAIT) || k & A_RUN && c_pace->integer < 2 || Dennis() && Walks(e, anim)) return speed;
	const Gait* g = GaitOf(e, anim); if (!g) return speed;
	const float own = g->pace * speed * 20.0f * Scale(e);                 // at the speed the game would play it: 1 is 20 frames a second
	const float* u = e->client->ps.velocity;
	if (own < 15) return speed;
	const float v = sqrtf(u[0] * u[0] + u[1] * u[1]); if (v < 5) return speed;
	const bool run = strstr(animTable[anim].name, "RUN") != nullptr; const float r = v / own, most = run ? 1.35f : 1.55f;
	if (c_debug->integer == 9) gi.Printf("~p %d %s speed %.2f own %.1f v %.1f r %.2f\n", level.time, animTable[anim].name, speed, own, v, r);
	return speed * (r < .7f ? .7f : r > most ? most : r);
}

int MD_Loco_Steps(const centity_t* cent)
{
	Loco* s = cent ? Of(cent->gent) : nullptr;
	if (!s) return 0;
	const int k = s->steps; s->steps = 0; return k;
}

static bool BodyYaw(centity_t* cent, float* yaw);
bool MD_Loco_BodyYaw(centity_t* cent, float* yaw)
{
	const int n = cent && cent->gent ? cent->gent->s.number : -1;
	if (n < 0 || n >= MAX_GENTITIES) return false;
	const float before = AngleSubtract(lastview_[n], cent->pe.legs.yawAngle); const int seen = lastviewtime_[n];
	if (!BodyYaw(cent, yaw)) return false;
	if (cg.time - body_at_[n] > 200 || cg.time < body_at_[n]) { twist_[n] = cg.time - seen < 200 ? (before > 70 ? 70 : before < -70 ? -70 : before) : 0.0f; twist_at_[n] = cg.time; }
	body_at_[n] = cg.time;
	return true;
}
float MD_Loco_Twist(const centity_t* cent)
{
	const int n = cent && cent->gent ? cent->gent->s.number : -1;
	if (n < 0 || n >= MAX_GENTITIES) return 0;
	const float t = (cg.time - twist_at_[n]) / 170.0f;
	return t < 0 || t >= 1 ? 0.0f : twist_[n] * (1 - t * t * (3 - 2 * t));
}
static bool BodyYaw(centity_t* cent, float* yaw)
{
	gentity_t* e = cent ? cent->gent : nullptr;
	Loco* p = Of(e);
	if (!p || !e->client || !c_moves || !c_moves->integer) return false;
	Loco& s = *p; const int n = e->s.number, now = cg.time; const float view = cent->lerpAngles[YAW];
	// how fast he looks round
	if (lastviewtime_[n] != now)
	{
		const int dt = now - lastviewtime_[n];
		const float w = dt > 0 && dt < 250 ? AngleSubtract(view, lastview_[n]) * 1000.0f / dt : 0.0f;
		yawspeed_[n] += (w - yawspeed_[n]) * (dt > 0 && dt < 250 ? 1.0f - expf(-dt / 50.0f) : 1.0f);
		lastview_[n] = view; lastviewtime_[n] = now;
	}
	if (s.who != e) return false;
	if (s.state == S_PIVOT && s.own[0])
	{// round by the clip's own curve, from the way he came into the way he looks now
		const Clip& c = s.set->c[s.clip]; const float all = fabsf(c.f[c.n - 1].yaw - s.turn_base);
		float want = AngleSubtract(view, s.turn_from) * s.turn_dir; if (want < 20.0f) want += 360.0f;
		want = want > 300 ? 300 : want;
		s.turn_total += (want - s.turn_total) * (1.0f - expf(-cg.frametime / 60.0f));
		*yaw = AngleNormalize360(s.turn_from + (CurveAt(c, s.f) - s.turn_base) * s.turn_total / (all > 90 ? all : 180.0f));
		return s.own[1];
	}
	playerState_t& ps = e->client->ps;
	const float off = s.state == S_STOP ? AngleSubtract(view, s.yaw) : 0.0f;
	const bool stopped = s.state == S_STOP && fabsf(ps.velocity[0]) + fabsf(ps.velocity[1]) < 20.0f && s.f > s.set->c[s.clip].m[1];
	if (s.state == S_STOP && fabsf(off) > 75.0f && !(stopped && ps.weapon == WP_SABER && const_cast<playerState_t&>(ps).SaberActive()))
	{// he looks away while he stops: the body finishes the stop first
		*yaw = s.yaw; return s.own[0] && s.own[1];
	}
	if (s.state == NONE || stopped && fabsf(off) > 75.0f)
	{// stands with the blade on and looks behind him: once round on his feet
		if (!s.found || !s.set || ps.groundEntityNum == ENTITYNUM_NONE || ps.weapon != WP_SABER || !const_cast<playerState_t&>(ps).SaberActive() || level.time - s.time > 300) return false;
		if (fabsf(ps.velocity[0]) + fabsf(ps.velocity[1]) > (stopped ? 20.0f : 8.0f) || !(Kind(ps.legsAnim) & A_STAND) || !(Kind(ps.torsoAnim) & A_STAND) || ps.pm_flags & PMF_DUCKED) return false;
		own_gait_ = MD_Feet_Grievous(e); if (!Able(e) || Off("turn")) return false;
		float aim = view + (e->NPC ? 0.0f : yawspeed_[n] * .05f);
		if (e->NPC && n) aim = e->NPC->desiredYaw;
		const float legs = stopped ? s.yaw : cent->pe.legs.yawAngle, d = AngleSubtract(aim, legs), have = AngleSubtract(view, legs);
		if (fabsf(d) < (stopped ? 70.0f : 115.0f) || fabsf(have) < 25.0f) return false;
		s.turn_dir = fabsf(d) > 165.0f && fabsf(yawspeed_[n]) > 60.0f ? (yawspeed_[n] > 0 ? 1 : -1) : d > 0 ? 1 : -1;
		s.turn_from = legs; s.turn_total = d * s.turn_dir < 0 ? 360.0f - fabsf(d) : fabsf(d);
		s.set = s.found; s.own[1] = true;
		Go(e, s, S_TURN, s.turn_dir > 0 ? TURN_L : TURN_R, 2, 1.25f, 120);
		s.down = 3;
	}
	if (s.state != S_TURN) return false;
	const Clip& c = s.set->c[s.clip];
	if (!Able(e) || !s.own[0] || !s.own[1] || !(Kind(ps.torsoAnim) & (A_STAND | A_GAIT)))
	{// a strike or a block in the turn: that one has the body at once
		s.state = NONE; GiveBack(e, s, 0, 120); GiveBack(e, s, 1, 120);
		return false;
	}
	{
		const float dt = cg.frametime * .001f; s.f += s.rate * FPS * dt;
		const int i = static_cast<int>(s.f) < c.n ? static_cast<int>(s.f) : c.n - 1, d = c.f[i].down; s.steps |= d & ~s.down; s.down = d;
	}
	// he may look further round in the meantime
	float aim = view; if (e->NPC && n) aim = e->NPC->desiredYaw;
	float want = AngleSubtract(aim, s.turn_from) * s.turn_dir; if (want < -60.0f) want += 360.0f;
	want = want < 60 ? 60 : want > 250 ? 250 : want;
	s.turn_total += (want - s.turn_total) * (1.0f - expf(-cg.frametime / 120.0f));
	*yaw = AngleNormalize360(s.turn_from + s.turn_dir * s.turn_total * fabsf(CurveAt(c, s.f)) / TURN_OF_CLIP);
	if (s.f >= c.n - 2.5f)
	{
		if (c_debug->integer) gi.Printf("weight %d %d: round\n", now, n);
		s.state = NONE; GiveBack(e, s, 0, 260); GiveBack(e, s, 1, 260);
		return true;
	}
	Show(e, s, 0, 0); Show(e, s, 1, 0);
	return true;
}
