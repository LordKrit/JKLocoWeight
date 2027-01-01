// Stand-in for source trees without Film Duels (https://github.com/LordKrit/Film_Duels): nobody is in one.
// Leave this file out if your tree has its own md_filmduel.h.
#pragma once

struct gentity_s;
inline bool MD_FilmDuel_Active(const gentity_s*)
{
	return false;
}
