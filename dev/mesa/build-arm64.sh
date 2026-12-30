#!/bin/bash
# Alpine's Mesa version + Mali-G710 row, installed over /usr on the phone.
# Needs ~/lynx-ws/build/mesa: sysroot/ (Alpine aarch64 -dev packages, incl. X11
# ones for GLX), cross.ini, mesa-$VER/ with 0001-*.patch applied.
VER=${VER:-26.3.2}
W=$HOME/lynx-ws/build/mesa
J=${J:-$(($(nproc) / 2))}
cd $W/mesa-$VER || exit 1

# build-machine helper needed by the cross build
[ -f ../b-native-$VER/build.ninja ] || meson setup ../b-native-$VER -Dplatforms= -Dglx=disabled -Dllvm=disabled \
 -Dgallium-drivers=panfrost -Dvulkan-drivers= -Dtools= -Dmesa-clc=system -Dprecomp-compiler=enabled \
 -Dinstall-precomp-compiler=true -Dbuildtype=release || { echo SETUP_NATIVE_FAIL; exit 1; }
ninja -C ../b-native-$VER -j$J src/panfrost/clc/panfrost_compile || { echo NATIVE_FAIL; exit 1; }
mkdir -p ../hosttools; cp ../b-native-$VER/src/panfrost/clc/panfrost_compile ../hosttools/
export PATH=$W/hosttools:$PATH

[ -f ../b-arm64-$VER/build.ninja ] || meson setup ../b-arm64-$VER --cross-file ../cross.ini \
 --prefix /usr --libdir lib --sysconfdir /etc \
 -Dplatforms=x11,wayland -Dglx=dri -Dopengl=true -Degl=enabled -Dgbm=enabled -Dgles1=enabled -Dgles2=enabled \
 -Dllvm=disabled -Dmesa-clc=system -Dprecomp-compiler=system \
 -Dgallium-drivers=panfrost,softpipe -Dvulkan-drivers=panfrost -Dvideo-codecs= -Dgallium-va=disabled \
 -Dgallium-rusticl=false -Dvalgrind=disabled -Dlibunwind=disabled -Dlmsensors=disabled -Dglvnd=disabled \
 -Dshader-cache=enabled -Dzstd=enabled -Dexpat=enabled -Dxmlconfig=enabled \
 -Dbuildtype=release -Db_ndebug=true || { echo SETUP_FAIL; exit 1; }
ninja -C ../b-arm64-$VER -j$J && rm -rf ../inst-$VER && DESTDIR=$W/inst-$VER meson install -C ../b-arm64-$VER --strip --no-rebuild && echo T_OK
