#ifndef _TIMER_SPECIF_H
#define _TIMER_SPECIF_H

#include "MTH/MTH_def.h" /* target selection: NO_ASSEMBLY_IN_AI */

#if defined(USE_SDL) || defined(NO_ASSEMBLY_IN_AI)
/* targets without x86 inline assembly: a function, defined by TMR/sdl_timer.c (USE_SDL), else
   by TMR/Timer.c from the time stamp counter */
unsigned long TMR_fn_ulFastGetInternalCounter(void);
#else /* the PC form: the CPU's time stamp counter, inline */
#pragma warning(disable:4035)
static __inline unsigned long TMR_fn_ulFastGetInternalCounter(void)
{
	__asm
	{
		push edx
		_emit 0x0F
		_emit 0x31
		pop edx
	}
}
#pragma warning(default:4035)
#endif /* USE_SDL || NO_ASSEMBLY_IN_AI */

#endif
