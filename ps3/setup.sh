# Shared by the commands here. Where the PS3 tools and RPCS3 are.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"; WORK="$ROOT/work"; RES="$WORK/results"
VANA="$HOME/Documents/Codex/2026-12-26/wou/work" # The toolchain of the Vana port. Only read.
export PS3DEV="${PS3DEV:-$VANA/ps3dev}" # Set PS3DEV and RPCS3 yourself on another machine, see docs/getting-started.md.
if [ -d "$VANA/gmp" ]; then export DYLD_LIBRARY_PATH="$VANA/gmp/6.3.0/lib"; fi
APP="${RPCS3:-$HOME/Documents/rpcs3-v0.0.38-18375-7f684270_macos_arm64 2/RPCS3.app}"
TTY="$HOME/Library/Caches/rpcs3/TTY.log"; RLOG="$HOME/Library/Caches/rpcs3/RPCS3.log"
stop(){ echo; echo "STOP $*"; echo "You can close this window."; exit 1; }
[ -x "$PS3DEV/ppu/bin/ppu-g++" ] || stop "the PS3 compiler is not at $PS3DEV"
[ -s "$WORK/maps.txt" ] || stop "work/maps.txt is missing, so there are no maps"
if [ -z "${CONSOLE:-}" ]; then # The commands for the real PS3 do not need it.
  [ -d "$APP" ] || stop "RPCS3 is not at $APP"
  if pgrep -ix rpcs3 >/dev/null; then stop "RPCS3 is open. Close it, then open this again."; fi
else
  # Its address: a file of our own if there is one, or else the one the Vana port uses. One to a line: the PS3 changes between two.
  ADDRESS="$WORK/ps3-address.txt"; [ -s "$ADDRESS" ] || ADDRESS="$VANA/../../i-m-in-the-process-of/work/ps3/address.txt"
  IPS="$(tr -d ' \t\r' < "$ADDRESS" 2>/dev/null | grep .)"; IP="${IPS%%$'\n'*}"
  case "$IP" in 192.168.*|10.*|172.1[6-9].*|172.2[0-9].*|172.3[01].*) ;; *) stop "write the PS3's address on your network into work/ps3-address.txt";; esac
  ID=XIVV00001; THERE="/dev_hdd0/game/$ID/USRDIR"; CONSOLE="$WORK/console"; mkdir -p "$CONSOLE"
  there(){ curl -sI --connect-timeout 8 "ftp://$IP$1" 2>/dev/null | tr -d '\r' | awk '/^Content-Length/{print $2}'; }
  answers(){ curl -sS --connect-timeout 6 --max-time 20 "ftp://$1/dev_hdd0/game/" 2>"$CONSOLE/error.txt"; }
  mine(){ case "$1" in 192.168.*|10.*|172.1[6-9].*|172.2[0-9].*|172.3[01].*) return 0;; esac; return 1; }
  keep(){ IPS="$(echo "$IP"; echo "$IPS" | grep -vxF "$IP")"; echo "$IPS" > "$WORK/ps3-address.txt"; } # The one that answered goes first.
  # Makes sure that $IP is the PS3, or stops and says why not. With your yes it looks through the home network for it:
  # who takes files at all, and among those, who has the viewer or a Vana title. The new address goes to
  # work/ps3-address.txt.
  reach(){ # who gets the lines
    local say="$1" try="" dev="" own="" reply="" n="" found="" one=""
    for try in 1 2 3; do
      for one in $IPS; do mine "$one" && answers "$one" >"$CONSOLE/games.txt" && { IP="$one"; keep; $say "The PS3 answers at $IP."; return 0; }; done; sleep 1
    done
    dev="$(route -n get "$IP" 2>/dev/null | awk '/interface:/{print $2}')"; own="$(ipconfig getifaddr "$dev" 2>/dev/null)"
    $say "Nothing takes a call at $IP: $(nc -z -v -G 3 "$IP" 21 2>&1 | tail -1)"
    $say "This Mac is ${own:-not on a home network} (${dev:-no way there})."
    mine "$own" || { $say "It is not on the PS3's network now. Is the Wi-Fi the right one, or is a VPN on?"; return 1; }
    if [ "${own%.*}" != "${IP%.*}" ]; then $say "That is another network than the PS3's $IP."; fi
    echo; echo "Is the PS3 on, at its main menu? Then its address has probably changed."
    printf "Shall I look for it on your home network, ${own%.*}.1 to .254? It takes a few seconds. (y/n) "; read -r reply
    case "$reply" in y|Y|yes|Yes|YES) ;; *) $say "Not looked for it."; return 1;; esac
    : > "$CONSOLE/open.txt"
    for ((n=1;n<255;n++)); do one="${own%.*}.$n"; [ "$one" = "$own" ] || { nc -z -G 2 "$one" 21 >/dev/null 2>&1 && echo "$one" >> "$CONSOLE/open.txt"; } & done; wait
    while read -r one; do if answers "$one" >"$CONSOLE/games.txt" && grep -q "$ID\|VANA0000" "$CONSOLE/games.txt"; then found="$one"; break; fi; done < "$CONSOLE/open.txt"
    if [ -z "$found" ]; then $say "No PS3 there. $(wc -l < "$CONSOLE/open.txt" | tr -d ' ') others take files, none has the viewer or a Vana title. So the PS3 is off, or webMAN does not run on it."; return 1; fi
    IP="$found"; keep
    $say "Found the PS3 at $IP, and kept that in work/ps3-address.txt."
    return 0
  }
  send(){ curl --connect-timeout 8 --progress-bar -T "$1" "ftp://$IP$2" || return 1; [ "$(there "$2")" = "$(stat -f %z "$1")" ]; }
fi
mkdir -p "$RES"
build(){ (cd "$ROOT/ps3" && TEST_FLAGS="$1" TARGET="$2" bash build.sh) >"$3" 2>&1; }
