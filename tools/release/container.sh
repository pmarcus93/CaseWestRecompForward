# shellcheck shell=bash
# Which container engine the Linux release scripts use, and with which arguments.
# Sourced, never run: tools/release_build_oldbase.sh, release_package_appimage.sh,
# release_gate_clean_container.sh and release_build_linux.sh.
#
# WHY IT EXISTS. The scripts were written for podman on an x86-64 Linux machine. Docker
# Desktop on an Apple Silicon Mac runs the same x86-64 containers through Rosetta, but it
# has to be told three things podman on that machine never needed:
#   the platform   without it an image is pulled or built for arm64, and the result is an
#                  arm64 "release"
#   the cores      three, because a build on more makes the Mac hot, or fewer if Docker's
#                  memory is small: a build with one compiler per core runs out of it.
#                  `nproc` in the container follows the limit, and every -j is `nproc`.
#   the names      `podman image exists` has no Docker spelling
# With podman nothing is added: the commands are the ones the scripts always ran.
#
#   CW_CONTAINER=podman|docker   choose the engine (default: podman if installed, else docker)
#   CW_CONTAINER_CPUS=N          cores a Docker container may use (default: 3, or one for
#                                each 1.25 GB of Docker's memory if that is fewer)
#
# Written for bash 3.2, which is what macOS has.

cw_die() { echo "FAIL: $*" >&2; exit 1; }

# The SHA-256 of a file. Linux has sha256sum, older versions of macOS only shasum.
cw_sha256() {
    if command -v sha256sum >/dev/null 2>&1; then sha256sum "$1"; else shasum -a 256 "$1"; fi | cut -d' ' -f1
}

# Sets CW_ENGINE, and the arrays CW_RUN and CW_BUILD that start every run and every build.
cw_container_init() {
    local info ncpu mem cpus
    CW_ENGINE=${CW_CONTAINER:-}
    if [ -z "$CW_ENGINE" ]; then
        if command -v podman >/dev/null 2>&1; then CW_ENGINE=podman
        elif command -v docker >/dev/null 2>&1; then CW_ENGINE=docker
        else cw_die "no container engine: install podman (Linux) or Docker Desktop (macOS)"; fi
    fi
    case $CW_ENGINE in
        podman|docker) ;;
        *) cw_die "CW_CONTAINER is '$CW_ENGINE'; it must be podman or docker" ;;
    esac
    command -v "$CW_ENGINE" >/dev/null 2>&1 || cw_die "$CW_ENGINE not installed"

    CW_RUN=("$CW_ENGINE" run)
    CW_BUILD=("$CW_ENGINE" build)
    [ "$CW_ENGINE" = docker ] || return 0

    info=$(docker info --format '{{.NCPU}} {{.MemTotal}}' 2>/dev/null) || info=""
    ncpu=${info%% *}
    mem=${info##* }
    case $ncpu$mem in ''|*[!0-9]*) ncpu=0 ;; esac
    [ "$ncpu" -gt 0 ] || cw_die "docker is installed but its daemon does not answer: start Docker Desktop"
    cpus=$((mem / 1342177280))
    [ "$cpus" -le 3 ] || cpus=3
    cpus=${CW_CONTAINER_CPUS:-$cpus}
    case $cpus in *[!0-9]*) cw_die "CW_CONTAINER_CPUS is '$cpus'; it must be a number" ;; esac
    [ "$cpus" -ge 1 ] || cpus=1
    [ "$cpus" -le "$ncpu" ] || cpus=$ncpu
    CW_RUN+=(--platform linux/amd64 --cpuset-cpus "0-$((cpus - 1))")
    CW_BUILD+=(--platform linux/amd64)
    echo "==> docker, linux/amd64, $cpus of its $ncpu cores ($((mem / 1048576)) MB of memory)"
}

# Build the image $1 from tools/release/oldbase if it is missing, and refuse one that is
# not x86-64: everything built in it would carry its architecture. $2 is the repository.
cw_oldbase_image() {
    local arch
    if [ "$CW_ENGINE" = podman ]; then podman image exists "$1"
    else docker image inspect "$1" >/dev/null 2>&1; fi || {
        echo "==> building the image $1 (tools/release/oldbase/Containerfile)"
        "${CW_BUILD[@]}" -t "$1" -f "$2/tools/release/oldbase/Containerfile" "$2/tools/release/oldbase" \
            || cw_die "the image $1 did not build"
    }
    arch=$("$CW_ENGINE" image inspect --format '{{.Architecture}}' "$1") || cw_die "cannot inspect the image $1"
    [ "$arch" = amd64 ] || cw_die "the image $1 is $arch, and the release is built in an amd64 one.
  Remove it, or name another with CW_OLDBASE_IMAGE, and run this again."
}
