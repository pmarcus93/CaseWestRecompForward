# CMake toolchain file: Windows x86-64 from Linux, with clang-cl and lld-link against the
# MSVC CRT and Windows SDK that xwin lays out (docs/windows-build.md).
#
# The same compiler driver the native Windows build uses, so every
# `if(MSVC)` branch in runtime/CMakeLists.txt applies unchanged: CMake sets MSVC for
# clang-cl, because it selects on the driver, not the vendor.
#
# The sysroot path comes from the environment, not a cache variable, because CMake
# re-reads this file inside every try_compile, where the cache of the outer project is not
# visible. The container mounts it at /winsysroot.
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_VERSION 10.0)
set(CMAKE_SYSTEM_PROCESSOR AMD64)

if(DEFINED ENV{CW_WINSYSROOT})
    set(CW_WINSYSROOT "$ENV{CW_WINSYSROOT}")
else()
    set(CW_WINSYSROOT /winsysroot)
endif()

set(CMAKE_C_COMPILER clang-cl)
set(CMAKE_CXX_COMPILER clang-cl)
set(CMAKE_LINKER lld-link)
set(CMAKE_AR llvm-lib)
set(CMAKE_RC_COMPILER llvm-rc)
set(CMAKE_MT llvm-mt)

# /winsysroot points clang-cl and lld-link at a Visual Studio style tree
# (VC/Tools/MSVC/<ver>, Windows Kits/10), which is what `xwin splat --use-winsysroot-style`
# writes. With one CRT and one SDK in it, neither tool needs a version named.
set(_cw_target "--target=x86_64-pc-windows-msvc /winsysroot \"${CW_WINSYSROOT}\"")
set(CMAKE_C_FLAGS_INIT "${_cw_target}")
set(CMAKE_CXX_FLAGS_INIT "${_cw_target}")
foreach(_kind EXE SHARED MODULE)
    set(CMAKE_${_kind}_LINKER_FLAGS_INIT "/winsysroot:\"${CW_WINSYSROOT}\"")
endforeach()

# The runtime links XenonUtils, SDL2, ffmpeg and the overlay into one /MD executable
# (docs/windows-build.md: the recompiler's library needs the DLL runtime there too).
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL)

# Programs are the build machine's; libraries and headers are the target's.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
