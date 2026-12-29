#!/bin/bash
# mods.sh DEST KO...: build single modules with the current tree
D=~/lynx-ws/build/b1/$1; shift; mkdir -p $D; cd ~/lynx-ws/kernel/mainline
exec 9>/tmp/lynx-build.lock; flock 9
make -s -j$(nproc) O=$HOME/lynx-ws/build/out ARCH=arm64 LLVM=1 "$@" > $D/mods.log 2>&1; echo "mods rc=$?" >> $D/mods.log
for m in "$@"; do cp ~/lynx-ws/build/out/$m $D/ 2>>$D/mods.log; done; echo M_END >> $D/mods.log
