#include <stddef.h>
#include <string.h>

#include "SND/SND.h"
#include "SND/Specif/PC_Snddll.h"
#include "SND/Specif/PC_Drivers.h"
#include "SND/Specif/PC_CpuTest.h"
#include "SNX/errSnd.h"

#include "SND/snderr.h"
#include "FIL/Specif/PC_Ini.h"
#include "SND/sndfile.h"
#include "ERM/CpaError.h"
#include "MMG/CpaMmg.h"
#include "SND/sndspace.h"
#if defined(_DLL_COMPILATION_MODE)
#include "SND/snddbg.h"
#endif

#include <stdio.h>

static char SND_PC_szDllDir[0x100] = ".";   /* 0x004A3E18 */

#pragma intrinsic(strcmp)

static long SND_PC_lMpegOn = 0;                 /* 0x004B94A0 */
static long SND_PC_lCdOn = 0;                   /* 0x004B94A4 */
static long SND_PC_lWavOn = 0;                  /* 0x004B94A8 */
static long SND_PC_lAdpcmOn = 0;                /* 0x004B94AC */
static long SND_PC_lRecordOn = 0;               /* 0x004B94B0 */
static long SND_PC_lSupervisaterOn = 0;         /* 0x004B94B4 */
static char SND_PC_szCpaIniPath[0x100] = { 0 }; /* 0x004B94B8 */
static long SND_PC_lSoundOnOff = 1;             /* 0x004A3F18 */

#if defined(_DLL_COMPILATION_MODE)

#pragma intrinsic(strcmp)
HMODULE __cdecl SND_PC_fn_hLoadDriverDll(LPCSTR pszSection, HMODULE *phModules, int iCount)
{
    char szValue[0x100];
    char szDllPath[0x100];
    char szKey[0x100];
    FARPROC pfn;
    HMODULE hLib;
    int iIndex;
    int iProc;
    int bContinue;

    /* 0x004588B0 */
    pfn = NULL;
    FIL_PC_M_ulGetProfileString(pszSection, "Unconditionnal", "None", szValue, sizeof(szValue) - 1, SND_PC_szCpaIniPath);
    if (strcmp(szValue, "None") != 0)
    {
        sprintf(szDllPath, "%s\\%s%c%c%c.dll", SND_PC_szDllDir, szValue, 'b', 'v', 'r');
        hLib = LoadLibraryA(szDllPath);
        if (hLib == NULL)
        {
            SND_fn_vDisplayError(E_uwSndDLLCannotLoadDLL, szDllPath);
        }
        return hLib;
    }

    iIndex = 0;
    bContinue = 1;
    do
    {
        sprintf(szKey, "Test%x", iIndex);
        FIL_PC_M_ulGetProfileString(pszSection, szKey, "None", szValue, sizeof(szValue) - 1, SND_PC_szCpaIniPath);
        if (strcmp(szValue, "None") != 0)
        {
            for (iProc = 0; iProc < iCount; iProc++)
            {
                pfn = GetProcAddress(phModules[iProc], szValue);
                if (pfn != NULL) break;
            }
            if (pfn != NULL)
            {
                if (pfn())
                {
                    sprintf(szKey, "File%x", iIndex);
                    FIL_PC_M_ulGetProfileString(pszSection, szKey, "None", szValue, sizeof(szValue) - 1, SND_PC_szCpaIniPath);
                    bContinue = 0;
                }
            }
            else
            {
                SND_fn_vDisplayError(E_uwSndDLLCannotFindFunction, szValue);
            }
            iIndex++;
        }
        else
        {
            FIL_PC_M_ulGetProfileString(pszSection, "Default", "None", szValue, sizeof(szValue) - 1, SND_PC_szCpaIniPath);
            bContinue = 0;
        }
    } while (bContinue);

    if (strcmp(szValue, "None") != 0)
    {
        sprintf(szDllPath, "%s\\%s%c%c%c.dll", SND_PC_szDllDir, szValue, 'b', 'v', 'r');
        hLib = LoadLibraryA(szDllPath);
        if (hLib == NULL)
        {
            GetLastError();
            SND_fn_vDisplayError(E_uwSndDLLCannotLoadDLL, szDllPath);
        }
        return hLib;
    }
    return NULL;
}
#endif
void __cdecl SND_PC_fn_vLoadSxdDistances(RollOffParam *p_stRollOff)
{
    char szValue[0x100];
    float fBack;
    float fSatur;

    FIL_PC_M_ulGetProfileString("Options", "SXD_DIST_SATUR", "None", szValue, sizeof(szValue) - 1, SND_PC_szCpaIniPath);
    if (strcmp(szValue, "None") == 0)
    {
        p_stRollOff->rDistSatur = C_ROLLOFFPARAM_DEFAULT;
    }
    else
    {
        sscanf(szValue, "%f", &fSatur);
        p_stRollOff->rDistSatur = M_DoubleToRealSnd(fSatur);
    }
    FIL_PC_M_ulGetProfileString("Options", "SXD_DIST_BACK", "None", szValue, sizeof(szValue) - 1, SND_PC_szCpaIniPath);
    if (strcmp(szValue, "None") == 0)
    {
        p_stRollOff->rDistBackGround = C_ROLLOFFPARAM_DEFAULT;
    }
    else
    {
        sscanf(szValue, "%f", &fBack);
        p_stRollOff->rDistBackGround = M_DoubleToRealSnd(fBack);
    }
}

void __cdecl SND_PC_fn_vLoadDriversFromIni(long *plAppInfo)
{
    char szValue[0x100];
#if defined(_DLL_COMPILATION_MODE)
    char szKey[0x100];
    char szPath[0x100];
    HMODULE hModules[10];
#endif
    RollOffParam stRollOff;
#if defined(_DLL_COMPILATION_MODE)
    int iCount;
    int iIndex;
    int bContinue;
#endif

    strncpy(SND_PC_szDllDir, SND_fn_szGetSoftDirectory(), sizeof(SND_PC_szDllDir) - 1);
    strncpy(SND_PC_szCpaIniPath, SND_PC_szDllDir, sizeof(SND_PC_szCpaIniPath) - 1);
    strncat(SND_PC_szCpaIniPath, "\\", sizeof(SND_PC_szCpaIniPath) - 1 - strlen(SND_PC_szCpaIniPath));
    strncat(SND_PC_szCpaIniPath, "SND_CPA.INI", sizeof(SND_PC_szCpaIniPath) - 1 - strlen(SND_PC_szCpaIniPath));

    if (SND_fn_bTestSnd_Win32() == 0)
    {
        SND_fn_vDisplayError(4, "Windows needed");
    }

    FIL_PC_M_ulGetProfileString(NULL, NULL, "None", szValue, sizeof(szValue) - 1, SND_PC_szCpaIniPath);
    if (szValue[0] == '\0' || strcmp(szValue, "None") == 0)
    {
        sprintf(szValue, "The INI file doesn't exist (%s)", SND_PC_szCpaIniPath);
        SND_fn_vDisplayError(E_uwSndINIFileNotFound, szValue);
    }

    FIL_PC_M_ulGetProfileString("Options", "Sound_ON_OFF", "None", szValue, sizeof(szValue), SND_PC_szCpaIniPath);
    if (strcmp(szValue, "OFF") == 0)
    {
        SND_PC_lSoundOnOff = 0;
        SND_PC_lAdpcmOn = 0;
        SND_PC_lMpegOn = 0;
        SND_PC_lCdOn = 0;
        SND_PC_lWavOn = 0;
        SND_PC_lRecordOn = 0;
        SND_PC_lSupervisaterOn = 0;
    }
    else
    {
        FIL_PC_M_ulGetProfileString("Options", "MPEG_ON_OFF", "None", szValue, sizeof(szValue), SND_PC_szCpaIniPath);
        if (strcmp(szValue, "ON") == 0)
        {
            SND_PC_lMpegOn = 1;
        }
        FIL_PC_M_ulGetProfileString("Options", "CD_ON_OFF", "None", szValue, sizeof(szValue), SND_PC_szCpaIniPath);
        if (strcmp(szValue, "ON") == 0)
        {
            SND_PC_lCdOn = 1;
        }
        FIL_PC_M_ulGetProfileString("Options", "WAV_ON_OFF", "None", szValue, sizeof(szValue), SND_PC_szCpaIniPath);
        if (strcmp(szValue, "ON") == 0)
        {
            SND_PC_lWavOn = 1;
        }
        FIL_PC_M_ulGetProfileString("Options", "ADPCM_ON_OFF", "None", szValue, sizeof(szValue), SND_PC_szCpaIniPath);
        if (strcmp(szValue, "ON") == 0)
        {
            SND_PC_lAdpcmOn = 1;
        }
        FIL_PC_M_ulGetProfileString("Options", "RECORD_ON_OFF", "None", szValue, sizeof(szValue), SND_PC_szCpaIniPath);
        if (strcmp(szValue, "ON") == 0)
        {
            SND_PC_lRecordOn = 1;
        }
    }

#if defined(_DLL_COMPILATION_MODE)
    hModules[0] = (HMODULE)plAppInfo[0];
    bContinue = 1;
    iCount = 1;
    /* 0x00458CB0 */
    while (bContinue && iCount < 10)
    {
        sprintf(szKey, "File%x", iCount - 1);
        FIL_PC_M_ulGetProfileString("DLL_Test", szKey, "None", szValue, sizeof(szValue), SND_PC_szCpaIniPath);
        if (strcmp(szValue, "None") != 0)
        {
            sprintf(szPath, "%s\\%s%c%c%c.dll", SND_PC_szDllDir, szValue, 'b', 'v', 'r');
            hModules[iCount] = LoadLibraryA(szPath);
            if (hModules[iCount] == NULL)
            {
                SND_fn_vDisplayError(E_uwSndDLLCannotLoadDLL, szPath);
            }
            iCount++;
        }
        else
        {
            bContinue = 0;
        }
    }

    if (SND_PC_lWavOn) SND_PC_hModuleSxd = SND_PC_fn_hLoadDriverDll("DLL_Sxd", hModules, iCount);
    else SND_PC_hModuleSxd = NULL;

    if (SND_PC_lCdOn) SND_PC_hModuleCd = SND_PC_fn_hLoadDriverDll("DLL_Cd", hModules, iCount);
    else SND_PC_hModuleCd = NULL;

    if (SND_PC_lMpegOn) SND_PC_hModuleMpeg = SND_PC_fn_hLoadDriverDll("DLL_MPEG", hModules, iCount);
    else SND_PC_hModuleMpeg = NULL;

    if (SND_PC_lAdpcmOn) SND_PC_hModuleAdpcm = SND_PC_fn_hLoadDriverDll("DLL_Adpcm", hModules, iCount);
    else SND_PC_hModuleAdpcm = NULL;

    if (SND_PC_lRecordOn) SND_PC_hModuleRecord = SND_PC_fn_hLoadDriverDll("DLL_Record", hModules, iCount);
    else SND_PC_hModuleRecord = NULL;

    SND_PC_fn_vLoadSxdProcs(SND_PC_hModuleSxd);
    SND_PC_fn_vLoadMidiCdProcs(SND_PC_hModuleCd);
    SND_PC_fn_vLoadCanFreeDataMPEG(SND_PC_hModuleMpeg);
    SND_PC_fn_vLoadCanFreeDataADPCM(SND_PC_hModuleAdpcm);
    SND_PC_fn_vLoadRecordProcs(SND_PC_hModuleRecord);

    if (iCount > 1)
    {
        for (iIndex = 1; iIndex < iCount; iIndex = iIndex + 1)
        {
            FreeLibrary(hModules[iIndex]);
        }
    }
#endif

    SND_PC_fn_vLoadSxdDistances(&stRollOff);
    SND_fn_vSetDefaultRollOff(&stRollOff);

    FIL_PC_M_ulGetProfileString("Options", "SUPERVISATER_ON_OFF", "None", szValue, sizeof(szValue), SND_PC_szCpaIniPath);
    if (strcmp(szValue, "ON") == 0)
    {
        SND_PC_lSupervisaterOn = 1;
    }
#if defined(_DLL_COMPILATION_MODE)
    if (SND_PC_lSupervisaterOn)
    {
        strncpy(szPath, SND_PC_szDllDir, sizeof(szPath));
        strncat(szPath, "\\SNDdbgV.DLL", sizeof(szPath) - 1 - strlen(szPath));
        SND_PC_hModuleDbg = LoadLibraryA(szPath);
    }
    else
    {
        SND_PC_hModuleDbg = NULL;
    }
    SND_PC_fn_vLoadDbgProcs(SND_PC_hModuleDbg);
    if (SND_PC_lSupervisaterOn != 0)
    {
        SND_fn_vSetSupervisaterActive();
    }
#endif
}

#if defined(_DLL_COMPILATION_MODE)
void __cdecl SND_PC_fn_vFreeDriverDlls(void)
{
    if (SND_PC_hModuleSxd != NULL)
    {
        FreeLibrary(SND_PC_hModuleSxd);
    }
    if (SND_PC_hModuleCd != NULL)
    {
        FreeLibrary(SND_PC_hModuleCd);
    }
    if (SND_PC_hModuleMpeg != NULL)
    {
        FreeLibrary(SND_PC_hModuleMpeg);
    }
    if (SND_PC_hModuleDbg != NULL)
    {
        FreeLibrary(SND_PC_hModuleDbg);
    }
    if (SND_PC_hModuleAdpcm != NULL)
    {
        FreeLibrary(SND_PC_hModuleAdpcm);
    }
    if (SND_PC_hModuleRecord != NULL)
    {
        FreeLibrary(SND_PC_hModuleRecord);
    }
}
#endif

/* 0x004593C0 */
SndBool __stdcall SND_fn_bGetOptions(LPCSTR pszSection, LPCSTR pszKey, char *pszValue, DWORD ulSize)
{
    FIL_PC_M_ulGetProfileString(pszSection, pszKey, "None", pszValue, ulSize, SND_PC_szCpaIniPath);
    return strcmp(pszValue, "None") != 0;
}

/* 0x00459440 */
void __stdcall SND_fn_vSetOptions(LPCSTR pszSection, LPCSTR pszKey, LPCSTR pszValue)
{
    FIL_PC_M_bWriteProfileString(pszSection, pszKey, pszValue, SND_PC_szCpaIniPath);
}

#if defined(_DLL_COMPILATION_MODE)
#endif

#if defined(_DLL_COMPILATION_MODE)
#endif
