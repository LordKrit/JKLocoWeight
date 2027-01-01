#!/bin/bash
# Builds the clips of the weight mode from the captures: frames_weight.bin and md_loco.bin.
#   build.sh <folder with pal_f9.gla and animation.cfg (models/players/_humanoid of Movie Duels)> [work folder]
# Needs g++ (C++20), python3, tar with xz and about 400 MB of room. The skeleton is not in this repository: take it from the game.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); GAME=$(cd "$1" && pwd); WORK=${2:-$HERE/work}; STAND=14552   # first frame of BOTH_STAND1
mkdir -p "$WORK"/{c,game2,x/models/players} && cd "$WORK"; ln -sfn "$GAME" x/models/players/_humanoid; G=x/models/players/_humanoid/pal_f9.gla
for t in retarget cast gamepack stock; do g++ -O2 -std=c++20 -o $t "$HERE/$t.cpp"; done
echo "1/4 stances"; tar xf "$HERE/stances.tar.xz"                                                  # poses and gaits of the game the moves start from and end in
IN="$WORK" bash "$HERE/st4.sh"                                                            # the other characters' come straight out of the skeleton
echo "2/4 captures"; for b in "$HERE"/../../mocap/bvh/*.bvh; do ./retarget $G $STAND "$b" c/$(basename "$b" .bvh).clip > /dev/null 2>&1; done
./retarget $G $STAND "$HERE/../../mocap/bvh/143_42.bvh" c/143_42m.clip 0 100000 mirror > /dev/null 2>&1
echo "3/4 moves"; WHO="obi ani mace vader sid1 sid3 yoda maul plag jedi qui doo luke ben gal ahs cal ren rey gri gun bd sbd"; BARE="obi ani mace vader sid3 yoda maul jedi doo ben rey gri"; ALL="$WHO"; mkdir -p $(for w in $WHO $BARE; do echo game2/$w game2/${w}_u; done)
for w in $WHO; do GAME=1 ./cast $G $w game2/$w > game2/$w.log 2>&1; done; for w in $BARE; do GAME=2 ./cast $G $w game2/${w}_u > game2/${w}_u.log 2>&1; ALL="$ALL ${w}_u"; done
echo "4/4 files"; mkdir -p out; DIR=game2 ./gamepack $G out $ALL
python3 -c "import zlib;open('out/frames_weight.bin','wb').write(zlib.compress(open('out/frames.raw','rb').read(),9))"; rm out/frames.raw
echo "ready: $WORK/out/frames_weight.bin, $WORK/out/md_loco.bin. They go into installer/install."
