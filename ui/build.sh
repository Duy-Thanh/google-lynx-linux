#!/bin/sh
# Cross-build lynx-ui for the phone (aarch64-musl, dynamic) on the PC.
# Needs the Alpine sysroot also used for Mesa (dev/mesa/build-arm64.sh).
set -e
W=$HOME/lynx-ws/build/ui
S=$HOME/lynx-ws/build/mesa/sysroot
mkdir -p $W
cat > $W/cc <<EOC
#!/bin/sh
exec /usr/lib/llvm/23/bin/clang --target=aarch64-alpine-linux-musl --sysroot=$S --gcc-toolchain=$S/usr \
  -fuse-ld=lld --rtlib=libgcc --unwindlib=libgcc -Wno-unused-command-line-argument "\$@"
EOC
chmod +x $W/cc
export CARGO_TARGET_DIR=$W/target
export CARGO_TARGET_AARCH64_UNKNOWN_LINUX_MUSL_LINKER=$W/cc
export CARGO_TARGET_AARCH64_UNKNOWN_LINUX_MUSL_RUSTFLAGS="-C target-feature=-crt-static -C link-self-contained=no -C strip=symbols"
export CC_aarch64_unknown_linux_musl=$W/cc
export PKG_CONFIG_ALLOW_CROSS=1 PKG_CONFIG_SYSROOT_DIR=$S PKG_CONFIG_LIBDIR=$S/usr/lib/pkgconfig:$S/usr/share/pkgconfig
cd "$(dirname "$0")"
exec cargo build --release --target aarch64-unknown-linux-musl "$@"
