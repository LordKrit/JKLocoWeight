// How General Grievous moves, by the phase of his step, used by md_feet.cpp (md_weightGrievous).
// This is the form only.  The keys in LordKrit's build were sampled from a game he owns and are not published; without them Grievous keeps the
// animations of his own file.  To have gaits here: fill the three tables from your own clips and set G_HAS to true.
// Lengths in leg lengths (hip to ankle), angles in degrees.  Model space: x his left, y backward, z up over the ankle of a standing foot.
// A key: hips x y z, hips turned, hips tilted; left leg: ankle x y z, turn of the foot from flat and forward (axis * angle), where the knee
// points x y z; right leg the same; how much the left and the right foot stand (0 .. 1).  Key 0: the left foot passes the right one.
#pragma once
enum { G_STAND, G_WALK_F, G_RUN_F, G_SPRINT, G_WALK_B, G_RUN_B, G_WALK_L, G_RUN_L, G_WALK_R, G_RUN_R, G_KINDS };
constexpr int G_KEYS = 16;
constexpr bool G_HAS = false;
static const float g_lean[G_KINDS] = {};                                 // how far the trunk hangs forward
static const float g_stride[G_KINDS] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }; // a whole step, left and right
static const float g_key[G_KINDS][G_KEYS][25] = {};
