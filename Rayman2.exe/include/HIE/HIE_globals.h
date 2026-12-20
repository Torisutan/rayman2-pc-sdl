#ifndef __HIE_globals_h__
#define __HIE_globals_h__

#undef EXTERN
#if !defined(D_HIE_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

extern unsigned char HIE_g_ucRenderMode;
extern unsigned char HIE_g_ucShadowIdx;
extern unsigned char HIE_g_ucMirrorIdx;
extern float HIE_g_xMirrorBlend;
EXTERN long gs_CurrentNumberOfLightInViewport;   /* 0x00503D4C */
#include "acp_base.h"

EXTERN ACP_tdxBool bViewingInMirror;	/* 0x005115C9 */
extern long HIE_g_lNbMatrixInCameraStack;
extern unsigned char g_ucContext;
extern ACP_tdxIndex g_xFixIndex;
extern ACP_tdxIndex g_xFixIndexSave;

#endif

#undef EXTERN
#if !defined(D_HIE_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN struct GEO_tdstGeometricObject_ * GeoHandle;
/* 0x00514D60 */
extern MTH_tdxReal VoidReal;
