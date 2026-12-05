#pragma once

#include "MMG/MMG_globals.h"
#include "MMG/CpaMmg.h"

#if defined(USE_SDL)
/* The calling thread's id with USE_SDL (MMG/sdl_mmg.c) */
unsigned long __cdecl MMG_fn_ulGetCurrentThreadId(void);
#define MMG_PC_M_ulGetCurrentThreadId() MMG_fn_ulGetCurrentThreadId()
#else /* original Win32 */
#define MMG_PC_M_ulGetCurrentThreadId() GetCurrentThreadId()
#endif /* USE_SDL */
