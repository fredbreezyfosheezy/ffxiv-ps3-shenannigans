#!/bin/bash
# Builds the PS3 map viewer and lets it draw two spots of every map in RPCS3. It closes by itself.
# Offline: no server, no sign-in. Results are in work/results. For this run only, RPCS3 gets ps3/rpcs3.yml: your settings
# with "Write Color Buffers" on, because the test cannot read its own pictures back without it.
cd "$(dirname "$0")" || exit 1
. ps3/setup.sh
SUM="$RES/summary.txt"; OUT="$RES/test-tty.log"; HDD="$HOME/Library/Application Support/rpcs3/dev_hdd0/tmp"
say(){ echo "$*" | tee -a "$SUM"; }
: > "$SUM"; say "PS3 map viewer test $(date '+%Y-%m-%d %H:%M:%S')"
echo "1/2 Building"
build "-DSELF_TEST" "$WORK/ViewerTest.elf" "$RES/build-test.log" || { tail -15 "$RES/build-test.log"; say "FAIL build (results/build-test.log)"; stop "the build failed"; }
build "" "$WORK/Viewer.elf" "$RES/build.log" || { say "FAIL build (results/build.log)"; stop "the build failed"; }
say "PASS both programs built"
echo "2/2 Drawing in RPCS3. The first start prepares the program, which can take a minute."
fresh(){ [ -f "$1" ] && [ "$(stat -f %m "$1")" -ge "$2" ]; }
broken(){ fresh "$RLOG" "$1" && grep -aq "Thread terminated due to fatal error\|Access violation" "$RLOG"; }
# Now and then RPCS3 loses one of its own threads while it prepares a new program and then stands still. The copy that
# was started here is closed then and started again, unless the test had begun.
for try in 1 2 3; do
  : > "$OUT"; why=""; last=-1; still=0; mark="$(date +%s)"
  open -W -a "$APP" --args --no-gui --config "$ROOT/ps3/rpcs3.yml" "$WORK/ViewerTest.elf" & opener=$!
  while kill -0 "$opener" 2>/dev/null; do
    sleep 2
    size=0; if fresh "$TTY" "$mark"; then size="$(stat -f %z "$TTY")"; fi
    if [ "$size" = "$last" ]; then still=$((still+2)); else still=0; last="$size"; fi
    if broken "$mark"; then sleep 4; why="RPCS3 lost a thread"; elif [ "$still" -ge 180 ]; then why="nothing happened for three minutes"; fi
    if [ -n "$why" ]; then
      kill -0 "$opener" 2>/dev/null || { why=""; break; }
      cp "$RLOG" "$RES/rpcs3.log" 2>/dev/null
      pid="$(pgrep -nix rpcs3)"; if [ -n "$pid" ]; then kill "$pid" 2>/dev/null; sleep 4; kill -9 "$pid" 2>/dev/null; fi
      break
    fi
  done
  wait "$opener" 2>/dev/null
  if fresh "$TTY" "$mark"; then cp "$TTY" "$OUT"; fi
  if fresh "$RLOG" "$mark"; then cp "$RLOG" "$RES/rpcs3.log"; fi
  if [ -z "$why" ] || grep -q "^VIEW" "$OUT"; then break; fi
  say "NOTE $why before the test began, try $try of 3"
done
[ -z "$why" ] || say "NOTE $why (results/rpcs3.log)"
grep "^VIEW" "$OUT" | tee -a "$SUM"
for f in "$WORK"/test-*.ppm "$HDD"/test-*.ppm; do [ -f "$f" ] && fresh "$f" "$mark" && mv -f "$f" "$RES/"; done
n="$(ls "$RES"/test-*.ppm 2>/dev/null | wc -l | tr -d ' ')"
if grep -q "^VIEW end 0" "$OUT" && [ "$n" -gt 0 ]; then say "PASS drew $n pictures, in work/results"; open "$RES"; elif grep -q "^VIEW BLANK" "$OUT"; then say "FAIL blank pictures: $(grep -c "^VIEW BLANK" "$OUT") of $n"
elif grep -q "^VIEW end" "$OUT"; then say "FAIL the test ended with something missing: $(grep -m1 "does not fit\|is missing\|damaged\|too early\|no room" "$OUT" || grep -m1 "^VIEW end" "$OUT")"
else say "FAIL the test did not reach its end"; fi
echo; echo "Done. You can close this window. Fly in PS3 Viewer.command starts the viewer to play with."
