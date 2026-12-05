#if !defined(__BASIC_H__)
#define __BASIC_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "cpa_expt.h"
#include "acp_base.h"
#include "GLI/GLD.h"

#if defined(__cplusplus)
extern "C"
{
#endif

extern CPA_EXPORT void fn_vSetFirstLevelName(char * _szName);
extern CPA_EXPORT char *fn_p_szGetFirstLevelName(void);

extern CPA_EXPORT void fn_vSetLevelName(char * _szName);
extern CPA_EXPORT char *fn_p_szGetLevelName(void);

extern CPA_EXPORT void fn_vSetNextLevelName(char * _szName);
extern CPA_EXPORT char *fn_p_szGetNextLevelName(void);
extern CPA_EXPORT void fn_vFreeNextLevelName(void);
extern CPA_EXPORT unsigned char fn_bIsNextLevelNameValid(void);

extern CPA_EXPORT long fn_lGetSubMapNumber(void);

extern CPA_EXPORT void fn_vChangeViewPortPercent
(
	unsigned long	_ulMode,
	unsigned long	_ulWhat,
	unsigned long	_ulWidth,
	unsigned long	_ulHeight,
	unsigned long	_ulClipTop,
	unsigned long	_ulClipLeft,
	unsigned long	_ulClipBottom,
	unsigned long	_ulClipRight,
	int				_iPosX,
	int				_iPosY
);

extern CPA_EXPORT void fn_vChangeViewportRatio ( unsigned long ulMode, MTH_tdxReal xRatio) ;

extern CPA_EXPORT void GAM_fn_vActualizeAllGameViewportSize(void);
extern CPA_EXPORT void GAM_fn_vCreateGameDeviceAndViewPorts(void);
extern CPA_EXPORT void GAM_fn_vDestroyGameDeviceAndViewPorts(void);
extern CPA_EXPORT void fn_vCreateFixViewPort(GLD_tdhDevice _hDevice);
extern CPA_EXPORT void fn_vDestroyFixViewPort(GLD_tdhDevice _hDevice);
extern CPA_EXPORT void fn_vChangeFixViewPortSize(unsigned long _ulXMin,unsigned long _ulYMin,unsigned long _ulXMax,unsigned long _ulYMax);
extern CPA_EXPORT void fn_vCreateFixCamera(void);
extern CPA_EXPORT void fn_vCreateGameViewPortCamera(void);
extern CPA_EXPORT void fn_vReputGameViewportCamera(void);
extern CPA_EXPORT void GAM_fn_vAskToChangeLevel(char *szNewLevelName, ACP_tdxBool _bAskForAutosave ) ;

extern CPA_EXPORT void GAM_fn_vCreateListOfLevel(void);

extern CPA_EXPORT unsigned char GAM_fn_bIsEngineInFixMode(void);
extern CPA_EXPORT unsigned char GAM_fn_bIsEngineInLevelMode(void);

extern CPA_EXPORT void GAM_fn_vSetEngineInFixMode(void);
extern CPA_EXPORT void GAM_fn_vSetEngineInLevelMode(void);

extern CPA_EXPORT void GAM_fn_vTreatExeParameters(void);
extern CPA_EXPORT void GAM_fn_vReadUbiIniFileForGame(void);

extern CPA_EXPORT void fn_vSetEngineInPaused(void);
extern CPA_EXPORT void fn_vResetEngineFromPaused(void);
extern CPA_EXPORT unsigned char fn_bIsEngineInPause(void);

/* 0x00405170 */
void GAM_PC_fn_vDeleteEngineFixViewport(void);
/* 0x00405850 */
void __cdecl GAM_PC_fn_vLoadGliDll(void);

#if defined(__cplusplus)
}
#endif

#endif
