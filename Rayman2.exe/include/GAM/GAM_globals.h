#pragma once

#ifdef WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

/* 0x0049f080 */
extern HANDLE g_hWnd_storage;
#define g_hWnd (&g_hWnd_storage)

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN unsigned char GAM_g_ucRefreshUi;
/* 0x005010E8 */
extern struct GLI_PC_stProgressUi GAM_PC_g_stUiSurface;

typedef long GAM_globals_h_knob0;
EXTERN long GAM_g_lSoundObjectTypeMenu;
EXTERN unsigned long PLA_g_ulMaxOccupationOfSupObjHeap;
EXTERN unsigned long g_Randomhandle;
EXTERN unsigned long PLA_g_ulMaxOccupationOfChannels;
EXTERN float TFMT_g_xFallbackScale;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

#if defined(WIN64)
/* sound module handles, pointer-wide on WIN64 (docs/DEVIATIONS.md 75) */
#include "SND/sndtype.h"
EXTERN SND_tdxHandle GAM_g_lSoundVolumeLineSound;
EXTERN SND_tdxHandle GAM_g_lSoundVolumeLineMusic;
#else /* WIN64 */
EXTERN long GAM_g_lSoundVolumeLineSound;
EXTERN long GAM_g_lSoundVolumeLineMusic;
#endif /* WIN64 */
EXTERN void * CAM_g_hOldTargetedPerso;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN unsigned char GAM_g_ucIsEdInGhostMode;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN void *gp_stLight;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

#include "GAM/ia_dnm.h"

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

EXTERN long GAM_g_lSoundObjectTypeMusic;
EXTERN long GAM_g_lSoundObjectTypeAnim;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif
EXTERN unsigned char GAM_g_bInGameMenu;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif
EXTERN char GAM_g_aszCmdLine[260];
#define GAM_g_szCmdLine (GAM_g_aszCmdLine)

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif
EXTERN char g_cCDROM;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif
EXTERN float GAM_PC_g_xParticuleRate;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif
EXTERN char g_cIsLevelOk;   /* 0x00500371 */
EXTERN unsigned char GAM_g_b4b7464;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif
EXTERN unsigned long GAM_g_ul4b7468;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif
/* the actual world: the original's HIE_tdxHandleToSuperObject (a pointer, not a long) */
EXTERN struct HIE_tdstSuperObject_ *GAM_g_ul5013c8;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif
EXTERN unsigned long GAM_g_ul4a6ac8;

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif
typedef struct GAM_PC_tdstMapLinkPos_
{
    long                                 lSubMapNumber;
    struct POS_tdstCompletePosition_    *p_stPosition;
    struct GAM_PC_tdstMapLinkPos_       *p_stNext;
} GAM_PC_tdstMapLinkPos;
EXTERN GAM_PC_tdstMapLinkPos *GAM_PC_g_p_stMapLinkPosList;
/* 0x00412BA0 */
struct POS_tdstCompletePosition_ *__cdecl GAM_PC_fn_p_stFindMapLinkPos(long lSubMap, long lEntry);

#undef EXTERN
#if !defined(D_GAM_VariableDefine)
#define EXTERN extern
#else
#define EXTERN
#endif
EXTERN unsigned char GAM_g_ucHLMMemoryBlock;

/* 0x004077E0 */
void *__cdecl fnp_vGameMallocInHLM(unsigned int ulSize);

EXTERN struct SNA_PC_tdstStream_ GAM_PC_g_stExternalCtrlFile;   /* 0x005116C0 */
