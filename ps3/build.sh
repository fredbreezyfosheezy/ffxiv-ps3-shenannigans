#!/bin/bash
# Builds the viewer: TARGET=/where/Viewer.elf TEST_FLAGS="-DSELF_TEST" bash build.sh
# PS3DEV has to point at a PSL1GHT toolchain. The commands in the project's folder see to that.
set -eu
cd "$(dirname "$0")"
export PSL1GHT="$PS3DEV" PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
for f in map near dome cloud cast post move ui glow; do rsx-cgc -profile rsx_vp -bin -o $f-vertex.bin $f.vcg; done
for f in plain edged map near portrait nearedged nearlayered dome cloud cast small soft lens crease lay move ui glow; do rsx-cgc -profile rsx_fp -bin -o $f-fragment.bin $f.fcg; done
# Those for the world once more with its shadows, with the lamps, and with both. shade.fcg and lamp.fcg go before the others then.
# And those for what is far away with a cheaper look at the shadows, which is called thin.
with() { # NAME FILES WITH...
  local name=$1 files=$2 flags=""; shift 2
  for w in "$@"; do flags="$flags -D$w"; done
  for f in $files; do
    case $f in *.vcg) rsx-cgc -profile rsx_vp $flags -bin -o ${f%.vcg}-$name-vertex.bin $f;; *)
      cat shade.fcg lamp.fcg $f > with.cg
      rsx-cgc -profile rsx_fp $flags -bin -o ${f%.fcg}-$name-fragment.bin with.cg;; esac
  done
}
far="plain.fcg edged.fcg map.fcg" near="near.fcg portrait.fcg nearedged.fcg nearlayered.fcg"
with shade "map.vcg near.vcg $far $near" SHADE
with lamp "map.vcg near.vcg $far $near" LAMP
with both "map.vcg near.vcg $far $near" SHADE LAMP
with thin "$far" SHADE THIN
with boththin "$far" SHADE LAMP THIN
# The finer shadows, by themselves and with the lamps. They look the same to the corners.
with rich "$far $near" SHADE RICH
with whole "$far $near" SHADE LAMP RICH
with richthin "$far" SHADE RICH THIN
with wholethin "$far" SHADE LAMP RICH THIN
# What a console's RSX does not take in one step.
python3 split.py {map,near,dome,cloud,cast,post,move,ui,glow,map-shade,near-shade,map-lamp,near-lamp,map-both,near-both}-vertex.bin
ppu-g++ -DVIEW_AUDIO -I"$PS3DEV/portlibs/ppu/include" -L"$PS3DEV/portlibs/ppu/lib" ${TEST_FLAGS:-} -mcpu=cell -std=gnu++17 -O2 -Wall -Wno-attributes -I"$PS3DEV/ppu/include" main.cpp rsxutil.cpp data.S -L"$PS3DEV/ppu/lib" -lvorbisfile -lvorbis -logg -laudio -lsysmodule -lrsx -lgcm_sys -lio -lsysutil -lrt -llv2 -lm -o "$TARGET"
ppu-strip "$TARGET"
sprxlinker "$TARGET"
