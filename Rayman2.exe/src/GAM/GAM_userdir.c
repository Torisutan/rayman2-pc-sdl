/*
 =======================================================================================
  Name        : GAM_userdir.c
  Description : The user's folders for ubi.ini, the options and the saves
                (RAYMAN2_USER_FOLDER, docs/PLAN.md "User folder")

  Without portable.txt in the game folder (the working directory), ubi.ini and Game.dsb's
  options and save folders live in the user's folders:
    WIN32  Documents\UbiSoft\Rayman 2 (the system's Documents folder, through SDL)
    LINUX  ubi.ini and the options in $XDG_CONFIG_HOME/UbiSoft/Rayman 2 (~/.config),
           the saves in $XDG_DATA_HOME/UbiSoft/Rayman 2 (~/.local/share), the logs in
           $XDG_STATE_HOME/UbiSoft/Rayman 2/logs (~/.local/state), as the XDG base
           directory specification places configuration, data and state
  The log files go to a logs folder in the others' (GAM/GAM_errlog.c creates it).
  RAYMAN2_USER_DIR, when set, names one folder for all three instead, and wins over
  portable.txt: a launcher that keeps each game's data with the game passes it. Such a
  launcher may write a few ubi.ini keys before the game's first start: in that folder the
  game folder's ubi.ini keys the user's lacks are added on each start.
  A folder is created when missing. A file or folder the user's folder does not have yet
  is copied once from the game folder; nothing is overwritten and the game folder is
  never written. With portable.txt, or when the system gives no usable folder (logged),
  the game folder's are used, as without RAYMAN2_USER_FOLDER.
 =======================================================================================
 */
#ifdef RAYMAN2_USER_FOLDER

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_log.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(WIN32)
#include <windows.h>
#elif defined(LINUX)
#include <sys/stat.h>
#include <utime.h>
#endif /* WIN32 / LINUX */

#include "GAM/GAM_userdir.h"
#include "FIL/Specif/PC_File.h"
#include "FIL/Specif/PC_Ini.h"

/* the engine's path buffers hold 260 characters: a user folder leaves room for the
   names the engine appends ("\SaveGame\Slot3\Learn_31_0.sav", ...) */
#define C_lMaxFolder        160
#define C_szPortableMarker  "portable.txt"
#define C_szUserDirVariable "RAYMAN2_USER_DIR"

#if defined(WIN32)
#define C_szUserSubFolder   "UbiSoft\\Rayman 2"
#define C_szLogSubFolder    "\\logs"
#else
#define C_szUserSubFolder   "/UbiSoft/Rayman 2"
#define C_szLogSubFolder    "/logs"
#endif /* WIN32 */

/* 1: the user's folders are used; 0: the game folder's; -1: not decided yet */
static int  gs_bUserFolders = -1;
static char gs_a_szFolder[GAM_C_lNbUserFolders][C_lMaxFolder];
/* 1: the folders are the one $RAYMAN2_USER_DIR names */
static int  gs_bGivenFolder;

/*
 ----------------------------------------------------------------------------------------
  Description   : szPath as the system's file calls take it (LINUX: '/' and the case
                  the names have on disk, LDR/Specif/u_files.h)
 ----------------------------------------------------------------------------------------
 */
#if defined(LINUX)
static const char *fn_szSystemPath(const char *szPath, char *szSystem)
{
    return LDR_fn_szSystemPath(szPath, szSystem);
}
#define C_lMaxSystemPath    LDR_C_lMaxPath
#else
static const char *fn_szSystemPath(const char *szPath, char *szSystem)
{
    (void)szSystem;
    return szPath;
}
#define C_lMaxSystemPath    1
#endif /* LINUX */

/*
 ----------------------------------------------------------------------------------------
  Description   : The game folder's folder of a kind
 ----------------------------------------------------------------------------------------
 */
static const char *fn_szGameFolder(long lKind)
{
    if ( lKind == GAM_C_lUserLog )
        return "logs";
    return (lKind == GAM_C_lUserIni) ? "." : fn_szGetGameDataPath();
}

#if defined(LINUX)
/*
 ----------------------------------------------------------------------------------------
  Description   : An XDG base directory: the variable when it holds an absolute path,
                  else $HOME followed by szDefault. 0 when there is neither.
 ----------------------------------------------------------------------------------------
 */
static int fn_bGetXdgFolder(const char *szVariable, const char *szDefault, char *szFolder)
{
    const char *szValue = getenv(szVariable);

    if ( szValue != NULL && szValue[0] == '/' )
    {
        snprintf(szFolder, C_lMaxFolder, "%s%s", szValue, C_szUserSubFolder);
        return 1;
    }
    szValue = getenv("HOME");
    if ( szValue == NULL || szValue[0] != '/' )
        return 0;
    snprintf(szFolder, C_lMaxFolder, "%s/%s%s", szValue, szDefault, C_szUserSubFolder);
    return 1;
}
#endif /* LINUX */

/*
 ----------------------------------------------------------------------------------------
  Description   : The one folder $RAYMAN2_USER_DIR names, for all three kinds. 0 when
                  the variable is not set or empty.
 ----------------------------------------------------------------------------------------
 */
static int fn_bGetGivenFolder(void)
{
    const char *szValue = getenv(C_szUserDirVariable);
    long lKind;

    if ( szValue == NULL || szValue[0] == '\0' )
        return 0;
    for ( lKind = 0 ; lKind < GAM_C_lNbUserFolders ; lKind++ )
    {
        snprintf(gs_a_szFolder[lKind], C_lMaxFolder, "%s", szValue);
    }
    strncat(gs_a_szFolder[GAM_C_lUserLog], C_szLogSubFolder, C_lMaxFolder - 1 - strlen(gs_a_szFolder[GAM_C_lUserLog]));
    return 1;
}

/*
 ----------------------------------------------------------------------------------------
  Description   : Decides once where the folders are and creates the user's
 ----------------------------------------------------------------------------------------
 */
static void fn_vInitFolders(void)
{
    long lKind;
    int  bFound;

    if ( gs_bUserFolders >= 0 )
        return;
    gs_bUserFolders = 0;
    /* a folder given by whoever starts the game wins over portable.txt */
    bFound = fn_bGetGivenFolder();
    gs_bGivenFolder = bFound;
    if ( !bFound && SDL_GetPathInfo(C_szPortableMarker, NULL) )
        return;

#if defined(WIN32)
    if ( !bFound )
    {
        const char *szDocuments = SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS);

        if ( szDocuments != NULL )
        {
            snprintf(gs_a_szFolder[GAM_C_lUserIni], C_lMaxFolder, "%s%s", szDocuments, C_szUserSubFolder);
            strcpy(gs_a_szFolder[GAM_C_lUserOptions], gs_a_szFolder[GAM_C_lUserIni]);
            strcpy(gs_a_szFolder[GAM_C_lUserSave], gs_a_szFolder[GAM_C_lUserIni]);
            snprintf(gs_a_szFolder[GAM_C_lUserLog], C_lMaxFolder, "%s%s", gs_a_szFolder[GAM_C_lUserIni], C_szLogSubFolder);
            bFound = 1;
        }
    }
#elif defined(LINUX)
    if ( !bFound
      && fn_bGetXdgFolder("XDG_CONFIG_HOME", ".config", gs_a_szFolder[GAM_C_lUserIni])
      && fn_bGetXdgFolder("XDG_DATA_HOME", ".local/share", gs_a_szFolder[GAM_C_lUserSave])
      && fn_bGetXdgFolder("XDG_STATE_HOME", ".local/state", gs_a_szFolder[GAM_C_lUserLog]) )
    {
        strcpy(gs_a_szFolder[GAM_C_lUserOptions], gs_a_szFolder[GAM_C_lUserIni]);
        strncat(gs_a_szFolder[GAM_C_lUserLog], C_szLogSubFolder, C_lMaxFolder - 1 - strlen(gs_a_szFolder[GAM_C_lUserLog]));
        bFound = 1;
    }
#endif /* WIN32 / LINUX */

    for ( lKind = 0 ; bFound && lKind < GAM_C_lUserLog ; lKind++ )
    {
        /* a cut folder name, or one that cannot be created, is not used (the log's is
           created by the log: a missing one leaves the others in use) */
        if ( strlen(gs_a_szFolder[lKind]) >= C_lMaxFolder - 1
          || !SDL_CreateDirectory(gs_a_szFolder[lKind]) )
        {
            bFound = 0;
        }
    }
    if ( !bFound )
    {
        SDL_Log("No user folder: ubi.ini, options and saves stay in the game folder");
        return;
    }
    gs_bUserFolders = 1;
}

/*
 ----------------------------------------------------------------------------------------
  Description   : The folder szTo takes the write time of the folder szFrom (system
                  paths). The save code dates a slot without General.sav by its folder
                  (GAM_PC_fn_lCompareSaveSlotDates).
 ----------------------------------------------------------------------------------------
 */
#if defined(WIN32)
static void fn_vCopyFolderTime(const char *szFrom, const char *szTo)
{
    FILETIME stWrite;
    HANDLE   hFrom;
    HANDLE   hTo;

    /* folders open only with FILE_FLAG_BACKUP_SEMANTICS */
    hFrom = CreateFileA(szFrom, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if ( hFrom == INVALID_HANDLE_VALUE )
        return;
    hTo = CreateFileA(szTo, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                      OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if ( hTo != INVALID_HANDLE_VALUE )
    {
        if ( GetFileTime(hFrom, NULL, NULL, &stWrite) )
            SetFileTime(hTo, NULL, NULL, &stWrite);
        CloseHandle(hTo);
    }
    CloseHandle(hFrom);
}
#elif defined(LINUX)
static void fn_vCopyFolderTime(const char *szFrom, const char *szTo)
{
    struct stat    stFrom;
    struct utimbuf stTimes;

    if ( stat(szFrom, &stFrom) != 0 )
        return;
    stTimes.actime = stFrom.st_atime;
    stTimes.modtime = stFrom.st_mtime;
    utime(szTo, &stTimes);
}
#endif /* WIN32 / LINUX */

/*
 ----------------------------------------------------------------------------------------
  Description   : Copies the folder or file szFrom to szTo, which does not exist yet
                  (system paths); a folder with everything in it
 ----------------------------------------------------------------------------------------
 */
static void fn_vCopyTree(const char *szFrom, const char *szTo);

typedef struct tdstCopyTree_
{
    const char *szTo;
} tdstCopyTree;

static SDL_EnumerationResult SDLCALL fn_eCopyEntry(void *p_vData, const char *szDir, const char *szName)
{
    tdstCopyTree *p_stCopy = (tdstCopyTree *)p_vData;
    char szFrom[1024];
    char szTo[1024];

    snprintf(szFrom, sizeof(szFrom), "%s%s", szDir, szName);
    snprintf(szTo, sizeof(szTo), "%s/%s", p_stCopy->szTo, szName);
    fn_vCopyTree(szFrom, szTo);
    return SDL_ENUM_CONTINUE;
}

static void fn_vCopyTree(const char *szFrom, const char *szTo)
{
    SDL_PathInfo stInfo;

    if ( !SDL_GetPathInfo(szFrom, &stInfo) )
        return;
    if ( stInfo.type == SDL_PATHTYPE_DIRECTORY )
    {
        tdstCopyTree stCopy;

        if ( !SDL_CreateDirectory(szTo) )
            return;
        stCopy.szTo = szTo;
        SDL_EnumerateDirectory(szFrom, fn_eCopyEntry, &stCopy);
        /* after its files: a slot without General.sav is dated by its folder */
        fn_vCopyFolderTime(szFrom, szTo);
    }
    else if ( stInfo.type == SDL_PATHTYPE_FILE )
    {
        /* the save code's copy (CopyFileA): it keeps the write time, by which the save
           slots are sorted (GAM_PC_fn_lCompareSaveSlotDates) */
        FIL_PC_M_bCopyFile(szFrom, szTo, 1);
    }
}

/*
 ----------------------------------------------------------------------------------------
  Description   : The folder in place of the game folder's (GAM/GAM_userdir.h)
 ----------------------------------------------------------------------------------------
 */
char *GAM_fn_szGetUserFolder(long lKind)
{
    fn_vInitFolders();
    if ( !gs_bUserFolders )
        return (char *)fn_szGameFolder(lKind);
    return gs_a_szFolder[lKind];
}

/*
 ----------------------------------------------------------------------------------------
  Description   : The keys of the ini file szFrom that szTo lacks are written to szTo
                  (engine paths), section by section
 ----------------------------------------------------------------------------------------
 */
static void fn_vAddMissingIniKeys(const char *szFrom, const char *szTo)
{
    char  a_cSections[1024];
    char  a_cKeys[2048];
    char  szValue[1024];
    char *p_cSection;
    char *p_cKey;

    FIL_PC_M_ulGetProfileString(NULL, NULL, "", a_cSections, sizeof(a_cSections), szFrom);
    for ( p_cSection = a_cSections ; *p_cSection != '\0' ; p_cSection += strlen(p_cSection) + 1 )
    {
        FIL_PC_M_ulGetProfileString(p_cSection, NULL, "", a_cKeys, sizeof(a_cKeys), szFrom);
        for ( p_cKey = a_cKeys ; *p_cKey != '\0' ; p_cKey += strlen(p_cKey) + 1 )
        {
            /* a key szTo has, even empty, stays as it is */
            FIL_PC_M_ulGetProfileString(p_cSection, p_cKey, "\1", szValue, sizeof(szValue), szTo);
            if ( strcmp(szValue, "\1") != 0 )
                continue;
            FIL_PC_M_ulGetProfileString(p_cSection, p_cKey, "", szValue, sizeof(szValue), szFrom);
            FIL_PC_M_bWriteProfileString(p_cSection, p_cKey, szValue, szTo);
        }
    }
}

/*
 ----------------------------------------------------------------------------------------
  Description   : That folder followed by szName; the game folder's copied there first
                  when the user's has none (GAM/GAM_userdir.h)
 ----------------------------------------------------------------------------------------
 */
void GAM_fn_vGetUserPath(long lKind, const char *szName, char *szPath)
{
    char szGame[260];
    char szSystemTo[C_lMaxSystemPath];
    char szSystemFrom[C_lMaxSystemPath];
    const char *szTo;

    strcpy(szPath, GAM_fn_szGetUserFolder(lKind));
    strcat(szPath, szName);
    if ( !gs_bUserFolders )
        return;

    szTo = fn_szSystemPath(szPath, szSystemTo);
    snprintf(szGame, sizeof(szGame), "%s%s", fn_szGameFolder(lKind), szName);
    if ( SDL_GetPathInfo(szTo, NULL) )
    {
        /* a launcher's ubi.ini written before the first start gets the game folder's keys */
        if ( lKind == GAM_C_lUserIni && gs_bGivenFolder )
            fn_vAddMissingIniKeys(szGame, szPath);
        return;
    }
    fn_vCopyTree(fn_szSystemPath(szGame, szSystemFrom), szTo);
}

#endif /* RAYMAN2_USER_FOLDER */
