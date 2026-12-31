#!/bin/bash
# Checks the viewer without a PS3: build.sh PSL1GHT FOLDER_WITH_PACKS. MORE=-DTHEN_FLY goes on as the console does. Needs g++-powerpc64-linux-gnu and qemu-user.
set -e; cd "$(dirname "$0")"; P="$1"
mkdir -p shim run; sed 's/__attribute__((mode(SI)))//g' "$P/ppu/include/ppu-types.h" > shim/ppu-types.h
powerpc64-linux-gnu-g++ -std=gnu++17 -O2 -maltivec -static -w -fpermissive -DSELF_TEST ${MORE:-} -DPICTURES=${PICS:-3} -DTIMED=${TIMED:-1} -DWAYS=${WAYS:-1} -DASSETS='"run/"' '-Dhowmany(a,b)=1' -DFD_SETSIZE=64 -DNFDBITS=64 -Ishim -I"$P/ppu/include" -I"$P/common/librsxcgc/common" -o view ../main.cpp desk.cpp
[ -z "$2" ] || cp "$2"/*.zone "$2"/*.ground "$2"/*.chr "$2"/*.sky "$2"/*.seen "$2"/*.walls "$2"/*.lamps "$2"/*.map "$2"/*.ui "$2/maps.txt" run/ 2>/dev/null || true
time qemu-ppc64-static ./view
