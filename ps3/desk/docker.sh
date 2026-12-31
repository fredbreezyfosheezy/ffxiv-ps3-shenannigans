#!/bin/bash
# check.sh on the Mac, in Docker: docker.sh quick "limsa", and whatever else check.sh takes. Docker has to run, as for the Bahamut server.
# The first time it makes an image named ffxiv-ps3-desk, with compilers from Ubuntu and PSL1GHT's headers from GitHub. That takes some minutes.
# The container sees this project only, and has no network.
set -e
DESK="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$DESK/../.." && pwd)"
docker info >/dev/null 2>&1 || { echo "STOP Docker does not answer. Start it as for the Bahamut server (Docker Desktop, or: colima start)"; exit 2; }
docker image inspect ffxiv-ps3-desk >/dev/null 2>&1 || docker build -t ffxiv-ps3-desk ${DOCKER_BUILD:-} - < "$DESK/Dockerfile"
keep=(); for v in AT HOUR SHADE CREASES HIDE ME CLASS FOE LEVE AWAY SIDE TURN FAST WAYS NOWORLD ALONE ARRIVED DESK_REAL; do [ -z "${!v:-}" ] || keep+=(-e "$v=${!v}"); done
exec docker run --rm --network none -u "$(id -u):$(id -g)" -v "$ROOT:/project" -w /project ${keep[@]+"${keep[@]}"} ffxiv-ps3-desk bash ps3/desk/check.sh "$@"
