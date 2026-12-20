#if !defined(__ENGMODE_H__)
#define __ENGMODE_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#ifdef  __cplusplus
extern "C" {
#endif

#include "TMR/TMR.h"

#include "GAM/Header.h"
#include "GAM/GAMHandl.h"

#define C_NumberOfCounter 16

M_BeginDeclareEnumerate(tdeEngineMode)
 EM_ModeInvalid = 0,
 EM_ModeStartingProgram,
 EM_ModeStoppingProgram,
 EM_ModeEnterGame,
 EM_ModeQuitGame,
 EM_ModeEnterLevel,
 EM_ModeChangeLevel,
 EM_ModeDeadLoop,
 EM_ModePlayerDead,
 EM_ModePlaying,

 NbTotalEngineMode
M_EndDeclareEnumerate(tdeEngineMode, unsigned char)

M_BeginDeclareEnumerate(tdeInputMode)
 IM_Normal,
 IM_Commands,
 IM_NumberOfMode
M_EndDeclareEnumerate(tdeInputMode, unsigned char)

M_BeginDeclareEnumerate(tdeDisplayFixMode)
 DFM_DisplayAll       = 0xff,
 DFM_DisplayHitPoints = 0x01,
 DFM_DisplayGameSave  = 0x02,
 DFM_DisplayNothing   = 0x00,
 DFM_NumberOfMode
M_EndDeclareEnumerate(tdeDisplayFixMode, unsigned char)

typedef struct tdstEngineTimerStructure_
{
 unsigned long ulTrameNumber;
 short sTimerHandle;
 unsigned long ulCurrentTimerCount;
 unsigned long ulDeltaTimerCount;
 unsigned long a_ulCounter[C_NumberOfCounter];
 unsigned long ulUsefulDeltaTime;
 unsigned long ulPauseTime;
 MTH_tdxReal xFrameLength;
#if !defined(U64) && !defined(NITRO)
 struct _stTimerCount stRealTimeCount;
 struct _stTimerCount stPauseTime;
 unsigned long ulTickPerMS;
#endif
} tdstEngineTimerStructure;

typedef struct tdstLanguageStructure_
{
	char	szLanguageCode[20];
	char	szLanguageText[20];
}tdstLanguageStructure;

#define M_ulGetUsefulDeltaTimeInMilliSeconds(stTimer) ((stTimer).ulUsefulDeltaTime)
#define M_xGetUsefulDeltaTimeInSeconds(stTimer)\
	(MTH_M_xDiv(MTH_M_xLongToReal(stTimer.ulUsefulDeltaTime),\
				MTH_M_xLongToReal(1000)))
#define M_xGetFrameLength(stTimer) ((stTimer).xFrameLength)

#define _MAX_NAME_LEVEL		30
typedef struct tdstEngineStructure_
{
	tdeEngineMode eEngineMode;
	char szLevelName[_MAX_NAME_LEVEL];
	char szNextLevelName[_MAX_NAME_LEVEL];
	char szFirstLevelName[_MAX_NAME_LEVEL];

	tdeInputMode eInputMode;
	tdeDisplayFixMode eDisplayFixMode;
	unsigned long ulDisplayMode;

	tdstEngineTimerStructure stEngineTimer;

#if !defined(U64) && !defined(NITRO)
	GLD_tdhDevice    hGLDDevice;
	GLD_tdhViewport  hGLDViewport;
#endif

	GLD_tdstViewportAttributes stViewportAttr;
	struct GLI_tdstCamera_	*p_stGameViewportCamera;

#if !defined(U64) && !defined(NITRO)
	void *           hDrawSem;
#endif

	GLD_tdhViewport  hGLDFixViewport;
	GLD_tdstViewportAttributes stFixViewportAttr;

	GLI_tdstSpecificAttributesFor3D stFixAttributes3D;
	struct GLI_tdstCamera_	*p_stFixCamera;

	tdxHandleToViewportManagement	a_hViewportArray;

	LST2_M_DynamicAnchorDeclaration(tdxHandleToNodeCamera) hCameraList;

	LST2_M_DynamicAnchorDeclaration(tdxHandleToFamilyList) hFamilyList;

	LST2_M_DynamicAnchorDeclaration(tdxHandleToAlwaysActiveCharacterNode) hAlwaysActiveCharactersList;

	HIE_tdxHandleToSuperObject	g_hMainActor;
	HIE_tdxHandleToSuperObject	g_hNextMainActor;

	HIE_tdxHandleToSuperObject	h_StdCamCaracter;

	tdstLanguageStructure		*p_stLanguageTable;

	FIL_tdxHandleToFileNameList hLevelNameList;

	POS_tdstCompletePosition	stMainCharacterPosition;
	POS_tdstCompletePosition	stMainCameraPosition;

	long						lSubMapNumber;

	unsigned char				bEngineIsInPaused;
	unsigned char				bEngineHasInPaused;

	char						a_szLevelName[80][_MAX_NAME_LEVEL];
	unsigned char				ucNumberOfLevels;
	unsigned char				ucCurrentLevel;

	unsigned char				ucPreviousLevel;
	unsigned char				ucExitIdToQuitPrevLevel;
	unsigned char				ucLevelGlobalCounter;

	ACP_tdxBool					xDemoMode;
	unsigned char				ucCurrentLanguage;
	unsigned char				ucNbLanguages;

	ACP_tdxBool					bEngineFrozen;

	ACP_tdxBool					bResurection;

	char						cCameraMode;

} tdstEngineStructure;

#ifdef ACP_PC_RETAIL_LAYOUT
#define GAM_M_AssertEngineOffset(field, off) \
    typedef char GAM_ct_assert_eng_##field[(offsetof(tdstEngineStructure, field) == (off)) ? 1 : -1]
GAM_M_AssertEngineOffset(eEngineMode,        0x000);
GAM_M_AssertEngineOffset(eInputMode,         0x05b);
GAM_M_AssertEngineOffset(eDisplayFixMode,    0x05c);
GAM_M_AssertEngineOffset(ulDisplayMode,      0x060);
GAM_M_AssertEngineOffset(stEngineTimer,      0x064);
GAM_M_AssertEngineOffset(hGLDDevice,         0x0d4);
GAM_M_AssertEngineOffset(hGLDViewport,       0x0d6);
GAM_M_AssertEngineOffset(stViewportAttr,     0x0d8);
GAM_M_AssertEngineOffset(hGLDFixViewport,    0x150);
GAM_M_AssertEngineOffset(stFixViewportAttr,  0x154);
GAM_M_AssertEngineOffset(stFixAttributes3D,  0x1c4);
GAM_M_AssertEngineOffset(p_stFixCamera,      0x1cc);
GAM_M_AssertEngineOffset(lSubMapNumber,      0x2bc);
GAM_M_AssertEngineOffset(bEngineIsInPaused,  0x2c0);
GAM_M_AssertEngineOffset(a_szLevelName,      0x2c2);
GAM_M_AssertEngineOffset(ucNumberOfLevels,   0xc22);
GAM_M_AssertEngineOffset(ucCurrentLanguage,  0xc28);
GAM_M_AssertEngineOffset(cCameraMode,        0xc2c);
typedef char GAM_ct_assert_eng_sizeof[(sizeof(tdstEngineStructure) == 0xc30) ? 1 : -1];
typedef char GAM_ct_assert_timer_delta[(offsetof(tdstEngineTimerStructure, ulDeltaTimerCount) == 0x0c) ? 1 : -1];
typedef char GAM_ct_assert_timer_useful[(offsetof(tdstEngineTimerStructure, ulUsefulDeltaTime) == 0x50) ? 1 : -1];
typedef char GAM_ct_assert_timer_tick[(offsetof(tdstEngineTimerStructure, ulTickPerMS) == 0x6c) ? 1 : -1];
typedef char GAM_ct_assert_timer_sizeof[(sizeof(tdstEngineTimerStructure) == 0x70) ? 1 : -1];
#endif

#define C_CamModeNormal 0
#define C_CamModeLook	1

EXTERN CPA_EXPORT struct tdstEngineStructure_ g_stEngineStructure;	/* 0x00500380 */

#ifndef _FIRE_DEADCODE_U64_
EXTERN CPA_EXPORT char	g_cIsLevelOk;		/* 0x00500371 */
#endif

#ifndef _FIRE_DEADCODE_U64_

#endif
#ifndef _FIRE_DEADCODE_U64_

#endif
#ifndef _FIRE_DEADCODE_U64_

#endif

#ifdef  __cplusplus
}
#endif

#endif
