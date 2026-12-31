# For docker.sh: what check.sh needs. PSL1GHT is MIT licensed, and only its headers are used, at the commit the Mac's kit goes up to.
FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends qemu-user-static python3 python3-pil git ca-certificates
# On Apple's chips Ubuntu has no package of the first name. The second is the same compiler, and check.sh knows both.
RUN apt-get install -y --no-install-recommends g++-powerpc64-linux-gnu || apt-get install -y --no-install-recommends g++-multilib-powerpc-linux-gnu
RUN git clone -q --filter=blob:none https://github.com/ps3dev/PSL1GHT.git /kit && git -C /kit checkout -q d39070a
