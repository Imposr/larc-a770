#!/bin/bash
# Builds the patched Intel Vulkan driver from the original Mesa source.
#   ./build-driver.sh            result: driver/libvulkan_intel.so
# Needs: curl, meson, ninja, a C/C++ compiler, python with mako, glslang, LLVM/clang with libclc and SPIRV-LLVM-Translator,
# and the development files of libdrm, libxcb, wayland, zstd, expat and libudev.
# Nothing is installed and the system's driver is not touched.
set -euo pipefail
HERE=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P); VERSION=26.3.2; SUM=a517285df253e605b5f5cb3ed600c2b2d44540e32ce46aa118d244bec89b103d
WORK=${WORK:-$HERE/build}; TAR=$WORK/mesa-$VERSION.tar.xz; SRC=$WORK/mesa-$VERSION; OUT=$WORK/out
mkdir -p "$WORK" "$HERE/driver"
[ -f "$TAR" ] || { curl -fL -o "$TAR.part" "https://archive.mesa3d.org/mesa-$VERSION.tar.xz"; mv "$TAR.part" "$TAR"; }
echo "$SUM  $TAR" | sha256sum -c --quiet
if [ ! -f "$SRC/.patched" ]; then
  rm -rf "$SRC"; tar -xJf "$TAR" -C "$WORK"
  for p in "$HERE"/patches/*.patch; do echo "patch: $(basename "$p")"; patch -d "$SRC" -p1 -s --no-backup-if-mismatch < "$p"; done
  touch "$SRC/.patched"
fi
[ -f "$OUT/build.ninja" ] || meson setup "$OUT" "$SRC" --prefix=/opt/larc-a770 -Dlibdir=lib -Dbuildtype=release -Doptimization=2 -Db_ndebug=true \
  -Dvulkan-drivers=intel -Dgallium-drivers= -Dvulkan-layers= -Dplatforms=x11,wayland -Dopengl=false -Dgles1=disabled -Dgles2=disabled \
  -Degl=disabled -Dgbm=disabled -Dglx=disabled -Dintel-rt=enabled -Dllvm=enabled -Dvalgrind=disabled -Dlibunwind=disabled \
  -Dlmsensors=disabled -Dandroid-libbacktrace=disabled -Dvideo-codecs= -Dbuild-tests=false -Dtools= -Dzstd=enabled \
  -Ddisplay-info=disabled
ninja -C "$OUT" ${JOBS:+-j"$JOBS"}
install -m 755 "$OUT/src/intel/vulkan/libvulkan_intel.so" "$HERE/driver/libvulkan_intel.so"; strip --strip-unneeded "$HERE/driver/libvulkan_intel.so"
echo "done: $HERE/driver/libvulkan_intel.so"
