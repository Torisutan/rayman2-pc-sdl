#if !defined(__BASIC_H__)
#define __BASIC_H__

#if _MSC_VER >= 1000
#pragma once
#endif

#include "GAM/Options/Options.h"
#include "GAM/Header.h"
#include "GLI/GLD.h"
#if defined(__cplusplus)
extern "C"
{
#endif

M_BeginDeclareEnumerate(tdeEngineDisplayMode)
 edmDisplayModeAll                  = 0x00000000,
 edmDisplayModeGouraud              = 0x00000001,
 edmDisplayModeTexture              = 0x00000002,
 edmDisplayModeUseStaticLight       = 0x00000003,
 edmDisplayModeUseRLI               = 0x00000004,
 edmDisplayModeWired                = 0x00000005,
 edmDisplayModeChromed              = 0x00000006,
 edmNumberOfDisplayMode
M_EndDeclareEnumerate(tdeEngineDisplayMode,unsigned long)

#if !defined(U64) && !defined(NITRO)

typedef struct tdstPreferences_
{
	char cAsk;
	char cBinary;
	char cSave;
	char szBinaryDirectory[64];

    char cBinaryDsc;
} tdstPreferences;
extern CPA_EXPORT void GAM_fn_vSavePreferences(void);
#endif

void fn_vChangeEngineMode(tdeEngineMode eNewMode);
tdeEngineMode fn_eGetEngineMode();

extern CPA_EXPORT char *fn_zsGetCharaterFilenameByEngineObject(char *_szFilename,struct tdstEngineObject_ *_stEngineObject,unsigned char _bCommon);
extern CPA_EXPORT char *fn_zsGetCharaterFilenameByTypeName(char *_szFilename,char *_szFamily,char *_szModel,char *_szPersonnal,unsigned char _bCommon);
extern CPA_EXPORT char *fn_zsGetLevelFilename(char *_szFilename,char *_szLevelName,char *_szExtension);
extern CPA_EXPORT char *fn_zsGetActualLevelFilename(char *_szFilename,char *_szExtension);

extern CPA_EXPORT unsigned char fn_bIsLevelExist(char *_szLevelName);

extern CPA_EXPORT void fn_vSetFirstLevelName(char * _szName);
extern CPA_EXPORT char *fn_p_szGetFirstLevelName(void);

extern CPA_EXPORT void fn_vSetLevelName(char * _szName);
extern CPA_EXPORT char *fn_p_szGetLevelName(void);

extern CPA_EXPORT void fn_vSetNextLevelName(char * _szName);
extern CPA_EXPORT char *fn_p_szGetNextLevelName(void);
extern CPA_EXPORT void fn_vFreeNextLevelName(void);
extern CPA_EXPORT unsigned char fn_bIsNextLevelNameValid(void);

extern CPA_EXPORT long fn_lGetSubMapNumber(void);

extern CPA_EXPORT void GAM_fn_vSetSlotName(short _wSlotdId, char *_szSlotName);
extern CPA_EXPORT char *GAM_fn_szGetSlotName(short _wSlotId);
extern CPA_EXPORT unsigned char GAM_fn_bIsSlotNameValid(const char *_szName);
unsigned char GAM_fn_bIsSlotValid(short _wSlotdId);

extern CPA_EXPORT void fn_vRecurseSetDisplayBoudingVolumeFlag(HIE_tdxHandleToSuperObject _hSuperObject,unsigned char _bOnOff);

long fn_lAToI(char *szString);
MTH_tdxReal fn_fAToF(char *szString);
void fn_vInitAndRegisterAllScriptSections(void);

extern CPA_EXPORT void fn_vSetDisplayFlag(tdeEngineDisplayMode ulFlag,unsigned char ucValue);
extern CPA_EXPORT void fn_vSetGLIDisplayFlag(unsigned long *p_DisplayMode,tdeEngineDisplayMode ulFlag,unsigned char ucValue);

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
/* 0x00405930 */
extern void GAM_fn_vReadStringInUbiIniFile( char *_szKey, char *_szID, unsigned long _ulSize, char *_szBuffer );
extern void GAM_fn_vWriteStringInUbiIniFile( char *_szKey, char *_szID, char *_szBuffer );

extern CPA_EXPORT void fn_vSetEngineInPaused(void);
extern CPA_EXPORT void fn_vResetEngineFromPaused(void);
extern CPA_EXPORT unsigned char fn_bIsEngineInPause(void);

extern CPA_EXPORT void fn_vSetDisplayFixFlag(enum tdeDisplayFixMode_ _eValue);

extern void GAM_fn_vInitDemoTimer();
extern void GAM_fn_vTestDemoTimer();
extern void GAM_fn_vReturnToMenuLevel();
extern void GAM_fn_vLaunchDemoMode();

extern void *GAM_PC_g_pvGliLoadResume;   /* 0x00511414 */
extern void *GAM_PC_g_pvGliLoadExit;     /* 0x00511334 */
extern long GAM_PC_g_lSoundOnHD;         /* 0x004A6ADC */
extern long GAM_PC_g_lComplete;          /* 0x004A6AE0 */

#if defined(__cplusplus)
}
#endif

#endif
