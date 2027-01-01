/*
 =======================================================================================
  Name        : ps4_userdir.c
  Description : PlayStation 4 persistent user folder with native libSceSaveData support

  Mounts the console's native PS4 SaveData volume (/savedata0) via sceSaveDataMount2
  for SaveGame and Options so saves integrate natively with the PS4 OS (Application
  Saved Data Management, USB backup, etc.), with automatic fallback to /data/rayman2/user
  if SaveData mounting is unavailable on a given firmware/HEN configuration.
 =======================================================================================
 */
#if defined(PS4) && defined(RAYMAN2_USER_FOLDER)

#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <utime.h>

#include <orbis/SaveData.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>

#include "GAM/GAM_userdir.h"
#include "FIL/Specif/PC_File.h"
#include "FIL/Specif/PC_Ini.h"
#include "LDR/Specif/u_files.h"
#include "PS4/ps4_platform.h"
#include "PS4/ps4_saveicon.h"

#define C_lMaxFolder        160
#define C_szPS4UserBase     "/data/rayman2/user"
#define C_szPS4LogBase      "/data/rayman2/logs"
#define C_szPS4SaveDirName  "RAYMAN2SAVE"

typedef struct PS4_tdstUserOrbisStat_
{
    uint32_t        st_dev;
    uint32_t        st_ino;
    uint16_t        st_mode;
    uint16_t        st_nlink;
    uint32_t        st_uid;
    uint32_t        st_gid;
    uint32_t        st_rdev;
    struct timespec st_atim;
    struct timespec st_mtim;
    struct timespec st_ctim;
    int64_t         st_size;
    int64_t         st_blocks;
    uint32_t        st_blksize;
    uint32_t        st_flags;
    uint32_t        st_gen;
    int32_t         st_lspare;
    struct timespec st_birthtim;
    uint8_t         a_ucPad[16];
} PS4_tdstUserOrbisStat;

static int                     gs_bInited = 0;
static int                     gs_bSaveSyncedOnBoot = 0;
static int                     gs_bSaveServiceReady = 0;
static int32_t                 gs_iSaveUserId = -1;
static char                    gs_szUserRoot[C_lMaxFolder];
static char                    gs_a_szFolder[GAM_C_lNbUserFolders][C_lMaxFolder];

static void fn_vEnsureUserId(void)
{
    if ( gs_iSaveUserId >= 0 )
    {
        return;
    }

    sceUserServiceInitialize(NULL);
    if ( sceUserServiceGetInitialUser(&gs_iSaveUserId) < 0 )
    {
        gs_iSaveUserId = -1;
    }
}

static const char *fn_szGetPerUserBase(void)
{
    if ( gs_szUserRoot[0] != '\0' )
    {
        return gs_szUserRoot;
    }

    fn_vEnsureUserId();
    if ( gs_iSaveUserId >= 0 )
    {
        snprintf(gs_szUserRoot, sizeof(gs_szUserRoot), "%s/%08x", C_szPS4UserBase, (unsigned)gs_iSaveUserId);
    }
    else
    {
        snprintf(gs_szUserRoot, sizeof(gs_szUserRoot), "%s", C_szPS4UserBase);
    }
    return gs_szUserRoot;
}

const char *PS4_fn_szGetUserRoot(void)
{
    return fn_szGetPerUserBase();
}

static void fn_vCopyTree(const char *szFrom, const char *szTo, int bOverwrite)
{
    PS4_tdstUserOrbisStat stInfo;

    if ( stat(szFrom, (struct stat *)&stInfo) != 0 )
        return;

    if ( S_ISDIR(stInfo.st_mode) )
    {
        DIR           *p_stDir;
        struct dirent *p_stEntry;

        if ( !PS4_fn_bEnsureDirectoryRecursive(szTo) )
            return;

        p_stDir = opendir(szFrom);
        if ( p_stDir != NULL )
        {
            while ( (p_stEntry = readdir(p_stDir)) != NULL )
            {
                char szChildFrom[LDR_C_lMaxPath];
                char szChildTo[LDR_C_lMaxPath];

                if ( strcmp(p_stEntry->d_name, ".") == 0 || strcmp(p_stEntry->d_name, "..") == 0 )
                    continue;
                snprintf(szChildFrom, sizeof(szChildFrom), "%s/%s", szFrom, p_stEntry->d_name);
                snprintf(szChildTo, sizeof(szChildTo), "%s/%s", szTo, p_stEntry->d_name);
                fn_vCopyTree(szChildFrom, szChildTo, bOverwrite);
            }
            closedir(p_stDir);
        }
    }
    else if ( S_ISREG(stInfo.st_mode) )
    {
        FIL_fn_bCopyFile(szFrom, szTo, bOverwrite ? 0 : 1);
    }
}

static int fn_bInitSaveService(void)
{
    int32_t iModRc;
    int32_t iInitRc;

    if ( gs_bSaveServiceReady )
    {
        return 1;
    }

    sceUserServiceInitialize(NULL);

    iModRc = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SAVE_DATA);
    if ( iModRc < 0 && iModRc != (int32_t)0x805A1002 )
    {
        PS4_fn_vLog("PS4 SaveData: LoadModuleInternal failed (0x%08x)", (unsigned)iModRc);
        return 0;
    }

    iInitRc = sceSaveDataInitialize3(0);
    if ( iInitRc < 0 && iInitRc != (int32_t)0x809F0002 )
    {
        PS4_fn_vLog("PS4 SaveData: Initialize3 failed (0x%08x)", (unsigned)iInitRc);
        return 0;
    }

    fn_vEnsureUserId();
    if ( gs_iSaveUserId < 0 )
    {
        PS4_fn_vLog("PS4 SaveData: no initial user");
        return 0;
    }

    gs_bSaveServiceReady = 1;
    return 1;
}

static int fn_bMountSaveDataVolume(OrbisSaveDataMountPoint *p_stOutPoint, char *szOutPath,
                                   size_t ulPathSize, int bReadOnly)
{
    static const uint32_t c_a_ulWriteModes[3] = {
        ORBIS_SAVE_DATA_MOUNT_MODE_RDWR | ORBIS_SAVE_DATA_MOUNT_MODE_CREATE2,
        ORBIS_SAVE_DATA_MOUNT_MODE_RDWR | ORBIS_SAVE_DATA_MOUNT_MODE_CREATE,
        ORBIS_SAVE_DATA_MOUNT_MODE_RDWR
    };
    OrbisSaveDataDirName stDirName;
    OrbisSaveDataMount2  stMount;
    union
    {
        OrbisSaveDataMountResult stResult;
        uint8_t                  a_ucPad[64];
    } uResult;
    int32_t iMountRc = -1;
    int     bSawBroken = 0;
    int     i;
    int     iTries = bReadOnly ? 1 : 3;

    if ( !fn_bInitSaveService() )
    {
        return 0;
    }

    memset(&stDirName, 0, sizeof(stDirName));
    snprintf(stDirName.data, sizeof(stDirName.data), "%s", C_szPS4SaveDirName);

    for ( i = 0 ; i < iTries ; i++ )
    {
        memset(&stMount, 0, sizeof(stMount));
        stMount.userId    = gs_iSaveUserId;
        stMount.dirName   = &stDirName;
        stMount.blocks    = bReadOnly ? 0 : ORBIS_SAVE_DATA_BLOCKS_MIN2; /* 96 blocks = 3 MiB */
        stMount.mountMode = bReadOnly ? ORBIS_SAVE_DATA_MOUNT_MODE_RDONLY : c_a_ulWriteModes[i];

        memset(&uResult, 0, sizeof(uResult));
        iMountRc = sceSaveDataMount2(&stMount, &uResult.stResult);
        if ( iMountRc >= 0 && uResult.stResult.mountPathName[0] != '\0' )
        {
            break;
        }
        if ( iMountRc == (int32_t)0x809f000f ) /* SCE_SAVE_DATA_ERROR_BROKEN */
        {
            bSawBroken = 1;
        }
    }

    /* Recover from a dirty/broken volume left by an abrupt PS-button exit */
    if ( !bReadOnly && (iMountRc < 0 || uResult.stResult.mountPathName[0] == '\0') && bSawBroken )
    {
        OrbisSaveDataDelete stDel;
        int32_t             iDelRc;

        memset(&stDel, 0, sizeof(stDel));
        stDel.userId  = gs_iSaveUserId;
        stDel.dirName = &stDirName;
        iDelRc = sceSaveDataDelete(&stDel);
        PS4_fn_vLog("PS4 SaveData: recovering broken volume (delete=0x%08x)", (unsigned)iDelRc);

        memset(&stMount, 0, sizeof(stMount));
        stMount.userId    = gs_iSaveUserId;
        stMount.dirName   = &stDirName;
        stMount.blocks    = ORBIS_SAVE_DATA_BLOCKS_MIN2;
        stMount.mountMode = ORBIS_SAVE_DATA_MOUNT_MODE_RDWR | ORBIS_SAVE_DATA_MOUNT_MODE_CREATE2;

        memset(&uResult, 0, sizeof(uResult));
        iMountRc = sceSaveDataMount2(&stMount, &uResult.stResult);
    }

    if ( iMountRc < 0 || uResult.stResult.mountPathName[0] == '\0' )
    {
        if ( !bReadOnly )
        {
            PS4_fn_vLog("PS4 SaveData: mount failed (0x%08x)", (unsigned)iMountRc);
        }
        return 0;
    }

    memset(p_stOutPoint, 0, sizeof(*p_stOutPoint));
    snprintf(p_stOutPoint->data, sizeof(p_stOutPoint->data), "%s", uResult.stResult.mountPathName);
    snprintf(szOutPath, ulPathSize, "%s", uResult.stResult.mountPathName);
    return 1;
}

static void fn_vSetSaveDataMetadata(const OrbisSaveDataMountPoint *p_stPoint)
{
    OrbisSaveDataParam stParam;
    OrbisSaveDataIcon  stIcon;
    int32_t            iIconRc;

    memset(&stParam, 0, sizeof(stParam));
    snprintf(stParam.title, sizeof(stParam.title), "Rayman 2: The Great Escape");
    snprintf(stParam.subtitle, sizeof(stParam.subtitle), "Save Data");
    snprintf(stParam.details, sizeof(stParam.details), "Rayman 2 PS4 Port Save Slots & Options");
    sceSaveDataSetParam(p_stPoint, ORBIS_SAVE_DATA_PARAM_TYPE_ALL, &stParam, sizeof(stParam));

    memset(&stIcon, 0, sizeof(stIcon));
    stIcon.buf      = (void *)gs_a_ucPS4SaveIconPng;
    stIcon.bufSize  = (size_t)gs_ulPS4SaveIconSize;
    stIcon.dataSize = (size_t)gs_ulPS4SaveIconSize;
    iIconRc = sceSaveDataSaveIcon(p_stPoint, &stIcon);
    PS4_fn_vLog("PS4 SaveData: saved icon (%u bytes, rc=0x%08x)",
                (unsigned)gs_ulPS4SaveIconSize, (unsigned)iIconRc);
}

static void fn_vSyncSaveDataOnBoot(void)
{
    OrbisSaveDataMountPoint stMountPoint;
    char                    szMountPath[C_lMaxFolder];
    char                    szSaveMount[LDR_C_lMaxPath];
    char                    szOptMount[LDR_C_lMaxPath];
    char                    szIniMount[LDR_C_lMaxPath];
    char                    szSaveLocal[LDR_C_lMaxPath];
    char                    szOptLocal[LDR_C_lMaxPath];
    char                    szIniLocal[LDR_C_lMaxPath];
    PS4_tdstUserOrbisStat   stStat;
    const char             *szUserBase = fn_szGetPerUserBase();

    if ( gs_bSaveSyncedOnBoot )
    {
        return;
    }
    gs_bSaveSyncedOnBoot = 1;

    snprintf(szSaveLocal, sizeof(szSaveLocal), "%s/SaveGame", szUserBase);
    snprintf(szOptLocal,  sizeof(szOptLocal),  "%s/Options",  szUserBase);
    snprintf(szIniLocal,  sizeof(szIniLocal),  "%s/ubi.ini",  szUserBase);

    /* Official PS4 pattern: mount RDONLY first on boot to restore saves/options/ubi.ini */
    if ( fn_bMountSaveDataVolume(&stMountPoint, szMountPath, sizeof(szMountPath), 1) )
    {
        snprintf(szSaveMount, sizeof(szSaveMount), "%s/SaveGame", szMountPath);
        snprintf(szOptMount,  sizeof(szOptMount),  "%s/Options",  szMountPath);
        snprintf(szIniMount,  sizeof(szIniMount),  "%s/ubi.ini",  szMountPath);

        if ( stat(szSaveMount, (struct stat *)&stStat) == 0 && stat(szSaveLocal, (struct stat *)&stStat) != 0 )
        {
            fn_vCopyTree(szSaveMount, szSaveLocal, 0);
            fn_vCopyTree(szOptMount,  szOptLocal,  0);
            PS4_fn_vLog("PS4 SaveData: restored saves from %s (RDONLY)", szMountPath);
        }
        if ( stat(szIniMount, (struct stat *)&stStat) == 0 && stat(szIniLocal, (struct stat *)&stStat) != 0 )
        {
            FIL_fn_bCopyFile(szIniMount, szIniLocal, 1);
            PS4_fn_vLog("PS4 SaveData: restored ubi.ini from %s (RDONLY)", szMountPath);
        }

        sceSaveDataUmount(&stMountPoint);
        PS4_fn_vLog("PS4 SaveData: boot sync complete (%s unmounted safely)", szMountPath);
        return;
    }

    /* No existing container yet: seed from local saves if present */
    if ( stat(szSaveLocal, (struct stat *)&stStat) == 0 )
    {
        if ( fn_bMountSaveDataVolume(&stMountPoint, szMountPath, sizeof(szMountPath), 0) )
        {
            snprintf(szSaveMount, sizeof(szSaveMount), "%s/SaveGame", szMountPath);
            snprintf(szOptMount,  sizeof(szOptMount),  "%s/Options",  szMountPath);
            snprintf(szIniMount,  sizeof(szIniMount),  "%s/ubi.ini",  szMountPath);

            fn_vCopyTree(szSaveLocal, szSaveMount, 1);
            fn_vCopyTree(szOptLocal,  szOptMount,  1);
            if ( stat(szIniLocal, (struct stat *)&stStat) == 0 )
            {
                FIL_fn_bCopyFile(szIniLocal, szIniMount, 0);
            }
            fn_vSetSaveDataMetadata(&stMountPoint);
            sceSaveDataUmount(&stMountPoint);
            PS4_fn_vLog("PS4 SaveData: seeded %s from local saves and unmounted cleanly", szMountPath);
        }
    }
}

void PS4_fn_vSyncSaveDataToPS4(void)
{
    OrbisSaveDataMountPoint stMountPoint;
    char                    szMountPath[C_lMaxFolder];
    char                    szSaveMount[LDR_C_lMaxPath];
    char                    szOptMount[LDR_C_lMaxPath];
    char                    szIniMount[LDR_C_lMaxPath];
    char                    szSaveLocal[LDR_C_lMaxPath];
    char                    szOptLocal[LDR_C_lMaxPath];
    char                    szIniLocal[LDR_C_lMaxPath];
    PS4_tdstUserOrbisStat   stStat;
    const char             *szUserBase = fn_szGetPerUserBase();

    if ( !fn_bMountSaveDataVolume(&stMountPoint, szMountPath, sizeof(szMountPath), 0) )
    {
        return;
    }

    snprintf(szSaveMount, sizeof(szSaveMount), "%s/SaveGame", szMountPath);
    snprintf(szOptMount,  sizeof(szOptMount),  "%s/Options",  szMountPath);
    snprintf(szIniMount,  sizeof(szIniMount),  "%s/ubi.ini",  szMountPath);
    snprintf(szSaveLocal, sizeof(szSaveLocal), "%s/SaveGame", szUserBase);
    snprintf(szOptLocal,  sizeof(szOptLocal),  "%s/Options",  szUserBase);
    snprintf(szIniLocal,  sizeof(szIniLocal),  "%s/ubi.ini",  szUserBase);

    fn_vCopyTree(szSaveLocal, szSaveMount, 1);
    fn_vCopyTree(szOptLocal,  szOptMount,  1);
    if ( stat(szIniLocal, (struct stat *)&stStat) == 0 )
    {
        FIL_fn_bCopyFile(szIniLocal, szIniMount, 0);
    }
    fn_vSetSaveDataMetadata(&stMountPoint);
    sceSaveDataUmount(&stMountPoint);
    PS4_fn_vLog("PS4 SaveData: synced saves & ubi.ini to %s and unmounted cleanly", szMountPath);
}

void PS4_fn_vShutdownSaveData(void)
{
    PS4_fn_vSyncSaveDataToPS4();
}

static const char *fn_szGameFolder(long lKind)
{
    if ( lKind == GAM_C_lUserLog )
        return "logs";
    return (lKind == GAM_C_lUserIni) ? "." : fn_szGetGameDataPath();
}

static void fn_vInitFolders(long lKind)
{
    long i;

    if ( !gs_bInited )
    {
        const char *szUserBase = fn_szGetPerUserBase();

        snprintf(gs_a_szFolder[GAM_C_lUserIni],     C_lMaxFolder, "%s", szUserBase);
        snprintf(gs_a_szFolder[GAM_C_lUserOptions], C_lMaxFolder, "%s", szUserBase);
        snprintf(gs_a_szFolder[GAM_C_lUserSave],    C_lMaxFolder, "%s", szUserBase);
        snprintf(gs_a_szFolder[GAM_C_lUserLog],     C_lMaxFolder, "%s", C_szPS4LogBase);

        for ( i = 0 ; i < GAM_C_lNbUserFolders ; i++ )
        {
            PS4_fn_bEnsureDirectoryRecursive(gs_a_szFolder[i]);
        }
        gs_bInited = 1;
    }

    if ( !gs_bSaveSyncedOnBoot && (lKind == GAM_C_lUserSave || lKind == GAM_C_lUserOptions) )
    {
        fn_vSyncSaveDataOnBoot();
    }
}

char *GAM_fn_szGetUserFolder(long lKind)
{
    if ( lKind < 0 || lKind >= GAM_C_lNbUserFolders )
        lKind = GAM_C_lUserIni;
    fn_vInitFolders(lKind);
    return gs_a_szFolder[lKind];
}

void GAM_fn_vGetUserPath(long lKind, const char *szName, char *szPath)
{
    char                  szGame[260];
    char                  szSystemTo[LDR_C_lMaxPath];
    char                  szSystemFrom[LDR_C_lMaxPath];
    PS4_tdstUserOrbisStat stStat;

    strcpy(szPath, GAM_fn_szGetUserFolder(lKind));
    strcat(szPath, szName);

    LDR_fn_szSystemPath(szPath, szSystemTo);
    if ( stat(szSystemTo, (struct stat *)&stStat) == 0 )
    {
        return;
    }

    snprintf(szGame, sizeof(szGame), "%s%s", fn_szGameFolder(lKind), szName);
    LDR_fn_szSystemPath(szGame, szSystemFrom);
    fn_vCopyTree(szSystemFrom, szSystemTo, 0);
}

#endif /* PS4 && RAYMAN2_USER_FOLDER */
