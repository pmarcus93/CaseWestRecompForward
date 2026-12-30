# Making the build faster

Most of a build is the recompiled image: 230 generated C++ files. They change only when `ppc/` is regenerated, yet every
new build directory and every git worktree used to compile them again.

## What the build does

- **With `ccache` installed** (`brew install ccache`, or your distribution's package), CMake compiles through it by itself.
  A file whose compiler, flags and source have not changed is copied from the cache. `-DCW_COMPILER_CACHE=OFF` turns this
  off, and `CCACHE_DISABLE=1` skips the cache for one command.
- **Across git worktrees** the image is shared too, if `ppc/` is the same and the build directory is in the same place in both
  (such as `runtime/build`). The runtime's own files are not shared: their debug info would name the other worktree.
- **Without `ccache`**, the image uses a precompiled header (`-DCW_PPC_PCH=OFF` turns it off).
- **On Windows neither is used**, because they are untested in a native build.

The Linux and Windows release containers have their own `ccache` settings and keep them. A build directory from before this
change starts using the cache the next time it is built.

## Measured

The `ppc_image` target alone, M4 Pro, `-j8`, one run each, 2026-12-30:

| setup | time | from the cache |
|---|---|---|
| neither | 37 s | |
| precompiled header | 32 s | |
| `ccache`, first build | 45 s | 0 of 230 |
| **`ccache`, a second build directory** | **1 s** | 230 of 230 |
| **`ccache`, another worktree** | **1 s** | 230 of 230 |

A full Steam Deck configuration built after a desktop one took 350 of its 353 objects from the cache.

The code is the same in every row: each section of all 230 objects, debug information and unwind tables aside, was compared
with the first row's, and none differed.

## Why not both, and why the debug information stays

These are Case Zero's findings ([its page](https://github.com/pmarcus93/CaseZeroRecompForward/blob/master/docs/build-speed.md)),
not measured again here. `ccache` refuses a file that uses a precompiled header, and when told to accept it, it misses in every
new build directory. Less debug information (`-g0`, `-gline-tables-only`) compiles faster but changes the code of a few files.
