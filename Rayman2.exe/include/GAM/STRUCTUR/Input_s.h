#if !defined(__INPUT_S_H__)
#define __INPUT_S_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "GAM/Header.h"
#include "IPT/IPT_Hdl.h"

struct tdst_EntryActions_
{
 #if !defined(U64) && !defined(NITRO)
 IPT_tdxHandleToEntryElement hScreenSnapShot;

 #endif

#if !defined(PRESS_DEMO)

 IPT_tdxHandleToEntryElement hDisplayModeToggle;

 IPT_tdxHandleToEntryElement hDisplayRaster;
 IPT_tdxHandleToEntryElement hDisplayRasterMode;
 IPT_tdxHandleToEntryElement hDisplayRasterPCU64;
 IPT_tdxHandleToEntryElement hReinitTheMap;

#if defined(U64) || defined(NITRO)
 IPT_tdxHandleToEntryElement hRecordDemo;
 IPT_tdxHandleToEntryElement hPlayDemo;

#endif
 IPT_tdxHandleToEntryElement hDisplayOnlyStatic;
 IPT_tdxHandleToEntryElement hDisplayLight;
 IPT_tdxHandleToEntryElement hDisplayZDC;
 IPT_tdxHandleToEntryElement hDisplaySectorInfos;
 IPT_tdxHandleToEntryElement hDisplayWaypoints;
 IPT_tdxHandleToEntryElement hDisplayBoundingVolumes;
#if !defined(U64) && !defined(NITRO)
 IPT_tdxHandleToEntryElement hDisplayRayTraceSegments;
#endif

IPT_tdxHandleToEntryElement hDisplayActivatedGendoors;

#if !defined(U64) && !defined(NITRO)
IPT_tdxHandleToEntryElement hClearOptionsDisplayed;
#endif

 IPT_tdxHandleToEntryElement hChooseLevel;
 IPT_tdxHandleToEntryElement hChooseLevelUp;
 IPT_tdxHandleToEntryElement hChooseLevelDown;
 IPT_tdxHandleToEntryElement hChooseLevelValidate;
 IPT_tdxHandleToEntryElement hChooseLevelInvalidate;

 IPT_tdxHandleToEntryElement hFlyingMode;
 IPT_tdxHandleToEntryElement hFlyingModeForward;
 IPT_tdxHandleToEntryElement hFlyingModeBackward;
 IPT_tdxHandleToEntryElement hFlyingModeUp;
 IPT_tdxHandleToEntryElement hFlyingModeDown;
 IPT_tdxHandleToEntryElement hFlyingModeLeft;
 IPT_tdxHandleToEntryElement hFlyingModeRight;
 IPT_tdxHandleToEntryElement hFlyingModeStrafeLeft;
 IPT_tdxHandleToEntryElement hFlyingModeStrafeRight;

 IPT_tdxHandleToEntryElement hFlyingModeDoubleSpeed;

#if !defined(U64) && !defined(NITRO)

 IPT_tdxHandleToEntryElement hEndPause;

 IPT_tdxHandleToEntryElement hSoftReset;
#endif

#if defined(WIN32) || defined(LINUX)   /* LINUX reads the PC's levels: the PC's 0xAC block */
 IPT_tdxHandleToEntryElement hMemoryStackLog;
#endif /* WIN32 || LINUX */

#if defined(WIN32) || defined(LINUX)
 IPT_tdxHandleToEntryElement hDisplayTextOverScanLimit ;
 IPT_tdxHandleToEntryElement hAltDisplayTextOverScanLimit ;

 IPT_tdxHandleToEntryElement hGliMenu_Activate ;
 IPT_tdxHandleToEntryElement hGliMenu_Next ;
 IPT_tdxHandleToEntryElement hGliMenu_Prev ;
 IPT_tdxHandleToEntryElement hGliMenu_Select ;
 IPT_tdxHandleToEntryElement hGliMenu_Zoom ;
 IPT_tdxHandleToEntryElement hGliMenu_Goto ;

 IPT_tdxHandleToEntryElement hStartStopStep ;
 IPT_tdxHandleToEntryElement hPulseStep ;
#endif /* WIN32 || LINUX */

#endif

};

EXTERN struct tdst_EntryActions_ g_st_3DOS_EntryActions;

#endif
