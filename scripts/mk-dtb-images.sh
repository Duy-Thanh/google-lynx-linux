#!/usr/bin/env bash
# Pack our DTB the way ABL expects it. Only writes files, never flashes.
#   vendor_kernel_boot-lynx.img  vendor ramdisk of $VKB (unchanged) + gs201-lynx-dev.dtb
#   dtbo-lynx.img                one empty overlay for board 0x30506 rev 0x10000 (MP 1.0)
# Env: WS, OUT, VKB (image to take the vendor ramdisk from)
set -euo pipefail
export PATH="$HOME/.local/bin:$PATH"

WS="${WS:-$HOME/lynx-ws}"
OUT="${OUT:-$WS/build/out}"
REPO="$(cd "$(dirname "$0")/.." && pwd)"
VKB="${VKB:-$WS/firmware/slot-backup-20261228/vendor_kernel_boot_b.img}"
MKB="$WS/tools/mkbootimg"
MKDTBO="$WS/kernel/downstream/prebuilts/kernel-build-tools/linux-x86/bin/mkdtboimg"
DTC="$OUT/scripts/dtc/dtc"
DTB="$OUT/arch/arm64/boot/dts/exynos/google/gs201-lynx-dev.dtb"
AVB_ROLLBACK="${AVB_ROLLBACK:-1796428800}"

T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
"$DTC" -q -@ -I dts -O dtb -o "$T/ov.dtbo" "$REPO/dev/dts/gs201-lynx-abl.dtso"
"$OUT/scripts/dtc/fdtoverlay" -i "$DTB" -o "$T/merged.dtb" "$T/ov.dtbo"   # must apply

python3 "$MKB/unpack_bootimg.py" --boot_img "$VKB" --out "$T/vkb" > /dev/null
python3 "$MKB/mkbootimg.py" --header_version 4 --pagesize 0x800 --base 0 \
	--kernel_offset 0x10008000 --ramdisk_offset 0x11000000 \
	--tags_offset 0x10000100 --dtb_offset 0x11f00000 --vendor_cmdline '' \
	--dtb "$DTB" --ramdisk_type 1 --ramdisk_name '' \
	--vendor_ramdisk_fragment "$T/vkb/vendor_ramdisk00" \
	--vendor_boot "$OUT/vendor_kernel_boot-lynx.img"
"$MKDTBO" create "$OUT/dtbo-lynx.img" --page_size=4096 \
	--id=0x30506 --rev=0x10000 "$T/ov.dtbo"

avbtool add_hash_footer --image "$OUT/vendor_kernel_boot-lynx.img" \
	--partition_name vendor_kernel_boot --partition_size 67108864 \
	--rollback_index "$AVB_ROLLBACK"
avbtool add_hash_footer --image "$OUT/dtbo-lynx.img" \
	--partition_name dtbo --partition_size 16777216 \
	--rollback_index "$AVB_ROLLBACK"

# read both images back
python3 "$MKB/unpack_bootimg.py" --boot_img "$OUT/vendor_kernel_boot-lynx.img" --out "$T/chk" > /dev/null
cmp "$T/chk/dtb" "$DTB"
cmp "$T/chk/vendor_ramdisk00" "$T/vkb/vendor_ramdisk00"
"$MKDTBO" dump "$OUT/dtbo-lynx.img" | grep -E "dt_entry_count|id =|rev ="
echo "ok: $OUT/vendor_kernel_boot-lynx.img $OUT/dtbo-lynx.img"
