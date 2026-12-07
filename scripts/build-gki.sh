#!/usr/bin/env bash
# Build a vanilla Android GKI kernel (no KernelSU/SUSFS) for Phase 0 tests.
# Usage:
#   scripts/build-gki.sh [workdir]
# Env:
#   GKI_BRANCH  default: android14-6.1
#   SPL         security patch branch suffix (default: 2026-06, matches device 6.1.172-android14-11)
#               Must be the same or newer than the device's kernel.
#   JOBS        default: nproc
set -euo pipefail

WORK="${1:-$HOME/src/gki}"
GKI_BRANCH="${GKI_BRANCH:-android14-6.1}"
SPL="${SPL:-2026-06}"
JOBS="${JOBS:-$(nproc)}"
BRANCH="common-${GKI_BRANCH}-${SPL}"

mkdir -p "$WORK"
cd "$WORK"

if [ ! -d .repo ]; then
	repo init --depth=1 -u https://android.googlesource.com/kernel/manifest -b "$BRANCH"
fi
repo sync -c --no-tags --no-clone-bundle -j"$JOBS"

tools/bazel build \
	--config=fast \
	--jobs="$JOBS" \
	//common:kernel_aarch64/Image

IMG="$WORK/bazel-bin/common/kernel_aarch64/Image"
[ -f "$IMG" ] || { echo "Image not found" >&2; exit 1; }
echo "branch: $BRANCH"
echo "kernel: $IMG"
strings "$IMG" | grep -m1 'Linux version' || true