#!/usr/bin/env bash
# Build the macOS release so it runs on macOS 15, not only on the Mac that built it: the
# sibling of tools/release_build_oldbase.sh, which does the same for Linux and glibc.
#
# WHY IT EXISTS. Clang targets the macOS it runs on unless told otherwise. Case Zero's first
# v1.2.0 package was stamped for macOS 27.3 throughout while its Info.plist promised 13.0.
# Every check passed, because every check ran on the build machine. Two things go wrong on
# an older Mac: `__builtin_available` guards are compiled away as always true, and the C++
# headers call library functions that system does not have.
#
# So everything linked is built here with one floor: SDL2, the LGPL ffmpeg, the Vulkan
# loader (Homebrew's is built for the current macOS only), and XenonRecomp's static
# libraries, then the runtime. The linker says when an object is newer than the target;
# that is a failure here and not a warning. MoltenVK (12.0) and DXC (15.0) are prebuilt.
# DXC's is why the floor is 15.0: lowering it needs a DXC built for less.
#
# Usage:  tools/release_build_macos.sh            build what is missing, build, package
#         CW_CLEAN_DEPS=1 tools/...               rebuild the dependencies too
#   XENON_ROOT / XENOS_ROOT / XLIVE_ROOT / XLIVE_LAUNCHER_ROOT   default ~/GithubRepo/<name>
#   CW_PPC_DIR                                    the generated code, default ppc/
#   CW_JOBS                                       parallel jobs, default one per core
#   CW_MACOS_MIN                                  the floor, default 15.0
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
fail() { echo "FAIL: $*" >&2; exit 1; }
[ "$(uname -sm)" = "Darwin arm64" ] || fail "this script runs on an Apple Silicon Mac"

export MACOSX_DEPLOYMENT_TARGET=${CW_MACOS_MIN:-15.0}
MIN=$MACOSX_DEPLOYMENT_TARGET
TP=$ROOT/thirdparty/macos
WORK=$TP/work
JOBS=${CW_JOBS:-$(sysctl -n hw.ncpu)}
PPC=${CW_PPC_DIR:-$ROOT/ppc}
XENON_ROOT=${XENON_ROOT:-$HOME/GithubRepo/XenonRecomp}
XENOS_ROOT=${XENOS_ROOT:-$HOME/GithubRepo/XenosRecomp}
XLIVE_ROOT=${XLIVE_ROOT:-$HOME/GithubRepo/XenonLive}
XLIVE_LAUNCHER_ROOT=${XLIVE_LAUNCHER_ROOT:-$HOME/GithubRepo/XenonLive_Launcher}
for d in "$XENON_ROOT/XenonUtils" "$XENOS_ROOT/XenosRecomp" "$XLIVE_ROOT/client" "$XLIVE_LAUNCHER_ROOT/overlay"; do
    [ -d "$d" ] || fail "no $d (see the usage above for the variable that moves it)"
done
[ -f "$PPC/ppc_recomp.0.cpp" ] || fail "no generated code in $PPC: run XenonRecomp first (CLAUDE.md, Commands)"
[ -z "${CW_CLEAN_DEPS:-}" ] || rm -rf "$TP"
mkdir -p "$WORK"

# The builder's folders and account name must not be in what players download. The compiler
# writes them wherever code uses __FILE__. The packager checks the result.
MAP="-ffile-prefix-map=$ROOT/= -ffile-prefix-map=$HOME/="
export CFLAGS="$MAP ${CFLAGS:-}" CXXFLAGS="$MAP ${CXXFLAGS:-}"

# $1 = file name, $2 = URL, $3 = sha256
fetch() {
    [ -f "$WORK/$1" ] || { curl -fsSL --retry 3 -o "$WORK/$1.part" "$2" && mv "$WORK/$1.part" "$WORK/$1"; }
    echo "$3  $WORK/$1" | shasum -a 256 -c - >/dev/null || fail "$1 is not the file this script was written for"
}
quiet() { "$@" > "$WORK/step.log" 2>&1 || { tail -30 "$WORK/step.log"; fail "$*"; }; }
minos() { otool -l "$1" | awk '/ minos /{print $2; exit}'; }
have() { [ -f "$1" ] && [ "$(minos "$1")" = "$MIN" ]; }

if ! have "$TP/sdl2/lib/libSDL2-2.0.0.dylib"; then
    echo "==> SDL2 2.32.10"
    fetch SDL2-2.32.10.tar.gz \
        https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10.tar.gz \
        5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165
    rm -rf "$WORK/SDL2-2.32.10" "$WORK/sdl2-build" "$TP/sdl2"
    tar xf "$WORK/SDL2-2.32.10.tar.gz" -C "$WORK"
    quiet cmake -S "$WORK/SDL2-2.32.10" -B "$WORK/sdl2-build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$TP/sdl2" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF
    quiet cmake --build "$WORK/sdl2-build" -j"$JOBS"
    quiet cmake --install "$WORK/sdl2-build"
fi

if ! have "$TP/ffmpeg-lgpl/lib/libavcodec.62.dylib"; then
    echo "==> ffmpeg 8.1.2 (LGPL, xma1 + xma2 only)"
    fetch ffmpeg-8.1.2.tar.xz https://ffmpeg.org/releases/ffmpeg-8.1.2.tar.xz \
        464beb5e7bf0c311e68b45ae2f04e9cc2af88851abb4082231742a74d97b524c
    rm -rf "$WORK/ffmpeg-8.1.2" "$WORK/ffmpeg-build" "$TP/ffmpeg-lgpl"
    tar xf "$WORK/ffmpeg-8.1.2.tar.xz" -C "$WORK"
    mkdir -p "$WORK/ffmpeg-build"
    # The flags of tools/build_ffmpeg_lgpl.sh, which says what each is for.
    (cd "$WORK/ffmpeg-build" && quiet "$WORK/ffmpeg-8.1.2/configure" --prefix="$TP/ffmpeg-lgpl" \
        --enable-shared --disable-static --disable-everything --disable-autodetect \
        --disable-programs --disable-doc --disable-avdevice --disable-avformat --disable-avfilter \
        --disable-swscale --disable-swresample --disable-network --disable-iconv \
        --enable-decoder=xma1,xma2 --disable-gpl --disable-nonfree --disable-version3
     grep -qE '^#define CONFIG_(GPL|NONFREE) 1' config.h && fail "this ffmpeg is GPL or non-free"
     # ffmpeg keeps its configure line as text, with the install folder in it.
     sed -i '' "/FFMPEG_CONFIGURATION/s|$ROOT/||g" config.h
     quiet make -j"$JOBS"
     quiet make install)
fi

# Tarballs and not clones, so that they have a checksum. These are the ones Homebrew's
# vulkan-loader and vulkan-headers formulas pin for the same release.
LOADER=vulkan-sdk-1.4.363.0
if ! have "$TP/vulkan/lib/libvulkan.1.dylib"; then
    echo "==> the Vulkan loader, $LOADER"
    for r in Vulkan-Headers:4a078be12bef21cfebc09d878b77a63cff9d68f899254a0b00d0e37ef73e7f7e \
             Vulkan-Loader:941eff558fc74f248745fb7df367640cf89a8457f216dae498a74ae14b6ba6f7; do
        n=${r%%:*}
        fetch "$n-$LOADER.tar.gz" "https://github.com/KhronosGroup/$n/archive/refs/tags/$LOADER.tar.gz" "${r#*:}"
        rm -rf "${WORK:?}/$n"
        mkdir "$WORK/$n"
        tar xf "$WORK/$n-$LOADER.tar.gz" -C "$WORK/$n" --strip-components 1
    done
    rm -rf "$WORK/headers-build" "$WORK/loader-build" "$TP/vulkan"
    quiet cmake -S "$WORK/Vulkan-Headers" -B "$WORK/headers-build" -G Ninja -DCMAKE_INSTALL_PREFIX="$TP/vulkan"
    quiet cmake --install "$WORK/headers-build"
    quiet cmake -S "$WORK/Vulkan-Loader" -B "$WORK/loader-build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$TP/vulkan" -DVULKAN_HEADERS_INSTALL_DIR="$TP/vulkan" -DBUILD_TESTS=OFF \
        -DSYSCONFDIR=/etc
    quiet cmake --build "$WORK/loader-build" -j"$JOBS"
    quiet cmake --install "$WORK/loader-build"
fi

echo "==> XenonRecomp's static libraries"
XB=$TP/xenon-build
quiet cmake -S "$XENON_ROOT" -B "$XB" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET="$MIN"
quiet cmake --build "$XB" -j"$JOBS" --target XenonUtils fmt xxhash

BUILD=$ROOT/runtime/build-release-macos
echo "==> the runtime, for macOS $MIN"
quiet cmake -S "$ROOT/runtime" -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$MIN" -DCW_PPC_DIR="$PPC" \
    -DXENON_ROOT="$XENON_ROOT" -DXENON_BUILD="$XB" -DXENOS_ROOT="$XENOS_ROOT" -DXLIVE_ROOT="$XLIVE_ROOT" \
    -DXLIVE_LAUNCHER_ROOT="$XLIVE_LAUNCHER_ROOT" -DCW_XLIVE_OVERLAY=ON \
    -DCW_FFMPEG_PREFIX="$TP/ffmpeg-lgpl" -DCW_SDL2_PREFIX="$TP/sdl2" -DCMAKE_PREFIX_PATH="$TP/vulkan" \
    -DVulkan_LIBRARY="$TP/vulkan/lib/libvulkan.dylib" -DVulkan_INCLUDE_DIR="$TP/vulkan/include" \
    -DCW_BUNDLE_RPATH=OFF -DCW_SPLIT_DEBUG=OFF
grep 'Case West Recomp Forward' "$WORK/step.log"
grep -q 'XenonLive overlay: on' "$WORK/step.log" || fail "the overlay did not configure on"
rm -f "$BUILD/cw_runtime"     # so the link, and what the linker says, happens every time
cmake --build "$BUILD" -j"$JOBS" --target cw_runtime > "$WORK/runtime.log" 2>&1 || { tail -30 "$WORK/runtime.log"; fail "the runtime did not build"; }
if grep -E "built for newer" "$WORK/runtime.log"; then fail "something linked is newer than macOS $MIN"; fi

CW_MACOS_MIN=$MIN CW_FFMPEG_PREFIX=$TP/ffmpeg-lgpl CW_SDL2_PREFIX=$TP/sdl2 \
CW_VULKAN_LIB=$TP/vulkan/lib/libvulkan.1.dylib CW_FFMPEG_TARBALL=$WORK/ffmpeg-8.1.2.tar.xz \
XENOS_ROOT=$XENOS_ROOT "$ROOT/tools/release_package_macos.sh" "$BUILD"
