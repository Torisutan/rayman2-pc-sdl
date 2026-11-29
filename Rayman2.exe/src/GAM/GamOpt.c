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

typedef struct GAM_tdstSaveSlot_ {
    long                       lSlotId;
    struct GAM_tdstSaveSlot_  *pNext;
    char                       szNameScore[0xB];
    char                       szScoreTail[0xD];
} GAM_tdstSaveSlot;

long  GAM_gs_lNbSaveSlots;        /* 0x4A7064 */
void *GAM_gs_pSaveSlotHead;      /* 0x4A706C */
#define GAM_g_p_stSaveSlotHead  (*(GAM_tdstSaveSlot **)&GAM_gs_pSaveSlotHead)
#define GAM_g_lNbSaveSlots      GAM_gs_lNbSaveSlots
#define GAM_g_ulSaveSlotCount2  GAM_gs_ulSaveSlotCount2
/* 0x49F77C */
static const char GAM_g_szDefaultSlotName_storage[] = "007";
char              GAM_g_szSlotNameWork_storage[4] = "\\";
#define GAM_g_szDefaultSlotName  (GAM_g_szDefaultSlotName_storage)
#define GAM_g_szSlotNameWork     (GAM_g_szSlotNameWork_storage)

extern char *__cdecl FUN_00492700(void);

extern unsigned char __cdecl GAM_pc_fn_ucSortSaveSlotsByDate(void);   /* 0x410A80 */

#define GAM_RT_pvAllocZeroed(n) GLI_pc_fn_p_vAlloc(n)

/* 0x0049F780 */
static const char GAM_g_szSlotScoreTail_storage[] = "\\";

extern char *GAM_gs_pszHiddenSlot;                  /* 0x49F8C0 */
#define GAM_SS_pszHiddenSlot   GAM_gs_pszHiddenSlot

#define GAM_SS_pszEmptyPrefix  ("")

tdstGameOptions g_stGameOptions;   /* 0x00500020 */

extern char  AI_PAD_cAnalogMinX_storage;      /* 0x4A40A4 */
extern char  AI_PAD_cAnalogMaxX_storage;      /* 0x4A40A8 */
extern char  AI_PAD_cAnalogMinY_storage;      /* 0x4A40AC */
extern char  AI_PAD_cAnalogMaxY_storage;      /* 0x4A40B0 */
extern char  AI_PAD_cAnalogValueX_storage;    /* 0x4B9B5C */
extern char  AI_PAD_cAnalogValueY_storage;    /* 0x4B9B60 */
extern char *__cdecl FUN_00492850(void);
extern char *__cdecl FUN_004928c0(void);

/* 0x49F734 */
static char GAM_SS_szOptionsVersion[] = "V1";

extern void fn_vValidateAllOption(void);
extern unsigned char __cdecl IPT_fn_bLoadOptionsFromFile(FILE *p_stFile);
extern void *_alloca(unsigned int);                        /* 0x0045FE80 */

unsigned char __cdecl fn_bLoadDefaultGameOptions(void);

/* 0x0049F8D4 */
extern unsigned char GAM_pc_g_ucMode6SaveFlag_storage;
#define GAM_pc_g_ucMode6SaveFlag  GAM_pc_g_ucMode6SaveFlag_storage

/* 0x004104A0 */
unsigned char __cdecl GAM_pc_fn_bDeleteSaveSlot(unsigned int uSlot);

void __cdecl fn_vSetDefaultGameOptionsFileName(char *pszSrc)
{
    strcpy(g_stGameOptions.szDefaultFileName, pszSrc);
}

void __cdecl fn_vSetCurrentGameOptionsFileName(char *pszSrc)
{
    strcpy(g_stGameOptions.szCurrentFileName, pszSrc);
}

unsigned char __cdecl fn_bSaveCurrentGameOptions(void)
{
    unsigned char     bResult = 1;
    char              szTmpPath[0x104];
    char              szOptPath[0x104];
    FILE             *p_stFile;
    long              lTemp;
    long              lNb;
    GAM_tdstSaveSlot *p_stSlot;

    sprintf(szTmpPath, "%s/TT.tmp", FUN_004928c0());
    sprintf(szOptPath, "%s/%s", FUN_00492850(), g_stGameOptions.szCurrentFileName);
    FIL_fn_bValidatePath(".", szOptPath);
    remove(szTmpPath);
    p_stFile = fopen(szTmpPath, "wb");
    if (p_stFile != NULL)
    {
        lTemp = strlen(GAM_SS_szOptionsVersion);
        fwrite(&lTemp, 1, 4, p_stFile);
        fwrite(GAM_SS_szOptionsVersion, 1, lTemp + 1, p_stFile);
        lNb = GAM_g_lNbSaveSlots;
        fwrite(&lNb, 1, 4, p_stFile);
        p_stSlot = GAM_g_p_stSaveSlotHead;
        lTemp = 0;
        if (0 < lNb)
        {
            do {
                fwrite(&p_stSlot->szNameScore[0], 1, 0xb, p_stFile);
                fwrite(p_stSlot, 1, 4, p_stFile);
                p_stSlot = p_stSlot->pNext;
                lTemp++;
            } while (lTemp < lNb);
        }
        fwrite(&g_stGameOptions.ulDetails, 1, 4, p_stFile);
        fwrite(&g_stGameOptions.ulScreenSize, 1, 4, p_stFile);
        lTemp = GLI_fn_lGetBrightness();
        fwrite(&lTemp, 1, 4, p_stFile);
        fwrite(&g_stGameOptions.ulFxVolume, 1, 4, p_stFile);
        fwrite(&g_stGameOptions.ulMusicVolume, 1, 4, p_stFile);
        fwrite(&g_stGameOptions.ulVoiceVolume, 1, 4, p_stFile);
        fwrite(&AI_PAD_cAnalogMinX_storage, 1, 1, p_stFile);
        fwrite(&AI_PAD_cAnalogMaxX_storage, 1, 1, p_stFile);
        fwrite(&AI_PAD_cAnalogMinY_storage, 1, 1, p_stFile);
        fwrite(&AI_PAD_cAnalogMaxY_storage, 1, 1, p_stFile);
        fwrite(&AI_PAD_cAnalogValueX_storage, 1, 1, p_stFile);
        fwrite(&AI_PAD_cAnalogValueY_storage, 1, 1, p_stFile);
        IPT_fn_bSaveOptionsInFile(p_stFile);
        fclose(p_stFile);
        FUN_0048d2c0(szTmpPath, szOptPath, 2);
    }
    else
    {
        bResult = 0;
    }
    remove(szTmpPath);
    return bResult;
}

unsigned char __cdecl fn_bLoadGameOptions(char *pszFileName);

/* 0x00407DD0 */
unsigned char fn_bLoadCurrentGameOptions(void)
{
    unsigned char ucReturn = 1;
    int uwFileNode;

    if (!fn_bLoadGameOptions(g_stGameOptions.szCurrentFileName))
    {
        if (!fn_bLoadDefaultGameOptions())
            ucReturn = 0;
    }
    if (!ucReturn)
    {
        g_stGameOptions.ulDetails = 0;
        g_stGameOptions.ulFxVolume = 127;
        g_stGameOptions.ulVoiceVolume = 127;
        g_stGameOptions.ulMusicVolume = 127;
        g_stGameOptions.ulScreenSize = 0;
        for (uwFileNode = 0; uwFileNode < 3; uwFileNode++)
        {
            memset(g_stGameOptions.a_szSlotNames[uwFileNode], ' ', 8);
            g_stGameOptions.a_szSlotNames[uwFileNode][8] = '\0';
        }
    }
    return ucReturn;
}

/* 0x00407E50 */
unsigned char __cdecl fn_bLoadDefaultGameOptions(void)
{
    return fn_bLoadGameOptions(g_stGameOptions.szDefaultFileName);
}

unsigned char __cdecl GAM_pc_fn_bBuildSaveSlotPath(char *pszOut, long lSlotId);
long __cdecl fn_lGetNbAvailableSlots(void);

/* 0x00407E60 */
unsigned char __cdecl fn_bLoadGameOptions(char *pszFileName)
{
    unsigned char     bResult = 0;
    char              szTmpPath[0x104];
    char              szOptPath[0x104];
    char              szDiscard[0xb];
    FILE             *p_stFile;
    long              lHeaderLen;
    unsigned long    ulCount;
    char             *pszVersionBuf;
    long              lFileNb;
    long              lAvail;
    long              lSlotId;
    long              lChanged;
    long              lWalk;
    long              lScanId;
    long              lBrightness;
    GAM_tdstSaveSlot *p_stNode;
    GAM_tdstSaveSlot *p_stScan;
    GAM_tdstSaveSlot *p_stNext;
    unsigned char     bDecoded;

    lChanged = 0;
    sprintf(szTmpPath, "%s/TT.tmp", FUN_004928c0());
    sprintf(szOptPath, "%s/%s", FUN_00492850(), pszFileName);
    remove(szTmpPath);
    bDecoded = FUN_0048d370(szOptPath, szTmpPath, 2);
    if (bDecoded && (p_stFile = fopen(szTmpPath, "rb")) != NULL)
    {
        fread(&lHeaderLen, 1, 4, p_stFile);
        ulCount = (unsigned long)lHeaderLen + 1;
        pszVersionBuf = (char *)_alloca((unsigned int)((ulCount + 3) & 0xfc));
        fread(pszVersionBuf, 1, ulCount, p_stFile);
        if (strcmp(GAM_SS_szOptionsVersion, pszVersionBuf) == 0)
        {
            lAvail = GAM_g_lNbSaveSlots;
            if (lAvail == 0)
            {
                lAvail = fn_lGetNbAvailableSlots();
            }
            fread(&lFileNb, 1, 4, p_stFile);
            lWalk = 0;
            p_stNode = GAM_g_p_stSaveSlotHead;
            if (0 < lFileNb)
            {
                do {
                    if (lWalk < lAvail)
                    {
                        fread(p_stNode->szNameScore, 1, 0xb, p_stFile);
                        fread(&lSlotId, 1, 4, p_stFile);
                        if ((char)GAM_pc_fn_bBuildSaveSlotPath(szTmpPath, lSlotId) != 0 &&
                            FIL_fn_bIsValidPath(szTmpPath))
                        {
                            lScanId = GAM_g_p_stSaveSlotHead->lSlotId;
                            p_stScan = GAM_g_p_stSaveSlotHead;
                            while (lScanId != lSlotId && (p_stNext = p_stScan->pNext) != NULL)
                            {
                                lScanId = p_stNext->lSlotId;
                                p_stScan = p_stNext;
                            }
                            if (p_stScan != p_stNode)
                            {
                                lChanged = 1;
                                p_stScan->lSlotId = p_stNode->lSlotId;
                                p_stNode->lSlotId = lSlotId;
                            }
                        }
                        p_stNode = p_stNode->pNext;
                    }
                    else
                    {
                        fread(szDiscard, 1, 0xb, p_stFile);
                        fread(&lSlotId, 1, 4, p_stFile);
                    }
                    lWalk = lWalk + 1;
                } while (lWalk < lFileNb);
            }
            if (lWalk < lAvail)
            {
                do {

                    unsigned long ulLen;
                    unsigned long ulDw;
                    char         *pSrc;
                    char         *pDst;
                    char          cChar;

                    ulLen = 0xffffffff;
                    pSrc = "007 100";
                    do
                    {
                        if (ulLen == 0)
                            break;
                        ulLen = ulLen - 1;
                        cChar = *pSrc;
                        pSrc = pSrc + 1;
                    } while (cChar != 0);
                    ulLen = ~ulLen;
                    pSrc = pSrc - ulLen;
                    pDst = p_stNode->szNameScore;
                    for (ulDw = ulLen >> 2; ulDw != 0; ulDw--)
                    {
                        *(unsigned long *)pDst = *(unsigned long *)pSrc;
                        pSrc = pSrc + 4;
                        pDst = pDst + 4;
                    }
                    for (ulLen = ulLen & 3; ulLen != 0; ulLen--)
                    {
                        *pDst = *pSrc;
                        pSrc = pSrc + 1;
                        pDst = pDst + 1;
                    }
                    p_stNode = p_stNode->pNext;
                    lWalk = lWalk + 1;
                } while (lWalk < lAvail);
            }
            if (lChanged != 0)
            {
                GAM_pc_fn_ucSortSaveSlotsByDate();
            }
            g_stGameOptions.ulCurrentSlot = 0;
            fread(&g_stGameOptions.ulDetails, 1, 4, p_stFile);
            fread(&g_stGameOptions.ulScreenSize, 1, 4, p_stFile);
            fread(&lBrightness, 1, 4, p_stFile);
            GLI_fn_vSetBrightness(lBrightness);
            fread(&g_stGameOptions.ulFxVolume, 1, 4, p_stFile);
            fread(&g_stGameOptions.ulMusicVolume, 1, 4, p_stFile);
            fread(&g_stGameOptions.ulVoiceVolume, 1, 4, p_stFile);
            fread(&AI_PAD_cAnalogMinX_storage, 1, 1, p_stFile);
            fread(&AI_PAD_cAnalogMaxX_storage, 1, 1, p_stFile);
            fread(&AI_PAD_cAnalogMinY_storage, 1, 1, p_stFile);
            fread(&AI_PAD_cAnalogMaxY_storage, 1, 1, p_stFile);
            fread(&AI_PAD_cAnalogValueX_storage, 1, 1, p_stFile);
            fread(&AI_PAD_cAnalogValueY_storage, 1, 1, p_stFile);
            IPT_fn_bLoadOptionsFromFile(p_stFile);
            fclose(p_stFile);
            fn_vValidateAllOption();
            bResult = 1;
        }
    }
    remove(szTmpPath);
    return bResult;
}

/* 0x004081D0 */
long __cdecl GAM_pc_fn_lGetSaveSlotId(long lSlotId)
{
    GAM_tdstSaveSlot *p_stSlot = GAM_g_p_stSaveSlotHead;
    GAM_tdstSaveSlot *p_stNext;
    long lIndex;

    for (lIndex = 1; lIndex != lSlotId; lIndex++) {
        p_stNext = p_stSlot->pNext;
        if (p_stNext == NULL)
            break;
        p_stSlot = p_stNext;
    }
    return p_stSlot->lSlotId;
}

long __cdecl GAM_pc_fn_lCountSaveSlotDirs(char *pszPath)
{
    struct _finddata_t stFind;
    long               lCount = 0;
    intptr_t           hFind;

    if (_chdir(pszPath) != 0)
        return 0;

    hFind = _findfirst("*.*", &stFind);
    if (hFind != -1) {
        do {
            if (stFind.attrib & _A_SUBDIR) {
                if (stFind.name[0] != '.' && strncmp(stFind.name, "Slot", 4) == 0)
                    lCount++;
            }
        } while (_findnext(hFind, &stFind) == 0);
        _findclose(hFind);
    }
    return lCount;
}

/* 0x00408290 */
long __cdecl fn_lGetNbAvailableSlots(void)
{
    char szCwd[0x100];
    long lNbSlots;

    FIL_pc_M_ulGetCurrentDirectory(0x100, szCwd);
    lNbSlots = GAM_pc_fn_lCountSaveSlotDirs(FUN_00492700());
    FIL_pc_M_bSetCurrentDirectory(szCwd);
    GAM_pc_fn_ucGrowSaveSlotList(lNbSlots);
    return lNbSlots;
}

int __cdecl GAM_pc_fn_bDeleteDirectoryTree(char *pszDir);

/* 0x004082E0 */
int __cdecl GAM_pc_fn_lEnsureDefaultSaveSlot(void)
{
    GAM_tdstSaveSlot *p_stOldHead;
    GAM_tdstSaveSlot *p_stHead;
    char              szPath[260];
    int               bResult = 0;

    *(unsigned long *)GAM_g_szSlotNameWork = *(unsigned long *)GAM_g_szDefaultSlotName;

    p_stOldHead = GAM_g_p_stSaveSlotHead;
    if (GAM_g_lNbSaveSlots < 1) {
        GAM_g_p_stSaveSlotHead = (GAM_tdstSaveSlot *)GAM_RT_pvAllocZeroed(0x20);
        GAM_g_p_stSaveSlotHead->pNext   = p_stOldHead;
        GAM_g_lNbSaveSlots              = GAM_g_lNbSaveSlots + 1;
        GAM_g_p_stSaveSlotHead->lSlotId = GAM_g_lNbSaveSlots;
    }
    p_stHead = GAM_g_p_stSaveSlotHead;

    g_stGameOptions.ulCurrentSlot = 1;

    strcpy(p_stHead->szScoreTail, p_stHead->szNameScore);

    sprintf(p_stHead->szNameScore, "%3s 0%2.1f", GAM_g_szSlotNameWork, 0.0);

    if (GAM_pc_fn_bBuildSaveSlotPath(szPath, p_stHead->lSlotId))
        bResult = GAM_pc_fn_bDeleteDirectoryTree(szPath);

    return bResult;
}

/* 0x004083B0 */
char *__cdecl GAM_pc_fn_p_szGetSaveSlotNameScore(long lSlotId)
{
    GAM_tdstSaveSlot *p_stSlot = GAM_g_p_stSaveSlotHead;

    if (lSlotId != 1) {
        long lCount = lSlotId - 1;
        do {
            p_stSlot = p_stSlot->pNext;
            lCount--;
        } while (lCount != 0);
    }
    return p_stSlot->szNameScore;
}

/* 0x004083D0 */
unsigned long __cdecl GAM_pc_fn_ulRemoveSaveSlotNode(long lSlotIndex)
{
    GAM_tdstSaveSlot *p_stHead;
    GAM_tdstSaveSlot *p_stPrev;
    GAM_tdstSaveSlot *p_stCursor;
    long              lWalk;
    long              lLast;

    lWalk = 0;
    if (lSlotIndex > 1)
    {
        lLast = lSlotIndex - 1;
        p_stCursor = GAM_g_p_stSaveSlotHead;
        p_stPrev = p_stCursor;
        while (lWalk != lLast)
        {
            if (p_stCursor == NULL)
            {
                break;
            }
            p_stPrev = p_stCursor;
            p_stCursor = p_stPrev->pNext;
            lWalk = lWalk + 1;
        }

        p_stPrev->pNext = p_stCursor->pNext;
        GLI_pc_fn_vFree((void **)&p_stCursor);
        GAM_g_lNbSaveSlots = GAM_g_lNbSaveSlots - 1;
        return 1;
    }

    p_stHead = GAM_g_p_stSaveSlotHead;
    GLI_pc_fn_vFree((void **)&GAM_gs_pSaveSlotHead);
    GAM_g_lNbSaveSlots = GAM_g_lNbSaveSlots - 1;
    GAM_g_p_stSaveSlotHead = p_stHead->pNext;
    return 1;
}

/* 0x408460 */
unsigned char __cdecl GAM_pc_fn_ucGrowSaveSlotList(long lCount)
{
    long lNbSlots = GAM_g_lNbSaveSlots;
    unsigned char ucRet = 0;

    if (lCount != lNbSlots) {
    if (lCount > lNbSlots) {
        do {
            GAM_tdstSaveSlot *p_stOldHead = GAM_g_p_stSaveSlotHead;

            GAM_g_p_stSaveSlotHead = (GAM_tdstSaveSlot *)GAM_RT_pvAllocZeroed(0x20);
            GAM_g_p_stSaveSlotHead->pNext = p_stOldHead;
            GAM_g_lNbSaveSlots = GAM_g_lNbSaveSlots + 1;
            GAM_g_p_stSaveSlotHead->lSlotId = GAM_g_lNbSaveSlots;
            strncpy(GAM_g_p_stSaveSlotHead->szNameScore, GAM_g_szSlotNameWork, 3);
            *(unsigned short *)GAM_g_p_stSaveSlotHead->szScoreTail =
                *(unsigned short *)GAM_g_szSlotScoreTail_storage;
        } while (lCount > GAM_g_lNbSaveSlots);
    }

    ucRet = GAM_pc_fn_ucSortSaveSlotsByDate();
    }

    return ucRet;
}
void __cdecl fn_vChangeDetailsValue(unsigned long ulValue);
void __cdecl fn_vChangeMusicVolumeValue(unsigned long ulValue);
void __cdecl fn_vChangeFxVolumeValue(unsigned long ulValue);

/* 0x4084e0 */
void fn_vValidateAllOption(void)
{
    fn_vChangeDetailsValue(g_stGameOptions.ulDetails);
    fn_vChangeMusicVolumeValue(g_stGameOptions.ulMusicVolume);
    fn_vChangeFxVolumeValue(g_stGameOptions.ulFxVolume);
}

void __cdecl fn_vChangeDetailsValue(unsigned long ulValue)
{
    g_stGameOptions.ulDetails = ulValue;
}
extern void __cdecl SND_fn_vSetVolumeLineSound(void *pLine, long lNewVolume);

void __cdecl fn_vChangeMusicVolumeValue(unsigned long ulValue)
{
    if (ulValue > 127)
        ulValue = 127;
    g_stGameOptions.ulMusicVolume = ulValue;
    SND_fn_vSetVolumeLineSound(GAM_g_lSoundVolumeLineMusic, ulValue);
}

/* 0x00408550 */
void __cdecl fn_vChangeFxVolumeValue(unsigned long ulValue)
{
    if (ulValue > 127)
        ulValue = 127;
    g_stGameOptions.ulFxVolume = ulValue;
    SND_fn_vSetVolumeLineSound(GAM_g_lSoundVolumeLineSound, ulValue);
}

unsigned char __cdecl GAM_pc_fn_ucUpdateSaveSlotList(void *unused, unsigned long lSlotId);

long __cdecl GAM_pc_fn_lCompareSaveSlotDates(char *pszDirA, char *pszDirB);
