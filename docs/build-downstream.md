# Building the downstream lynx kernel

Source: `repo init --depth=1 -u https://android.googlesource.com/kernel/manifest -b android-gs-lynx-6.1-android16`
then `repo sync -c --no-tags --no-clone-bundle -j8`.

`build_lynx.sh` wraps:

    tools/bazel run --config=stamp --config=lynx //private/devices/google/lynx:gs201_lynx_dist

Arguments to `build_lynx.sh` go to the dist binary, not Bazel. To pass Bazel
flags (e.g. `--jobs=3`), call `tools/bazel run` directly with the flags
before the target.

Host used: 4 cores, ~19 GB free before build (record actual usage below).

Relevant flags (from `private/devices/google/common/device.bazelrc`):
- Defaults use internal-only prebuilts (`androidbuildinternal.googleapis.com`), which 404 publicly.
- Build fully from source with:
  `--config=no_download_gki_fips140 --use_prebuilt_gki=false --use_signed_prebuilts=false`
  (both prebuilt flags must be off; same as the `testing`/`aosp_staging` configs).

The `dist` target packages `system_dlkm` and the GKI boot image, which still
depend on internal `gki_prebuilts` even when building GKI from source. For
Phase 0 build only the kernel and vendor modules:

    tools/bazel build <flags above> \
        //private/devices/google/lynx:kernel \
        //private/devices/google/lynx:kernel_modules_install

## Decision
Pixel's public Kleaf config cannot build without internal GKI artifacts.
Use the GKI design instead:
- Kernel: `android14-6.1` GKI `Image` built from `kernel/common`
  (Duy-Thanh/GKI_KernelSU_SUSFS), same or newer KMI than the factory kernel.
- Vendor modules: extracted from the matching factory image
  (`vendor_kernel_boot.img`, `vendor_dlkm`).
- Test with `fastboot boot` only.

## Vanilla GKI (Phase 0)
Device kernel (CalyxOS): `6.1.172-android14-11` = `android14-6.1-2026-06_r21`, KMI generation 11.
Build with `scripts/build-gki.sh` (branch `common-android14-6.1-2026-06`), no KernelSU/SUSFS.

## Results
| Date | Flags | Time | Disk used (out + bazel cache) | Result |
|------|-------|------|-------------------------------|--------|
| 2026-12-07 | `--jobs=3` | 12 s | - | FAIL: prebuilt GKI download 404 (`fips140.ko`, build 11690398); need to build GKI from source |
| 2026-12-07 | `--config=no_download_gki_fips140 --jobs=3` | 20 s | - | FAIL: prebuilt GKI (build 13202960) artifacts 404 |
| 2026-12-07 | + `--use_prebuilt_gki=false` | 3 s | - | FAIL: still fetches `gki_prebuilts` (system_dlkm.modules.load 404); flag alone is not enough |
| 2026-12-07 | + `--use_signed_prebuilts=false` | 4 s | - | FAIL: `@gki_prebuilts//system_dlkm.modules.load` still fetched (hard reference, not flag-gated) |
| 2026-12-07 | `:kernel` + `KLEAF_DOWNLOAD_BUILD_NUMBER_MAP=` | 2 s | - | FAIL: lynx `:kernel` always bases on `@gki_prebuilts` (needs `vmlinux.symvers`); public tree cannot build without internal artifacts |
