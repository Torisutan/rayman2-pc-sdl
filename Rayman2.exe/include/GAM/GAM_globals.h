#pragma once

#ifdef WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include "SPO/HieHand.h"

/* 0x0049f080 */
extern HANDLE g_hWnd_storage;
#define g_hWnd (&g_hWnd_storage)

#include "GAM/Header.h"

EXTERN unsigned char GAM_g_ucRefreshUi;
/* 0x005010E8 */
extern struct GLI_PC_stProgressUi g_stDisplayVignetteDuringPlaying;

typedef long GAM_globals_h_knob0;
EXTERN unsigned long PLA_g_ulMaxOccupationOfSupObjHeap;
EXTERN unsigned long g_Randomhandle;
EXTERN unsigned long PLA_g_ulMaxOccupationOfChannels;
EXTERN float TFMT_g_xFallbackScale;

#include "GAM/Header.h"

#include "GAM/ia_dnm.h"

#include "GAM/Header.h"
extern ACP_tdxBool g_bInGameMenu;

#include "GAM/Header.h"
EXTERN char GAM_g_aszCmdLine[260];
#define GAM_g_szCmdLine (GAM_g_aszCmdLine)

#include "acp_opfi.h"

#include "GAM/Header.h"

/* 0x004B7464 */
extern unsigned char g_ucMemDescSnapshot;

/* 0x004B7468 */
extern unsigned long SNA_g_eFileCurrentlyOpened;

#include "GAM/Header.h"
extern HIE_tdxHandleToSuperObject g_hLoadedSuperObjectRoot;

#include "GAM/Header.h"

#include "GAM/Header.h"
typedef struct GAM_PC_tdstMapLinkPos_
{
    long                                 lSubMapNumber;
    struct POS_stCompletePosition    *p_stPosition;
    struct GAM_PC_tdstMapLinkPos_       *p_stNext;
} GAM_PC_tdstMapLinkPos;
EXTERN GAM_PC_tdstMapLinkPos *gs_hFirstSubMapPosition;
/* 0x00412BA0 */
struct POS_stCompletePosition *__cdecl GAM_fn_hGetSubMapPosition(long lSubMap, long lEntry);

#include "GAM/Header.h"
EXTERN unsigned char GAM_g_ucHLMMemoryBlock;

EXTERN struct SNA_PC_tdstStream_ g_stDscFile;   /* 0x005116C0 */
