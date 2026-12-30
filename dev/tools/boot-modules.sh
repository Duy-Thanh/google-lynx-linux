#!/bin/bash
# DEV: build the modules that the lynx-* services load, into
# DEST/lib/modules/<release>/ with the modprobe index.
# usage: boot-modules.sh KSRC OUT DEST
set -euo pipefail
KSRC=$1 OUT=$2 DEST=$3
G=drivers/gpu/drm A=drivers/soc/google P=drivers
KO=($G/drm_exec.ko $G/scheduler/gpu-sched.ko $G/drm_gpuvm.ko $G/panthor/panthor.ko)
for n in $(cat "$(dirname "$0")/boot-modules.list"); do KO+=("$n"); done
make -s -j"$(nproc)" -C "$KSRC" O="$OUT" ARCH=arm64 LLVM=1 "${KO[@]}"
REL=$(cat "$OUT/include/config/kernel.release")
D=$DEST/lib/modules/$REL
rm -rf "$D"
for k in "${KO[@]}"; do
	install -D -m 644 "$OUT/$k" "$D/kernel/$k"
	"${STRIP:-llvm-strip}" --strip-debug "$D/kernel/$k"
done
[ ! -f "$OUT/modules.builtin" ] || cp "$OUT/modules.builtin" "$OUT/modules.builtin.modinfo" "$D/"
# -e -F: report symbols that neither the kernel nor these modules provide
depmod -e -F "$OUT/System.map" -b "$DEST" "$REL"
echo "$REL: ${#KO[@]} modules, $(du -sh "$D" | cut -f1)"
