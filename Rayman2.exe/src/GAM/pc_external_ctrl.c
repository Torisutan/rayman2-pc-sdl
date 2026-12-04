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

static const char GAM_INIT_szRbMode[]      = "rb";
/* 0x0049F8C0 */
extern char *GAM_gs_pszHiddenSlot;

/* 0x004A7064 */
extern long GAM_gs_lNbSaveSlots;
#define GAM_INIT_ulSlotCount  (*(unsigned int *)&GAM_gs_lNbSaveSlots)

extern unsigned char g_ucErmModuleId;   /* 0x0049F14C */
#define GAM_PC_g_ucErmChannelIdA g_ucErmModuleId
#define GAM_PC_g_ucErmChannelIdB GAM_PC_gs_ucErmChannelIdB

extern void __cdecl Mmg_fn_vFirstInitMmgModule(unsigned char ucMaxNbChannel);
extern void __cdecl GMT_fn_vInitFor3DOS(void);
/* 0x0042DEC0 */
void __cdecl IPT_PC_fn_vInitInputDevices(short sHistoricSize, HINSTANCE hInstance, HWND hWindow, long lParam);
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

/* 0x00501420 */
static char GAM_PC_szDirTail[16];
#include "SND/sndtype.h"
#include "SND/sndfile.h"

/* 0x004A22A4 */
unsigned char GAM_PC_g_ucLevelMemInitPasses = 2;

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

/* 0x0044f530 */
static const char GAM_PC_szPleaseInsertCD[] = "Please insert the CD";

extern char *__cdecl FIL_PC_fn_szGetDirectoryOfLevels(void);
extern void __cdecl GLI_FatalExitOrSleep(void);

extern long __cdecl GLI_fnl_InitDll(void);

/* 0x00492690 */
extern void __cdecl FIL_PC_fn_vSetDataDir(char *param_1);

#  define GLILOAD_ERR_MSG    "Graphics Dll not found, run install"  /* 0x0049f3c8 */
#  define GLILOAD_ERR_TITLE  "Setup problem"                        /* 0x0049f3ec */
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
extern void          __cdecl FIL_fn_vDestroyOnElementInFileNameList(
                                 struct FIL_tdstFileNameListElement_ *hElem);  /* 0x00492930 */

extern unsigned char __cdecl GAM_PC_fn_bBuildSaveSlotPath(char *p_szOut, long lSlot);

void FUN_00403690(void);
void FIL_fn_vFirstInit(void);
void FUN_0044d410(void);
unsigned char __cdecl FUN_0044f4f0(void);
void __cdecl SNA_PC_fn_vSetLoadType(unsigned char ucValue);
void GAM_fn_vSetEngineInFixMode(void);
void FIL_PC_fn_vInitTempPath(void);
void GAM_PC_fn_vOpenDsbAndReadStateDword(unsigned long ulArg);
void __cdecl GAM_PC_fn_vLoadGliDll(void);
void __cdecl GAM_PC_fn_vProcessExternalCtrlCmds(short nCount);

void __cdecl FUN_0044f500(unsigned char ucValue);

void __cdecl AI_fn_vAIUseFixMemory(void);
void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
void __cdecl GAM_fn_vSetGameMemoryInFix(void);

void __cdecl FUN_00414e70(float xRate);

#include "GAM/a3x_mem.h"

void __cdecl GAM_PC_fn_vSetParticuleRate(float xRate);

/* 0x0044f4d0 */
void __cdecl SNA_PC_fn_vSetLoadType(unsigned char ucValue)
{
    SNA_PC_g_ucMemorySnapshot = ucValue;
}

/* 0x005116ec */
unsigned char SNA_PC_fn_ucGetLoadType(void)
{
    return SNA_PC_g_ucMemorySnapshot;
}

/* 0x0044f4f0 */
unsigned char __cdecl FUN_0044f4f0(void)
{
    return GAM_g_b4b7464;   /* 0x004b7464 */
}

/* 0x0044f500 */
void __cdecl FUN_0044f500(unsigned char ucValue)
{
    GAM_g_b4b7464 = ucValue;
}

/* 0x0044f510 */
void __cdecl GAM_PC_fn_vCloseExternalCtrlFile(void)
{
    if (GAM_PC_g_stExternalCtrlFile.hFile != SNA_PC_C_hInvalidFile)
        SNA_PC_bCloseFile(&GAM_PC_g_stExternalCtrlFile);
}
void __cdecl GAM_PC_fn_vOpenDsbFile(int lMode, const char *szOpenMode)
{
    /* 0x00404da0 */
    char szPath[256];
    char szOrig[256];
    char cMode;

    if (GAM_PC_g_stExternalCtrlFile.hFile != SNA_PC_C_hInvalidFile)
    {
        GAM_PC_fn_vCloseExternalCtrlFile();
    }
    switch (lMode)
    {
    case 0:
        break;
    case 1:
        strcpy(szPath, FIL_PC_fn_szGetDataDir());
        strcat(szPath, "\\");
        strcat(szPath, "Game.dsb");
        break;
    case 2:
        strcpy(szPath, FIL_PC_fn_szGetDirectoryOfLevels());
        strcat(szPath, "\\");
        strcat(szPath, fn_p_szGetLevelName());
        strcat(szPath, "\\");
        strcat(szPath, fn_p_szGetLevelName());
        strcat(szPath, ".");
        strcat(szPath, "d");
        strcat(szPath, "s");
        strcat(szPath, "b");
        break;
    default:
        return;
    }

    cMode = (szOpenMode[0] == 'w') ? 1 : 2;
    if (SNA_PC_bOpenFile(szPath, cMode, 2, &GAM_PC_g_stExternalCtrlFile) == 0)
    {
        strcpy(szOrig, szPath);
        sprintf(szPath, "%c\\\\%s", g_cCDROM, szOrig);   /* 0x004A06D8 */
        while (SNA_PC_bOpenFile(szPath, cMode, 2, &GAM_PC_g_stExternalCtrlFile) == 0)
        {
            if (Erm_fn_iMessageBox((char *)GAM_PC_szPleaseInsertCD,
                                   (char *)GAM_PC_szPleaseInsertCD, 0x40035) == 2)
            {
                GLI_FatalExitOrSleep();
            }
        }
        strcpy(szPath, szOrig);
    }
}

/* 0x0044f870 */
void GAM_PC_fn_vOpenDsbAndReadStateDword(unsigned long ulArg)
{
    /* 0x0044f530 */
    GAM_PC_fn_vOpenDsbFile((int)ulArg, GAM_INIT_szRbMode);
    GAM_PC_g_stExternalCtrlFile.ulValid =
        (unsigned long)SNA_PC_M_bReadFile(GAM_PC_g_stExternalCtrlFile.hFile,
                                          &GAM_PC_g_stExternalCtrlFile.uKey.ulState,
                                          4, &ulArg);
}

/* 0x0044f8b0 */
void __cdecl GAM_PC_fn_vReadExternalCtrlDwordInto(unsigned int *_p_uDst)
{
    SNA_fn_ulFRead(_p_uDst, 4, 1, &GAM_PC_g_stExternalCtrlFile);
}

/* 0x0044f8d0 */
unsigned int __cdecl GAM_PC_fn_ulReadExternalCtrlDword(void)
{
    unsigned int uC;
    SNA_fn_ulFRead(&uC, 4, 1, &GAM_PC_g_stExternalCtrlFile);
    return uC;
}

/* 0x0044f8f0 */
void __cdecl GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(void *_p_vBuffer)
{
    unsigned int uwLength;

    SNA_fn_ulFRead(&uwLength, 2, 1, &GAM_PC_g_stExternalCtrlFile);
    SNA_fn_ulFRead(_p_vBuffer, 1, uwLength & 0xffffu, &GAM_PC_g_stExternalCtrlFile);
}

/* 0x0044f930 */
void __cdecl GAM_PC_fn_vReadExternalCtrlBytes(void *_p_vBuffer, size_t _ulBytes)
{
    SNA_fn_ulFRead(_p_vBuffer, 1, _ulBytes, &GAM_PC_g_stExternalCtrlFile);
}

/* 0x0044f950 */
unsigned long __cdecl GAM_PC_fn_ulReadExternalCtrlCmd(void)
{
    unsigned long ulWord;
    if (GAM_PC_g_stExternalCtrlFile.hFile == SNA_PC_C_hInvalidFile)
        return 0xffffffff;
    if (GAM_PC_g_stExternalCtrlFile.ulValid == 0)
        return 0xffff;
    if (SNA_fn_ulFRead(&ulWord, 4, 1, &GAM_PC_g_stExternalCtrlFile) < 1)
        return 0xffff;
    return ulWord;
}

/* 0x0044f9a0 */
void __cdecl GAM_PC_fn_vReadExternalCtrlLevelNames(void)
{
    unsigned char ucFirstWord[4];
    unsigned int  ulTag;
    char          szName[52];
    unsigned int  ulIndex;

    GAM_PC_fn_vReadExternalCtrlDwordInto((unsigned int *)ucFirstWord);
    GAM_g_stEngineStructure.ucNumberOfLevels = 0;
    GAM_g_stEngineStructure.ucCurrentLevel = ucFirstWord[0];
    GAM_PC_fn_vReadExternalCtrlDwordInto(&ulTag);
    while (ulTag != 0xffff)
    {
        if (ulTag == 0x1f)
        {
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
            if (g_cIsLevelOk == 0 &&
                (GAM_g_stEngineStructure.ucNumberOfLevels == GAM_g_stEngineStructure.ucCurrentLevel ||
                 GAM_g_stEngineStructure.ucNumberOfLevels == 0))
            {
                fn_vSetFirstLevelName(szName);
            }
            ulIndex = GAM_g_stEngineStructure.ucNumberOfLevels;
            GAM_g_stEngineStructure.ucNumberOfLevels = (unsigned char)(GAM_g_stEngineStructure.ucNumberOfLevels + 1);
            strcpy(GAM_g_stEngineStructure.a_szLevelName[ulIndex], szName);
        }
        GAM_PC_fn_vReadExternalCtrlDwordInto(&ulTag);
    }
}
void __cdecl GAM_PC_fn_vReadExternalCtrlRandomTable(void)
{
    unsigned int ulTag;
    unsigned int ulSize;

    GAM_PC_fn_vReadExternalCtrlDwordInto(&ulSize);
    RND_g_stRandomStructure.ulSizeOfTable = ulSize;
    Mmg_fn_vInitSpecificBlock(0, (unsigned char)ulSize,
                              g_a_p_stMmgModuleBlocksInfo[g_ucRNDModuleId],
                              ulSize * 4 + 4, 100000, 1, 0);
    Mmg_fn_v_SetModeAlloc(g_ucRNDModuleId, 0, 0);
    RND_g_stRandomStructure.p_ulTable = (unsigned long *)fn_p_vGenAlloc(RND_g_stRandomStructure.ulSizeOfTable * 4, 0);

    GAM_PC_fn_vReadExternalCtrlDwordInto(&ulTag);
    while (ulTag != 0xffff)
    {
        if (ulTag == 0x21)
        {
            RND_fn_vComputeRandomTable();
            RND_fn_vRemapRandomTable();
        }
        else if (ulTag == 0x22)
        {
            GAM_PC_fn_vReadExternalCtrlBytes(RND_g_stRandomStructure.p_ulTable, RND_g_stRandomStructure.ulSizeOfTable * 4);
            RND_fn_vRemapRandomTable();
        }
        GAM_PC_fn_vReadExternalCtrlDwordInto(&ulTag);
    }
}

/* 0x0044fb60 */
void __cdecl GAM_PC_fn_vReadExternalCtrlDirectories(void)
{
    unsigned int ulTag;
    char         szName[52];
    char         szPath0[256];
    char         szPath1[256];
    char         szPath2[256];

    GAM_PC_fn_vReadExternalCtrlDwordInto(&ulTag);
    while (ulTag != 0xffff)
    {
        switch (ulTag)
        {
        case 0x29:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
            FIL_PC_fn_vSetSoundDir(szName);
            break;
        case 0x2a:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
            break;
        case 0x2b:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
            strcpy(szPath0, FIL_PC_fn_szGetDataDir());
            strcat(szPath0, szName);
            FIL_PC_fn_vSetDirectoryOfWorld(szPath0);
            break;
        case 0x2c:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
            strcpy(szPath0, FIL_PC_fn_szGetDataDir());
            strcat(szPath0, szName);
            FIL_PC_fn_vSetDirectoryOfLevels(szPath0);
            break;
        case 0x2d:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
            strcpy(szPath0, FIL_PC_fn_szGetDataDir());
            strcat(szPath0, szName);
            FIL_PC_fn_vSetDirectoryOfSound(szPath0);
            strcpy(szPath1, FIL_PC_fn_szGetDataDir());
            strcat(szPath1, szName);
            FUN_00492780(szPath1);
            strcat(szPath1, "\\");
            SND_fn_vAddDataDirectory(szPath1);
            strcpy(szPath2, szPath1);
            strcat(szPath2, GAM_PC_szDirTail);
            strcat(szPath2, "\\");
            SND_fn_vAddDataDirectory(szPath2);
            break;
        case 0x2e:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
#if defined(RAYMAN2_USER_FOLDER)
            GAM_fn_vGetUserPath(GAM_C_lUserSave, szName, szPath0);
#else
            strcpy(szPath0, FIL_PC_fn_szGetDataDir());
            strcat(szPath0, szName);
#endif
            FIL_PC_fn_vSetDirectoryOfSaveGame(szPath0);
            break;
        case 0x30:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
            strcpy(szPath0, FIL_PC_fn_szGetDataDir());
            strcat(szPath0, szName);
            FIL_PC_fn_vSetDirectoryOfVignettes(szPath0);
            break;
        case 0x31:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
#if defined(RAYMAN2_USER_FOLDER)
            GAM_fn_vGetUserPath(GAM_C_lUserOptions, szName, szPath0);
#else
            strcpy(szPath0, FIL_PC_fn_szGetDataDir());
            strcat(szPath0, szName);
#endif
            FIL_PC_fn_vSetDirectoryOfOptions(szPath0);
            break;
        default:
            break;
        }
        GAM_PC_fn_vReadExternalCtrlDwordInto(&ulTag);
    }
}

/* 0x00450000 */
void __cdecl GAM_PC_fn_vReadExternalCtrlCommands(void)
{
    unsigned int uCmd;

    GAM_PC_fn_vReadExternalCtrlDwordInto(&uCmd);
    while (uCmd != 0xffff)
    {
        switch (uCmd)
        {
        case 1:
            Mmg_fn_vInitSpecificBlock(0, g_ucGameModuleId, g_a_p_stMmgModuleBlocksInfo[g_ucGameModuleId],
                                      GAM_PC_fn_ulReadExternalCtrlDword(), 100000, 1, 0);
            GAM_fn_vSetGameMemoryInFix();
            break;
        case 2:
            GEO_xCreateMemoryChannel(1, GAM_PC_fn_ulReadExternalCtrlDword());
            GEO_xSelectMemoryChannel(1);
            break;
        case 3:
            GEO_xCreateMemoryChannel(0, GAM_PC_fn_ulReadExternalCtrlDword());
            break;
        case 4:
            fn_vInitAIFixMemory(GAM_PC_fn_ulReadExternalCtrlDword());
            AI_fn_vAIUseFixMemory();
            break;
        case 5:
            GLI_PC_fn_vInitGliBlock0(GAM_PC_fn_ulReadExternalCtrlDword());
            break;
        case 15:
            GLI_PC_fn_vInitGliBlock1(GAM_PC_fn_ulReadExternalCtrlDword());
            break;
        case 7:
            SAI_fn_vInitFixMemory(GAM_PC_fn_ulReadExternalCtrlDword());
            SAI_fn_vSAIUseFixMemory();
            break;
        case 6:
            IPT_fn_vInitMemory(GAM_PC_fn_ulReadExternalCtrlDword());
            break;
        case 8:
            FON_fn_vFirstInitFONMemory(GAM_PC_fn_ulReadExternalCtrlDword());
            break;
        case 16:
            GAM_PC_fn_ulReadExternalCtrlDword();
            GAM_PC_fn_ulReadExternalCtrlDword();
            break;
        case 11:
            {
                unsigned int uSize = GAM_PC_fn_ulReadExternalCtrlDword();
                if (GAM_PC_g_ucLevelMemInitPasses)
                    Mmg_fn_vInitSpecificBlock(1, g_ucGameModuleId,
                                              g_a_p_stMmgModuleBlocksInfo[g_ucGameModuleId],
                                              uSize, 100000, 1, 0);
            }
            GAM_fn_vSetGameMemoryInLevel();
            break;
        case 12:
            {
                unsigned int uSize = GAM_PC_fn_ulReadExternalCtrlDword();
                if (GAM_PC_g_ucLevelMemInitPasses)
                    fn_vInitAILevelMemory(uSize);
            }
            AI_fn_vAIUseLevelMemory();
            break;
        case 13:
            {
                unsigned int uSize = GAM_PC_fn_ulReadExternalCtrlDword();
                if (GAM_PC_g_ucLevelMemInitPasses)
                    GEO_xCreateMemoryChannel(2, uSize);
            }
            GEO_xSelectMemoryChannel(2);
            break;
        case 14:
            {
                unsigned int uSize = GAM_PC_fn_ulReadExternalCtrlDword();
                if (GAM_PC_g_ucLevelMemInitPasses)
                    SAI_fn_vInitLevelMemory(uSize);
            }
            SAI_fn_vSAIUseLevelMemory();
            break;
        }
        GAM_PC_fn_vReadExternalCtrlDwordInto(&uCmd);
    }
    if (GAM_PC_g_ucLevelMemInitPasses)
        GAM_PC_g_ucLevelMemInitPasses--;
}

void __cdecl GAM_PC_fn_vReadExternalCtrlProgressUi(void)
{
    unsigned int ulTag;
    char         szName[152];

    GAM_PC_fn_vReadExternalCtrlDwordInto(&ulTag);
    while (ulTag != 0xffff)
    {
        switch (ulTag)
        {
        case 0x48:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
            strcpy(GLI_PC_g_stProgressUi.szName + 0x104, szName);
            GLI_PC_fn_vResetAndLoadProgressUiImage(&GLI_PC_g_stProgressUi, szName, 2);
            break;
        case 0x47:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(szName);
            GLI_PC_fn_vDisableProgressUiAndClearName(&GLI_PC_g_stProgressUi);
            GLI_PC_fn_vResetAndLoadProgressUiImage(&GLI_PC_g_stProgressUi, szName, 2);
            break;
        case 0x49:
            GLI_PC_fn_vAllocOverlayBuffer();
            break;
        case 0x4b:
            GLI_PC_fn_vShowProgressUiImage(&GLI_PC_g_stProgressUi);
            GLI_PC_fn_vShowProgressUiImage(&GLI_PC_g_stProgressUi);
            break;
        case 0x4c:
            GAM_PC_fn_vReadExternalCtrlBytes(GLI_PC_g_stProgressUi.a_xBorderBlend, sizeof(GLI_PC_g_stProgressUi.a_xBorderBlend));
            break;
        case 0x4d:
            GAM_PC_fn_vReadExternalCtrlBytes(GLI_PC_g_stProgressUi.a_xBackgroundBlend, sizeof(GLI_PC_g_stProgressUi.a_xBackgroundBlend));
            break;
        case 0x4e:
            GAM_PC_fn_vReadExternalCtrlBytes(GLI_PC_g_stProgressUi.a_xCornerBlend[0], sizeof(GLI_PC_g_stProgressUi.a_xCornerBlend[0]));
            GAM_PC_fn_vReadExternalCtrlBytes(GLI_PC_g_stProgressUi.a_xCornerBlend[1], sizeof(GLI_PC_g_stProgressUi.a_xCornerBlend[1]));
            GAM_PC_fn_vReadExternalCtrlBytes(GLI_PC_g_stProgressUi.a_xCornerBlend[2], sizeof(GLI_PC_g_stProgressUi.a_xCornerBlend[2]));
            GAM_PC_fn_vReadExternalCtrlBytes(GLI_PC_g_stProgressUi.a_xCornerBlend[3], sizeof(GLI_PC_g_stProgressUi.a_xCornerBlend[3]));
            break;
        case 0x4f:
            GLI_PC_g_lProgressBarLastPos = 0;
            GLI_PC_g_lProgressBarCurPos = 0;

            GLI_PC_g_lProgressBarStart =
                (long)(GAM_PC_fn_ulReadExternalCtrlDword() * (unsigned long)GLI_PC_g_stProgressUi.lBufferDimC / 0x280);
            GLI_PC_g_stProgressUi.lBarYStart =
                (long)(GAM_PC_fn_ulReadExternalCtrlDword() * (unsigned long)GLI_PC_g_stProgressUi.lBufferDim8 / 0x1e0);
            GLI_PC_g_lProgressBarEnd =
                (long)(GAM_PC_fn_ulReadExternalCtrlDword() * (unsigned long)GLI_PC_g_stProgressUi.lBufferDimC / 0x280);
            GLI_PC_g_stProgressUi.lBarYEnd =
                (long)(GAM_PC_fn_ulReadExternalCtrlDword() * (unsigned long)GLI_PC_g_stProgressUi.lBufferDim8 / 0x1e0);
            break;
        case 0x50:
            GLI_DrawProgressBarFrameAndFill((int)&GLI_PC_g_stProgressUi);
            GLI_PC_g_bProgressBarEnabled = 1;
            break;
        case 0x51:
            GAM_PC_fn_ulReadExternalCtrlDword();
            GLI_PC_g_lProgressBarDivisor = SND_pc_fn_lGetTwicePlus25();
            GLI_PC_g_lProgressBarAccum = 0;
            break;
        default:
            break;
        }
        GAM_PC_fn_vReadExternalCtrlDwordInto(&ulTag);
    }
}
void __cdecl GAM_PC_fn_vReadExternalCtrlOpenDataFiles(void)
{
    char szPath[256];
    unsigned int uaName[38];
    unsigned int uCmd;

    GAM_PC_fn_vReadExternalCtrlDwordInto(&uCmd);
    while (uCmd != 0xffff)
    {
        switch (uCmd)
        {
        case 0x41:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(uaName);
            GAM_PC_fn_vCloseCdFallbackFile();
            strcpy(szPath, FIL_PC_fn_szGetDataDir());
            strcat(szPath, (char *)uaName);
            GLI_PC_fn_vOpenFileWithCdFallback(szPath);
            break;
        case 0x42:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(uaName);
            GLI_fn_vCloseBigFileTextures();
            strcpy(szPath, FIL_PC_fn_szGetDataDir());
            strcat(szPath, (char *)uaName);
            GLI_fn_vOpenBigFileTextures(szPath);
            break;
        default:
            break;
        }
        GAM_PC_fn_vReadExternalCtrlDwordInto(&uCmd);
    }
}

/* 0x004505e0 */
void __cdecl GAM_PC_fn_vReadExternalCtrlFileAndGldOptions(void)
{
    unsigned int uaKey[38];
    unsigned int uaValue[5];
    unsigned int uaPercent[5];
    unsigned int uCmd;

    GAM_PC_fn_vReadExternalCtrlDwordInto(&uCmd);
    while (uCmd != 0xffff)
    {
        switch (uCmd)
        {
        case 0x65:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(uaKey);
            fn_vSetDefaultGameOptionsFileName((char *)uaKey);
            break;
        case 0x66:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(uaKey);
            fn_vSetCurrentGameOptionsFileName((char *)uaKey);
            break;
        case 0x67:
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(uaKey);
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(uaValue);
            GAM_PC_fn_vReadExternalCtrlLengthPrefixedBytes(uaPercent);
            GLD_vSetFrameSynchro((char *)uaKey, (char *)uaValue, (char *)uaPercent);
            break;
        default:
            break;
        }
        GAM_PC_fn_vReadExternalCtrlDwordInto(&uCmd);
    }
}

/* 0x004506b0 */
void __cdecl GAM_PC_fn_vReadExternalCtrlInputDevices(void)
{
    unsigned int uCmd;
    unsigned int uDevice;

    GAM_PC_fn_vReadExternalCtrlDwordInto(&uCmd);
    while (uCmd != 0xffff)
    {
        switch (uCmd)
        {
        case 0x79:
            uDevice = GAM_PC_fn_ulReadExternalCtrlDword();
            if (IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_Pad00DeviceEvent + uDevice] == IPT_C_ValideDevice)
            {
                INO_fn_wActivateDevice(IPT_g_hInputStructure.a_hINODevice[IPT_E_Pad00DeviceEvent + uDevice]);
                IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_Pad00DeviceEvent + uDevice] = IPT_C_ActivatePadDevice;
                IPT_g_hInputStructure.ucOnePadActivate = IPT_C_ActivateDevice;
            }
            break;
        case 0x7a:
            uDevice = GAM_PC_fn_ulReadExternalCtrlDword();
            if (IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_Pad00DeviceEvent + uDevice] == IPT_C_ValideDevice)
            {
                INO_fn_wActivateDevice(IPT_g_hInputStructure.a_hINODevice[IPT_E_Pad00DeviceEvent + uDevice]);
                IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_Pad00DeviceEvent + uDevice] = IPT_C_ActivateJoystickDevice;
                IPT_g_hInputStructure.ucOnePadActivate = IPT_C_ActivateDevice;
            }
            break;
        case 0x7b:
            if (IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_KeyboardDeviceEvent] == IPT_C_ValideDevice)
            {
                IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_KeyboardDeviceEvent] = IPT_C_ActivateDevice;
            }
            break;
        case 0x7c:
            IPT_PC_g_bMouseEnabled = 1;
            IPT_PC_fn_vCreateMouseDevice(0);
            if (IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_MouseDeviceEvent] == IPT_C_ValideDevice)
            {
                IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_MouseDeviceEvent] = IPT_C_ActivateMouseDevice;
            }
            break;
        }
        GAM_PC_fn_vReadExternalCtrlDwordInto(&uCmd);
    }
}

void __cdecl GAM_PC_fn_vLoadExternalCtrlSoundBanks(void)
{
    unsigned int ulCmd;
    unsigned int ulCount;
    unsigned int ulBanks[500];
    unsigned int *p_ulBank;

    SND_fn_bStartLoadBanks();
    GAM_PC_fn_vReadExternalCtrlDwordInto(&ulCmd);
    while (ulCmd != 0xffff)
    {
        switch (ulCmd)
        {
        case 0x5d:
            ulCount = GAM_PC_fn_ulReadExternalCtrlDword();
            GAM_PC_fn_vReadExternalCtrlBytes(ulBanks, ulCount * 4);
            if ((int)ulCount > 0)
            {
                p_ulBank = ulBanks;
                do
                {
                    SND_fn_bInitBank((int)*p_ulBank);
                    p_ulBank = p_ulBank + 1;
                    ulCount = ulCount - 1;
                } while (ulCount != 0);
            }
            break;
        case 0x5e:
            ulCount = GAM_PC_fn_ulReadExternalCtrlDword();
            SND_fn_bInitBank((int)ulCount);
            break;
        }
        GAM_PC_fn_vReadExternalCtrlDwordInto(&ulCmd);
    }
    SND_fn_bEndLoadBanks();
}

/* 0x00450850 */
void __cdecl GAM_PC_fn_vReadExternalCtrlAlwaysMaxAndBanks(void)
{
    unsigned int uCmd;

    GAM_PC_fn_vReadExternalCtrlDwordInto(&uCmd);
    while (uCmd != 0xffff)
    {
        switch (uCmd)
        {
        case 0x5b:
            GAM_g_ulMaxNumberOfAlways = GAM_PC_fn_ulReadExternalCtrlDword();
            break;
        case 0x5c:
            GAM_PC_fn_vLoadExternalCtrlSoundBanks();
            break;
        default:
            break;
        }
        GAM_PC_fn_vReadExternalCtrlDwordInto(&uCmd);
    }
}
void __cdecl GAM_PC_fn_vProcessExternalCtrlCmds(short nCount)
{
    while (nCount != 0)
    {
        nCount = (short)(nCount - 1);
        switch (GAM_PC_fn_ulReadExternalCtrlCmd())
        {
        case 0x00: GAM_PC_fn_vReadExternalCtrlCommands(); break;
        case 0x1e: GAM_PC_fn_vReadExternalCtrlLevelNames(); break;
        case 0x20: GAM_PC_fn_vReadExternalCtrlRandomTable(); break;
        case 0x28: GAM_PC_fn_vReadExternalCtrlDirectories(); break;
        case 0x40: GAM_PC_fn_vReadExternalCtrlOpenDataFiles(); break;       /* 0x00450480 */
        case 0x46: GAM_PC_fn_vReadExternalCtrlProgressUi(); break;          /* 0x00450230 */
        case 0x5a: GAM_PC_fn_vReadExternalCtrlAlwaysMaxAndBanks(); break;   /* 0x00450850 */
        case 0x5c: GAM_PC_fn_vLoadExternalCtrlSoundBanks(); break;          /* 0x004507b0 */
        case 0x64: GAM_PC_fn_vReadExternalCtrlFileAndGldOptions(); break;   /* 0x004505e0 */
        case 0x6e: {

            /* 0x450913 */
            IPT_PC_fn_vInitInputDevices((short)GAM_PC_fn_ulReadExternalCtrlDword(),
                                        (HINSTANCE)GAM_PC_fn_hGetAppInstance(),
                                        (HWND)GAM_fn_hGetWindowHandle(), 0);
            break;
        }
        case 0x78: GAM_PC_fn_vReadExternalCtrlInputDevices(); break;        /* 0x004506b0 */
        default: return;
        }
    }
}
