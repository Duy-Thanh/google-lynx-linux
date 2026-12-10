#!/usr/bin/env bash
# Build an arm64 kernel and pack a boot image for Pixel 7a (lynx).
# Usage:
#   KSRC=~/src/linux DTB=path/to/gs201-lynx.dtb scripts/build-kernel.sh
# Env:
#   INITRAMFS_DIR  built-in initramfs dir (CONFIG_INITRAMFS_SOURCE), assembled by
#                  scripts/mk-initramfs.sh (default ~/src/initramfs; NO_INITRAMFS=1 skips)
#   AVB_PART_SIZE  boot partition size for the AVB footer (default 67108864 = 64 MiB)
#   AVB_ROLLBACK   rollback index (default: stock CP4A.261205.008.B2 value)
#   AVB_OS_VERSION / AVB_SPL   os_version / security_patch props (default: stock values)
#   KIMG       kernel image to pack: Image.lz4 (default, stock format), Image or Image.gz
#   LLVM       1 (default): build with clang/lld; 0: use CROSS gcc
#   BAUD       console baud (default: 3000000, as set by `fastboot oem uart config`)
#   KSRC       kernel source tree (required)
#   DTB        dtb to pack (required unless SKIP_BOOTIMG=1)
#   OUT        build dir (default: $KSRC/../out-lynx)
#   CROSS      cross prefix (default: aarch64-unknown-linux-gnu-, Gentoo crossdev)
#   DEFCONFIG  default: defconfig
#   HDR        boot image header version (default: 2, verify on device)
#   INITRD     optional initramfs (cpio.gz)
#   SKIP_BOOTIMG=1  only build kernel
set -euo pipefail

: "${KSRC:?set KSRC to kernel source}"
OUT="${OUT:-$KSRC/../out-lynx}"
CROSS="${CROSS:-aarch64-unknown-linux-gnu-}"
LLVM="${LLVM:-1}"   # 1 = build with clang/lld (no cross gcc needed)
DEFCONFIG="${DEFCONFIG:-defconfig}"
HDR="${HDR:-2}"
KIMG="${KIMG:-Image.lz4}"
AVB_PART_SIZE="${AVB_PART_SIZE:-67108864}"
AVB_ROLLBACK="${AVB_ROLLBACK:-1796428800}"
AVB_OS_VERSION="${AVB_OS_VERSION:-17}"
AVB_SPL="${AVB_SPL:-2026-12-05}"
JOBS="${JOBS:-$(nproc)}"

BAUD="${BAUD:-3000000}"
# EARLYCON="" disables earlycon (unset = default)
EARLYCON="${EARLYCON-earlycon=exynos4210,mmio32,0x10A00000}"
CMDLINE="${EARLYCON:+$EARLYCON }console=ttySAC0,${BAUD}n8 clk_ignore_unused panic=5"
CMDLINE="${CMDLINE} ${EXTRA_CMDLINE:-}"

kmake() {
	if [ "$LLVM" = 1 ]; then
		make -C "$KSRC" O="$OUT" ARCH=arm64 LLVM=1 -j"$JOBS" "$@"
	else
		make -C "$KSRC" O="$OUT" ARCH=arm64 CROSS_COMPILE="$CROSS" -j"$JOBS" "$@"
	fi
}

# DEV: (re)assemble the built-in initramfs from the repo before every build
[ "${NO_INITRAMFS:-0}" = 1 ] || "$(dirname "$0")/mk-initramfs.sh"

# DEV: the repo's dts/ is the source of truth; sync it into the kernel tree
DTSDIR="$KSRC/arch/arm64/boot/dts/exynos/google"
for f in "$(dirname "$0")"/../dts/*.dts*; do
	cmp -s "$f" "$DTSDIR/$(basename "$f")" || { cp -v "$f" "$DTSDIR/"; FORCE_DTB=1; }
done
# DEV: kernel/ mirrors the kernel tree (new files only, e.g. clk-gs201.c); sync it too
KOVL="$(dirname "$0")/../kernel"
if [ -d "$KOVL" ]; then
	(cd "$KOVL" && find . -type f) | while read -r f; do
		cmp -s "$KOVL/$f" "$KSRC/$f" || { mkdir -p "$(dirname "$KSRC/$f")"; cp -v "$KOVL/$f" "$KSRC/$f"; }
	done
fi
# the built-in DTB object only .incbin's the dtb; rebuild it when the DTS changed
[ "${FORCE_DTB:-0}" = 1 ] && rm -f "$OUT/drivers/soc/samsung/dev-lynx-dtb.o"

mkdir -p "$OUT"
[ -f "$OUT/.config" ] || kmake "$DEFCONFIG"
# always apply the lynx fragment (a stale .config silently drops new options)
FRAG="$(dirname "$0")/../configs/lynx.config"
if [ -f "$FRAG" ]; then
	ARCH=arm64 "$KSRC/scripts/kconfig/merge_config.sh" -m -O "$OUT" "$OUT/.config" "$FRAG" >/dev/null
	kmake olddefconfig
	# fail loudly if a fragment option did not survive olddefconfig
	grep -E '^(CONFIG_[A-Z0-9_]+=.*|# CONFIG_[A-Z0-9_]+ is not set)$' "$FRAG" | while read -r l; do
		grep -qxF "$l" "$OUT/.config" || echo "WARNING: config not applied: $l" >&2
	done
fi
# dtbs first: the DEV built-in DTB (dev-lynx-dtb.S) .incbin's gs201-lynx.dtb
kmake dtbs
# dev-lynx-dtb.o only .incbin's the dtb; make it follow the dtb just built
[ "$DTB" -nt "$OUT/drivers/soc/samsung/dev-lynx-dtb.o" ] && rm -f "$OUT/drivers/soc/samsung/dev-lynx-dtb.o"
kmake "$KIMG"

echo "kernel: $OUT/arch/arm64/boot/$KIMG ($(stat -c %s "$OUT/arch/arm64/boot/$KIMG") bytes)"
[ "${SKIP_BOOTIMG:-0}" = 1 ] && exit 0

: "${DTB:?set DTB to the dtb to pack}"
command -v mkbootimg >/dev/null || {
	echo "mkbootimg not found (AOSP system/tools/mkbootimg)" >&2
	exit 1
}

args=(
	--header_version "$HDR"
	--kernel "$OUT/arch/arm64/boot/$KIMG"
	--cmdline "$CMDLINE"
	--output "$OUT/boot-lynx.img"
)
[ -n "${INITRD:-}" ] && args+=(--ramdisk "$INITRD")
[ "$HDR" = 2 ] && args+=(--dtb "$DTB")

# the kernel uses the DTB built in via drivers/soc/samsung/dev-lynx-dtb.o; refuse
# to package a kernel whose embedded copy differs from the freshly built DTB
EMB=$(mktemp)
llvm-objcopy -O binary -j .rodata "$OUT/drivers/soc/samsung/dev-lynx-dtb.o" "$EMB"
if ! cmp -s "$EMB" "$DTB"; then
	rm -f "$EMB"
	echo "embedded DTB (dev-lynx-dtb.o) differs from $DTB: rm the .o and rebuild" >&2
	exit 1
fi
rm -f "$EMB"
echo "embedded DTB matches $DTB"

mkbootimg "${args[@]}"

# ABL silently refuses images without an AVB hash footer (see docs/mainline-boot.md)
command -v avbtool >/dev/null || { echo "avbtool not found (AOSP external/avb)" >&2; exit 1; }
avbtool add_hash_footer --image "$OUT/boot-lynx.img" \
	--partition_name boot --partition_size "$AVB_PART_SIZE" \
	--rollback_index "$AVB_ROLLBACK" \
	--prop "com.android.build.boot.os_version:$AVB_OS_VERSION" \
	--prop "com.android.build.boot.security_patch:$AVB_SPL"
echo "boot image: $OUT/boot-lynx.img"
echo "test (no flash):  fastboot boot $OUT/boot-lynx.img"