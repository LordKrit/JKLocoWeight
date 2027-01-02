/*
===========================================================================
Movie Duels weight mode: the legs in the air (1 Jan 2027), used by md_feet.cpp

Measured on the heroes of Battlefront 2 (2017) in their own jumps: no leg ever hangs.  One is tucked up (the knee 100-130 degrees), the other
half bent, the toes point down.  Just over the floor ("low") the leading leg reaches for it, its foot nearly flat.  Every hero does it
his own way: Maul wide and high, Vader lets both trail and comes down on the heel, Obi-Wan stays compact.

Against the hips (x to his left across them, y back, z up): the ankle from the hip joint in lengths of the leg, where the knee points, how the
foot is turned from flat and forward (rotation vector, degrees).  [0] left, [1] right.
===========================================================================
*/
#pragma once

struct AirLeg { float ankle[3], knee[3], foot[3]; };
struct AirPose { const char* who; AirLeg high[2], low[2]; };
static const AirPose air_poses[] =
{
		{ "ObiWan", { { { -0.08f, -0.08f, -0.82f }, { 0.46f, -0.89f, 0.04f }, { 47, 23, 16 } }, { { -0.03f, -0.11f, -0.64f }, { -0.04f, -0.98f, 0.17f }, { 51, 1, -5 } } },
			{ { { -0.00f, -0.04f, -0.76f }, { 0.45f, -0.89f, 0.05f }, { 55, 19, 17 } }, { { -0.03f, -0.14f, -0.57f }, { -0.15f, -0.96f, 0.24f }, { 52, -3, -10 } } } },
		{ "Maul", { { { 0.12f, -0.18f, -0.51f }, { 0.33f, -0.86f, 0.38f }, { 45, 38, 14 } }, { { 0.01f, 0.24f, -0.41f }, { -0.59f, -0.69f, -0.41f }, { 107, -58, -21 } } },
			{ { { 0.10f, -0.31f, -0.86f }, { 0.39f, -0.85f, 0.35f }, { 32, 25, 19 } }, { { -0.08f, 0.02f, -0.63f }, { -0.52f, -0.85f, 0.04f }, { 54, -17, -8 } } } },
		{ "Vader", { { { -0.09f, 0.59f, -0.66f }, { 0.41f, -0.65f, -0.64f }, { 89, 8, 14 } }, { { -0.06f, 0.46f, -0.74f }, { -0.17f, -0.84f, -0.51f }, { 72, -16, -6 } } },
			{ { { 0.05f, -0.26f, -0.95f }, { 0.49f, -0.83f, 0.25f }, { -33, 3, 27 } }, { { -0.00f, -0.00f, -0.56f }, { -0.29f, -0.96f, 0.00f }, { 26, -1, -3 } } } },
		{ "Luke", { { { -0.12f, 0.18f, -0.72f }, { 0.28f, -0.92f, -0.28f }, { 72, 28, 12 } }, { { -0.07f, -0.02f, -0.54f }, { 0.12f, -0.99f, 0.03f }, { 57, -6, 6 } } },
			{ { { 0.01f, -0.12f, -0.86f }, { 0.48f, -0.87f, 0.12f }, { 24, 24, 22 } }, { { -0.09f, -0.09f, -0.53f }, { 0.32f, -0.94f, 0.11f }, { 48, -5, 21 } } } },
		{ "Anakin", { { { -0.03f, 0.11f, -0.64f }, { 0.34f, -0.92f, -0.17f }, { 67, 12, 10 } }, { { -0.00f, -0.09f, -0.75f }, { -0.12f, -0.98f, 0.12f }, { 61, -17, -11 } } },
			{ { { -0.02f, -0.04f, -0.56f }, { 0.23f, -0.97f, 0.07f }, { 59, 5, 1 } }, { { 0.04f, -0.22f, -0.88f }, { -0.15f, -0.96f, 0.23f }, { 38, -12, -14 } } } },
		{ "Yoda", { { { -0.07f, 0.25f, -0.72f }, { 0.25f, -0.91f, -0.33f }, { 81, 16, 7 } }, { { -0.23f, -0.01f, -0.42f }, { -0.19f, -0.97f, 0.13f }, { 79, 11, -22 } } },
			{ { { 0.01f, -0.17f, -0.86f }, { 0.45f, -0.87f, 0.19f }, { 13, 9, 34 } }, { { -0.15f, -0.30f, -0.53f }, { -0.09f, -0.86f, 0.50f }, { 33, -0, 11 } } } },
		{ "Dooku", { { { -0.04f, 0.15f, -0.63f }, { 0.32f, -0.92f, -0.25f }, { 79, 30, 9 } }, { { -0.03f, -0.07f, -0.76f }, { 0.07f, -0.99f, 0.08f }, { 35, -11, 2 } } },
			{ { { -0.00f, -0.14f, -0.94f }, { 0.35f, -0.92f, 0.14f }, { 27, 17, 18 } }, { { 0.03f, -0.25f, -0.75f }, { 0.11f, -0.94f, 0.32f }, { 21, -13, 7 } } } },
		{ "Palpatine", { { { 0.06f, 0.28f, -0.58f }, { 0.15f, -0.89f, -0.42f }, { 88, 26, 14 } }, { { 0.02f, 0.39f, -0.69f }, { -0.12f, -0.86f, -0.49f }, { 77, -20, -36 } } },
			{ { { 0.09f, -0.38f, -0.86f }, { 0.06f, -0.91f, 0.41f }, { -25, 11, 11 } }, { { 0.05f, -0.03f, -0.64f }, { -0.14f, -0.99f, 0.04f }, { 31, -16, -36 } } } },
		{ "Kylo", { { { -0.12f, 0.06f, -0.68f }, { 0.34f, -0.93f, -0.14f }, { 71, 27, 6 } }, { { -0.02f, -0.18f, -0.48f }, { 0.10f, -0.93f, 0.36f }, { 30, -1, 12 } } },
			{ { { 0.01f, -0.12f, -0.86f }, { 0.48f, -0.87f, 0.12f }, { 26, 19, 17 } }, { { -0.09f, -0.09f, -0.53f }, { 0.32f, -0.94f, 0.11f }, { 49, 2, 28 } } } },
		{ "Rey", { { { -0.16f, 0.50f, -0.44f }, { 0.09f, -0.66f, -0.75f }, { 108, 44, 3 } }, { { -0.14f, -0.11f, -0.62f }, { -0.05f, -0.98f, 0.18f }, { 61, -16, -10 } } },
			{ { { 0.04f, -0.08f, -0.92f }, { 0.35f, -0.93f, 0.10f }, { 35, 22, 15 } }, { { -0.04f, -0.14f, -0.62f }, { 0.10f, -0.98f, 0.20f }, { 27, -14, 7 } } } },
};
// whose jump a character of the weight mode has (md_loco.cpp, Nature), and how he takes the floor: how far his knees give in units after a
// plain jump and after how many seconds he is lowest (measured: Maul 10 cm in 0.10 s, Luke, Anakin and Dooku 14 cm, Vader 6 cm but in 0.23 s, Grievous 30 cm in 0.43 s)
struct AirAs { const char* set; const char* who; float much, give, sink; };
static const AirAs air_as[] = { { "obi", "ObiWan", 1, 4.2f, .12f }, { "jedi", "ObiWan", 1, 4.2f, .12f }, { "ben", "ObiWan", .85f, 3.0f, .20f }, { "qui", "Dooku", 1, 4.4f, .13f }, { "doo", "Dooku", 1, 4.6f, .10f }, { "plag", "Dooku", 1, 3.4f, .18f },
	{ "mace", "Anakin", 1, 4.5f, .13f }, { "ani", "Anakin", 1, 4.7f, .13f }, { "vader", "Vader", 1, 2.3f, .23f }, { "sid1", "Palpatine", 1, 3.0f, .20f }, { "sid3", "Palpatine", 1, 4.0f, .12f }, { "yoda", "Yoda", 1, 2.8f, .18f },
	{ "maul", "Maul", 1, 3.5f, .10f }, { "luke", "Luke", 1, 4.7f, .10f }, { "cal", "Luke", 1, 4.5f, .11f }, { "gal", "Kylo", 1, 4.6f, .13f }, { "ren", "Kylo", 1, 4.6f, .14f }, { "ahs", "Rey", 1, 3.2f, .18f }, { "rey", "Rey", 1, 3.2f, .20f },
	{ "gri", "Anakin", .8f, 7.5f, .35f }, { "gun", "ObiWan", .9f, 4.2f, .14f }, { "bd", "ObiWan", .6f, 2.5f, .08f }, { "sbd", "Vader", .4f, 2.5f, .20f } };
