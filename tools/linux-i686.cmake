# Toolchain for the Linux build, 32-bit x86 (ILP32 as on Windows x86, so the level data loads
# unchanged; docs/PLAN.md Phase 5 step 8). Needs gcc with 32-bit support (gcc-multilib) and the
# i386 SDL3 (libsdl3-dev:i386). See CMakeLists.txt for the configure line.
set(CMAKE_SYSTEM_PROCESSOR i686)
# Floats on SSE2 as the Windows build (MSVC's x86 default, /arch:SSE2): each float operation
# rounds to its type; gcc's i386 default, the x87 with wider intermediates, gives other values.
# No contraction either: with a -march that has FMA (distribution CFLAGS, e.g. makepkg's), gcc
# fuses a*b+c into one rounding.
set(CMAKE_C_FLAGS_INIT "-m32 -msse2 -mfpmath=sse -ffp-contract=off")
# C++ only in the profiler's client library (R2_PROFILER, TracyClient): the same target.
set(CMAKE_CXX_FLAGS_INIT "-m32 -msse2 -mfpmath=sse -ffp-contract=off")
set(CMAKE_EXE_LINKER_FLAGS_INIT -m32)
set(CMAKE_SHARED_LINKER_FLAGS_INIT -m32)
# find_package() looks in the i386 multiarch folders (SDL3's CMake package).
set(CMAKE_LIBRARY_ARCHITECTURE i386-linux-gnu)
