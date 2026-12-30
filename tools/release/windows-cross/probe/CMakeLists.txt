# The toolchain probe (probe.cpp). Configured with tools/release/windows-cross/clang-cl.cmake;
# its link line copies the runtime's Windows one (runtime/CMakeLists.txt) so a failure here
# predicts a failure there.
cmake_minimum_required(VERSION 3.20)
project(cw_cross_probe CXX RC)

add_executable(cw_cross_probe probe.cpp probe.rc)
set_target_properties(cw_cross_probe PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_compile_options(cw_cross_probe PRIVATE /EHsc)
target_compile_definitions(cw_cross_probe PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
set_source_files_properties(probe.rc PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../../icon/cw_runtime.ico")
target_link_libraries(cw_cross_probe PRIVATE onecore dbghelp synchronization ole32 version)

# The runtime's compiler-rt lookup, word for word: a probe that found the library another
# way would not prove the runtime's glob finds it.
get_filename_component(CW_LLVM_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
file(GLOB CW_CLANG_RT "${CW_LLVM_BIN}/../lib/clang/*/lib/windows/clang_rt.builtins-x86_64.lib")
if(NOT CW_CLANG_RT)
    message(FATAL_ERROR "clang_rt.builtins-x86_64.lib not found under ${CW_LLVM_BIN}/../lib/clang/")
endif()
list(GET CW_CLANG_RT 0 CW_CLANG_RT_LIB)
message(STATUS "compiler-rt builtins: ${CW_CLANG_RT_LIB}")
target_link_libraries(cw_cross_probe PRIVATE "${CW_CLANG_RT_LIB}")
