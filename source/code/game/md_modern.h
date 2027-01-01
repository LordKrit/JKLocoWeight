/*
===========================================================================
Movie Duels "Modern" animation and gameplay layer (Krit, Dec 2026).

Everything here runs after the game's own animation and movement code and is
switched off by md_animMode 0 (Legacy), so the original behaviour stays
available unchanged. See docs: "MD Next-Gen Animation & Gameplay Overhaul".

Phase 1:
  - Full-body taunts that face forward (md_tauntFullBody)
  - Foot placement on stairs/slopes (md_footIK)
  - Character weight / momentum (md_weight)
===========================================================================
*/
#pragma once

struct gentity_s;
struct centity_s;
struct pmove_t;

// Cvars (registered on first use; game and cgame share this DLL in SP).
bool MD_Modern();                       // md_animMode >= 1
bool MD_TauntFullBodyOn();
bool MD_FootIKOn();
float MD_WeightAmount();                // md_weight (0 = off, 1 = default)

// Taunts
bool MD_IsFullBodyTaunt(int anim);
void MD_TauntFullBody(gentity_s* ent);  // after a taunt was set on the torso
bool MD_TauntHoldForward(const centity_s* cent);

// Weight
float MD_CharacterWeight(const gentity_s* ent); // 1 = normal human
float MD_AccelScale(const gentity_s* ent, bool on_ground);
float MD_FrictionScale(const gentity_s* ent, bool on_ground);

// Foot placement: may lower origin[2] (pelvis drop) and bends the legs.
void MD_FootPlacement(centity_s* cent, const float angles[3], float origin[3]);
