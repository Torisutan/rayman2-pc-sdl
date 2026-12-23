#ifndef MMG_SPECIF_PC_CPAMMG_H
#define MMG_SPECIF_PC_CPAMMG_H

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

extern TypeCriticalSection g_csMmg;   /* 0x0050B0C0 */

#if defined(USE_SDL)
/* The calling thread's id with USE_SDL (MMG/sdl_mmg.c) */
unsigned long __cdecl MMG_fn_ulGetCurrentThreadId(void);
#define MMG_PC_M_ulGetCurrentThreadId() MMG_fn_ulGetCurrentThreadId()
#else /* original Win32 */
#define MMG_PC_M_ulGetCurrentThreadId() GetCurrentThreadId()
#endif /* USE_SDL */

#endif
