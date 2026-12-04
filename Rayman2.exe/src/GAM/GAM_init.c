#ifdef WIN32
#include <windows.h>
#endif
#include <stdio.h>
#include <string.h>

#include "GAM/GAM_types.h"
#include "GAM/GAM_globals.h"
#include "GAM/GAM_PC_session.h"
#include "AI/AI_types.h"
#include "SAI/SAI_types.h"
#include "SAI/SAI_globals.h"
#include "SAI/SAI_Codec.h"
#include "ERM/CpaError.h"
#include "MMG/MMG_alloc.h"
#include "MMG/MMG_globals.h"
#include "GEO/GEO_globals.h"
#include "MMG/SNA_reloc.h"
#include "MMG/SNA_pc.h"
#include "MMG/SNA.h"
#include "FIL/FIL_pc.h"
#include "FIL/File.h"
#include "IPT/IPT.h"
#include "RND/RND_globals.h"
#include "GLI/ErrGLI.h"
#include "ALW/ALW_globals.h"
#include "GAM/A3d.h"
#if defined(RAYMAN2_USER_FOLDER)
#include "GAM/GAM_userdir.h"
#endif
/* 0x0049F8C0 */
extern char *GAM_gs_pszHiddenSlot;

/* 0x004A7064 */
extern long GAM_gs_lNbSaveSlots;

extern void __cdecl Mmg_fn_vFirstInitMmgModule(unsigned char ucMaxNbChannel);
extern void __cdecl GMT_fn_vInitFor3DOS(void);
/* 0x00403290 */
extern void __cdecl SND_PrintUsedStaticMemory(void);
/* 0x00403290 */
extern void __cdecl Mmg_fn_cCheckAlignmentValidity(void);

extern void __cdecl GLI_fnv_SetDllFileName(const char *szBaseName);
extern void __cdecl GLI_fnv_SetDllName(const char *name);
extern void __cdecl GLI_fnv_SetDriverName(const char *name);
extern void __cdecl GLI_fnv_SetDeviceName(const char *name);
extern void __cdecl GLI_fnv_SetModeByString(char *value);
extern void __cdecl GLI_PC_fn_vParseTexturesMemIni(char *value);
extern void __cdecl FUN_00424fe0(unsigned int arg);

extern void __cdecl GEO_xInitGEOError(void);         /* 0x0041BBE0 */
extern void __cdecl IPT_fn_vFirstInitInput(void);    /* 0x0042DE50 */
extern void __cdecl RND_fn_vFirstInitRandom(void);   /* 0x00449A50 */
extern void __cdecl fn_vFirstInitGameMemory(void);   /* 0x004077A0 */
extern void __cdecl fn_vFirstInitAIMemory(void);     /* 0x00466770 */

/* 0x00449f00 */
extern void __cdecl SAI_fn_vFirstInit(void);
extern void __cdecl SAI_fn_vSAIUseFixMemory(void);   /* 0x00449fe0 */

/* 0x004928d0 */
extern unsigned char FIL_PC_g_ucInitMarker;

/* 0x0041bc60 */
extern void __cdecl FUN_00421860(unsigned int arg);

/* 0x0044fa80 */
extern void __cdecl RND_fn_vComputeRandomTable(void);
extern void __cdecl RND_fn_vRemapRandomTable(void);
#include "SND/sndtype.h"
#include "SND/sndfile.h"

void __cdecl GAM_fn_vSetGameMemoryInLevel(void);
void __cdecl GEO_xCreateMemoryChannel(unsigned char ucChannel, unsigned long ulSize);
void __cdecl fn_vInitAIFixMemory(unsigned long ulSize);
void __cdecl fn_vInitAILevelMemory(unsigned long ulSize);
void __cdecl AI_fn_vAIUseLevelMemory(void);
void __cdecl GLI_PC_fn_vInitGliBlock0(uint32_t ulSize);
void __cdecl GLI_PC_fn_vInitGliBlock1(uint32_t ulSize);
void __cdecl IPT_fn_vInitMemory(unsigned long _ulMemSize);
void __cdecl SAI_fn_vInitFixMemory(unsigned long _ulMemSize);
void __cdecl SAI_fn_vInitLevelMemory(unsigned long _ulMemSize);
void __cdecl SAI_fn_vSAIUseLevelMemory(void);
void FON_fn_vFirstInitFONMemory(unsigned long _ulFontTextMemorySize);

extern char *__cdecl FIL_PC_fn_szGetDirectoryOfLevels(void);
extern void __cdecl GLI_FatalExitOrSleep(void);

extern long __cdecl GLI_fnl_InitDll(void);

/* 0x00492690 */
extern void __cdecl FIL_PC_fn_vSetDataDir(char *param_1);

#  define GLILOAD_ERR_MSG    "Graphics Dll not found, run install"  /* 0x0049f3c8 */
#  define GLILOAD_ERR_TITLE  "Setup problem"                        /* 0x0049f3ec */

#ifndef RAYMAN2_NO_PROTECTION   /* protection gate of FUN_00405850 */
void *GAM_PC_g_pvGliLoadResume;   /* 0x00511414 */
void *GAM_PC_g_pvGliLoadExit;     /* 0x00511334 */
#endif /* RAYMAN2_NO_PROTECTION */
extern void __cdecl GLI_FatalExitOrSleep(void);   /* 0x004011C0 */

#define GAM_PC_M_vNop8 \
    __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 \
    __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90 __asm _emit 0x90

#  define UBIINI_FILE        "\\Ubi.ini"        /* 0x0049f40c */
#  define UBIINI_SEC_GLI     "Rayman2"          /* 0x0049f2f0 */
#  define UBIINI_SEC_GAME    "RAYMAN2"          /* 0x0049f310 */
#  define UBIINI_EMPTY       ""                 /* 0x004a6abc */
#  define UBIINI_K_DLLFILE   "GLI_DllFile"      /* 0x0049f4ac */
#  define UBIINI_K_DLL       "GLI_Dll"          /* 0x0049f4a4 */
#  define UBIINI_K_DRIVER    "GLI_Driver"       /* 0x0049f498 */
#  define UBIINI_K_DEVICE    "GLI_Device"       /* 0x0049f48c */
#  define UBIINI_K_MODE      "GLI_Mode"         /* 0x0049f480 */
#  define UBIINI_K_TEXMEM    "TexturesMem"      /* 0x0049f470 */
#  define UBIINI_D_AGP       "Agp"              /* 0x0049f47c */
#  define UBIINI_K_PARTRATE  "ParticuleRate"    /* 0x0049f458 */
#  define UBIINI_D_MEDIUM    "Medium"           /* 0x0049f468 */
#  define UBIINI_V_NULL      "Null"             /* 0x0049f450 */
#  define UBIINI_V_LOW       "Low"              /* 0x0049f44c */
#  define UBIINI_V_HIGH      "High"             /* 0x0049f444 */
#  define UBIINI_K_SOUNDHD   "SoundOnHD"        /* 0x0049f434 */
#  define UBIINI_D_ZERO      "0"                /* 0x0049f440 */
#  define UBIINI_K_COMPLETE  "Complete"         /* 0x0049f420 */
#  define UBIINI_D_ONE       "1"                /* 0x0049f42c */

long GAM_PC_g_lSoundOnHD;    /* 0x004A6ADC */
long GAM_PC_g_lComplete;     /* 0x004A6AE0 */

void __cdecl GAM_PC_fn_vLoadExternalCtrlSoundBanks(void);

void __cdecl fn_vSetDefaultGameOptionsFileName(char *pszSrc);   /* 0x00407B20 */
void __cdecl fn_vSetCurrentGameOptionsFileName(char *pszSrc);   /* 0x00407B50 */
void __cdecl GLD_vSetFrameSynchro(const char *szKey, const char *szValue, const char *szPercent); /* 0x00420D20 */
void __cdecl GLI_PC_fn_vOpenFileWithCdFallback(char *path);            /* 0x0045ECC0 */
void __cdecl GLI_fn_vCloseBigFileTextures(void);                         /* 0x004251B0 */
void __cdecl GLI_fn_vOpenBigFileTextures(char *p_szArchivePath);       /* 0x004250D0 */
void __cdecl IPT_PC_fn_vCreateMouseDevice(long _lParam);               /* 0x0042E040 */

#include "INO/INO.h"

#include "GLI/GLI_globals.h"

extern void __cdecl GLI_PC_fn_vAllocOverlayBuffer(void);                                          /* 0x0045ec40 */
extern void __cdecl GLI_PC_fn_vShowProgressUiImage(struct GLI_PC_stProgressUi *p_stUiObject);        /* 0x0045ee10 */
extern void __cdecl GLI_DrawProgressBarFrameAndFill(int ui_object);            /* 0x0045f420 */
extern void __cdecl GLI_PC_fn_vDisableProgressUiAndClearName(struct GLI_PC_stProgressUi *p_stUiObject);                          /* 0x0045fc70 */
extern void __cdecl GLI_PC_fn_vResetAndLoadProgressUiImage(struct GLI_PC_stProgressUi *p_stUiObject, char *p_szName, int iFmt); /* 0x0045fbf0 */
extern long __cdecl SND_pc_fn_lGetTwicePlus25(void);                           /* 0x00451440 */

/* 0x00450480 */
extern void __cdecl GAM_PC_fn_vCloseCdFallbackFile(void);

/* 0x004507b0 */
extern int __stdcall SND_fn_bStartLoadBanks(void);
extern int __stdcall SND_fn_bInitBank(int _iBankNum);
extern int __stdcall SND_fn_bEndLoadBanks(void);

extern void *__cdecl GLI_PC_fn_p_vAlloc(unsigned long ulSize);                         /* 0x0045DC60 */

/* 0x004508a0 */
extern void *__cdecl GAM_PC_fn_hGetAppInstance(void);

extern void __cdecl FUN_0045ec20(void);

#include "GAM/ObjType.h"

extern char         *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void);
extern char         *__cdecl FIL_PC_fn_szGetDirectoryOfLevels(void);
extern unsigned char __cdecl FIL_fn_bDestroyFileOrDirectory(char *_szFileName);
extern void         *__cdecl FIL_fn_hSearchFile(char *_szFileName, unsigned long ulAttrib);
extern unsigned char __cdecl FIL_fn_bIsFileExist(char *_szFileName);   /* 0x004929c0 */
struct FIL_tdstFileNameListElement_;
extern void          __cdecl FIL_fn_vDestroyOnElementInFileNameList(
                                 struct FIL_tdstFileNameListElement_ *hElem);  /* 0x00492930 */

extern unsigned char __cdecl GAM_PC_fn_bBuildSaveSlotPath(char *p_szOut, long lSlot);

void FUN_00403690(void);

void GLI_PC_fn_vFirstInitErrAndMemory(void);
void FIL_fn_vFirstInit(void);
void FUN_0044d410(void);
unsigned char __cdecl FUN_0044f4f0(void);
void __cdecl SNA_PC_fn_vSetLoadType(unsigned char ucValue);
void GAM_fn_vSetEngineInFixMode(void);
void FIL_PC_fn_vInitTempPath(void);
void GAM_PC_fn_vOpenDsbAndReadStateDword(unsigned long ulArg);
void __cdecl GAM_PC_fn_vLoadGliDll(void);
void FUN_00405a30(void);
void __cdecl GAM_PC_fn_vProcessExternalCtrlCmds(short nCount);

void __cdecl FUN_0044f500(unsigned char ucValue);

void __cdecl AI_fn_vAIUseFixMemory(void);
void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
void __cdecl GAM_fn_vSetGameMemoryInFix(void);

void __cdecl FUN_00414e70(float xRate);

#include "GAM/a3x_mem.h"

void __cdecl GAM_PC_fn_vSetParticuleRate(float xRate);
