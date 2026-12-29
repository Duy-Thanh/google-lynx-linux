#!/usr/bin/env bash
# Assemble the DEV built-in initramfs directory from the repo (single source of truth).
# Layout produced in $INITRAMFS_DIR:
#   lynx/init     <- dev/initramfs/lynx/init
#   lynx/rd32     <- built from dev/tools/rd32.c (freestanding aarch64)
#   lynx/i2crd    <- built from dev/tools/i2crd.c (freestanding aarch64)
#   lynx/dmlin    <- built from dev/tools/dmlin.c (nolibc, needs KSRC and OUT)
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

# nolibc tools: need the kernel's UAPI headers
HDR="${HDR_DIR:-${OUT:+$OUT/lynx-hdr}}"
for t in dmlin; do
	if [ ! -f "$dst/$t" ] || [ "$REPO/dev/tools/$t.c" -nt "$dst/$t" ]; then
		: "${KSRC:?mk-initramfs: set KSRC and OUT to build $t}" "${HDR:?}"
		[ -d "$HDR/include/linux" ] || make -s -C "$KSRC" O="$OUT" ARCH=arm64 LLVM=1 \
			headers_install INSTALL_HDR_PATH="$HDR" >/dev/null
		"$CLANG" --target=aarch64-linux-gnu -O2 -static -nostdlib -nostdinc -ffreestanding \
			-fno-stack-protector -fuse-ld=lld -isystem "$("$CLANG" -print-resource-dir)/include" \
			-isystem "$HDR/include" -I "$KSRC/tools/include/nolibc" \
			-o "$dst/$t" "$REPO/dev/tools/$t.c"
	fi
done

echo "mk-initramfs: $INITRAMFS_DIR ready:"
ls -l "$dst"