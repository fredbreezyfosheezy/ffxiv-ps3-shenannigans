#!/bin/bash
# Runs the viewer without a PS3 and without RPCS3, on an emulated PowerPC, and says what is wrong. On Linux; on the Mac by docker.sh,
# which takes the same words. It uses the packs in work/ and writes to work/desk/ only.
#   check.sh syntax                          compiles in the three ways the commands do, and shows warnings. Seconds.
#   check.sh quick ["MAPS"] [BUTTONS]        the self test and a play-through of every map, without pictures. A minute or two.
#   check.sh test ["MAPS"]                   the self test with its pictures. Slow: some minutes a map.
#   check.sh look MAP YAW PITCH KEYS [SPOT]  one whole picture with everything over it, as work/desk/look/look.png
# MAPS: names out of work/maps.txt in one word, or nothing for all of them. YAW and PITCH in radians, a YAW of -99 leaves it.
# BUTTONS, one after the other: X O S T Q as cross, circle, start, triangle, square, U D L R the arrows, A R1, E select, 2 R2, h lets go
#   of the left stick, f pushes it forward again, . waits. Without them it goes through the menus and two maps.
# KEYS: the same for X O S T U D L R A; . a tenth of a second, ; one, , a thirtieth, p keeps a picture in between (p0.ppm ...),
#   r runs, w walks, s stops, l runs a curve, c turns the view, E goes next to a dodo, G tells how a fight stands, P fills TP, b lifts the shield, K leaves him 3 HP, V begins the guildleve,
#   F holds the eye still, W wanders for ten minutes and says whether there was a floor everywhere.
# Before it, with look: AT=x,z HOUR=14.5 SHADE=0..2 CREASES=1 HIDE=1 ME=n CLASS=n FOE=n LEVE=n AWAY=metres SIDE=radians TURN=radians
# FAST=1 with quick leaves the self test out.
set -e
DESK="$(cd "$(dirname "$0")" && pwd)"; PS3="$DESK/.."; WORK="$(cd "$DESK/../.." && pwd)/work"
KIT="${KIT:-/kit}"; [ -f "$KIT/ppu/include/ppu-types.h" ] || { echo "STOP KIT has to be PSL1GHT's source, https://github.com/ps3dev/PSL1GHT at d39070a"; exit 2; }
CXX=(powerpc64-linux-gnu-g++); link=-static; run=(qemu-ppc64-static)
if ! command -v ${CXX[0]} >/dev/null; then # The same compiler under another name, which is all that Ubuntu has for Apple's chips. Its libm.a is damaged, so not -static there.
  CXX=(powerpc-linux-gnu-g++ -m64); link=; run=(qemu-ppc64-static -L /usr/powerpc-linux-gnu)
fi
for t in "${CXX[0]}" qemu-ppc64-static python3; do command -v $t >/dev/null || { echo "STOP $t is missing. On the Mac use docker.sh"; exit 2; }; done
what="${1:-quick}"; [ $# -eq 0 ] || shift
D="$WORK/desk/$what"; mkdir -p "$D/desk/shim" "$D/run"
cp "$PS3"/*.h "$PS3"/*.cpp "$PS3/data.S" "$D/"; cp "$DESK/desk.cpp" "$D/desk/"
sed 's/__attribute__((mode(SI)))//g' "$KIT/ppu/include/ppu-types.h" > "$D/desk/shim/ppu-types.h"
flags=(-std=gnu++17 -O2 -maltivec '-Dhowmany(a,b)=1' -DFD_SETSIZE=64 -DNFDBITS=64 -Ishim "-I$KIT/ppu/include" "-I$KIT/common/librsxcgc/common")
compile() { (cd "$D/desk" && "${CXX[@]}" "${flags[@]}" $link -w -fpermissive -DSELF_TEST "$@" '-DASSETS="run/"' -o view ../main.cpp desk.cpp) || { echo "STOP it does not compile"; exit 1; }; }
packs() { # MAPS: those, or all of work/maps.txt
  : > "$D/run/maps.txt"; for f in "$D"/run/*.ppm; do [ ! -f "$f" ] || : > "$f"; done
  for f in hero.chr fight.chr sky.sky sea.sky ui.ui; do ln -sf "../../../$f" "$D/run/$f"; done
  for m in ${1:-$(cat "$WORK/maps.txt")}; do
    [ -s "$WORK/$m.zone" ] || { echo "STOP work/$m.zone is missing"; exit 2; }
    echo "$m" >> "$D/run/maps.txt"; for f in "$WORK/$m".*; do ln -sf "../../../$(basename "$f")" "$D/run/$(basename "$f")"; done
  done
}
verdict() { # What must not be there, and what has to be. Pictures are blank on purpose when nothing is drawn.
  local bad; bad="$(grep -aE "DESK wrong|does not fit|is missing|damaged|ends too early|no room|not load|cannot learn|CANNOT|no floor" "$D/log" || true)"
  [ "$1" = blank ] || bad="$bad$(grep -a "BLANK" "$D/log" || true)"
  grep -aE "^VIEW (video memory|characters|end)|: [0-9]+ textures|a fight:|^DESK [0-9]+ things" "$D/log" | cut -c1-200
  [ "$1" != blank ] || echo "(end 4 is right here: nothing is drawn, so its pictures are blank)"
  if [ -z "$bad" ] && grep -aq "^DESK 0 things wrong" "$D/log" && grep -aq "^VIEW end" "$D/log"; then echo "PASS, the log is work/desk/$what/log"
  else echo "$bad" | head -20; echo "FAIL, the log is work/desk/$what/log"; exit 1; fi
}
case "$what" in
  syntax)
    cd "$D/desk"; for v in "" "-DSELF_TEST" "-DREAL_PS3 -DSELF_TEST -DTHEN_FLY"; do for f in ../main.cpp ../rsxutil.cpp; do
      "${CXX[@]}" "${flags[@]}" -Wall -Wextra -Wno-attributes -Wno-unused-parameter -Wno-missing-field-initializers -Wno-psabi -fsyntax-only $v $f; done; done 2>&1 | { grep -E "error|warning" -A3 || echo "PASS no errors and no warnings"; };;
  quick)
    packs "$1"; python3 "$DESK/patch.py" play "$PS3/main.cpp" "$D/main.cpp"; compile -DTHEN_FLY -DPICTURES=3 -DTIMED=1 -DWAYS=${WAYS:-1}
    cd "$D"; [ -z "$2" ] || export DESK_SCRIPT="$2"; DESK_NONE=1 DESK_SLOW=1 "${run[@]}" desk/view > log 2>&1 || true; verdict blank;;
  test)
    packs "$1"; compile -DPICTURES=3 -DTIMED=1 -DWAYS=${WAYS:-1}
    cd "$D"; "${run[@]}" desk/view > log 2>&1 || true; verdict; echo "Look at the pictures too: work/desk/test/run/test-*.ppm";;
  look)
    [ $# -ge 4 ] || { sed -n 2,20p "$DESK/check.sh"; exit 2; }
    packs "$1"; python3 "$DESK/patch.py" look "$PS3/main.cpp" "$D/main.cpp"; compile -DPICTURES=3 -DTIMED=1 -DWAYS=1
    cd "$D"; DESK_WHOLE=1 DESK_EVERY=1 MAP=0 YAW="$2" PITCH="$3" KEYS="$4" SPOT="${5:-}" "${run[@]}" desk/view > log 2>&1 || true
    grep -aE "wrong|LOOK|cannot|does not fit|is missing" log || true
    python3 -c "from PIL import Image; Image.open('run/over.ppm').save('look.png')"; echo "work/desk/look/look.png";;
  *) sed -n 2,20p "$DESK/check.sh"; exit 2;;
esac
