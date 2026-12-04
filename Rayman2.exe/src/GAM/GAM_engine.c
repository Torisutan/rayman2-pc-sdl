#include <stdio.h>
#include <string.h>
#include "AI/AI_globals.h"
#include "MMG/SNA_reloc.h"
#include "MMG/MMG_globals.h"
#include "AI/AI_types.h"
#include "GAM/GAM_globals.h"
#include "GAM/GamOpt.h"
#include "GAM/GAM_PC_session.h"
#include "MGT/MGT_globals.h"
#include "GAM/GAM_types.h"

#include "GAM/TextFrmt.h"
#include "GMT/GMT_types.h"
#include "ERM/CpaError.h"

#include "GAM/GAM_pc.h"

#include "HIE/HIE_types.h"

#include "POS/POS_types.h"
#include "GAM/PlayAnim.h"
#include "SAI/SAI.h"
#include "GLI/Init_Gli.h"
#include "GLI/RasterDefaults.h"
#include "GLI/light.h"
#include "GLI/Camera.h"
#include "FON/FON_globals.h"
#include "GAM/A3d.h"

extern void __cdecl fn_vDestructAllFatherSonLinks(void);  /* 0x0040b0e0 */
extern void __cdecl fn_vKillAllAlways(void);              /* 0x0040c200 */
extern void __cdecl AGO_vInit(void);                     /* 0x0045ffa0 */
extern char *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void);                 /* 0x00492700 */
extern void __cdecl fn_vKillAllAlwaysModel(void);
#include "GAM/Always.h"
#include "SND/sndtype.h"
#include "SND/sndfile.h"
extern void __cdecl MOR_PC_fn_vCleanAllMorphTasks(void); /* 0x00443EF0 */
extern void __cdecl SND_PrintUsedStaticMemory(void);   /* 0x00403290 */
extern void __cdecl fn_vReinitEngineClock(void);
extern void __cdecl fn_vInitAllObjectsWhenNewGameStart(void);
extern void __cdecl fn_vTestUnusedComport(void);
/* 0x0049F8C0 */
static const char GAM_ENG_szHiddenSlot[]     = "HiddenSlot";
char *GAM_gs_pszHiddenSlot = (char *)GAM_ENG_szHiddenSlot;  /* 0x0049F8C0 */
#define GAM_PC_g_ucMode6SaveFlag  GAM_PC_g_ucMode6SaveFlag_storage

/* 0x00422720 */
extern void GLI_xAdjustCameraToViewport(short, short, struct GLI_tdstCamera_ *);

/* 0x00408520 */
extern void __cdecl SND_fn_vSetVolumeLineSound(void *pLine, long lNewVolume);

/* 0x004099d0 */
extern void __cdecl GAM_fn_vSetEngineInLevelMode(void);

extern void __cdecl TFMT_vInitTextAfficheStructure(void);

void         GAM_PC_fn_vCheckMemoryCanary(void);
void __cdecl FUN_004668e0(int iIgnored);
void         fn_vFirstInitObjectTypeStructure(void);
void         GAM_fn_vCreateListOfLevel(void);
void         fn_v_UnclearPreviousLoadedAnims(void);
unsigned char __cdecl GAM_PC_fn_bDeleteSaveSlot(unsigned int uSlot);

/* 0x004A71A4 */
GMT_tdxHandleToGameMaterial GAM_PC_g_hEngineGameMaterial;

#include "GAM/a3x_mem.h"
#include "IPT/IPT_Str.h"

extern void __cdecl SNA_PC_vVerifyCdLevelsFile(void);   /* 0x44DE60 */
extern char __cdecl FUN_00418960(void);
extern char *__cdecl FIL_PC_fn_szGetDirectoryOfLevels(void);
extern void __cdecl FUN_00421820(void);
extern void __cdecl GLI_PC_fn_vSetTexArchiveFileName(const char *name);

#define GAM_g_stMainCharacterPosition (GAM_g_stEngineStructure.stMainCharacterPosition)
#define GAM_g_stMainCameraPosition    (GAM_g_stEngineStructure.stMainCameraPosition)

/* 0x4543c0 */
extern unsigned char fn_bLoadCurrentGameOptions(void);

extern char *__cdecl FIL_PC_fn_szGetDataDir(void);
extern char *__cdecl FIL_PC_fn_szGetSoundDir(void);
extern void __cdecl MTH_fn_vInit(void);
extern void __cdecl GLI_xInitGli(void);
extern void __cdecl fn_vInitFrameLenght(void);
extern void __cdecl GAM_fn_vCreateGameDeviceAndViewPorts(void);
extern void __cdecl GLI_PC_fn_vSetOverlayDevice(unsigned short, unsigned short, void *);
extern void __cdecl GLI_PC_fn_vAllocOverlayBuffer(void);
extern void __cdecl FUN_00407760(void);
extern unsigned char __cdecl FUN_0044f4f0(void);

extern void __cdecl GAM_PC_fn_vProcessExternalCtrlCmds();
#include "SND/sound3D.h"
extern void __cdecl SND_fn_vSetDopplerFactorSound(long factor);

extern int __cdecl SND_fn_bInitDataLoadSnd(const char *_szFileTitle);
extern void __cdecl GAM_PC_fn_vCloseExternalCtrlFile(void);
extern void __cdecl FUN_0044d420(void);

#include "GLI/GLI_Defn.h"

#include "GAM/STRUCTUR/Engmode.h"

#define GAM_g_h_StdCamCaracter (GAM_g_stEngineStructure.h_StdCamCaracter)

/* 0x40b950 */
extern void __cdecl fn_vStartEngineClock(void);
extern void __cdecl fn_vInitAllObjectsWhenPlayerDead(void);
extern void __cdecl IPT_fn_vActivateAllEntryElements(void);
extern void *__cdecl GAM_p_stGetBlockEventSlotMemory(unsigned long);
extern long __cdecl SND_fn_lSendRequestSound(long, long, void *, long, void *);

/* 0x40b950 */
extern long __cdecl GLD_bSetBackgroundColorForDevice(short, unsigned long);
extern void __cdecl SND_fn_vKillAllObjectTypeSound(long);
extern void __cdecl fn_vForceReinitAllObjects(void);
extern void __cdecl GAM_fn_lSaveBlockEventSlotMemory(void *, unsigned long);
extern void __cdecl MOR_fn_vRemoveAllMorphedObjects(void);
extern void __cdecl MGT_fn_vLastDesInitMagnet(void);
extern long __cdecl GLD_bClearViewportWithChoice(short, short, short);

/* 0x004052A0 */
long __cdecl GLD_bDeleteViewport(short hDev_unused, short hVpPacked);

/* 0x4077D0 */
extern void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
extern void __cdecl GAM_fn_vSetGameMemoryInLevel(void);
extern void __cdecl AI_fn_vAIUseLevelMemory(void);

/* 0x00509E74 */
extern struct IPT_tdstInput_ IPT_g_hInputStructure;
#define GAM_PC_a_hINODevice   (IPT_g_hInputStructure.a_hINODevice)
#define GAM_PC_C_lNbINODevice IPT_E_NumberOfDeviceEvent

extern short __cdecl INO_PC_wCheckInitReturnZero(void *_pvIgnored);
extern void  __cdecl INO_PC_fn_vShutdown(void);

/* 0x403290 */
extern void GAM_fn_vSetEngineInFixMode(void);
extern void __cdecl GAM_PC_fn_vCloseCdFallbackFile(void);
extern void __cdecl fn_vLastDesinitFamilyStructure(void);
extern void FON_fn_vDesInitFonts(void);

unsigned char SNA_PC_fn_ucGetLoadType(void);
void GAM_PC_fn_vDeleteEngineFixViewport(void);
void __cdecl GAM_PC_fn_vShutdownInputDevices(void);

/* 0x00492700 */
extern char *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void);
unsigned char __cdecl fn_bPlayerSaveGameGeneral(char *szPath);   /* 0x004103f0 */
unsigned char __cdecl fn_bLevelSaveGameItSelf(char *szPath);     /* 0x00410400 */

extern void (__cdecl *p_fn_vEngine)(void);       /* 0x0049F37C */
extern void (__cdecl *p_fn_vDisplayAll)(void);   /* 0x0049F380 */
void __cdecl GAM_fn_vEngine(void);
void __cdecl fn_vDisplayAll(void);

/* 0x004044A0 */
extern void __cdecl GLI_xSetViewportCamera(short hDevice, short hViewport, long lCam);

/* 0x500554 */
extern void __cdecl SND_fn_vKillAllObjectSound(void);

extern void __cdecl fn_vDesinitFamilyStructureForPriority(unsigned char ucPriority);
extern void __cdecl fn_vDestroyAllHierarchy(HIE_tdstSuperObject *p_stSuperObject);
extern void __cdecl fn_vRemoveAllMicros(void);
extern void __cdecl GAM_PC_fn_vFreeLevelMemoryUseFix(void);

extern void __cdecl GLI_PC_fn_vUnloadTexturesOfKey(unsigned long ulKey);
extern void __cdecl GEO_xDeleteMemoryChannel(unsigned long ulChannel);
extern void __cdecl Mmg_fn_vFreeBlock(unsigned char ucBlockId, unsigned char ucModuleId, void *p_stMyBlocksInfo);
extern void __cdecl Mmg_fn_vDeleteBlock(unsigned char ucBlockId, unsigned char ucModuleId, void *p_stMyBlocksInfo);
extern void __cdecl fn_vFreeAILevelMemory(void);
extern void __cdecl fn_vDeleteAILevelMemory(void);
extern void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
extern void __cdecl GAM_fn_vSetGameMemoryInFix(void);

extern void __cdecl AI_fn_vAIUseFixMemory(void);   /* 0x00466840 */

/* 0x00440AE0 */
extern void __cdecl MGT_PC_fn_vDestroyModifiedObject(short sModuleIdx);
extern void __cdecl MGT_PC_fn_vDestroyMagnetModification(MGT_tdstMagnetModification *p_stMod);
extern void __cdecl MGT_PC_fn_vReleaseActiveMagnetsClearMods(void);

/* 0x0045EDA0 */
extern void __cdecl FIL_fn_vCloseConcatFile(void **hConcatFile);
extern void __cdecl FIL_fn_vFreeGlobalHandleToFileInConcatFile(void);

void fn_vInitGameLoop(void);

void fn_vReinitTheStaticHierarchie(HIE_tdstSuperObject *hSuperObject);

void fn_vInitDeadLoop(void);

void fn_vDesInitDeadLoop(void);

void __cdecl GAM_PC_fn_vCreateEngineGameMaterial(void);

void fn_vFirstInitEngine(void);

void fn_vReputGameViewportCamera(void);

void fn_vDesInitLevelLoop(void);

void GAM_fn_vActualizeAllGameViewportSize(void);
void fn_vValidateAllOption(void);

unsigned char fn_bPlayerSaveGameAll(void);
unsigned char fn_bLevelSaveGameAll(void);

void fn_vDestroyFixViewPort(short _hDevice);

void __cdecl fn_vChangeDetailsValue(unsigned long ulValue);
void __cdecl fn_vChangeMusicVolumeValue(unsigned long ulValue);
void __cdecl fn_vChangeFxVolumeValue(unsigned long ulValue);

/* 0x00403430 */
void __cdecl GAM_PC_fn_vCreateEngineGameMaterial(void)
{
    GAM_PC_g_hEngineGameMaterial = GMT_fn_hCreateGameMaterial();
}
