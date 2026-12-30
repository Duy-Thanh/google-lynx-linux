#!/bin/bash
# DEV: build the modules that dev/rootfs/etc/lynx/boot.sh loads, into DEST.
# usage: boot-modules.sh KSRC OUT DEST
set -euo pipefail
KSRC=$1 OUT=$2 DEST=$3
G=drivers/gpu/drm A=drivers/soc/google P=drivers
KO=($G/drm_exec.ko $G/scheduler/gpu-sched.ko $G/drm_gpuvm.ko $G/panthor/panthor.ko)
for n in $(cat "$(dirname "$0")/boot-modules.list"); do KO+=("$n"); done
make -s -j"$(nproc)" -C "$KSRC" O="$OUT" ARCH=arm64 LLVM=1 "${KO[@]}"
mkdir -p "$DEST"
for k in "${KO[@]}"; do cp "$OUT/$k" "$DEST/"; done
ls "$DEST" | wc -l
