#!/bin/bash
# Builds the map viewer for your real PS3 and sends it there with webMAN's file server. The first time a package goes to
# /dev_hdd0/packages, which you install on the console with Package Manager. After that only what changed is sent.
# It is a title of its own, "1.23b Map Viewer", and touches neither the Vana titles nor any game. Nothing is installed,
# started or deleted from here. The package holds maps out of your game: keep it to yourself.
cd "$(dirname "$0")" || exit 1
CONSOLE=1; . ps3/setup.sh
export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH" PSL1GHT="$PS3DEV"
CONTENT="UP0001-${ID}_00-0000000000000000"; LOG="$RES/build-console.log"; PKG="$CONSOLE/MapViewer.pkg"; U="$CONSOLE/pkg/USRDIR"; SENT="$CONSOLE/sent.txt"
again(){ stop "$1 (work/results/build-console.log)"; }
sum(){ md5 -q "$1"; }

echo "1/3 Building for the console"
build "-DREAL_PS3 -DSELF_TEST -DTHEN_FLY" "$CONSOLE/Viewer.elf" "$LOG" || { tail -15 "$LOG"; again "the build failed"; }
mkdir -p "$U"
make_self_npdrm "$CONSOLE/Viewer.elf" "$U/EBOOT.BIN" "$CONTENT" >>"$LOG" 2>&1 && [ -s "$U/EBOOT.BIN" ] || again "signing failed"
copy(){ cp -c "$1" "$2" 2>/dev/null || cp "$1" "$2"; } # On APFS a copy like this takes no room.
copy "$WORK/maps.txt" "$U/maps.txt" || stop "no room on the Mac"
files="maps.txt"
while read -r key; do
  [ -n "$key" ] || continue
  [ -s "$WORK/$key.zone" ] || stop "work/$key.zone is missing"
  for f in "$key.zone" "$key.ground" "$key.walls" "$key.seen" "$key.lamps" "$key.map"; do # Only the first has to be there. The others: where one can walk, what one bumps into, what one sees from where, its lamps, and its drawn map.
    [ -s "$WORK/$f" ] || continue
    copy "$WORK/$f" "$U/$f" || stop "no room on the Mac"; files="$files $f"
  done
done < "$WORK/maps.txt"
for f in hero.chr fight.chr sky.sky sea.sky ui.ui music{21,25,53,59,62,66}.ogg effects.pcm; do
  [ -s "$WORK/$f" ] || continue
  copy "$WORK/$f" "$U/$f" || stop "no room on the Mac"; files="$files $f"
done

echo "2/3 Looking for the PS3 at $IP"
reach echo || stop "it is built, but the PS3 does not answer. Is it on, with webMAN running?"
if [ -n "$(there "$THERE/EBOOT.BIN")" ]; then
  echo "3/3 The viewer is installed there. Sending what is new. If it is open on the PS3, quit it first."
  for f in $files EBOOT.BIN; do
    now="$(sum "$U/$f")"
    if [ "$f" != EBOOT.BIN ] && [ "$(there "$THERE/$f")" = "$(stat -f %z "$U/$f")" ] && grep -qx "$f $now" "$SENT" 2>/dev/null; then continue; fi
    echo "    $f"; send "$U/$f" "$THERE/$f" || stop "$f did not arrive whole. Please try again."
    { grep -v "^$f " "$SENT" 2>/dev/null; echo "$f $now"; } > "$SENT.new"; mv -f "$SENT.new" "$SENT"
  done
  echo; echo "Done. Start \"1.23b Map Viewer\" on the PS3."
else
  sfo --title "1.23b Map Viewer" --appid "$ID" -f "$PS3DEV/bin/sfo.xml" "$CONSOLE/pkg/PARAM.SFO" >>"$LOG" 2>&1 || again "PARAM.SFO failed"
  cp -f ps3/icon.png "$CONSOLE/pkg/ICON0.PNG"
  pkg --contentid "$CONTENT" "$CONSOLE/pkg/" "$PKG" >>"$LOG" 2>&1 && [ -s "$PKG" ] || again "packing failed"
  package_finalize "$PKG" >>"$LOG" 2>&1 || again "finalizing failed"
  have="$(find "$CONSOLE/pkg" -type f -exec stat -f %z {} + | awk '{s+=$1}END{print s}')"
  [ "$(stat -f %z "$PKG")" -gt "$have" ] || stop "the package is incomplete"
  echo "3/3 Sending the package, $((have/1048576)) MB"
  send "$PKG" /dev_hdd0/packages/MapViewer.pkg || stop "the copy did not arrive whole. Please try again."
  for f in $files EBOOT.BIN; do echo "$f $(sum "$U/$f")"; done > "$SENT"
  echo; echo "Done. On the PS3, install MapViewer.pkg with Package Manager, then start \"1.23b Map Viewer\"."
fi
echo "It first shows some views and times them, about five minutes. START skips that. Then you can walk around. After that, open"
echo "Get PS3 Results.command here."
echo; echo "You can close this window."
