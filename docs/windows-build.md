# Building the Windows version

There are two ways: cross-built on a Mac or Linux, or built on a Windows PC. **Nobody has played either on Windows yet.**

## On a Mac or Linux

```
CW_ACCEPT_MS_LICENSE=1 tools/release_build_windows_cross.sh   # add --untagged for a trial
```

The zip goes to `dist-wincross/`. It needs Docker (or podman, not tried), the game unpacked in `assets/game`, the four
sibling checkouts and XenonRecomp built for this machine.

- `CW_ACCEPT_MS_LICENSE=1` accepts Microsoft's licence for the C++ runtime and the Windows SDK. The build downloads them
  from Microsoft and never commits them.
- The compiler is `clang-cl` with `lld-link`, as on Windows, inside a container (`tools/release/windows-cross/`). Every
  download is pinned by its checksum.
- What is built once stays in the Docker volume `cw-wincross`. `docker volume rm cw-wincross` starts again.
- `thirdparty/wincross/progress.html` shows the progress in a browser.
- The checks run under Wine: the exe starts and finds all its code, and ffmpeg decodes the game's music like a Linux
  build of it does. `CW_WINE=0` skips them. Wine is not Windows, so play the zip on a PC before publishing it.
- `probe` instead of a release builds two small test programs, to check the toolchain on a Windows PC.

[Case Zero's plan](https://github.com/pmarcus93/CaseZeroRecompForward/blob/master/docs/windows-cross-build-plan.md) has
the reasons and the traps.

### Every version from one Mac

```
CW_ACCEPT_MS_LICENSE=1 tools/release_build_all.sh   # add --untagged for a trial
```

It builds Linux, the Steam Deck, macOS and Windows in that order, stops at the first failure, and puts the five files and
their checksums in `dist-release/`, where `tools/release_publish.sh` takes them. `--skip macos|linux|windows` leaves one
out. `CW_JOBS=8` limits the macOS part, which otherwise uses every core; the containers use eight.

## On a Windows PC

**Not yet run for this version.** The commands are Case Zero's, with Case West's names.
[Case Zero's guide](https://github.com/pmarcus93/CaseZeroRecompForward/blob/master/docs/windows-build-setup.md)
has the reasons and the traps.

### What the PC needs

- Visual Studio 2022 Build Tools with the C++ workload and a Windows 11 SDK, LLVM (`clang-cl`), CMake, Ninja, Python 3
  and Git. MSYS2 for ffmpeg.
- `vc.bat`, a wrapper that every build goes through:

```bat
@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
set PATH=C:\Program Files\LLVM\bin;%PATH%
%*
```

- In one folder, `C:\cw` below: this repository, XenonRecomp and XenosRecomp with `patches/` applied, XenonLive and
  XenonLive_Launcher.
- `SDL2-devel-2.32.10-VC.zip` from libsdl.org, unpacked. Not `sdl2-compat`.
- The whole curl-for-win archive from <https://curl.se/windows/>, unpacked. The packager also takes the licences in
  its `dep` folder.
- ffmpeg from `tools/build_ffmpeg_lgpl.sh`, whose header has the Windows command. The packager refuses any other build.
- The game, unpacked in `assets\game` (CLAUDE.md, Commands).

### Build

```powershell
cd C:\cw\CaseWestRecompForward

# the recompiler; the runtime needs its library built with the DLL runtime
C:\cw\vc.bat cmake -S C:\cw\XenonRecomp -B C:\cw\XenonRecomp\build -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL
C:\cw\vc.bat cmake --build C:\cw\XenonRecomp\build

# the game's code: no "jump outside function" and no "ERROR:" in the output
mkdir ppc; cd config
C:\cw\vc.bat C:\cw\XenonRecomp\build\XenonRecomp\XenonRecomp.exe CaseWest.toml C:\cw\XenonRecomp\XenonUtils\ppc_context.h
cd ..

# the game
C:\cw\vc.bat cmake -S runtime -B runtime\build-release -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl `
  -DXENON_ROOT=C:/cw/XenonRecomp -DXENON_BUILD=C:/cw/XenonRecomp/build -DXENOS_ROOT=C:/cw/XenosRecomp `
  -DXLIVE_ROOT=C:/cw/XenonLive -DXLIVE_LAUNCHER_ROOT=C:/cw/XenonLive_Launcher `
  -DCMAKE_PREFIX_PATH=C:/cw/sdl2 -DCW_SDL2_PREFIX=C:/cw/sdl2 -DCW_FFMPEG_PREFIX=C:/cw/ffmpeg-lgpl `
  -DCURL_INCLUDE_DIR=C:/cw/curl/include -DCURL_LIBRARY=C:/cw/curl/lib/libcurl.dll.a `
  -DCW_SPLIT_DEBUG=OFF -DCW_BUNDLE_RPATH=OFF
C:\cw\vc.bat cmake --build runtime\build-release

# the zip
C:\cw\vc.bat powershell -ExecutionPolicy Bypass -File tools\release_package_windows.ps1 `
  -BuildDir runtime\build-release -Sdl2 C:\cw\sdl2 -Ffmpeg C:\cw\ffmpeg-lgpl -Xenos C:\cw\XenosRecomp -Curl C:\cw\curl
```

The configure step must say `CW_PPC_PLAIN: ... guest accesses, ... left volatile`.

## Check on the first build

1. The packager's own checks pass. It refuses a program or DLL with a `C:\Users\...` path in it,
   which would publish the builder's user name. Our own code no longer has one, so a refusal most likely means a
   library that was built in a home folder: build it somewhere else.
2. Unzip it in another account or on another PC, and install the game through the launcher.
3. `cw_runtime.log`: late frames released at once, and no thread pinning with four or fewer performance cores.
4. Sound with a DualSense on USB, and vibration.
5. 30 fps and 60 fps with VSync, and the same crowd with `-DCW_PPC_PLAIN=OFF`.
