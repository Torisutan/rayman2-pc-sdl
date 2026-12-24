#ifndef MMG_SPECIF_PC_CPAMMG_H
#define MMG_SPECIF_PC_CPAMMG_H

#ifdef WIN32
#include <windows.h>
#endif

/* The MMG lock (TypeCriticalSection in the original engine's CpaMmg.h): an SDL mutex,
   reentrant like the critical section of the PC (MMG/sdl_mmg.c). */
#define TypeCriticalSection struct SDL_Mutex *

extern TypeCriticalSection g_csMmg;   /* 0x0050B0C0 */

/* The calling thread's id (MMG/sdl_mmg.c) */
unsigned long __cdecl MMG_fn_ulGetCurrentThreadId(void);
#define MMG_PC_M_ulGetCurrentThreadId() MMG_fn_ulGetCurrentThreadId()

#endif
