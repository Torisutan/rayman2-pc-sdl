# Toolchain for the Linux build, 32-bit x86 (ILP32 as on Windows x86, so the level data loads
# unchanged; docs/PLAN.md Phase 5 step 8). Needs gcc with 32-bit support (gcc-multilib) and the
# i386 SDL3 (libsdl3-dev:i386). See CMakeLists.txt for the configure line.
set(CMAKE_SYSTEM_PROCESSOR i686)
set(CMAKE_C_FLAGS_INIT -m32)
set(CMAKE_EXE_LINKER_FLAGS_INIT -m32)
set(CMAKE_SHARED_LINKER_FLAGS_INIT -m32)
# find_package() looks in the i386 multiarch folders (SDL3's CMake package).
set(CMAKE_LIBRARY_ARCHITECTURE i386-linux-gnu)
