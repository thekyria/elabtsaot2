# A program that crashes on purpose, to check that crash reporting works with
# the toolchain of the Windows package: that the Sentry SDK writes a crash
# dump, and that the debug symbols (PDB) turn it into functions and lines.
# It is not part of the application. CI builds and runs it (the clang64 job in
# .github/workflows/app.yml); check-minidump.py reads the crash dump.
#
#   cmake -S scripts/crash-probe -B build-probe -G Ninja
#     -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<installed Sentry SDK>
#
# scripts/build-sentry-sdk.sh builds and installs the SDK.
cmake_minimum_required(VERSION 3.19)
project(crash-probe LANGUAGES CXX)

if(NOT (MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang"))
  message(FATAL_ERROR "The crash probe checks Clang for MinGW (MSYS2 CLANG64).")
endif()

find_package(sentry REQUIRED CONFIG)

add_executable(crash-probe crash-probe.cpp)
target_compile_features(crash-probe PRIVATE cxx_std_20)
target_link_libraries(crash-probe PRIVATE sentry::sentry)
# Debug information in the format of PDB files, which LLD then writes next to
# the executable
target_compile_options(crash-probe PRIVATE -g -gcodeview)
target_link_options(crash-probe PRIVATE -fuse-ld=lld -Wl,--pdb=)
# MinGW's start-up code brings its own DWARF debug information into the
# executable, and tools that find it there do not look at the PDB
add_custom_command(TARGET crash-probe POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} --strip-debug $<TARGET_FILE:crash-probe>)
