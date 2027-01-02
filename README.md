# JKLocoWeight

Real locomotion for Jedi Knight: Jedi Academy / Movie Duels (single player): characters have weight. They start, brake, turn round and land with their whole body, the standing foot carries them, and they step into a strike. Captured motion plus a foot layer that works on the finished pose.

This is version 4, from LordKrit's own Movie Duels Build 18 (1 January 2027).

## What it does

| | |
| --- | --- |
| **Start and stop** | forward, sideways, backward, from the walk, the run and the sprint. Clip, foot and entry frame are picked by where the feet are at that moment |
| **Turns** | turning round in the run (180), a big turn on the spot, change of side. NPCs turn to you the same way |
| **Walk** | forward, backward, sideways: the steps fit the speed, the standing foot stays where it is |
| **Strikes** | he steps into the blow: one foot is lifted and set down, the other holds. Never closer than 46 units to the other man |
| **Defence** | a parry gives way with a step back, a broken guard with a bigger one. On the move it brakes him for a moment |
| **Jumps** | to the side and back they carry him there. Landing keeps most of the speed (the game stops everybody dead at every landing), then he stops on the outer leg, or pushes off to the other side: zigzag |
| **Crouch, jump, running jump** | down, up, take-off and landing |
| **High jumps** | take-off with the whole body, one knee up, he reaches for the floor by the time that is left. Light, middle and deep landing by the depth of the fall, also out of the game's own somersaults |
| **Rolls** | the roll forward is a captured one and carries his speed; with the key held he runs out of it. Off a very deep fall with speed he rolls by himself |
| **Guns** | the legs are ours, arms and aim stay the game's |
| **Walks, jumps** | Dennis's own animations, untouched (`md_weightDennis 1`). A walk ends in itself: slower to the next moment the feet pass each other, then the stance |
| **Grievous** | with gait keys of your own (`md_griev.h`): legs, hips and lean by the phase of his step, as fast as he goes, no foot slides |
| **Saber off** | the hilt goes to the belt, fixed to him and beside the body, and is back in the hand the moment it is switched on |
| **Lean** | by acceleration, and the knees take a landing |

Own moves: Obi-Wan, Anakin, Yoda, Sidious (two), Vader (a fast walk, never a run), Mace, Maul, Plagueis, Dooku, Qui-Gon, Luke, Ben Kenobi, Starkiller, Ahsoka, Cal, Kylo Ren, Rey, Grievous (two and four arms), battle droid, super battle droid, one set for everybody with a gun and one for every other Jedi or civilian. Movie Duels' own runs, walks and sprints keep playing; the clips lead into them and out of them. Attack, block and Force come first at any moment.

## Folders

| Folder | What |
| --- | --- |
| [source/](source/) | **The files as they are in LordKrit's build**, whole. New: `md_loco.cpp/.h` (momentum, clips, strikes, jumps), `md_feet.cpp/.h` (feet, steps, lean), `md_air.h` (legs in the air by character, only with `md_weightDennis 0`), `md_griev.h` (form for Grievous's gait keys, empty here), `md_belt.cpp` (hilt on the belt). `md_modern.cpp/.h` holds `md_weight` itself. `bg_pmove.c`, `bg_panimate.c`, `cg_players.c`, `g_main.c`, `wp_saber.c` and `CMakeLists.txt` have the hooks |
| [patches/](patches/) | The same hooks alone, for a tree of your own |
| [installer/](installer/) | The clips (`install/frames_weight.bin`, `install/md_loco.bin`) and the programs that put them into the skeletons |
| [tools/clips/](tools/clips/) | Everything that makes the clips from the captures: `build.sh` |
| [mocap/](mocap/) | The 47 captures used (CMU, bvh) |
| [tools/test_view/](tools/test_view/), [tools/film/](tools/film/) | Test and preview scripts as used here. Their paths are those of the work machine |
| [tests/](tests/) | Console scripts that play all moves: `exec weight_all_moves` |

## Into a source tree

**LordKrit's version:** copy `source/` over the tree. The three big files also carry hooks of his other add-ons (Cinematic Studio, Film Duels, large maps ...), so they belong to his Build 18 tree and need those files too. To see only the weight mode in them, read `patches/hooks_only.patch`.

**Movie Duels as published** (made and compiled against `7a6d2b5`, 1 January 2027):

```
git apply patches/movie_duels_1_jan_2027.patch
```

then `git apply patches/keep_blend.patch` (new in version 4: the blends back into the game's runs are no longer cut off), then copy `md_loco.cpp/.h` and `md_feet.cpp/.h` from `source/code/game/`, and the two small headers from `patches/standalone/`, into `code/game/`. Do not copy `md_modern.cpp/.h` and `md_filmduel.h` from `source/` in this case: the two small headers stand in for them.

Build `MovieDuels-gamex86_64` as usual.

## The clips

60,621 frames go behind the last frame of the skeleton. Every frame that is there keeps its number, so `animation.cfg` stays as it is. `ext_data/md_loco.bin` tells the game where they begin.

```
cd installer
python add_clips.py _humanoid.gla out/_humanoid.gla out/md_loco.bin
```

Do this for every skeleton that should have them (`_humanoid.gla`, and `pal_f9.gla` / `plag_face9.gla` of [Face9](https://github.com/LordKrit/Face9)). They must all have the same number of frames before. Put the results into a pk3. `clipsw.py <pack.pk3> <out.pk3>` does it for a pack that holds all three.

Clips of other mods may be added behind these later. Without `md_loco.bin` only momentum and the foot layer work.

Skeletons of their own and the ones of the Film Duels hold the clips at another place: `ext_data/md_loco_more.bin` says where (made by `tools/clips/more.py`). `skel.py` makes the pack for Grievous with four arms and the super battle droid, `film4.py` the one for the [Film Duels](https://github.com/LordKrit/Film_Duels): the clips behind their frames, and captured steps in the pauses of a duel (`tools/clips/filmsteps.cpp`).

`1 Install weight mode 4.bat` is the installer for LordKrit's own folder: it expects `src_build18.zip` one folder up and the files of `source/` in `installer/add/`. His build also holds the lightning catch, which is in the [RendMD](https://github.com/LordKrit/RendMD) repository (`md_catch.cpp/.h`); `CMakeLists.txt` names it. The super battle droid's finished skeleton (`sbd.bin`) is not here because it is part of the game; without it `skel.py` leaves him out.

## Console

| | |
| --- | --- |
| `md_weight 1` | 0 off, up to 3 heavier |
| `md_weightMoves 1` | 0 only the momentum, no clips |
| `md_weightStop 0` | 0 short stops, full ones in film mode, 1 always short, 2 always full |
| `md_weightFeet 1` | feet hold and step |
| `md_weightLean 1` | how much he leans |
| `md_weightStep 1` | how far he steps into a strike or back from one |
| `md_weightPace 1` | steps fit the speed: 1 walks, side and back steps, 2 runs as well |
| `md_weightDennis 1` | walks, jumps and landings are the mod's animations as they are; 0 the legs and landings of the fourth pass |
| `md_weightAir 1` | with `md_weightDennis 0`: legs in the air and landings of each character |
| `md_weightGrievous 1` | his gaits by `md_griev.h` |
| `md_hiltDangle 1` | how much a saber swings on the belt: 0 not at all, up to 2 |
| `md_holsterSwing 0` | 1: a holstered saber swings as the renderer has it (`r_holsterPhysics`) |
| `md_saberBelt 1` | saber off = on the belt: 0 never, 1 the player, 2 everybody |
| `md_weightRuns 0` | 1 plays the captured runs instead of the game's |
| `md_weightOff ""` | moves given back to the game: `start stop pivot side back turn jump high roll crouch walk swing defense hop land` |
| `md_weightDebug 0` | 1 prints every move |

## Build the clips yourself

```
tools/clips/build.sh <folder with pal_f9.gla and animation.cfg>
```

Linux, g++ and Python 3, under a minute. The result is byte for byte what lies in `installer/install`. The skeleton is part of the game and not in this repository.

## Good to know

- Tested in the real game (MinGW build, classic renderer): the nine characters of version 3, Dooku, Qui-Gon, Grievous with four arms, a man with a blaster, NPC fights, save and load, death, switching off, and the Film Duels. The other new sets were looked at on the model outside the game, the super battle droid only as bones. The patches for the published source were compiled, not played.
- Cutscenes, crouch walking and rolls to the side and back are left to the game. Droideka and Jabba have no clips.
- The renderer mixes a part of the last pose into the next one (`r_Ghoul2AnimSmooth`). `md_feet.cpp` switches that off for the moment it reads the pose, otherwise its own correction comes back at it.

## Credits

- Code and tools: LordKrit, GPL v2 like the game source. Movie Duels source: Jacesolaris and the Movie Duels team. Jedi Academy source: Raven Software, OpenJK.
- Captures: Carnegie Mellon University Graphics Lab, mocap.cs.cmu.edu (created with funding from NSF EIA-0196217), bvh conversion by Bruce Hahne. Free for any use, see `mocap/CMU_READMEFIRST.txt`.
- Stances and gaits the moves start from and end in (`tools/clips/stances.tar.xz`), and Vader's walk: animators of Movie Duels (Dennis) and Raven Software.

Not affiliated with Lucasfilm, Disney or Raven Software.

## Legs (1 January 2027)
`md_feet.cpp` decides the next step from where both feet stand: weight, turn of the body, whether the way leads across the other leg. Knees follow their feet, shins never pass through each other, and a walk or run out of a strike goes on from the foot that is in front (`MD_Loco_FirstStep`, called in `bg_panimate.c`). `tests/weight_legs.cfg` with `tests/legs.py` counts crossed legs, wrung knees and jumps. The patch for Jace in `patches/` is from before this: take the files in `source/`.

### Straight legs
The people of the captures brake side-on: hips up to 60 degrees round, feet up to 80, and every stop ended in the same low stance. `tools/clips/legfix.h` brings every start, stop, side step, jump and landing back to the way he goes: hips at most about 12 degrees round (26 sideways), knees over the feet, flat soles, standing feet nailed, no splits. `legstat.cpp` prints the numbers before and after. Which stance he takes at the end only the game knows, so `MD_Loco_Arrives` and `md_feet.cpp` bring the last steps there: a foot moves to its place while it is in the air. Grievous with four arms gets clips solved for his own bones (`gri` in `more.py`, `installer/install/gri4.bin`). Tests: `tests/weight_stands.cfg` with `tests/stance.py` (how he stands) and `tests/feet_turn.py` (hips, feet and knees by move).

### Soles and toes
In `_humanoid` a foot that lies flat is rolled 17 degrees against the base pose, so "level" is measured against the foot in `BOTH_STAND1`, never against the base pose (`Sole` in `legfix.h`, `flat` in `more.py`). Rules, after D. Holden, *Inverse Kinematics and Foot Locking* (2026), and J. van den Heuvel and J. Cunliffe, *The Right Foot in the Wrong Place* (Valve, SIGGRAPH 2021):
1. The IK is a small correction on top of the clip. The clip keeps its own foot, only the difference is added.
2. The ball of the foot is what stands still, not the ankle.
3. The lowest point of the foot stays on the floor while it rolls, and no point of it goes below.
4. A foot only changes its place while it is in the air.

Checks: `tools/clips/soles.cpp` (clips), `tests/soles_level.py` (the game).

### Second pass over the feet
- Clips (`legfix.h`): a foot on its way is lifted, the further from both its stands the higher; it slows down before it lands; a foot that has stopped stands flat with its heel down; somebody who does not run or jump always has a foot on the floor; side steps are taller and at most 28 units wide; in the end he stands over both feet.
- Game (`md_feet.cpp`): a foot that stands in our clip is held to its spot in the world by its ball, up to 9 units off the clip, and lets go little by little; no point of the sole goes below the floor, also while two moves blend; one small step when he has stopped and a foot is off its place; the ankle height comes from the skeleton (Grievous 7.3, super battle droid 2.3, all others 4.2).
- Checks: `hover.cpp`, `afloat.cpp`, `bal.cpp` (clips), `tests/feet_lock.py`, `feet_pop.py`, `feet_end2.py`, `feet_pass.py` (the game, one character, `md_weightDebug 6`).

### Third pass: steps as DICE's heroes make them
Measure: the hero animations of Star Wars Battlefront II (2017), read out of a Source `.mdl` conversion with `tools/reference` (the reader only, none of the animations are here). The conversion holds no walks, runs, starts or stops and its timing is not reliable, so only poses were taken: 105 steps in strikes, 80 in emotes, standing feet of ten heroes.

| per leg length | DICE | before | now |
|---|---|---|---|
| a turning foot is lifted | .05 of the step | .09 | .06 |
| heel first, turning on the spot | 25 degrees | 0 | 25 |
| the foot lands at | -3 degrees | up to -45 (walk stop) | about -8 |
| knee against the toes, side steps | 9 inside | 15 outside | 5 outside at most |
| hips between the feet at the landing, strikes | .50 | .43 | .50 |

- Clips: the last block of `legfix.h` (heel, lift, landing). `gsteps.cpp` measures the clips, `tests/feet_steps.py` the game, both like `bsteps.cpp`.
- One move into the next (`md_feet.cpp`): what was added to feet and hips in the last picture stays and runs out, a foot on its way keeps its speed (after D. Bollo, *High Performance Animation in Gears of War 4*, SIGGRAPH 2017), a foot leaves the floor slowly, no leg swings faster than 420 units a second. Worst jump of a foot in one picture, seven characters: 8.0-15.2 units before, 4.5-9.9 now. `tests/feet_jumps.py`.
- `MD_Loco_Lag`: where he goes faster than the clip can step, the next foot lands further ahead.
- `cg_players.c`: the game's turn in place waits until a clip of ours has faded out (`MD_Loco_Fades`).

### Fourth pass: jumps, the walk without the saber, the belt
Measure: the player jumps, landings and walks of each hero in Star Wars Battlefront II (2017), the real clips with their own timing this time. Only the numbers are here, none of the clips.

| | DICE | the game before |
|---|---|---|
| knees in the air | one leg 100-130 degrees, the other half bent, toes down | both hang |
| just over the floor | the leading leg reaches, its foot nearly flat | feet hang by the toes |
| knees give at the landing | Maul 10 cm in .10 s, Luke 14 / .07, Anakin 14 / .13, Dooku 14 / .10, Vader 6 / .23, Yoda 8 / .20, Rey 9 / .23, Grievous 30 / .43 | one dip for all |
| walk: feet from the way / knee from the foot / toes up at the heel strike | 0-18 / within 10 / 30-37 degrees | saber on: the same. Saber off: steps for 27-34 units a second at a pace of 126 |

- `md_air.h`, `md_feet.cpp`: two leg poses per hero (high, and low over the floor), blended by the distance to the floor and the speed. Plain jumps, falls and noclip only: flips, strikes and wall moves keep their legs.
- (The longer legs for the walk without the saber, `MD_Loco_LegsAs`, are gone again with the fifth pass.)
- `md_belt.cpp`: with the saber off the game kept the hilt in the hand, in some stances inside the body. `wp_saber.c`: every long staff hangs beside the leg, and a saber without a holster place in its .sab gets one.
- Hooks alone: `patches/jumps_and_belt.patch`, on top of `source/` of the pass before. `tools/clips/walks.cpp` measures the steps of the game's own walks, `tests/weight_belt.cfg` plays belt and jump.
- The installer also puts a small pack with Maul's belt texture into LordKrit's game; it is made from Movie Duels' skins and not here.

### Fifth pass: the mod's own walks and jumps, Grievous, hilts (2 January 2027)
- `md_weightDennis`: no clip, no pace and no foot correction on walks (forward, back, to the side), jumps and landings. `S_WEND` in `md_loco.cpp` ends a walk in the walk that plays.
- **Two hilts in the body after playing Grievous, a bug of the mod:** with four arms he has two more hilts that only `g_grievous.c` knows, by the tag they hang on. After a change of the player's model they stayed, and the same number is another tag on the new body. `Strays` in `md_belt.cpp` takes them off, out of saved games too. To see it without the fix: `playermodel md_grievous`, `saberattackcycle`, `playermodel md_maul`.
- **Holstered saber:** the renderers swing and push whatever hangs on a hip or back tag. `G_HolsterFixed` (`wp_saber.c`) hangs the hilt on the bone instead, and `MD_Belt_Clear` reads the meshes of man and hilt once and moves it outward until it lies on him.
- **Grievous:** `md_griev.h` has the form of the keys but no keys. Those in LordKrit's build were sampled from a game he owns and are not published.
- Strikes out of a stop: the feet went up to 16 units in one picture because the offset was measured against an animation that had just changed. It is measured from where the foot was seen last now. Worst in the same test: 6.8.
- Hooks alone: `patches/walks_and_hilts.patch`, on top of `jumps_and_belt.patch`.

### A saber that hangs on the belt (2 January 2027)
- **The fifth pass had a mistake:** bones of `_humanoid` carry a scale of 0.64, tags do not. A hilt hung on the pelvis bone was drawn a third too small and out of place. `MD_Belt_Sized` takes the size of the bone out again. Anybody who bolts something to a bone of a Ghoul2 model meets this.
- `MD_Hang_Make` (`md_belt.cpp`): looks up once, on the model as it stands, where the body ends at the height of the belt, hangs the hilt there by a knob near its upper end and leans it out until it lies on him. The knob of Count Dooku's hilt is the one on the model (as the clip on the film prop).
- `MD_Hang_Pose` (called in `CG_Player` after `MD_Feet_Pose`): a damped weight on a string, driven by how the clip speeds up and slows down; the thigh takes it along. About 6 degrees to either side when walking.
