#include <stdio.h>
#include <string.h>
#ifdef WIN32
#include <io.h>
#include <direct.h>
#endif
#include <time.h>
#include <sys/stat.h>
#include <stdint.h>

#include "GAM/GAM_pc.h"
#include "GAM/GAM_globals.h"
#include "GAM/GamOpt.h"
#include "SAI/SAI_Codec.h"
#include "GLI/Memory.h"
#include "GLI/Brightness.h"
#include "IPT/IPT_Save.h"
#include "FIL/File.h"

extern long  GAM_gs_lNbSaveSlots;

#define GAM_g_p_stSaveSlotHead  GAM_gs_pSaveSlotHead
#define GAM_g_lNbSaveSlots      GAM_gs_lNbSaveSlots

unsigned long GAM_gs_ulSaveSlotCount2;   /* 0x4A7068 */
#define GAM_g_ulSaveSlotCount2  GAM_gs_ulSaveSlotCount2

extern char              GAM_g_szSlotNameWork_storage[4];
#define GAM_g_szDefaultSlotName  (GAM_g_szDefaultSlotName_storage)
#define GAM_g_szSlotNameWork     (GAM_g_szSlotNameWork_storage)

extern char *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void);

extern unsigned char __cdecl GAM_PC_fn_ucSortSaveSlotsByDate(void);   /* 0x410A80 */

#define GAM_RT_pvAllocZeroed(n) GLI_PC_fn_p_vAlloc(n)

static unsigned long GAM_g_ulAllFilesSuffix = 0x2A2E2A5CUL; /* 0x0049F928 */
static char GAM_g_cAllFilesSuffixNul = 0; /* 0x0049F92C */

extern char *GAM_gs_pszHiddenSlot;                  /* 0x49F8C0 */
#define GAM_SS_pszHiddenSlot   GAM_gs_pszHiddenSlot

#define GAM_SS_pszEmptyPrefix  ("")

extern char  AI_PAD_cAnalogMinX_storage;      /* 0x4A40A4 */
extern char  AI_PAD_cAnalogMaxX_storage;      /* 0x4A40A8 */
extern char  AI_PAD_cAnalogMinY_storage;      /* 0x4A40AC */
extern char  AI_PAD_cAnalogMaxY_storage;      /* 0x4A40B0 */
extern char  AI_PAD_cAnalogValueX_storage;    /* 0x4B9B5C */
extern char  AI_PAD_cAnalogValueY_storage;    /* 0x4B9B60 */
extern char *__cdecl FIL_PC_fn_szGetDirectoryOfOptions(void);
extern char *__cdecl FIL_PC_fn_szGetTempPath(void);

extern void fn_vValidateAllOption(void);
extern unsigned char __cdecl IPT_fn_bLoadOptionsFromFile(FILE *p_stFile);
extern void *_alloca(unsigned int);                        /* 0x0045FE80 */

unsigned char __cdecl fn_bLoadDefaultGameOptions(void);

/* 0x0049F8D4 */
extern unsigned char GAM_PC_g_ucMode6SaveFlag_storage;
#define GAM_PC_g_ucMode6SaveFlag  GAM_PC_g_ucMode6SaveFlag_storage

/* 0x004104A0 */
unsigned char __cdecl GAM_PC_fn_bDeleteSaveSlot(unsigned int uSlot);

unsigned char __cdecl fn_bLoadGameOptions(char *pszFileName);

unsigned char __cdecl GAM_PC_fn_bBuildSaveSlotPath(char *pszOut, long lSlotId);
long __cdecl fn_lGetNbAvailableSlots(void);

int __cdecl GAM_PC_fn_bDeleteDirectoryTree(char *pszDir);
void __cdecl fn_vChangeDetailsValue(unsigned long ulValue);
void __cdecl fn_vChangeMusicVolumeValue(unsigned long ulValue);
void __cdecl fn_vChangeFxVolumeValue(unsigned long ulValue);
extern void __cdecl SND_fn_vSetVolumeLineSound(void *pLine, long lNewVolume);

static const char GAM_ENG_szGeneralSaveFmt[] = "%s\\%s\\General.sav";
unsigned char __cdecl fn_bPlayerSaveGameGeneral(char *szPath);   /* 0x004103f0 */

unsigned char fn_bPlayerSaveGameAll(void)
{
    char  szPath[260];

    sprintf(szPath, (char *)GAM_ENG_szGeneralSaveFmt, FIL_PC_fn_szGetDirectoryOfSaveGame(), GAM_gs_pszHiddenSlot);
    /* 0x004103f0 */
    return fn_bPlayerSaveGameGeneral(szPath);
}

static const char GAM_ENG_szSlotSaveFmt[]    = "%s\\%s\\%s_%d.sav";
#include "GAM/GAM_types.h"

unsigned char __cdecl fn_bLevelSaveGameItSelf(char *szPath);     /* 0x00410400 */

unsigned char fn_bLevelSaveGameAll(void)
{
    /* 0x00404db0 */
    char  szPath[260];

    sprintf(szPath, (char *)GAM_ENG_szSlotSaveFmt, FIL_PC_fn_szGetDirectoryOfSaveGame(), GAM_gs_pszHiddenSlot,
            fn_p_szGetLevelName(), (int)((unsigned long)fn_lGetSubMapNumber() >> 0x10));
    /* 0x00410400 */
    return fn_bLevelSaveGameItSelf(szPath);
}
#include "SAI/SAI.h"

/* 0x004103f0 */
unsigned char __cdecl fn_bPlayerSaveGameGeneral(char *szPath)
{
    return SAI_fn_ucPlayerSaveValues(szPath);
}

unsigned char __cdecl fn_bLevelSaveGameItSelf(char *szPath)
{
    return SAI_fn_ucLevelSaveValues(szPath);
}

/* 0x00410410 */
unsigned char fn_bLoadPlayerSaveGameAfterLoadLevel(void)
{
    char  szPath[260];

    sprintf(szPath, (char *)GAM_ENG_szGeneralSaveFmt, FIL_PC_fn_szGetDirectoryOfSaveGame(), GAM_gs_pszHiddenSlot);
    /* 0x00410410 */
    return SAI_fn_ucLoadPlayerValues(szPath);
}

/* 0x00410450 */
unsigned char fn_bLoadLevelSaveGameAfterLoadLevel(void)
{
    char  szPath[260];

    sprintf(szPath, (char *)GAM_ENG_szSlotSaveFmt, FIL_PC_fn_szGetDirectoryOfSaveGame(), GAM_gs_pszHiddenSlot,
            fn_p_szGetLevelName(), (int)((unsigned long)fn_lGetSubMapNumber() >> 0x10));
    return SAI_fn_ucLoadPlayerValues(szPath);
}

static const char GAM_INIT_szPathJoinFmt[] = "%s\\%s";

/* 0x4928f0 */
unsigned char __cdecl GAM_PC_fn_bDeleteSaveSlot(unsigned int param_1)
{
    char szPath[260];
    if (param_1 == 0) {
        sprintf(szPath, GAM_INIT_szPathJoinFmt, FIL_PC_fn_szGetDirectoryOfSaveGame(),
                GAM_gs_pszHiddenSlot);
    } else if (param_1 < 1 || param_1 > (unsigned long)GAM_gs_lNbSaveSlots ||
               (char)GAM_PC_fn_bBuildSaveSlotPath(szPath, (long)param_1) == 0) {
        return 0;
    }
    return FIL_fn_bDestroyFileOrDirectory(szPath);
}

/* 0x410510 */
int __cdecl GAM_PC_fn_bCopyDirectoryTree(char *pszSrc, char *pszDst)
{
    char             szSrc[256];
    char             szDst[256];
    FIL_PC_tdstFindData stFind;
    FIL_PC_tdhFind      hFind;
    size_t           ulSrcLen;
    size_t           ulDstLen;
    unsigned long    ulSuffix;

    strcpy(szSrc, pszSrc);
    ulSuffix = GAM_g_ulAllFilesSuffix;
    strcpy(szDst, pszDst);
    ulSrcLen = strlen(szSrc);
    ulDstLen = strlen(szDst);
    *(unsigned long *)&szSrc[ulSrcLen] = ulSuffix;
    szSrc[ulSrcLen + 4] = GAM_g_cAllFilesSuffixNul;

    hFind = FIL_PC_M_hFindFirstFile(szSrc, &stFind);
    if (hFind == FIL_PC_C_hInvalidFind)
        return 0;
    do {
        szSrc[ulSrcLen] = '\\';
        szDst[ulDstLen] = '\\';
        if (!FIL_PC_M_bFindIsDirectory(&stFind)) {
            strcpy(&szSrc[ulSrcLen + 1], FIL_PC_M_szFindName(&stFind));
            strcpy(&szDst[ulDstLen + 1], FIL_PC_M_szFindName(&stFind));
            if (!FIL_PC_M_bCopyFile(szSrc, szDst, FALSE))
                return 0;
        }
        szDst[ulDstLen] = '\0';
        szSrc[ulSrcLen] = '\0';
    } while (FIL_PC_M_bFindNextFile(hFind, &stFind));
    FIL_PC_M_bFindClose(hFind);
    return 1;
}

/* 0x004106A0 */
int __cdecl GAM_PC_fn_bDeleteDirectoryTree(char *pszDir)
{
    char             szPattern[256];
    FIL_PC_tdstFindData stFind;
    FIL_PC_tdhFind      hFind;
    size_t           ulLen;
    char            *pSuffix;

    strcpy(szPattern, pszDir);
    ulLen = strlen(szPattern);
    pSuffix = &szPattern[ulLen];

    if (pSuffix[-1] == '\\')
        pSuffix[-1] = '\0';
    memcpy(pSuffix, &GAM_g_ulAllFilesSuffix, 4);
    pSuffix[4] = GAM_g_cAllFilesSuffixNul;

    hFind = FIL_PC_M_hFindFirstFile(szPattern, &stFind);
    if (hFind != FIL_PC_C_hInvalidFind) {
        do {
            if (!FIL_PC_M_bFindIsDirectory(&stFind)) {

                strcpy(pSuffix + 1, FIL_PC_M_szFindName(&stFind));
                if (!FIL_PC_M_bDeleteFile(szPattern))
                    return 0;
            } else if (strcmp(FIL_PC_M_szFindName(&stFind), ".") != 0 &&
                       strcmp(FIL_PC_M_szFindName(&stFind), "..") != 0) {

                strcpy(pSuffix + 1, FIL_PC_M_szFindName(&stFind));
                if (!GAM_PC_fn_bDeleteDirectoryTree(szPattern))
                    return 0;
                FIL_PC_M_bRemoveDirectory(szPattern);
            }
        } while (FIL_PC_M_bFindNextFile(hFind, &stFind));
        FIL_PC_M_bFindClose(hFind);
    }
    return 1;
}

unsigned char __cdecl GAM_PC_fn_ucUpdateSaveSlotList(void *unused, unsigned long lSlotId);

unsigned char __cdecl fn_bSaveGameInSlot(unsigned long ulSlotId)
{
    char              szSlotPath[0x104];
    char              szHiddenPath[0x104];
    GAM_tdstSaveSlot *p_stSlot;
    long              lSlotId;

    if (ulSlotId < 1 || ulSlotId > (unsigned long)GAM_g_lNbSaveSlots)
        return 0;

    sprintf(szHiddenPath, "%s\\%s", FIL_PC_fn_szGetDirectoryOfSaveGame(), GAM_SS_pszHiddenSlot);
    if (!FIL_fn_bIsValidPath(szHiddenPath))
        return 1;

    p_stSlot = GAM_g_p_stSaveSlotHead;
    if (ulSlotId != 1)
    {
        unsigned long ulCount2 = GAM_g_ulSaveSlotCount2;
        unsigned long i = 1;
        do {
            if (ulCount2 == 0)
                break;
            p_stSlot = p_stSlot->pNext;
            i++;
        } while (i != ulSlotId);
    }
    lSlotId = p_stSlot->lSlotId;

    if (GAM_PC_fn_bBuildSaveSlotPath(szSlotPath, lSlotId) &&
        GAM_PC_fn_bDeleteDirectoryTree(szSlotPath) &&
        FIL_fn_bValidatePath(szSlotPath, GAM_SS_pszEmptyPrefix) &&
        GAM_PC_fn_bCopyDirectoryTree(szHiddenPath, szSlotPath) &&
        GAM_PC_fn_ucUpdateSaveSlotList(szSlotPath, lSlotId) &&
        fn_bSaveCurrentGameOptions())
        return 1;

    return 0;
}

/* 0x00410980 */
unsigned char __cdecl GAM_PC_fn_bBuildSaveSlotPath(char *pszOut, long lSlotId)
{
    char szPath[128];

    sprintf(szPath, "%s\\%s%i", FIL_PC_fn_szGetDirectoryOfSaveGame(), "Slot", (int)lSlotId);
    if (strlen(szPath) > 0x80)
        return 0;
    strcpy(pszOut, szPath);
    return 1;
}

/* 0x00410A00 */
unsigned char __cdecl GAM_PC_fn_ucUpdateSaveSlotList(void *unused, unsigned long lSlotId)
{
    GAM_tdstSaveSlot *p_stOldHead;

    if (lSlotId >= 1 && lSlotId <= (unsigned long)GAM_g_lNbSaveSlots)
    {
        GAM_PC_fn_ucSortSaveSlotsByDate();
    }
    else
    {
        p_stOldHead = GAM_g_p_stSaveSlotHead;
        if (p_stOldHead != NULL)
        {
            GAM_g_p_stSaveSlotHead          = (GAM_tdstSaveSlot *)GLI_PC_fn_p_vAlloc(0x20);
            GAM_g_p_stSaveSlotHead->pNext   = p_stOldHead;
            GAM_g_lNbSaveSlots              = GAM_g_lNbSaveSlots + 1;
            GAM_g_p_stSaveSlotHead->lSlotId = GAM_g_lNbSaveSlots;
        }
    }

    strncpy(GAM_g_p_stSaveSlotHead->szNameScore, GAM_g_szSlotNameWork, 3);
    memcpy(GAM_g_p_stSaveSlotHead->szScoreTail, "\\", 2);
    return 1;
}

long __cdecl GAM_PC_fn_lCompareSaveSlotDates(char *pszDirA, char *pszDirB);

/* 0x4A7064 */
unsigned char __cdecl GAM_PC_fn_ucSortSaveSlotsByDate(void)
{
    char              szPathA[128];
    char              szPathB[128];
    char              szTmpName[12];
    char              szTmpScore[12];
    long              lPass = 0;
    long              lIdx;
    long              lSlotId;
    GAM_tdstSaveSlot *p_stNodeB = NULL;
    GAM_tdstSaveSlot *p_stNodeA;
    int               bSwapped = 1;

    if (GAM_g_lNbSaveSlots > 0) {
        do {
            if (!bSwapped)
                break;
            bSwapped = 0;
            p_stNodeA = p_stNodeB;
            lIdx = GAM_g_lNbSaveSlots;
            while (p_stNodeB = p_stNodeA, --lIdx, lPass < lIdx) {
                if (lIdx == GAM_g_lNbSaveSlots - 1) {
                    p_stNodeA = p_stNodeB = GAM_g_p_stSaveSlotHead;
                    p_stNodeA = p_stNodeA->pNext;
                } else {
                    p_stNodeA = p_stNodeB->pNext;
                }
                sprintf(szPathA, "%s\\%s%i", FIL_PC_fn_szGetDirectoryOfSaveGame(), "Slot", (int)p_stNodeA->lSlotId);
                sprintf(szPathB, "%s\\%s%i", FIL_PC_fn_szGetDirectoryOfSaveGame(), "Slot", (int)p_stNodeB->lSlotId);
                if (GAM_PC_fn_lCompareSaveSlotDates(szPathA, szPathB) != 0) {
                    lSlotId = p_stNodeA->lSlotId;
                    strcpy(szTmpName, p_stNodeA->szNameScore);
                    strcpy(szTmpScore, p_stNodeA->szScoreTail);
                    p_stNodeA->lSlotId = p_stNodeB->lSlotId;
                    strcpy(p_stNodeA->szNameScore, p_stNodeB->szNameScore);
                    p_stNodeB->lSlotId = lSlotId;
                    strcpy(p_stNodeB->szNameScore, szTmpName);
                    strcpy(p_stNodeB->szScoreTail, szTmpScore);
                    bSwapped = 1;
                }
            }
            lPass++;
        } while (lPass < GAM_g_lNbSaveSlots);
    }
    return 1;
}

/* 0x410C50 */
long __cdecl GAM_PC_fn_lCompareSaveSlotDates(char *pszDirA, char *pszDirB)
{
    struct _finddata_t stFindA;
    struct _finddata_t stFindB;
    char               szFileA[260];
    char               szFileB[260];
    intptr_t           hFindA;
    intptr_t           hFindB;
    long               lResult = 1;

    sprintf(szFileA, "%s\\General.sav", pszDirA);
    sprintf(szFileB, "%s\\General.sav", pszDirB);

    if (_access(szFileA, 0) == 0) {
        hFindA = _findfirst(szFileA, &stFindA);
    } else {
        hFindA = _findfirst(pszDirA, &stFindA);
        if (hFindA == -1)
            return -1;
        if ((stFindA.attrib & _A_RDONLY) == _A_RDONLY)
            _chmod(pszDirA, _S_IREAD | _S_IWRITE);
    }

    if (_access(szFileB, 0) == 0) {
        hFindB = _findfirst(szFileB, &stFindB);
    } else {
        hFindB = _findfirst(pszDirB, &stFindB);
        if (hFindB == -1) {
            _findclose(hFindA);
            return hFindB;
        }
    }

    if (!(difftime(stFindA.time_write, stFindB.time_write) > 0.0))
        lResult = 0;
    _findclose(hFindA);
    _findclose(hFindB);
    return lResult;
}

/* 0x00410DB0 */
char *__cdecl GAM_PC_fn_szFormatSaveSlotDate(long lSlotId)
{

    static char        szResult[128];
    char               szDir[128];
    char               szFile[128];
    struct _finddata_t stFind;
    intptr_t           hFind;
    struct tm         *p_stTime;

    if (!(unsigned char)GAM_PC_fn_bBuildSaveSlotPath(szDir, lSlotId))
        return NULL;

    sprintf(szFile, "%s\\%s", szDir, "general.sav");
    hFind = _findfirst(szFile, &stFind);
    if (hFind == -1) {
        hFind = _findfirst(szDir, &stFind);
        if (hFind == -1)
            return NULL;
    }
    if ((stFind.attrib & _A_RDONLY) == _A_RDONLY)
        _chmod(szDir, _S_IREAD | _S_IWRITE);

    p_stTime = localtime(&stFind.time_write);
    sprintf(szResult, "%02i;%02i %i=%02i",
            p_stTime->tm_mday, p_stTime->tm_mon + 1,
            p_stTime->tm_hour, p_stTime->tm_min);
    _findclose(hFind);
    return szResult;
}

/* 0x00410EC0 */
unsigned char __cdecl GAM_PC_fn_ucIsSaveSlotPathValid(unsigned long ulSlotId)
{
    char szSlotPath[260];
    long lSlotNum;

    if ((ulSlotId >= 1) && (ulSlotId <= (unsigned long)GAM_g_lNbSaveSlots)) {
        lSlotNum = GAM_PC_fn_lGetSaveSlotId((long)ulSlotId);
        sprintf(szSlotPath, "%s\\Slot%i", FIL_PC_fn_szGetDirectoryOfSaveGame(), (int)lSlotNum);
        return FIL_fn_bIsValidPath(szSlotPath);
    }
    return 0;
}

/* 0x00410F20 */
unsigned char __cdecl fn_bLoadGameFromSlot(unsigned long ulSlotId)
{
    char szHiddenPath[260];
    char szSlotPath[260];
    long lSlotNum;
    unsigned char ucResult;

    ucResult = 0;
    if (GAM_PC_fn_ucIsSaveSlotPathValid(ulSlotId)) {
        lSlotNum = GAM_PC_fn_lGetSaveSlotId((long)ulSlotId);
        sprintf(szSlotPath, "%s\\Slot%i", FIL_PC_fn_szGetDirectoryOfSaveGame(), (int)lSlotNum);
        strncpy(GAM_g_szSlotNameWork, GAM_PC_fn_p_szGetSaveSlotNameScore((long)ulSlotId), 3);
        sprintf(szHiddenPath, "%s\\%s", FIL_PC_fn_szGetDirectoryOfSaveGame(), GAM_SS_pszHiddenSlot);
        if (GAM_PC_fn_bDeleteDirectoryTree(szHiddenPath)) {
            FIL_fn_bValidatePath(szHiddenPath, GAM_SS_pszEmptyPrefix);
            ucResult = (unsigned char)GAM_PC_fn_bCopyDirectoryTree(szSlotPath, szHiddenPath);
        }
    }
    GAM_PC_g_ucMode6SaveFlag = 0;
    return ucResult;
}

/* 0x00410FF0 */
unsigned char __cdecl GAM_PC_fn_ucErasePrepSaveSlot(unsigned long ulSlotId)
{
    char szSlotPath[260];
    char szLastPath[260];
    GAM_tdstSaveSlot *p_stPrev;
    unsigned char ucResult;

    ucResult = 1;
    if (GAM_PC_fn_ucIsSaveSlotPathValid(ulSlotId)) {
        sprintf(szLastPath, "%s\\Slot%i", FIL_PC_fn_szGetDirectoryOfSaveGame(), (int)GAM_g_lNbSaveSlots);
        if (GAM_g_lNbSaveSlots != GAM_PC_fn_lGetSaveSlotId((long)ulSlotId)) {
            sprintf(szSlotPath, "%s\\Slot%i", FIL_PC_fn_szGetDirectoryOfSaveGame(),
                    (int)GAM_PC_fn_lGetSaveSlotId((long)ulSlotId));
            if (FIL_fn_bValidatePath(szSlotPath, GAM_SS_pszEmptyPrefix)) {
                GAM_PC_fn_bCopyDirectoryTree(szLastPath, szSlotPath);
            }
            p_stPrev = GAM_g_p_stSaveSlotHead;
            while ((p_stPrev->pNext != NULL) && (p_stPrev->lSlotId != GAM_g_lNbSaveSlots)) {
                p_stPrev = p_stPrev->pNext;
            }
            p_stPrev->lSlotId = GAM_PC_fn_lGetSaveSlotId((long)ulSlotId);
        }
        ucResult = FIL_fn_bDestroyFileOrDirectory(szLastPath);
    }
    return ucResult;
}

/* 0x004110E0 */
unsigned long __cdecl GAM_PC_fn_ulEraseSaveSlotDir(long lSlotIndex)
{
    long                 lWalk;
    GAM_tdstSaveSlot    *p_stNode;
    char                 szPath[260];
    unsigned long        ulResult;
    unsigned char        ucResult;

    lWalk = 1;
    p_stNode = GAM_g_p_stSaveSlotHead;
    if (lSlotIndex != 1)
    {
        do
        {
            if (GAM_g_ulSaveSlotCount2 == 0)
            {
                break;
            }
            p_stNode = p_stNode->pNext;
            lWalk = lWalk + 1;
        } while (lWalk != lSlotIndex);
    }
    if ((unsigned char)GAM_PC_fn_bBuildSaveSlotPath(szPath, p_stNode->lSlotId) == 0)
    {
        return 0;
    }
    if (GAM_PC_fn_bDeleteDirectoryTree(szPath) == 0)
    {
        return 0;
    }
    if (FIL_fn_bValidatePath(szPath, GAM_SS_pszEmptyPrefix) == 0)
    {
        return 0;
    }
    ucResult = GAM_PC_fn_bDeleteSaveSlot(0);
    ulResult = ucResult;
    return ulResult;
}
