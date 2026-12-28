# Building the Windows version

**Not yet run for this version.** The commands are Case Zero's, whose Windows builds are made this way, with
Case West's names. Correct this page after the first build.
[Case Zero's guide](https://github.com/pmarcus93/CaseZeroRecompForward/blob/master/docs/windows-build-setup.md)
has the reasons and the traps.

## What the PC needs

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

## Build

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

1. The packager's own checks pass. It warns if the program names a folder of the build PC.
2. Unzip it in another account or on another PC, and install the game through the launcher.
3. `cw_runtime.log`: late frames released at once, and no thread pinning with four or fewer performance cores.
4. Sound with a DualSense on USB, and vibration.
5. 30 fps and 60 fps with VSync, and the same crowd with `-DCW_PPC_PLAIN=OFF`.
