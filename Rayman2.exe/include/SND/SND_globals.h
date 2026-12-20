#ifndef __SND_globals_h__
#define __SND_globals_h__

#undef EXTERN
#if !defined(D_SND_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

#include "SNX/errSnd.h"

#endif

#undef EXTERN
#if !defined(D_SND_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN long g_xFadeOutDuration;   /* 0x004B74A4 */
extern unsigned long g_bFadeOutUsed;  /* 0x004A2438 */
