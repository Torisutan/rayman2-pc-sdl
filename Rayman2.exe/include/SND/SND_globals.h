#ifndef __SND_globals_h__
#define __SND_globals_h__

#undef EXTERN
#if !defined(D_SND_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

/* 0x004A22DC */
extern unsigned char g_ucSndModuleId;

#endif

#undef EXTERN
#if !defined(D_SND_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN long SND_pc_g_lSoundFixedValue;   /* 0x004B74A4 */
EXTERN unsigned long SND_PC_g_ulSoundFixedValueUsed;  /* 0x004A2438 */
