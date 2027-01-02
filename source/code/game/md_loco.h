/*
===========================================================================
Movie Duels weight mode: run start, run, stops, turns, crouch and jumps out of motion capture (31 Dec 2026).

The clips lie behind the other frames of the _humanoid skeletons; ext_data/md_loco.bin says where, and how the
body travels in each of them. While he stops or turns round in a run the clip moves him, so the standing foot
stands. Without the file, or on a skeleton without the frames, everything is as before.

  md_weight       how heavy (0 off, 1 normal, up to 3)
  md_weightStop   0 short stops in the game, full ones in film mode (rmd_film); 1 always short; 2 always full
  md_weightMoves  0 only the momentum, the game's own animations

Version 4 (1 Jan 2027): everybody on the shared skeleton, high jumps with two landings, a captured roll (asked for, or out of a deep
fall), people with guns (only the legs are ours), skeletons of their own (super battle droid, Grievous with four arms) and the ones of
the Film Duels: ext_data/md_loco_more.bin says where our frames lie in those.
===========================================================================
*/
#pragma once

struct gentity_s;
struct centity_s;

// movement (bg_pmove.c, PM_WalkMove)
bool MD_Loco_Ground();                                                  // this step is ours: no friction, no acceleration of the game
void MD_Loco_Move(const float* wishdir, float wishspeed);
void MD_Loco_Update(gentity_s* ent);                                    // after every Pmove
// animation (bg_panimate.c, PM_SetAnimFinal).  part: 0 legs, 1 upper body.  true: the clip of the weight mode stays on that part
bool MD_Loco_Keeps(gentity_s* ent, int part, int anim);
float MD_Loco_FirstStep(gentity_s* ent, int from, int anim);              // the frame of a walk or run that goes on from where his feet are. -1: it begins at its start
// A walk whose steps are far too small for how fast he goes (every walk with the saber away: 27 units a second, he goes 64): his legs take the
// longer one of the same character, the arms keep theirs.  Returns that animation, or anim; *phase: how far round its steps are ahead of the other's
float MD_Loco_Pace(gentity_s* ent, int anim, float speed);              // a walk plays as fast as its steps go over the ground
// drawing (cg_players.c)
bool MD_Loco_BodyYaw(centity_s* cent, float* yaw);                      // turns round: the whole body stands at this yaw, nothing may bend it
float MD_Loco_Twist(const centity_s* cent);                             // what is left of the trunk's turn against the legs
bool MD_Loco_LegsYaw(const centity_s* cent, float* yaw);                // stops: the legs stay where he came from
int MD_Loco_Steps(const centity_s* cent);                               // feet that came down since the last call: 1 left, 2 right
bool MD_Loco_OwnsLegs(int ent_num);
bool MD_Loco_Dennis(int ent_num, int anim);                            // a walk, jump or landing of Dennis's has him: nothing is to be changed on it
bool MD_Loco_DennisOn();
int MD_Loco_Down(int ent_num);                                         // the feet that stand in our clip just now: 1 left, 2 right
int MD_Loco_Clip(int ent_num);                                         // which of our clips has the legs, from 1; 0 none
bool MD_Loco_Fades(int ent_num);                                       // one of our clips is being faded out of his legs just now
float MD_Loco_Lag(int ent_num);                                        // units a second he goes faster than the steps of the clip (0: it keeps up)
// He comes to a stand in one of our clips, or has just done so (2 Jan 2027: every stop ended in one and the same stance of the capture, and
// his own of the game is another one: the last steps go to where his own stance has the feet)
struct MD_Arrival
{
	bool on = false;                                                     // the clip has the legs still
	bool still = false;                                                  // but nothing moves in it any more
	int end = 0, stand = 0, glas = 0;                                    // frames of the skeleton file: how the clip ends, his own stance of the game; which file
	float hips = 0, foot[2] = {};                                        // how much of the way from the one to the other he has made by now
	float left = 0;                                                      // on == false: what Ghoul2 still shows of the clip (1 .. 0)
};
bool MD_Loco_Arrives(gentity_s* ent, MD_Arrival* a);
const char* MD_Loco_Nature(gentity_s* ent);                              // whose way of moving he has ("obi", "maul" ...), nullptr: none
void MD_Loco_AddStep(gentity_s* ent, int foot);                         // md_feet.cpp: a foot came down
