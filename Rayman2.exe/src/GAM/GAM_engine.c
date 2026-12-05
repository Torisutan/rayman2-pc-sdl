#include <stdio.h>
#include <string.h>
#include "AI/AI_globals.h"
#include "MMG/SNA_reloc.h"
#include "MMG/MMG_globals.h"
#include "AI/AI_types.h"
#include "GAM/GAM_globals.h"
#include "GAM/GamOpt.h"
#include "GAM/ZeMem.h"
#include "GAM/ObjType.h"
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
#include "GLI/watrplan.h"
#include "GLI/light.h"
#include "GLI/Camera.h"
#include "FON/FON_globals.h"
#include "GAM/A3d.h"

#include "AGO/AGO_pub.h"
#include "FIL/File.h"
#include "GAM/Always.h"
#include "SND/sndtype.h"
#include "SND/sndfile.h"
extern void __cdecl MOR_PC_fn_vCleanAllMorphTasks(void); /* 0x00443EF0 */
extern void __cdecl SND_PrintUsedStaticMemory(void);   /* 0x00403290 */
#include "GAM/Clock.h"

/* 0x0049F8C0 */
static const char GAM_ENG_szHiddenSlot[]     = "HiddenSlot";
char *GAM_gs_pszHiddenSlot = (char *)GAM_ENG_szHiddenSlot;  /* 0x0049F8C0 */
#define GAM_PC_g_ucMode6SaveFlag  GAM_PC_g_ucMode6SaveFlag_storage

#include "SND/SND.h"

/* 0x004099d0 */
void         GAM_PC_fn_vCheckMemoryCanary(void);
void __cdecl FUN_004668e0(int iIgnored);
unsigned char __cdecl GAM_PC_fn_bDeleteSaveSlot(unsigned int uSlot);

/* 0x004A71A4 */
GMT_tdxHandleToGameMaterial GAM_PC_g_hEngineGameMaterial;

#include "GAM/a3x_mem.h"
#include "IPT/IPT_Str.h"

extern void __cdecl SNA_PC_vVerifyCdLevelsFile(void);   /* 0x44DE60 */
extern char __cdecl FUN_00418960(void);
extern void __cdecl FUN_00421820(void);
extern void __cdecl GLI_PC_fn_vSetTexArchiveFileName(const char *name);

#define GAM_g_stMainCharacterPosition (GAM_g_stEngineStructure.stMainCharacterPosition)
#define GAM_g_stMainCameraPosition    (GAM_g_stEngineStructure.stMainCameraPosition)

/* 0x4543c0 */
extern unsigned char fn_bLoadCurrentGameOptions(void);

#include "MTH/MTH_fopt.h"
extern void __cdecl GLI_PC_fn_vSetOverlayDevice(unsigned short, unsigned short, void *);
extern void __cdecl GLI_PC_fn_vAllocOverlayBuffer(void);
extern void __cdecl FUN_00407760(void);
extern unsigned char __cdecl FUN_0044f4f0(void);

extern void __cdecl GAM_PC_fn_vProcessExternalCtrlCmds();
#include "SND/sound3D.h"

extern int __cdecl SND_fn_bInitDataLoadSnd(const char *_szFileTitle);
extern void __cdecl GAM_PC_fn_vCloseExternalCtrlFile(void);
extern void __cdecl FUN_0044d420(void);

#include "GLI/GLI_Defn.h"

#include "GAM/STRUCTUR/Engmode.h"

#define GAM_g_h_StdCamCaracter (GAM_g_stEngineStructure.h_StdCamCaracter)

#include "IPT/IPT_Main.h"
extern void *__cdecl GAM_p_stGetBlockEventSlotMemory(unsigned long);

#include "GLI/GLD.h"
extern void __cdecl GAM_fn_lSaveBlockEventSlotMemory(void *, unsigned long);
#include "MOR/MOR.h"
#include "MGT/MGTProto.h"

#include "GEO/GeoMem.h"

/* 0x00509E74 */
extern struct IPT_tdstInput_ IPT_g_hInputStructure;
#define GAM_PC_a_hINODevice   (IPT_g_hInputStructure.a_hINODevice)
#define GAM_PC_C_lNbINODevice IPT_E_NumberOfDeviceEvent

extern short __cdecl INO_PC_wCheckInitReturnZero(void *_pvIgnored);
extern void  __cdecl INO_PC_fn_vShutdown(void);

/* 0x403290 */
extern void __cdecl GAM_PC_fn_vCloseCdFallbackFile(void);
#include "GAM/Family.h"
#include "FON/FonPub.h"

unsigned char SNA_PC_fn_ucGetLoadType(void);
void GAM_PC_fn_vDeleteEngineFixViewport(void);
void __cdecl GAM_PC_fn_vShutdownInputDevices(void);

unsigned char __cdecl fn_bPlayerSaveGameGeneral(char *szPath);   /* 0x004103f0 */
unsigned char __cdecl fn_bLevelSaveGameItSelf(char *szPath);     /* 0x00410400 */

extern void (__cdecl *p_fn_vEngine)(void);       /* 0x0049F37C */
extern void (__cdecl *p_fn_vDisplayAll)(void);   /* 0x0049F380 */
void __cdecl GAM_fn_vEngine(void);

/* 0x500554 */
extern void __cdecl fn_vRemoveAllMicros(void);
extern void __cdecl GAM_PC_fn_vFreeLevelMemoryUseFix(void);

extern void __cdecl GLI_PC_fn_vUnloadTexturesOfKey(unsigned char ucChannel);
#include "MMG/CpaMmg.h"

/* 0x00440AE0 */
extern void __cdecl MGT_PC_fn_vDestroyModifiedObject(short sModuleIdx);
extern void __cdecl MGT_PC_fn_vDestroyMagnetModification(MGT_tdstMagnetModification *p_stMod);
extern void __cdecl MGT_PC_fn_vReleaseActiveMagnetsClearMods(void);

/* 0x0045EDA0 */
void __cdecl GAM_PC_fn_vCreateEngineGameMaterial(void);

/* 0x00403430 */
void __cdecl GAM_PC_fn_vCreateEngineGameMaterial(void)
{
    GAM_PC_g_hEngineGameMaterial = GMT_fn_hCreateGameMaterial();
}
