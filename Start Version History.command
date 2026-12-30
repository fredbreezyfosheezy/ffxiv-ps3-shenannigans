#!/bin/bash
# Starts a history (git) for the code and the notes of this project, on this Mac only. Game data stays out, see .gitignore.
# It shows what would go in and asks before it does anything. Opened again later, it only says how things stand.
cd "$(dirname "$0")" || exit 1
stop(){ echo; echo "STOP $*"; echo "You can close this window."; exit 1; }
git --version >/dev/null 2>&1 || stop "git is not there. macOS offers to install its developer tools now: say yes, and open this again afterwards"
if [ -d .git ] && git rev-parse HEAD >/dev/null 2>&1; then
  echo "There is a history already. The last changes in it:"; git --no-pager log --oneline -8; echo; echo "Changed since then:"; git status --short
  echo; echo "Done. You can close this window."; exit 0
fi
[ -f .gitignore ] && grep -q '^/work/$' .gitignore || stop ".gitignore is missing, and without it the game's files would go in"
try="$(mktemp -d)"; git init -q --bare "$try" || stop "git does not work here"
git --git-dir="$try" --work-tree=. add -A || stop "git cannot read the folder"
git --git-dir="$try" -c core.quotepath=off --work-tree=. ls-files > "$try/list"; n="$(wc -l < "$try/list" | tr -d ' ')"
size="$(tr '\n' '\0' < "$try/list" | xargs -0 du -k | awk '{s+=$1} END {print s}')"
echo "These would go in, $n files with $size KB:"; echo; sed 's/^/  /' "$try/list"
bad="$(grep -E '^work/|^mac/maps/|\.(mov|zone|chr|ppm|DAT|password|env)$' "$try/list")"; rm -rf "$try"
[ -z "$bad" ] || stop "something private is among them: $bad"
[ "$size" -lt 5000 ] || stop "that is more than code and notes should be. Please show this to Claude or Codex"
echo; printf "Start the history with them? Nothing leaves this Mac. (y/n) "; read -r reply
case "$reply" in y|Y|yes|Yes|YES) ;; *) echo "Nothing was changed. You can close this window."; exit 0;; esac
git init -q -b main 2>/dev/null || git init -q
git config user.name >/dev/null || git config user.name "$(id -F 2>/dev/null || id -un)"
git config user.email >/dev/null || git config user.email "$(id -un)@$(hostname -s).local"
git add -A && git commit -q -m "Everything up to December 30, 2026: five maps, people, fights, deep shadows" || stop "git could not write the first entry"
echo; git --no-pager log --oneline -1; echo "Done. You can close this window."
