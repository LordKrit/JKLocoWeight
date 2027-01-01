# JKLocoWeight

Real locomotion for Jedi Knight: Jedi Academy / Movie Duels (single player): characters have weight. They start, brake, turn round and land with their whole body, the standing foot carries them, and they step into a strike. Captured motion plus a foot layer that works on the finished pose.

This is version 3, from LordKrit's own Movie Duels Build 18 (1 January 2027).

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
| **Lean** | by acceleration, and the knees take a landing |

Own moves: Obi-Wan, Anakin, Yoda, Sidious (two), Vader (a fast walk, never a run), Mace, Maul, Plagueis. Everybody else with a saber uses the set that suits his style. Movie Duels' own runs, walks and sprints keep playing; the clips lead into them and out of them. Attack, block and Force come first at any moment.

## Folders

| Folder | What |
| --- | --- |
| [source/](source/) | **The files as they are in LordKrit's build**, whole. New: `md_loco.cpp/.h` (momentum, clips, strikes, jumps), `md_feet.cpp/.h` (feet, steps, lean). `md_modern.cpp/.h` holds `md_weight` itself. `bg_pmove.c`, `bg_panimate.c`, `cg_players.c` and `CMakeLists.txt` have the hooks |
| [patches/](patches/) | The same hooks alone, for a tree of your own |
| [installer/](installer/) | The clips (`install/frames_weight.bin`, `install/md_loco.bin`) and the programs that put them into the skeletons |
| [tools/clips/](tools/clips/) | Everything that makes the clips from the captures: `build.sh` |
| [mocap/](mocap/) | The 42 captures used (CMU, bvh) |
| [tools/test_view/](tools/test_view/), [tools/film/](tools/film/) | Test and preview scripts as used here. Their paths are those of the work machine |
| [tests/](tests/) | Console scripts that play all moves: `exec weight_all_moves` |

## Into a source tree

**LordKrit's version:** copy `source/` over the tree. The three big files also carry hooks of his other add-ons (Cinematic Studio, Film Duels, large maps ...), so they belong to his Build 18 tree and need those files too. To see only the weight mode in them, read `patches/hooks_only.patch`.

**Movie Duels as published** (made and compiled against `7a6d2b5`, 1 January 2027):

```
git apply patches/movie_duels_1_jan_2027.patch
```

then copy `md_loco.cpp/.h` and `md_feet.cpp/.h` from `source/code/game/`, and the two small headers from `patches/standalone/`, into `code/game/`. Do not copy `md_modern.cpp/.h` and `md_filmduel.h` from `source/` in this case: the two small headers stand in for them.

Build `MovieDuels-gamex86_64` as usual.

## The clips

24,755 frames go behind the last frame of the skeleton. Every frame that is there keeps its number, so `animation.cfg` stays as it is. `ext_data/md_loco.bin` tells the game where they begin.

```
cd installer
python add_clips.py _humanoid.gla out/_humanoid.gla out/md_loco.bin
```

Do this for every skeleton that should have them (`_humanoid.gla`, and `pal_f9.gla` / `plag_face9.gla` of [Face9](https://github.com/LordKrit/Face9)). They must all have the same number of frames before. Put the results into a pk3. `clipsw.py <pack.pk3> <out.pk3>` does it for a pack that holds all three.

Clips of other mods may be added behind these later. Without `md_loco.bin` only momentum and the foot layer work.

`1 Install weight mode.bat` is the installer for LordKrit's own folder: it expects `src_build18.zip` one folder up and the files of `source/` in `installer/add/`.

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
| `md_weightRuns 0` | 1 plays the captured runs instead of the game's |
| `md_weightOff ""` | moves given back to the game: `start stop pivot side back turn jump crouch walk swing defense hop land` |
| `md_weightDebug 0` | 1 prints every move |

## Build the clips yourself

```
tools/clips/build.sh <folder with pal_f9.gla and animation.cfg>
```

Linux, g++ and Python 3, about half a minute. The result is byte for byte what lies in `installer/install`. The skeleton is part of the game and not in this repository.

## Good to know

- Tested in the real game (MinGW build, classic renderer): the nine characters, NPC fights, save and load, death, switching off. The patch for the published source was compiled, not played.
- Guns, cutscenes and crouch walking are left to the game. Characters with a skeleton of their own have no clips, only momentum and feet.
- The renderer mixes a part of the last pose into the next one (`r_Ghoul2AnimSmooth`). `md_feet.cpp` switches that off for the moment it reads the pose, otherwise its own correction comes back at it.

## Credits

- Code and tools: LordKrit, GPL v2 like the game source. Movie Duels source: Jacesolaris and the Movie Duels team. Jedi Academy source: Raven Software, OpenJK.
- Captures: Carnegie Mellon University Graphics Lab, mocap.cs.cmu.edu (created with funding from NSF EIA-0196217), bvh conversion by Bruce Hahne. Free for any use, see `mocap/CMU_READMEFIRST.txt`.
- Stances and gaits the moves start from and end in (`tools/clips/stances.tar.xz`), and Vader's walk: animators of Movie Duels (Dennis) and Raven Software.

Not affiliated with Lucasfilm, Disney or Raven Software.
