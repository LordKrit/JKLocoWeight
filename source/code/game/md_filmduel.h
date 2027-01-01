/*
===========================================================================
Film duels (Krit, Dec 2026, experimental): two fighters play choreography
captured from film footage, in step with each other, so that the blades meet.

g_filmCombat 0  off (default)
             1  fighters who have a form of their own: Mace, Sidious, Dooku,
                Anakin, Vader, Obi-Wan, Qui-Gon, Maul, whatever their model
             2  the same for anybody with one saber or a staff; their form
                comes from their saber style
Forms (they belong to the skeleton, not to a character; all of them share one
time line and the places where the blades meet, so any form fights any other):
  Juyo / Vaapad, Makashi (one hand), Djem So, Soresu, Juyo with the staff,
  Juyo with half a staff. g_filmForm 1-5 chooses yours, 0 by character.
g_filmTwo 1   a second man may join against one: he goes round, looks for his
              opening, and the man in the middle fights them in turn
g_filmStaffBreak 1  a staff can be cut in two when the guard behind it breaks

Console: filmduel            the whole duel, you against your opponent
         filmduel spawn      Mace and Sidious fight it out in front of you
         filmduel fight maul quigon obiwan   the first one alone against the others
                             (mace sidious dooku anakin obiwan quigon maul, me, any NPC)
         filmduel stop
g_filmStrikes 1  (default) you choose every strike: direction key + attack.
              Each strike comes with the answer to it, captured together.
              Parried: the blades meet. Not parried: he is hit.
              0  whole phrases of the film instead
g_filmDamage  what a strike does that nobody parried (30)
The choreography is data: ext_data/filmduel/<name>.fdl
===========================================================================
*/
#pragma once

struct gentity_s;
struct usercmd_s;

void MD_FilmDuel_Frame();                                      // once per game frame, before the entities think
bool MD_FilmDuel_Active(const gentity_s* ent);                 // is he in one now?
gentity_s* MD_FilmDuel_Opponent(const gentity_s* ent);          // the man he fights in it
bool MD_FilmDuel_ClientThink(gentity_s* ent, usercmd_s* ucmd);  // true: the duel moves him, skip his normal think
bool MD_FilmDuel_UseStrikes();                                 // film cuts in the _MACE and _PAL animation sets
bool MD_FilmDuel_IsStrikeAnim(int anim);
void Svcmd_FilmDuel_f();
