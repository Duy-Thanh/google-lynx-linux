#!/usr/bin/env bash
# Assemble the DEV built-in initramfs directory from the repo (single source of truth).
# Layout produced in $INITRAMFS_DIR:
#   lynx/init     <- dev/initramfs/lynx/init
#   lynx/rd32     <- built from dev/tools/rd32.c (freestanding aarch64)
#   lynx/i2crd    <- built from dev/tools/i2crd.c (freestanding aarch64)
#   lynx/rebootto <- built from dev/tools/rebootto.c (freestanding aarch64)
#   lynx/busybox  <- $BUSYBOX (static aarch64 busybox, not tracked in git)
# CONFIG_INITRAMFS_SOURCE must point to $INITRAMFS_DIR.
set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
INITRAMFS_DIR="${INITRAMFS_DIR:-$HOME/src/initramfs}"
BUSYBOX="${BUSYBOX:-$REPO/dev/initramfs/lynx/busybox}"
CLANG="${CLANG:-clang}"

dst="$INITRAMFS_DIR/lynx"
mkdir -p "$dst"

# busybox: static aarch64
[ -f "$BUSYBOX" ] || { echo "mk-initramfs: busybox not found: $BUSYBOX (set BUSYBOX=)" >&2; exit 1; }
file -b "$BUSYBOX" | grep -qE 'ARM aarch64.*(statically linked|static-pie linked)' || {
	echo "mk-initramfs: $BUSYBOX is not a static aarch64 binary: $(file -b "$BUSYBOX")" >&2; exit 1; }
cmp -s "$BUSYBOX" "$dst/busybox" || install -m 755 "$BUSYBOX" "$dst/busybox"

# init: from the repo
cmp -s "$REPO/dev/initramfs/lynx/init" "$dst/init" || \
	install -m 755 "$REPO/dev/initramfs/lynx/init" "$dst/init"

# freestanding DEV tools: rebuild only when the source is newer
for t in rd32 i2crd rebootto; do
	if [ ! -f "$dst/$t" ] || [ "$REPO/dev/tools/$t.c" -nt "$dst/$t" ]; then
		"$CLANG" --target=aarch64-linux-gnu -O2 -static -nostdlib -ffreestanding \
			-fno-stack-protector -fno-builtin -fuse-ld=lld -Wl,-e,_start \
			-o "$dst/$t" "$REPO/dev/tools/$t.c"
	fi
done

echo "mk-initramfs: $INITRAMFS_DIR ready:"
ls -l "$dst"