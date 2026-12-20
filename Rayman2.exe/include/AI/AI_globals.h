#ifndef __AI_globals_h__
#define __AI_globals_h__

#undef EXTERN
#if !defined(D_AI_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

extern char gcGlobAleat;   /* 0x004A7070 */

/* 0x004A544C */
extern char cCanTestStatic;

EXTERN char cRefAxisIsAlreadyComputed;
EXTERN char cNoDynChangeTheta;
/* 0x004E9300 */
EXTERN unsigned long g_xMask;
extern unsigned long g_bReInitAllDynamicActors;

/* 0x4B9B68 */
EXTERN long AI_PAD_lCurXValue;
EXTERN long AI_PAD_lCurYValue;

#endif

#undef EXTERN
#if !defined(D_AI_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

extern int iNumLoop;

/* 0x004E939C */
extern int		TEXT_gai_IntParameters[10];
extern float	TEXT_gaf_FloatParameters[10];

#ifdef RAYMAN2_WIDESCREEN
/* width of the 4:3 band: superimposed objects are scaled to it (width / 640) */
#include "GLI/GLI_ratio.h"
#define AI_TA_dwScreenWidth \
    ((unsigned long)MTH_M_xRealToLong(MTH_M_xMul(GLI_g_xSafeAreaRatio, MTH_M_xLongToReal( \
        g_stEngineStructure.stFixViewportAttr.dwWidth))))
#else
#define AI_TA_dwScreenWidth (g_stEngineStructure.stFixViewportAttr.dwWidth)
#endif /* RAYMAN2_WIDESCREEN */

#define AI_OPT_p_stLanguageTable  ((char *)g_stEngineStructure.p_stLanguageTable)
