/*
===========================================================================
Movie Duels weight mode: feet that stand (1 Jan 2027).

Works on the finished pose, while drawing. No animation is replaced: the legs of whatever plays are bent so that a
standing foot stays where it came down, and it takes a real step when the body has moved on. Used
  - in saber strikes, transitions, returns, parries and in the stance: step into the strike, step back in the defence
  - in walks, backward and sideways walks: what is left of the sliding is taken out
  - in runs: only the lean of the body into a turn, a start or a stop

  md_weightFeet   1 on, 0 off
  md_weightLean   how far he leans (1 normal, 0 not at all)
  md_weightGrievous   1: General Grievous walks and runs as in Battlefront 2 (md_griev.h: key numbers measured there), 0: his file's animations
===========================================================================
*/
#pragma once

struct gentity_s;
struct centity_s;

bool MD_Feet_Fights(int anim);                                           // a strike, a parry, a stance
void MD_Feet_Pose(centity_s* cent, const float (*axis)[3], const float* origin);      // cg_players.c, after the angles of the spine are set
bool MD_Feet_Grievous(gentity_s* ent);                                   // his legs are moved by md_feet.cpp: no clips of the weight mode for his gaits
float MD_Feet_GrievousPace(const gentity_s* ent, float speed, float cycles);
void MD_Hang_Pose(centity_s* cent, const float (*axis)[3], const float* origin);      // md_belt.cpp: the hilt on the belt
