#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#ifdef WIN32
#include <windows.h>

#endif
/* The MMG lock (TypeCriticalSection in the original engine's CpaMmg.h): a Win32 critical
   section on PC; with USE_SDL an SDL mutex, reentrant as well (MMG/sdl_mmg.c). */
#if defined(USE_SDL)
#define TypeCriticalSection struct SDL_Mutex *
#else /* original Win32 */
#define TypeCriticalSection CRITICAL_SECTION
#endif /* USE_SDL */

extern TypeCriticalSection g_csMmg;

#include "MMG/CpaMmg.h"

#ifdef __cplusplus
}
#endif
