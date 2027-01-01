# OpenOrbis PS4 cross-compilation toolchain for Rayman 2 (x86_64 FreeBSD 12 / Orbis OS).
#
# Requires:
#   - OO_PS4_TOOLCHAIN environment variable (default: /opt/OpenOrbis-PS4-Toolchain)
#   - clang (LLVM) with x86_64-pc-freebsd12-elf target support
#   - ld.lld (LLD)
#
# Usage:
#   cmake -S . -B build-ps4 -G Ninja --toolchain tools/ps4-orbis.cmake -DCMAKE_BUILD_TYPE=Release
#   cmake --build build-ps4

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_CROSSCOMPILING TRUE)
set(R2_TARGET_PS4 ON CACHE BOOL "Build for PlayStation 4 (OpenOrbis)" FORCE)

# OpenOrbis SDK root
if(DEFINED ENV{OO_PS4_TOOLCHAIN} AND NOT "$ENV{OO_PS4_TOOLCHAIN}" STREQUAL "")
  set(OO_PS4_TOOLCHAIN "$ENV{OO_PS4_TOOLCHAIN}" CACHE PATH "OpenOrbis PS4 Toolchain root")
else()
  set(OO_PS4_TOOLCHAIN "/opt/OpenOrbis-PS4-Toolchain" CACHE PATH "OpenOrbis PS4 Toolchain root")
endif()

if(NOT EXISTS "${OO_PS4_TOOLCHAIN}/link.x")
  message(FATAL_ERROR "OpenOrbis PS4 Toolchain not found at '${OO_PS4_TOOLCHAIN}'. Set OO_PS4_TOOLCHAIN.")
endif()

# Host OS directory for OpenOrbis host tools (create-fself, create-gp4, PkgTool.Core)
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
  set(OO_HOST_BIN_DIR "${OO_PS4_TOOLCHAIN}/bin/macos")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
  set(OO_HOST_BIN_DIR "${OO_PS4_TOOLCHAIN}/bin/linux")
else()
  set(OO_HOST_BIN_DIR "${OO_PS4_TOOLCHAIN}/bin/windows")
endif()

# Locate LLVM clang and ld.lld (prefer Homebrew LLVM/LLD on macOS, system LLVM on Linux)
find_program(PS4_CLANG NAMES clang
  HINTS
    /opt/homebrew/opt/llvm/bin
    /usr/local/opt/llvm/bin
    /opt/homebrew/opt/llvm@18/bin
    /usr/bin
  NO_DEFAULT_PATH)
if(NOT PS4_CLANG)
  find_program(PS4_CLANG NAMES clang REQUIRED)
endif()

find_program(PS4_LLD NAMES ld.lld
  HINTS
    /opt/homebrew/opt/lld/bin
    /opt/homebrew/opt/llvm/bin
    /usr/local/opt/lld/bin
    /usr/local/opt/llvm/bin
    /usr/bin
  NO_DEFAULT_PATH)
if(NOT PS4_LLD)
  find_program(PS4_LLD NAMES ld.lld REQUIRED)
endif()

find_program(PS4_AR NAMES llvm-ar ar
  HINTS
    /opt/homebrew/opt/llvm/bin
    /usr/local/opt/llvm/bin
    /usr/bin)
find_program(PS4_RANLIB NAMES llvm-ranlib ranlib
  HINTS
    /opt/homebrew/opt/llvm/bin
    /usr/local/opt/llvm/bin
    /usr/bin)

set(CMAKE_C_COMPILER "${PS4_CLANG}")
set(CMAKE_C_COMPILER_TARGET "x86_64-pc-freebsd12-elf")
set(CMAKE_C_COMPILER_WORKS 1)
set(CMAKE_AR "${PS4_AR}" CACHE FILEPATH "Archiver" FORCE)
set(CMAKE_RANLIB "${PS4_RANLIB}" CACHE FILEPATH "Ranlib" FORCE)

# 64-bit LP64 target
set(CMAKE_SIZEOF_VOID_P 8)
set(CMAKE_C_SIZEOF_DATA_PTR 8)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Compiler flags: PS4 x86_64 FreeBSD PIE, OpenOrbis sysroot, SSE2 deterministic FP (no FMA contraction)
set(PS4_COMMON_FLAGS
  "--target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -msse2 -mfpmath=sse -ffp-contract=off -isysroot ${OO_PS4_TOOLCHAIN} -isystem ${OO_PS4_TOOLCHAIN}/include")

set(CMAKE_C_FLAGS_INIT "${PS4_COMMON_FLAGS}")
set(CMAKE_C_FLAGS_RELEASE_INIT "-O2 -DNDEBUG")
set(CMAKE_C_FLAGS_DEBUG_INIT "-O0 -g")

# Link executables directly with ld.lld + fixed PS4 link.x (keeps .data.*) + crt1.o
set(PS4_LINK_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/ps4/link.x")
set(CMAKE_C_LINK_EXECUTABLE
  "${PS4_LLD} -m elf_x86_64 -pie --script ${PS4_LINK_SCRIPT} --eh-frame-hdr -L${OO_PS4_TOOLCHAIN}/lib <OBJECTS> <LINK_FLAGS> <LINK_LIBRARIES> ${OO_PS4_TOOLCHAIN}/lib/crt1.o -o <TARGET>")

set(CMAKE_FIND_ROOT_PATH "${OO_PS4_TOOLCHAIN}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
