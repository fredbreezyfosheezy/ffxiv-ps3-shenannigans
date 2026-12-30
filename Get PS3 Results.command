#!/bin/bash
# Brings the viewer's log and its test pictures from your PS3 to work/results/console. Only reads.
cd "$(dirname "$0")" || exit 1
CONSOLE=1; . ps3/setup.sh
TO="$RES/console"; WHY="$TO/why.txt"; mkdir -p "$TO"
say(){ echo "$*" | tee -a "$WHY"; }
: > "$WHY"; say "$(date '+%Y-%m-%d %H:%M:%S') asking the PS3 at $IP"

reach say || stop "the PS3 does not answer. The reason is in work/results/console/why.txt"
grep -q "$ID" "$CONSOLE/games.txt" || { say "But there is no $ID in its games."; stop "the viewer is not installed on it"; }

get(){ curl -sS --connect-timeout 8 "ftp://$IP$THERE/$1" -o "$TO/$1.new" 2>"$TO/error.new" && [ -s "$TO/$1.new" ] && mv -f "$TO/$1.new" "$TO/$1"; }
if ! get view.log; then
  say "The log does not come: $(head -1 "$TO/error.new" 2>/dev/null). This is what lies in the viewer's folder:"
  curl -sS --connect-timeout 8 "ftp://$IP$THERE/" 2>&1 | tee -a "$WHY"
  stop "no log. Please tell Claude, the reason is in work/results/console/why.txt"
fi
cat "$TO/view.log"; n=0; echo
while read -r key; do for s in 1 2 him people sky-06 sky-12 sky-18 sky-00 night turning over-walk over-menu over-desk over-map over-aim over-talk fight; do [ -n "$key" ] && get "test-$key-$s.ppm" && n=$((n+1)); done; done < "$WORK/maps.txt"
say "The log and $n pictures are in work/results/console."
echo; echo "You can close this window."
