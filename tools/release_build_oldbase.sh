#!/usr/bin/env bash
# Build the Linux release on the OLD BASE, so the artifact's glibc floor is the base's and
# not this machine's (docs/release-plan.md E.2 / §9.2 item 3, part 104).
#
# Everything the artifact links is built INSIDE the container: SDL2 and the LGPL ffmpeg
# (their host-built copies under thirdparty/ carry this machine's 2.43 and would raise the
# floor straight back), then the runtime, then the packaging — the packaging too, because
# tools/release_package_linux.sh bundles what `ldd` resolves, and an `ldd` run on the host
# would resolve libstdc++ to the host's GLIBCXX_3.4.35 / glibc-2.43 copy and ship that.
#
# The repository is mounted at ITS OWN ABSOLUTE PATH inside the container. Not a
# convenience: the build embeds RPATHs to thirdparty/oldbase/{sdl2,ffmpeg-lgpl}, and the
# packaging script's `ldd` must resolve them to the same files on either side; a different
# mount point would resolve them to nothing (or, on the host, to the wrong library).
#
# THE IDENTITY GATE MOVES INSIDE TOO. tools/release_text_identity.sh proves the build TYPE
# is a null by comparing .text between a RelWithDebInfo and a Release build of the same
# toolchain. Across toolchains it cannot hold — jammy's clang 15 and the dev box's clang 22
# generate different code for the same -O2, as clang-cl on Windows already does — so the
# matched RelWithDebInfo build is made here, with the same compiler, and the gate is run on
# that pair. The compiler change itself is a real code-generation change, stated as such in
# the release record; it is the same class of change the Windows leg has always carried.
#
# WHAT ccache DOES TO THAT GATE. The image compiles through ccache, so the matched build
# mostly links objects the release build made. A hit needs the same compiler, flags and
# source, so a flag that drifts between the two still misses, compiles and fails the gate.
# What it no longer shows is that compiling twice gives the same bytes. CCACHE_DISABLE=1
# in front of the command compiles everything again.
#
# Usage:  tools/release_build_oldbase.sh              build image if needed, build, package
#         tools/release_build_oldbase.sh --shell      an interactive shell in the image
#         CW_OLDBASE_SKIP_DEPS=1 ...                  reuse thirdparty/oldbase/{sdl2,ffmpeg-lgpl}
set -euo pipefail

fail() { echo "FAIL: $*" >&2; exit 1; }
ROOT=$(cd "$(dirname "$0")/.." && pwd)
# podman, or Docker where that is what the machine has (a Mac).
# shellcheck source=tools/release/container.sh
. "$ROOT/tools/release/container.sh"
IMAGE=${CW_OLDBASE_IMAGE:-cw-oldbase:jammy-2}
OB=$ROOT/thirdparty/oldbase
DXC_SRC=${CW_DXC_LIB:-$HOME/GithubRepo/XenosRecomp/thirdparty/dxc-bin/lib/x64/libdxcompiler.so}
# XenosRecomp's translator is compiled INTO the runtime (release D.2), so the checkout is
# mounted read-only at its own path and named to CMake explicitly — the CMakeLists
# default derives it from $HOME, which is the throwaway one inside the container.
XENOS_ROOT=${XENOS_ROOT:-$HOME/GithubRepo/XenosRecomp}
[ -f "$XENOS_ROOT/XenosRecomp/shader_recompiler.cpp" ] || fail "no XenosRecomp checkout at $XENOS_ROOT (set XENOS_ROOT)"
# XenonRecomp: the runtime links its XenonUtils (the XEX loader), fmt and xxHash as static
# libraries out of a BUILD TREE. The host's build tree was compiled by the host's clang
# against the host's glibc headers, so those objects are rebuilt inside the container
# into thirdparty/oldbase/xenon-build — three targets, not the recompiler.
XENON_ROOT=${XENON_ROOT:-$HOME/GithubRepo/XenonRecomp}
[ -f "$XENON_ROOT/XenonUtils/ppc_context.h" ] || fail "no XenonRecomp checkout at $XENON_ROOT (set XENON_ROOT)"
# XenonLive (co-op, the account, achievements): libxlive is built from the sibling
# checkout and its HTTPS is libcurl. The curl is STATIC, with a static OpenSSL, built
# in the container the way the XenonLive launcher's release builds it — distributions
# disagree about libcurl's symbol versioning (Debian's is versioned, Fedora's is not),
# so a dynamic one linked on either side fails on the other. A static OpenSSL knows no
# CA directory but the build machine's; the launcher names the system bundle through
# XLIVE_CA_FILE when it starts the game, and CURL_CA_FALLBACK covers a bare launch.
XLIVE_ROOT=${XLIVE_ROOT:-$HOME/GithubRepo/XenonLive}
[ -f "$XLIVE_ROOT/client/CMakeLists.txt" ] || fail "no XenonLive checkout at $XLIVE_ROOT (set XLIVE_ROOT)"
CURL_VERSION=8.14.1
CURL_SHA256=f4619a1e2474c4bbfedc88a7c2191209c8334b48fa1f4e53fd584cc12e9120dd
# The in-game overlay (Shift+Tab) comes from the launcher checkout's overlay/ and its
# vendored Dear ImGui; without the mount the CMake default falls to OFF silently
# (v1.1.0's first artifacts were built exactly so), hence REQUIRED here.
XLIVE_LAUNCHER_ROOT=${XLIVE_LAUNCHER_ROOT:-$HOME/GithubRepo/XenonLive_Launcher}
[ -f "$XLIVE_LAUNCHER_ROOT/overlay/CMakeLists.txt" ] || fail "no XenonLive_Launcher checkout at $XLIVE_LAUNCHER_ROOT (set XLIVE_LAUNCHER_ROOT) — the overlay comes from it"

[ -f "$DXC_SRC" ] || fail "no libdxcompiler.so at $DXC_SRC (set CW_DXC_LIB)"
[ -d "$ROOT/ppc" ] || fail "no ppc/ — regenerate the recompiled tree first (CLAUDE.md, Commands)"

cw_container_init
cw_oldbase_image "$IMAGE" "$ROOT"
mkdir -p "$OB/work"
if [ ! -f "$OB/curl/lib/libcurl.a" ]; then
    if [ ! -f "$OB/work/curl-$CURL_VERSION.tar.xz" ]; then
        curl -fsSL -o "$OB/work/curl-$CURL_VERSION.tar.xz" "https://curl.se/download/curl-$CURL_VERSION.tar.xz"
    fi
    [ "$(cw_sha256 "$OB/work/curl-$CURL_VERSION.tar.xz")" = "$CURL_SHA256" ] || fail "curl tarball checksum"
fi

mkdir -p "$OB/work/sdl2" "$OB/work/ffmpeg"
# The source tarballs the host scripts already fetched, so the container needs no network
# for them (it still has network; this is so a rebuild is byte-for-byte the same source).
[ -f /var/tmp/cw-sdl2-build/SDL2-2.32.10.tar.gz ] && cp -n /var/tmp/cw-sdl2-build/SDL2-2.32.10.tar.gz "$OB/work/sdl2/" || true
[ -f /var/tmp/cw-ffmpeg-build/ffmpeg-8.1.2.tar.xz ] && cp -n /var/tmp/cw-ffmpeg-build/ffmpeg-8.1.2.tar.xz "$OB/work/ffmpeg/" || true

# A throwaway HOME: the runtime's caches and the packaging script's $HOME-relative
# defaults must not touch the real one from inside the container. TAR_OPTIONS: the
# container's root is this user, but a tarball's recorded owners map through the subuid
# range, so a `tar xf` run as container root produced a source tree the HOST user could
# not read (`podman unshare rm -rf` is the way to delete one if it happens again).
HOMEDIR=$OB/home
mkdir -p "$HOMEDIR"

# ONE version string for BOTH configures (runtime/CMakeLists.txt explains why): computed
# on the host, before the container starts, so a tree that changes mid-build cannot make
# the release and matched configures bake different strings, which would fail the identity
# gate for a reason that is not code generation.
CW_GAME_VERSION=$(git -C "$ROOT" describe --tags --always --dirty 2>/dev/null || echo dev)
export CW_GAME_VERSION
echo "==> game version for bug reports: $CW_GAME_VERSION"

RUN=("${CW_RUN[@]}" --rm -i
     -e CW_GAME_VERSION="$CW_GAME_VERSION" -e CW_BUILDER_HOME="$HOME"
     -v "$ROOT:$ROOT:Z"
     -v "$DXC_SRC:/opt/dxc/libdxcompiler.so:ro,Z"
     -v "$XENOS_ROOT:$XENOS_ROOT:ro,Z"
     -v "$XENON_ROOT:$XENON_ROOT:ro,Z"
     -v "$XLIVE_ROOT:$XLIVE_ROOT:ro,Z"
     -v "$XLIVE_LAUNCHER_ROOT:$XLIVE_LAUNCHER_ROOT:ro,Z"
     -e XENOS_ROOT="$XENOS_ROOT" -e XENON_ROOT="$XENON_ROOT" -e XLIVE_ROOT="$XLIVE_ROOT"
     -e XLIVE_LAUNCHER_ROOT="$XLIVE_LAUNCHER_ROOT"
     -e CURL_VERSION="$CURL_VERSION"
     -e HOME="$HOMEDIR" -e CW_DXC_LIB=/opt/dxc/libdxcompiler.so
     -e CW_SDL2_WORK="$OB/work/sdl2" -e CW_FFMPEG_WORK="$OB/work/ffmpeg"
     -e CW_SDL2_PREFIX="$OB/sdl2" -e CW_FFMPEG_PREFIX="$OB/ffmpeg-lgpl"
     -e CW_OLDBASE_SKIP_DEPS="${CW_OLDBASE_SKIP_DEPS:-}"
     ${CCACHE_DISABLE:+-e CCACHE_DISABLE="$CCACHE_DISABLE"}
     -e TAR_OPTIONS=--no-same-owner
     # THE VARIANT SWITCHES (the Steam Deck artifact). Every one is empty on a normal
     # release build, and an empty value reproduces the desktop artifact exactly — the
     # variant adds a path, it does not change this one. CW_BUILD_TAG keeps the two
     # variants' build trees apart so a Deck build cannot clobber the desktop one's
     # .text and quietly invalidate its identity gate.
     -e CW_DECK="${CW_DECK:-}"
     -e CW_BUILD_TAG="${CW_BUILD_TAG:-}"
     -e CW_PKG_SUFFIX="${CW_PKG_SUFFIX:-}"
     -e CW_PKG_TARGZ="${CW_PKG_TARGZ:-}"
     -e CW_PKG_NO_LAUNCHER="${CW_PKG_NO_LAUNCHER:-}"
     -e CW_PKG_SYSTEM_CXX="${CW_PKG_SYSTEM_CXX:-}"
     -e CW_PKG_README="${CW_PKG_README:-}"
     -e CW_PKG_OUT="${CW_PKG_OUT:-}"
     -e CW_PKG_EXTRA_DEFAULTS="${CW_PKG_EXTRA_DEFAULTS:-}"
     -e CW_OLDBASE_INSIDE=1)
# In a git worktree the history is outside $ROOT, and without it `git describe` fails in
# the container and the game's log names no commit. Read-only; a normal checkout adds nothing.
GITDIR=$(cd "$ROOT" && cd "$(git rev-parse --git-common-dir 2>/dev/null || echo .)" && pwd)
case $GITDIR/ in "$ROOT"/*) ;; *) RUN+=(-v "$GITDIR:$GITDIR:ro,z") ;; esac
RUN+=(-w "$ROOT" "$IMAGE")

if [ "${1:-}" = "--shell" ]; then
    exec "${RUN[@]/-i/-it}" bash
fi

"${RUN[@]}" bash -s <<'IN'
set -euo pipefail
echo "==> inside $(. /etc/os-release; echo "$PRETTY_NAME"), $(ldd --version | head -1), $(clang++ --version | head -1)"
OB=$PWD/thirdparty/oldbase

# The builder's folders and account name must not be in what players download. The compiler
# writes them wherever code uses __FILE__. The packager checks the result.
MAP="-ffile-prefix-map=$PWD/= -ffile-prefix-map=$CW_BUILDER_HOME/="
export CFLAGS="$MAP" CXXFLAGS="$MAP"

if [ -z "${CW_OLDBASE_SKIP_DEPS:-}" ] || [ ! -f "$OB/sdl2/lib/libSDL2-2.0.so.0" ] || [ ! -f "$OB/ffmpeg-lgpl/lib/libavcodec.so" ]; then
    echo "==> SDL2 (real SDL2, X11 + Wayland dlopened) on the old base"
    tools/build_sdl2.sh "$OB/sdl2" | tail -4
    echo "==> ffmpeg (LGPL, xma1+xma2, WITH nasm) on the old base"
    tools/build_ffmpeg_lgpl.sh "$OB/ffmpeg-lgpl" | grep -E "licence|assembly|libavcodec |OK:"
fi

XB=$OB/xenon-build
if [ ! -f "$XB/XenonUtils/libXenonUtils.a" ] || [ ! -f "$XB/thirdparty/fmt/libfmt.a" ] \
   || [ ! -f "$XB/thirdparty/xxHash/cmake_unofficial/libxxhash.a" ]; then
    echo "==> XenonRecomp's XenonUtils + fmt + xxHash on the old base (static libs the runtime links)"
    cmake -S "$XENON_ROOT" -B "$XB" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ > "$XB.configure.log" 2>&1 \
        || { tail -30 "$XB.configure.log"; exit 1; }
    cmake --build "$XB" --target XenonUtils fmt xxhash -j"$(nproc)" 2>&1 | tail -1
fi

if [ ! -f "$OB/curl/lib/libcurl.a" ]; then
    echo "==> libcurl $CURL_VERSION, static, OpenSSL, HTTP only (the launcher's recipe)"
    rm -rf "$OB/work/curl-src" "$OB/curl"
    mkdir -p "$OB/work/curl-src"
    tar xf "$OB/work/curl-$CURL_VERSION.tar.xz" -C "$OB/work/curl-src" --strip-components=1
    cmake -S "$OB/work/curl-src" -B "$OB/work/curl-build" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang \
        -DCMAKE_INSTALL_PREFIX="$OB/curl" \
        -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON -DBUILD_CURL_EXE=OFF \
        -DBUILD_TESTING=OFF -DBUILD_LIBCURL_DOCS=OFF -DBUILD_MISC_DOCS=OFF -DENABLE_CURL_MANUAL=OFF \
        -DCURL_USE_OPENSSL=ON -DOPENSSL_USE_STATIC_LIBS=ON \
        -DCURL_ZLIB=OFF -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DUSE_NGHTTP2=OFF \
        -DUSE_LIBIDN2=OFF -DCURL_USE_LIBPSL=OFF -DCURL_USE_LIBSSH2=OFF -DCURL_USE_GSSAPI=OFF \
        -DCURL_DISABLE_LDAP=ON -DHTTP_ONLY=ON \
        -DCURL_CA_BUNDLE=none -DCURL_CA_PATH=none -DCURL_CA_FALLBACK=ON > "$OB/work/curl-build.configure.log" 2>&1 \
        || { tail -30 "$OB/work/curl-build.configure.log"; exit 1; }
    cmake --build "$OB/work/curl-build" -j"$(nproc)" >/dev/null
    cmake --install "$OB/work/curl-build" >/dev/null
fi

cfg() {
    # Spelled out as well: CMake reads CFLAGS only in a build folder that is new.
    cmake -S runtime -B "$1" -G Ninja -DCMAKE_BUILD_TYPE="$2" \
        -DCMAKE_C_FLAGS="$MAP" -DCMAKE_CXX_FLAGS="$MAP" \
        -DCW_FFMPEG_PREFIX="$OB/ffmpeg-lgpl" -DCW_SDL2_PREFIX="$OB/sdl2" -DCW_BUNDLE_RPATH=ON \
        -DXENOS_ROOT="$XENOS_ROOT" -DXENON_ROOT="$XENON_ROOT" -DXENON_BUILD="$XB" \
        -DXLIVE_ROOT="$XLIVE_ROOT" -DCMAKE_PREFIX_PATH="$OB/curl" -DOPENSSL_USE_STATIC_LIBS=ON \
        -DXLIVE_LAUNCHER_ROOT="$XLIVE_LAUNCHER_ROOT" -DCW_XLIVE_OVERLAY=ON \
        -DCW_DECK="${CW_DECK:-OFF}" -DCW_GAME_VERSION="$CW_GAME_VERSION" \
        > "$1.configure.log" 2>&1 || { tail -30 "$1.configure.log"; exit 1; }
    grep -q "XenonLive overlay: on" "$1.configure.log" || { echo "FAIL: the overlay did not configure ON"; exit 1; }
}
# Empty on a normal release build, so the tree names below are the ones they have
# always been; set for a variant so the two cannot share a build directory.
TAG=${CW_BUILD_TAG:-}
REL=runtime/build-release-oldbase$TAG
MATCH=runtime/build-relmatch-oldbase$TAG
echo "==> configuring + building $REL (Release)"
cfg "$REL" Release
cmake --build "$REL" -j"$(nproc)" 2>&1 | tail -2
echo "==> the matched RelWithDebInfo build for the identity gate (same toolchain)"
cfg "$MATCH" RelWithDebInfo
cmake --build "$MATCH" -j"$(nproc)" 2>&1 | tail -2
echo "==> tools/release_text_identity.sh (build type is a null on THIS toolchain)"
tools/release_text_identity.sh "$MATCH" "$REL"

echo "==> packaging (ldd resolved INSIDE the old base, so the bundled libstdc++ is the base's)"
# A variant packages into its OWN dist directory: the stage is $OUT/CaseWestRecompForward in
# both cases (players should find the same folder name inside either archive), so sharing
# an $OUT would have one build silently overwrite the other's staged tree.
tools/release_package_linux.sh "$REL" "${CW_PKG_OUT:-dist}"
IN

echo
echo "==> NEXT"
echo "    tools/release_package_appimage.sh                     # wrap dist/CaseWestRecompForward"
echo "    # AT THE FLOOR (ubuntu:22.04 = glibc 2.35, the base): both must print GATE PASSED"
echo "    tools/release_gate_clean_container.sh dist/CaseWestRecompForward docker.io/library/ubuntu:22.04"
echo "    tools/release_gate_clean_container.sh dist/CaseWestRecompForward-linux-x86_64.AppImage docker.io/library/ubuntu:22.04"
echo "    # BELOW the floor (Rocky 9 = glibc 2.34): expected to REFUSE with 'GLIBC_2.35 not found'"
echo "    # (libavutil needs 2.35) — a demonstration of the documented floor, not a passing gate"
echo "    tools/release_gate_clean_container.sh dist/CaseWestRecompForward quay.io/rockylinux/rockylinux:9-minimal"
