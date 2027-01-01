#!/bin/bash
# The PS3 viewer in RPCS3, to walk and fly around in. You begin as the character: left stick walks or runs, right stick
# looks around him, R2 brings the view back behind him, L2 held and the right stick goes nearer and further, L1 lets him run on. Next to somebody cross aims at them, and once more it talks to them,
# start opens the menu, triangle the map, square changes to flying and back, select hides everything that lies over the picture.
# Exit Game in the menu quits. What it wrote is in work/results/walk.log afterwards.
cd "$(dirname "$0")" || exit 1
. ps3/setup.sh
new=0; for f in ps3/*.cpp ps3/*.h ps3/*.vcg ps3/*.fcg; do [ "$f" -nt "$WORK/Viewer.elf" ] && new=1; done
if [ $new = 1 ]; then
  echo "Building"; build "" "$WORK/Viewer.elf" "$RES/build.log" || { tail -15 "$RES/build.log"; stop "the build failed (work/results/build.log)"; }
fi
[ -s "$WORK/ui.ui" ] || stop "The interface pack is missing. Rebuild work/ui.ui with tools/ui.py."
echo "Start > Configuration > Stamina enables manual attacks. Alpha HUD is a separate switch."
echo "Confirm a foe, move close and press Cross for each strike. Right chooses a skill."
echo "RPCS3 opens now. The first start prepares the program, which can take a minute."
echo "Leave this window open. It ends by itself when you leave the game in its menu (start, Exit Game)."
mark="$(date +%s)"; rm -f "$RES/walk.log"
open -W -a "$APP" --args --no-gui "$WORK/Viewer.elf"
fresh(){ [ -f "$1" ] && [ "$(stat -f %m "$1")" -ge "$mark" ]; }
fresh "$TTY" && cp "$TTY" "$RES/walk.log"; fresh "$RLOG" && cp "$RLOG" "$RES/walk-rpcs3.log"
echo; grep "^VIEW" "$RES/walk.log" 2>/dev/null | tail -12
echo; echo "Done. You can close this window."
