#!/bin/bash
# Mesa 26.2.7 + G710 for the phone, installed to /opt/mesa-g710
cd ~/lynx-ws/build/mesa || exit 1
while pgrep -x ninja >/dev/null; do sleep 2; done
mkdir -p hosttools; cp b-native/src/panfrost/clc/panfrost_compile hosttools/ || exit 1
export PATH=$PWD/hosttools:$PATH
cd mesa-26.2.7
[ -f ../b-arm64/build.ninja ] || meson setup ../b-arm64 --cross-file ../cross.ini --prefix /opt/mesa-g710 --libdir lib \
 -Dplatforms=wayland -Dglx=disabled -Dllvm=disabled -Dmesa-clc=system -Dprecomp-compiler=system \
 -Dgallium-drivers=panfrost,softpipe -Dvulkan-drivers=panfrost -Dvideo-codecs= -Dvalgrind=disabled -Dlibunwind=disabled \
 -Dgallium-va=disabled -Dgallium-rusticl=false -Dlmsensors=disabled -Dglvnd=disabled -Degl=enabled -Dgbm=enabled \
 -Dgles1=disabled -Dgles2=enabled -Dbuildtype=release || { echo SETUP_FAIL; exit 1; }
ninja -C ../b-arm64 -j4 && rm -rf ../inst && DESTDIR=$HOME/lynx-ws/build/mesa/inst meson install -C ../b-arm64 --strip --no-rebuild && echo T_OK
echo T_END
