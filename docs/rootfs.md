# Root filesystem on UFS

Survey of 2026-12-29, read only.

## Layout

| partition | size | use |
|---|---|---|
| `super` (sda30) | 8136 MiB | Android's logical partitions |
| `userdata` (sda31) | 110 GiB | Android's data, encrypted |
| `modem_b` | 200 MiB | the largest other partition of slot b |

`super` holds three metadata slots. Slot 0 is the one of Android in slot a: its
partitions take 1 to 4708 MiB, there is no snapshot (`-cow`) partition in any slot.
The rest, 4709 to 8136 MiB (about 3.4 GiB), belongs to nobody in that table. The
tables of the other two slots are left over from earlier systems, slot b cannot boot
Android.

## Choices

| | space | Android | drawback |
|---|---|---|---|
| A. free end of `super`, mapped with dm-linear | 3.4 GiB | untouched | an Android OTA or a flashed ROM may write over it |
| B. shrink `userdata`, new GPT partition | tens of GiB | wiped once | changes the GPT |
| C. partitions of slot b | 200 MiB | untouched | too small |

A file inside `userdata` is not possible: its encryption keys are held by Android.

## Booting without a PC

Separate from the rootfs: slot b must start our kernel from `boot_b`. Survey of
2026-12-29, read only: `boot_b` still holds the original kernel, which does not fit
our DTB in `vendor_kernel_boot_b`; that explains the hang of normal boots of slot b.
`devinfo` (version 3.19) has per slot: retry count, unbootable, successful, active,
fastboot_ok (struct in AOSP device/google/gs201 DevInfo.h, offset 48). Now: a = 2
tries, successful; b = 3 tries, active, not successful. `fastboot boot` does not use
up tries. `fastboot set_active b` gives 3 tries again. Android sets "successful" by
writing `devinfo`; we do not write it. Without it slot b should fall back to slot a
after 3 normal boots.

## Steps (choice A)

- R1 done (#214): device mapper built in, `dev/tools/dmlin.c` maps the area read
  only: `dmlin lynxroot /dev/sda30 9644032 7018496 ro` (sectors 9644032 = 4709 MiB
  to the end). Writes to it fail, an area past the end of `super` is refused. Its
  old content is saved on the PC (3.4 GiB, SHA-256 checked on both sides).
- R2 done (#214): first writes to UFS, only through the mapping. `dev/tools/blkpat.c`
  wrote 1 MiB, 256 MiB, then all 3427 MiB (4 s) and read them back without a wrong
  word, also after a reboot. The SHA-256 of everything around it did not change at
  any step: GPT up to the end of Android's part of `super`, the first 4 GiB of
  `userdata`, the end of the disk, and the bootloader LUNs sdb, sdc, sdd.
- R3 done (#215): ext4 `lynxroot`, a copy of the Alpine rootfs. `/lynx/init` maps
  the area given by `lynx.ufsroot=START,LEN` (boot image command line, set by
  `lx build`) and mounts it about 1 s after the kernel starts. If that fails, or if
  `/etc/lynx-ufs` is missing there, it uses the NFS root as before. With the root
  on UFS the export is mounted on `/mnt/pc`, its `var/tmp` also on `/var/tmp`, and
  the phone no longer gives up without a USB host.
  Tested: 4 reboots with 200 files each checked by MD5, a reset with the file
  system mounted (journal recovered, no file lost), the NFS fallback, e2fsck clean.
  Checksums of everything around the area unchanged after mkfs and its discard.
  `lx boot` now remounts read-only before it reboots.
- R4a done: the #215 image is in `boot_b`, slot b starts it on a normal boot, with
  the root on UFS. Each boot uses one try,
  `fastboot set_active b` gives 3 again. Switching to Android and back works, the
  root is intact afterwards. Without a cable it boots and keeps running; USB and the
  export come up when the cable is plugged in later.
  Open: how to keep slot b once the tries are used up.
