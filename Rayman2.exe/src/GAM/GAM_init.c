#ifdef WIN32
#include <windows.h>
#endif
#include <stdio.h>
#include <string.h>

#include "GAM/GAM_types.h"
#include "GAM/GAM_globals.h"
#include "GAM/GAM_pc_session.h"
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

extern unsigned char g_ucErmModuleId;   /* 0x0049F14C */
static unsigned char GAM_pc_gs_ucErmChannelIdB = 0xFF;
#define GAM_pc_g_ucErmChannelIdA g_ucErmModuleId
#define GAM_pc_g_ucErmChannelIdB GAM_pc_gs_ucErmChannelIdB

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
extern void __cdecl GLI_pc_fn_vParseTexturesMemIni(char *value);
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
extern unsigned char FIL_pc_g_ucInitMarker;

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
void __cdecl GLI_pc_fn_vInitGliBlock0(uint32_t ulSize);
void __cdecl GLI_pc_fn_vInitGliBlock1(uint32_t ulSize);
void __cdecl IPT_fn_vInitMemory(unsigned long _ulMemSize);
void __cdecl SAI_fn_vInitFixMemory(unsigned long _ulMemSize);
void __cdecl SAI_fn_vInitLevelMemory(unsigned long _ulMemSize);
void __cdecl SAI_fn_vSAIUseLevelMemory(void);
void FON_fn_vFirstInitFONMemory(unsigned long _ulFontTextMemorySize);

extern char *__cdecl FUN_00492770(void);
extern void __cdecl GLI_FatalExitOrSleep(void);

extern long __cdecl GLI_fnl_InitDll(void);

/* 0x00492690 */
extern void __cdecl FIL_pc_fn_vSetDataDir(char *param_1);

#  define GLILOAD_ERR_MSG    "Graphics Dll not found, run install"  /* 0x0049f3c8 */
#  define GLILOAD_ERR_TITLE  "Setup problem"                        /* 0x0049f3ec */

#ifndef RAYMAN2_NO_PROTECTION   /* protection gate of FUN_00405850 */
void *GAM_pc_g_pvGliLoadResume;   /* 0x00511414 */
void *GAM_pc_g_pvGliLoadExit;     /* 0x00511334 */
#endif /* RAYMAN2_NO_PROTECTION */

static const char GAM_pc_c_szGliLoadErrMsg[]   = GLILOAD_ERR_MSG;     /* 0x0049F3C8 */
static const char GAM_pc_c_szGliLoadErrTitle[] = GLILOAD_ERR_TITLE;   /* 0x0049F3EC */
extern void __cdecl GLI_FatalExitOrSleep(void);   /* 0x004011C0 */

#define GAM_pc_M_vNop8 \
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

long GAM_pc_g_lSoundOnHD;    /* 0x004A6ADC */
long GAM_pc_g_lComplete;     /* 0x004A6AE0 */

void __cdecl GAM_pc_fn_vLoadExternalCtrlSoundBanks(void);

void __cdecl fn_vSetDefaultGameOptionsFileName(char *pszSrc);   /* 0x00407B20 */
void __cdecl fn_vSetCurrentGameOptionsFileName(char *pszSrc);   /* 0x00407B50 */
void __cdecl GLD_vSetFrameSynchro(const char *szKey, const char *szValue, const char *szPercent); /* 0x00420D20 */
void __cdecl GLI_pc_fn_vOpenFileWithCdFallback(char *path);            /* 0x0045ECC0 */
void __cdecl GLI_fn_vCloseBigFileTextures(void);                         /* 0x004251B0 */
void __cdecl GLI_fn_vOpenBigFileTextures(char *p_szArchivePath);       /* 0x004250D0 */
void __cdecl IPT_pc_fn_vCreateMouseDevice(long _lParam);               /* 0x0042E040 */

#include "INO/INO.h"

#include "GLI/GLI_globals.h"

extern void __cdecl FUN_0045ec40(void);                                          /* 0x0045ec40 */
extern void __cdecl GLI_pc_fn_vShowProgressUiImage(char *p_stUiObject);        /* 0x0045ee10 */
extern void __cdecl GLI_DrawProgressBarFrameAndFill(int ui_object);            /* 0x0045f420 */
extern void __cdecl FUN_0045fc70(void *p_stUiObject);                          /* 0x0045fc70 */
extern void __cdecl FUN_0045fbf0(void *p_stUiObject, char *p_szName, int iFmt); /* 0x0045fbf0 */
extern long __cdecl SND_pc_fn_lGetTwicePlus25(void);                           /* 0x00451440 */

/* 0x00450480 */
extern void __cdecl GAM_pc_fn_vCloseCdFallbackFile(void);

/* 0x004507b0 */
extern int __stdcall SND_fn_bStartLoadBanks(void);
extern int __stdcall SND_fn_bInitBank(int _iBankNum);
extern int __stdcall SND_fn_bEndLoadBanks(void);

extern void *__cdecl GLI_pc_fn_p_vAlloc(unsigned long ulSize);                         /* 0x0045DC60 */

/* 0x004508a0 */
extern void *__cdecl GAM_pc_fn_hGetAppInstance(void);

extern void __cdecl FUN_0045ec20(void);

#include "GAM/ObjType.h"

extern char         *__cdecl FUN_00492700(void);
extern char         *__cdecl FUN_00492770(void);
extern unsigned char __cdecl FIL_fn_bDestroyFileOrDirectory(char *_szFileName);
extern void         *__cdecl FIL_fn_hSearchFile(char *_szFileName, unsigned long ulAttrib);
extern unsigned char __cdecl FIL_fn_bIsFileExist(char *_szFileName);   /* 0x004929c0 */
struct FIL_tdstFileNameListElement_;
extern void          __cdecl FIL_fn_vDestroyOnElementInFileNameList(
                                 struct FIL_tdstFileNameListElement_ *hElem);  /* 0x00492930 */

/* 0x45fe70 */
static const char GAM_INIT_szGlobFmt[]      = "%s/*";
static const char GAM_INIT_szGlobFmtDrive[] = "%c\\\\%s/*";
static const char GAM_INIT_szPathFmt[]      = "%s/%s/%s.%s";
static const char GAM_INIT_szPathFmtDrive[] = "%c\\\\%s/%s/%s.%s";
static const char GAM_INIT_szDscExt[]       = "dsc";

extern unsigned char __cdecl GAM_pc_fn_bBuildSaveSlotPath(char *p_szOut, long lSlot);

void FUN_00403690(void);

void fn_vInitEngineWhenInitApplication(void)
{

    if (GAM_pc_g_ucErmChannelIdA == 0xFF)
        GAM_pc_g_ucErmChannelIdA = Erm_fn_ucInitErrMsg();
    if (MMG_g_ucErmChannelId == 0xFF)
        MMG_g_ucErmChannelId = Erm_fn_ucInitErrMsg();

    /* 0x004433c0 */
    Mmg_fn_vFirstInitMmgModule(10);

    /* 0x0042daa0 */
    GMT_fn_vInitFor3DOS();

    if (GAM_pc_g_ucErmChannelIdB == 0xFF)
        GAM_pc_g_ucErmChannelIdB = Erm_fn_ucInitErrMsg();

    FUN_00403690();
}

static void FUN_0045dbb0(void);
void FUN_004928d0(void);
void FUN_0044d410(void);
unsigned char __cdecl FUN_0044f4f0(void);
void __cdecl FUN_0044f4d0(unsigned char ucValue);
void FUN_00405810(void);
void FUN_00492860(void);
void FUN_0044f870(unsigned long ulArg);
void __cdecl GAM_pc_fn_vLoadGliDll(void);
static void FUN_00405a30(void);
void __cdecl GAM_pc_fn_vProcessExternalCtrlCmds(short nCount);
void FUN_00403690(void)
{
    /* 0x004508a0 */
    unsigned char ucCond;

    if (g_ucGameModuleId == 0xff)
        g_ucGameModuleId = Erm_fn_ucInitErrMsg();

    FUN_00492860();
    FUN_00405a30();
    GAM_pc_fn_vLoadGliDll();

    GAM_g_stEngineStructure.eEngineMode = E_EM_ModeStartingProgram;

    GEO_xInitGEOError();
    IPT_fn_vFirstInitInput();
    RND_fn_vFirstInitRandom();
    FUN_0048d2a0();
    SAI_fn_vFirstInit();
    FUN_0045dbb0();
    FUN_004928d0();
    FUN_0045ec20();
    fn_vFirstInitAIMemory();
    fn_vFirstInitGameMemory();
    SND_PrintUsedStaticMemory();
    FUN_0044d410();

    ucCond = FUN_0044f4f0();
    if (ucCond == 1)
    {
        FUN_0044f870(1);
        /* 0x004b7468 */
        GAM_g_ul4b7468 = 1;
        GAM_pc_fn_vProcessExternalCtrlCmds(1);
    }
    else
    {
        FUN_0044f4d0(0);
    }

    FUN_00405810();
}

void GAM_pc_fn_vPruneDscLessDirectories(void)
{
    char  szPath[260];
    int  *pList;
    int  *pCur;
    int  *pNext;
    char *szName;

    sprintf(szPath, GAM_INIT_szGlobFmt, FUN_00492770());
    pList = (int *)FIL_fn_hSearchFile(szPath, 0x10);
    GAM_g_stEngineStructure.hLevelNameList = pList;

    if (pList[2] != 0)
    {
        pCur  = (int *)pList[0];
        pNext = (pCur != (int *)0) ? (int *)pCur[0] : (int *)0;
        while (pCur != (int *)0)
        {
            szName = (char *)pCur[3];
            sprintf(szPath, GAM_INIT_szPathFmt,
                    FUN_00492770(), szName, szName, (char *)GAM_INIT_szDscExt);
            if (FIL_fn_bIsFileExist(szPath) == 0)
                FIL_fn_vDestroyOnElementInFileNameList(
                    (struct FIL_tdstFileNameListElement_ *)pCur);
            pCur  = pNext;
            pNext = (pCur != (int *)0) ? (int *)pCur[0] : (int *)0;
        }
    }
    else
    {

        sprintf(szPath, GAM_INIT_szGlobFmtDrive,
                g_cCDROM, FUN_00492770());
        pList = (int *)FIL_fn_hSearchFile(szPath, 0x10);
        GAM_g_stEngineStructure.hLevelNameList = pList;
        pCur  = (int *)pList[0];
        pNext = (pCur != (int *)0) ? (int *)pCur[0] : (int *)0;
        while (pCur != (int *)0)
        {
            szName = (char *)pCur[3];
            sprintf(szPath, GAM_INIT_szPathFmtDrive,
                    g_cCDROM, FUN_00492770(), szName, szName,
                    (char *)GAM_INIT_szDscExt);
            if (FIL_fn_bIsFileExist(szPath) == 0)
                FIL_fn_vDestroyOnElementInFileNameList(
                    (struct FIL_tdstFileNameListElement_ *)pCur);
            pCur  = pNext;
            pNext = (pCur != (int *)0) ? (int *)pCur[0] : (int *)0;
        }
    }

    GAM_g_stEngineStructure.lSubMapNumber = 0xff00ff;
}

void __cdecl FUN_0044f500(unsigned char ucValue);

/* 0x00404ba0 */
void FUN_00404ba0(void)
{
    char szData[8];
    /* 0x404BA3 */
    szData[0] = 'D';
    szData[1] = 'a';
    szData[3] = 'a';
    szData[4] = '\0';
    szData[2] = 't';
    FIL_pc_fn_vSetDataDir(szData);
    FUN_0044f500(1);
    FUN_0044f4d0(1);
}

void __cdecl AI_fn_vAIUseFixMemory(void);
void __cdecl GEO_xSelectMemoryChannel(unsigned int uiMode);
void __cdecl GAM_fn_vSetGameMemoryInFix(void);

#ifdef RAYMAN2_NO_PROTECTION
/* Only the protection gate needs the naked body below (label addresses, room for a decrypted
   body); without it the function is plain C. */
void __cdecl GAM_pc_fn_vLoadGliDll(void)
{
    g_cIsLevelOk = 0;
    FUN_0044f500(0);
    if ( !GLI_fnl_InitDll() )
    {
        Erm_fn_iMessageBox((char *)GAM_pc_c_szGliLoadErrMsg, (char *)GAM_pc_c_szGliLoadErrTitle, 0x40010);
        GLI_FatalExitOrSleep();
    }
    FUN_00404ba0();
}
#else
__declspec(naked) void __cdecl GAM_pc_fn_vLoadGliDll(void)
{
    __asm {
        push    ebp
        mov     ebp, esp
        sub     esp, 0x28
#ifndef RAYMAN2_NO_PROTECTION   /* protection gate */
        mov     eax, dword ptr [SNA_g_lProtectionGate]
        test    eax, eax
        je      L_gate
        mov     dword ptr [GAM_pc_g_pvGliLoadResume], offset L_body
        mov     dword ptr [GAM_pc_g_pvGliLoadExit], offset L_epi
        mov     esp, ebp
        pop     ebp
        ret
L_gate:
#endif /* RAYMAN2_NO_PROTECTION */
        push    edi
        mov     byte ptr [g_cIsLevelOk], 0
#ifndef RAYMAN2_NO_PROTECTION   /* room for a decrypted body */
L_body:
        GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8
        GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8
        GAM_pc_M_vNop8 GAM_pc_M_vNop8 GAM_pc_M_vNop8
        __asm _emit 0x90 __asm _emit 0x90
L_epi:
#endif /* RAYMAN2_NO_PROTECTION */
        push    0
        call    FUN_0044f500
        add     esp, 4
        call    GLI_fnl_InitDll
        test    eax, eax
        jne     L_ok
        push    0x40010
        push    offset GAM_pc_c_szGliLoadErrTitle
        push    offset GAM_pc_c_szGliLoadErrMsg
        call    Erm_fn_iMessageBox
        add     esp, 0xC
        call    GLI_FatalExitOrSleep
L_ok:
        call    FUN_00404ba0
        pop     edi
        mov     esp, ebp
        pop     ebp
        ret
    }
}
#endif /* RAYMAN2_NO_PROTECTION */

void __cdecl FUN_00414e70(float xRate);

/* 0x00405a30 */
static void FUN_00405a30(void)
{

    char szValue[256];
    char szIniPath[260];
    float xRate;
    int   bHasRate;

#if defined(RAYMAN2_USER_FOLDER)
    strcpy(szIniPath, GAM_fn_szGetUserFolder(GAM_C_lUserIni));
#elif !defined(RAYMAN2_LOCAL_UBIINI)
    GetWindowsDirectoryA(szIniPath, 0x104);
#else
    strcpy(szIniPath, ".");
#endif
    strcat(szIniPath, UBIINI_FILE);                              /* 0x0049f40c */

    /* 0x4a6abc */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DLLFILE, UBIINI_EMPTY, szValue, 0xff, szIniPath);
    GLI_fnv_SetDllFileName(szValue);   /* 0x00421e60 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DLL, UBIINI_EMPTY, szValue, 0xff, szIniPath);
    GLI_fnv_SetDllName(szValue);   /* 0x00421e80 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DRIVER, UBIINI_EMPTY, szValue, 0xff, szIniPath);
    GLI_fnv_SetDriverName(szValue);     /* 0x00421eb0 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_DEVICE, UBIINI_EMPTY, szValue, 0xff, szIniPath);
    GLI_fnv_SetDeviceName(szValue);     /* 0x00421ee0 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_MODE, UBIINI_EMPTY, szValue, 0xff, szIniPath);
    GLI_fnv_SetModeByString(szValue);           /* 0x00421f10 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GLI, UBIINI_K_TEXMEM, UBIINI_D_AGP, szValue, 0xff, szIniPath);
    GLI_pc_fn_vParseTexturesMemIni(szValue);    /* 0x00424ef0 */

    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GAME, UBIINI_K_PARTRATE, UBIINI_D_MEDIUM, szValue, 0x104, szIniPath);
    if (_stricmp(szValue, UBIINI_V_NULL) == 0)                   /* 0x0049f450 */
        FUN_00414e70(0.0f);                  /* 0x00414e70 */
    bHasRate = 0;
    if (_stricmp(szValue, UBIINI_V_LOW) == 0)                    /* 0x0049f44c */
    {
        xRate = 1.0f; bHasRate = 1;
    }
    else if (_stricmp(szValue, UBIINI_D_MEDIUM) == 0)            /* 0x0049f468 */
    {
        xRate = 2.0f; bHasRate = 1;
    }
    else if (_stricmp(szValue, UBIINI_V_HIGH) == 0)              /* 0x0049f444 */
    {
        xRate = 3.0f; bHasRate = 1;
    }
    if (bHasRate)
        FUN_00414e70(xRate);                 /* 0x00414e70 */

    /* 0x0049f430 */
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GAME, UBIINI_K_SOUNDHD, UBIINI_D_ZERO, szValue, 0x104, szIniPath);
    sscanf(szValue, "%d", (int *)&GAM_pc_g_lSoundOnHD);
    FIL_pc_M_ulGetProfileString(UBIINI_SEC_GAME, UBIINI_K_COMPLETE, UBIINI_D_ONE, szValue, 0x104, szIniPath);
    sscanf(szValue, "%d", (int *)&GAM_pc_g_lComplete);
}

#include "GAM/a3x_mem.h"

void fn_v_UnclearPreviousLoadedAnims( void )
{
    unsigned short uwNumStack;

    for (uwNumStack = 0; uwNumStack < eStackNbMax; uwNumStack++)
        tdstStacks[uwNumStack].ulResetPos = tdstStacks[uwNumStack].ulStackPos;
}

/* 0x004067F0 */
void fn_v_ClearLoadedAnims(unsigned char ucClearAll)
{
    unsigned short uwNumStack;

    for (uwNumStack = 0; uwNumStack < eStackNbMax; uwNumStack++)
    {
        if (ucClearAll)
            tdstStacks[uwNumStack].ulResetPos = 0;
        M_v_ResetOneStack(uwNumStack);
    }
}

/* 0x00403604 */
void FUN_00407ad0(void)
{
    LST2_M_DynamicInitAnchor(&g_stObjectTypes.hFamilyType);
    LST2_M_DynamicInitAnchor(&g_stObjectTypes.hModelType);
    LST2_M_DynamicInitAnchor(&g_stObjectTypes.hPersonalType);
}

void __cdecl GAM_pc_fn_vSetParticuleRate(float xRate);

/* 0x00414e70 */
void __cdecl FUN_00414e70(float xRate)
{
    GAM_pc_fn_vSetParticuleRate(xRate);
}

/* 0x0042DEC0 */
void __cdecl IPT_pc_fn_vInitInputDevices(short sHistoricSize, HINSTANCE hInstance, HWND hWindow, long lParam)
{
    void *pBuffer;
    INO_tdstDevice *pDevice;
    struct INO_tdstDevice_ **pPadSlot;
    short swNbPads;
    int iPad;
    unsigned long ulBufferSize;

    IPT_g_hInputStructure.sEventHistoricSize = sHistoricSize;
    ulBufferSize = (unsigned long)((int)sHistoricSize * 6);
    pBuffer = GLI_pc_fn_p_vAlloc(ulBufferSize);
    IPT_g_hInputStructure.hEventHistoric = (IPT_tdstHistoricElement *)pBuffer;
    memset(pBuffer, 0, ulBufferSize);

    memset(IPT_g_hInputStructure.p_ucKeyboardCounter, 0, sizeof(IPT_g_hInputStructure.p_ucKeyboardCounter));
    memset(IPT_g_hInputStructure.p_ucPadAndJoyCounter, 0, sizeof(IPT_g_hInputStructure.p_ucPadAndJoyCounter));

    memset(IPT_g_hInputStructure.p_ucValideAndActiveDevice, 0, IPT_E_MouseDeviceEvent);
    memset(IPT_g_hInputStructure.a_ucMouseButtonsCounter, 0, sizeof(IPT_g_hInputStructure.a_ucMouseButtonsCounter));
    IPT_g_hInputStructure.ucOnePadActivate = 0;
    IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_MouseDeviceEvent] = IPT_C_InvalideDevice;

    if ((short)INO_fn_wInit(hInstance, hWindow) != 0)
    {
        pDevice = INO_fn_hCreateDevice(INO_C_uwKeyboard, 2);
        if (pDevice != NULL)
        {
            IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_KeyboardDeviceEvent] = IPT_C_ValideDevice;
            IPT_g_hInputStructure.a_hINODevice[IPT_E_KeyboardDeviceEvent] = pDevice;
            IPT_g_hInputStructure.ucKeyboardType = (unsigned char)(2 - (((INO_tdstKeyboardCaps *)pDevice->p_stCaps)->wIsAzerty != 0));
        }
        IPT_g_hInputStructure.ucOnePadActivate = IPT_C_ValideDevice;

        iPad = 0;
        swNbPads = INO_fn_wGetNbDevices(INO_C_uwJoystick);
        if (0 < swNbPads)
        {
            pPadSlot = &IPT_g_hInputStructure.a_hINODevice[IPT_E_Pad00DeviceEvent];
            do
            {
                pDevice = INO_fn_hCreateDevice(INO_C_uwJoystick, 2);
                if (pDevice != NULL)
                {
                    if ((pDevice->p_stState->ucStatus & INO_C_ucConnected) == 0)
                    {
                        INO_fn_wReleaseDevice(pDevice);
                    }
                    else
                    {
                        *pPadSlot = pDevice;
                        IPT_g_hInputStructure.p_ucValideAndActiveDevice[IPT_E_Pad00DeviceEvent + iPad] = IPT_C_ValideDevice;
                    }
                }
                iPad = iPad + 1;
                pPadSlot = pPadSlot + 1;
                swNbPads = INO_fn_wGetNbDevices(INO_C_uwJoystick);
            } while (iPad < (int)swNbPads);
        }
        IPT_pc_fn_vCreateMouseDevice(lParam);
    }
}

/* 0x004468d0 */
void __cdecl GAM_pc_fn_vSetParticuleRate(float xRate)
{
    GAM_pc_g_xParticuleRate = xRate;
}

/* 0x0045dbb0 */
static void FUN_0045dbb0(void)
{
    if (g_ucGliModuleId == 0xff)
        g_ucGliModuleId = Erm_fn_ucInitErrMsg();
    Mmg_fn_v_InitMmg(g_ucGliModuleId, 2, 0x186a0);
    Mmg_fn_cCheckAlignmentValidity();
}
