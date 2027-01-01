/*
 =======================================================================================
  Name        : ps4_gamedir.c
  Description : PlayStation 4 game data folder discovery (OpenOrbis)

  Searches standard PS4 locations for Rayman 2's GOG PC Data/Game.dsb folder
  (case-insensitively), stores the resolved root for U_files.c relative path
  resolution, and displays a native PS4 MsgDialog if the game data is not installed yet.
 =======================================================================================
 */
#if defined(PS4)

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include "GAM/GAM_gamedir.h"
#include "PS4/ps4_platform.h"

#define C_lMaxGameDir   512
#define C_ulCopyBufSize (64 * 1024)

static char          gs_szGameRoot[C_lMaxGameDir] = "/data/rayman2";
static int           gs_bChdirWorks = 0;
static unsigned char gs_a_ucCopyBuf[C_ulCopyBufSize];
static unsigned long gs_ulCopiedFiles = 0;
static uint64_t      gs_ullCopiedBytes = 0;

int PS4_fn_bHasWorkingChdir(void)
{
    return gs_bChdirWorks;
}

int PS4_fn_bEnsureDirectoryRecursive(const char *szPath)
{
    char   szTmp[C_lMaxGameDir];
    size_t ulLen;
    char  *p_cSlash;
    struct stat stStat;

    if ( szPath == NULL || szPath[0] == '\0' )
    {
        return 0;
    }
    if ( stat(szPath, &stStat) == 0 )
    {
        return S_ISDIR(stStat.st_mode) ? 1 : 0;
    }
    snprintf(szTmp, sizeof(szTmp), "%s", szPath);
    ulLen = strlen(szTmp);
    while ( ulLen > 1 && szTmp[ulLen - 1] == '/' )
    {
        szTmp[--ulLen] = '\0';
    }
    for ( p_cSlash = szTmp + 1 ; *p_cSlash != '\0' ; p_cSlash++ )
    {
        if ( *p_cSlash == '/' )
        {
            *p_cSlash = '\0';
            if ( stat(szTmp, &stStat) != 0 )
            {
                mkdir(szTmp, 0777);
            }
            *p_cSlash = '/';
        }
    }
    if ( mkdir(szTmp, 0777) == 0 || errno == EEXIST )
    {
        return stat(szTmp, &stStat) == 0 && S_ISDIR(stStat.st_mode);
    }
    return 0;
}

const char *PS4_fn_szGetGameRoot(void)
{
    return gs_szGameRoot;
}

static int fn_bFindCaseInsensitive(const char *szDir, const char *szTarget, int bWantDir,
                                   char *szOut, size_t ulOutSize)
{
    DIR           *p_stDir;
    struct dirent *p_stEntry;
    struct stat    stStat;
    char           szFull[C_lMaxGameDir];

    p_stDir = opendir(szDir);
    if ( p_stDir == NULL )
    {
        return 0;
    }
    while ( (p_stEntry = readdir(p_stDir)) != NULL )
    {
        if ( strcasecmp(p_stEntry->d_name, szTarget) != 0 )
        {
            continue;
        }
        snprintf(szFull, sizeof(szFull), "%s/%s", szDir, p_stEntry->d_name);
        if ( stat(szFull, &stStat) == 0 )
        {
            int bIsDir = S_ISDIR(stStat.st_mode) ? 1 : 0;
            if ( bIsDir == bWantDir )
            {
                if ( szOut != NULL && ulOutSize > 0 )
                {
                    snprintf(szOut, ulOutSize, "%s", szFull);
                }
                closedir(p_stDir);
                return 1;
            }
        }
    }
    closedir(p_stDir);
    return 0;
}

static int fn_bHoldsData(const char *szFolder)
{
    char szDataDir[C_lMaxGameDir];

    if ( !fn_bFindCaseInsensitive(szFolder, "Data", 1, szDataDir, sizeof(szDataDir)) )
    {
        return 0;
    }
    return fn_bFindCaseInsensitive(szDataDir, "Game.dsb", 0, NULL, 0);
}

static int fn_bCopyFileFast(const char *szFrom, const char *szTo)
{
    int     iInFd;
    int     iOutFd;
    ssize_t lRead;

    iInFd = open(szFrom, O_RDONLY);
    if ( iInFd < 0 )
    {
        PS4_fn_vLogError("USB import: cannot open source %s (errno=%d)", szFrom, errno);
        return 0;
    }

    iOutFd = open(szTo, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if ( iOutFd < 0 )
    {
        PS4_fn_vLogError("USB import: cannot create dest %s (errno=%d)", szTo, errno);
        close(iInFd);
        return 0;
    }

    while ( (lRead = read(iInFd, gs_a_ucCopyBuf, sizeof(gs_a_ucCopyBuf))) > 0 )
    {
        ssize_t lWritten = 0;
        while ( lWritten < lRead )
        {
            ssize_t lChunk = write(iOutFd, gs_a_ucCopyBuf + lWritten, (size_t)(lRead - lWritten));
            if ( lChunk <= 0 )
            {
                if ( lChunk < 0 && errno == EINTR )
                {
                    continue;
                }
                PS4_fn_vLogError("USB import: write failed on %s (errno=%d)", szTo, errno);
                close(iInFd);
                close(iOutFd);
                return 0;
            }
            lWritten += lChunk;
        }
        gs_ullCopiedBytes += (uint64_t)lRead;
    }

    close(iInFd);
    close(iOutFd);
    if ( lRead < 0 )
    {
        PS4_fn_vLogError("USB import: read failed on %s (errno=%d)", szFrom, errno);
        return 0;
    }
    gs_ulCopiedFiles++;
    return 1;
}

static int fn_bCopyTreeFast(const char *szFrom, const char *szTo)
{
    struct stat    stStat;
    DIR           *p_stDir;
    struct dirent *p_stEntry;
    char           szChildFrom[C_lMaxGameDir];
    char           szChildTo[C_lMaxGameDir];

    if ( stat(szFrom, &stStat) != 0 )
    {
        return 0;
    }

    if ( S_ISDIR(stStat.st_mode) )
    {
        if ( !PS4_fn_bEnsureDirectoryRecursive(szTo) )
        {
            return 0;
        }
        p_stDir = opendir(szFrom);
        if ( p_stDir == NULL )
        {
            return 0;
        }
        while ( (p_stEntry = readdir(p_stDir)) != NULL )
        {
            if ( strcmp(p_stEntry->d_name, ".") == 0 || strcmp(p_stEntry->d_name, "..") == 0 )
            {
                continue;
            }
            snprintf(szChildFrom, sizeof(szChildFrom), "%s/%s", szFrom, p_stEntry->d_name);
            snprintf(szChildTo,   sizeof(szChildTo),   "%s/%s", szTo,   p_stEntry->d_name);
            if ( !fn_bCopyTreeFast(szChildFrom, szChildTo) )
            {
                closedir(p_stDir);
                return 0;
            }
        }
        closedir(p_stDir);
        return 1;
    }

    return fn_bCopyFileFast(szFrom, szTo);
}

static int fn_bTryImportFromUSB(const char *szUsbRoot)
{
    char szSrcData[C_lMaxGameDir];
    char szSrcExtra[C_lMaxGameDir];
    char szMsg[512];
    int  bCopyOk;

    if ( !fn_bFindCaseInsensitive(szUsbRoot, "Data", 1, szSrcData, sizeof(szSrcData)) )
    {
        return 0;
    }

    snprintf(szMsg, sizeof(szMsg),
             "Rayman 2 game data was found on USB:\n\n"
             "  %s\n\n"
             "Copy game data to internal storage (/data/rayman2/) now?\n\n"
             "Yes: Copy once for faster loading (USB not needed afterwards)\n"
             "No: Run directly from USB",
             szSrcData);

    if ( !PS4_fn_iShowMessageDialog(1, "Rayman 2: USB Game Data Found", szMsg) )
    {
        PS4_fn_vLog("USB import: user chose to run directly from %s", szUsbRoot);
        return 0;
    }

    gs_ulCopiedFiles  = 0;
    gs_ullCopiedBytes = 0;
    PS4_fn_vLog("USB import: copying %s -> /data/rayman2/Data ...", szSrcData);

    bCopyOk = fn_bCopyTreeFast(szSrcData, "/data/rayman2/Data");

    /* Copy optional Dreamcast levels folder (DCDATA/) if present */
    if ( bCopyOk && fn_bFindCaseInsensitive(szUsbRoot, "DCDATA", 1, szSrcExtra, sizeof(szSrcExtra)) )
    {
        PS4_fn_vLog("USB import: copying optional %s -> /data/rayman2/DCDATA ...", szSrcExtra);
        fn_bCopyTreeFast(szSrcExtra, "/data/rayman2/DCDATA");
    }

    /* Copy optional ubi.ini if present */
    if ( bCopyOk && fn_bFindCaseInsensitive(szUsbRoot, "ubi.ini", 0, szSrcExtra, sizeof(szSrcExtra)) )
    {
        fn_bCopyFileFast(szSrcExtra, "/data/rayman2/ubi.ini");
    }

    if ( bCopyOk && fn_bHoldsData("/data/rayman2") )
    {
        unsigned long ulMB = (unsigned long)(gs_ullCopiedBytes / (1024ULL * 1024ULL));
        PS4_fn_vLog("USB import: complete (%lu files, %lu MB)", gs_ulCopiedFiles, ulMB);
        snprintf(szMsg, sizeof(szMsg),
                 "Copied %lu files (%lu MB) to internal storage:\n\n"
                 "  /data/rayman2/Data/\n\n"
                 "You can safely remove the USB drive.\n"
                 "Press OK to start Rayman 2.",
                 gs_ulCopiedFiles, ulMB);
        PS4_fn_iShowMessageDialog(0, "Rayman 2: Import Complete", szMsg);
        return 1;
    }

    PS4_fn_vLogError("USB import: failed after %lu files (%llu bytes)",
                     gs_ulCopiedFiles, (unsigned long long)gs_ullCopiedBytes);
    PS4_fn_iShowMessageDialog(
        0,
        "Rayman 2: USB Import Failed",
        "Could not finish copying game data to /data/rayman2/.\n\n"
        "Check free storage space and USB connection.\n"
        "Rayman 2 will now run directly from USB."
    );
    return 0;
}

static void fn_vSelectRoot(const char *szRoot)
{
    int iChdirRc;

    snprintf(gs_szGameRoot, sizeof(gs_szGameRoot), "%s", szRoot);
    iChdirRc = chdir(gs_szGameRoot);
    /* Always resolve relative paths explicitly against gs_szGameRoot in U_files.c:
       PS4's sandboxed chdir() can return 0 without affecting open()/stat() cwd. */
    gs_bChdirWorks = 0;
    PS4_fn_vLog("Game data folder found: %s (chdir_rc=%d)", gs_szGameRoot, iChdirRc);
}

int GAM_fn_bSetGameFolder(void)
{
    static const char *const a_szInternal[] =
    {
        "/data/rayman2",
        "/data/Rayman2",
        "/app0/assets/rayman2",
        "/app0"
    };
    static const char *const a_szUsb[] =
    {
        "/mnt/usb0/rayman2",
        "/mnt/usb0/Rayman2",
        "/mnt/usb0",
        "/mnt/usb1/rayman2",
        "/mnt/usb1/Rayman2",
        "/mnt/usb1"
    };
    size_t i;

    /* Ensure the default /data/rayman2 directory exists for logs, saves, and easy FTP drop-in */
    PS4_fn_bEnsureDirectoryRecursive("/data/rayman2");

    /* 1. Fast path: internal storage or bundled PKG assets */
    for ( i = 0 ; i < sizeof(a_szInternal) / sizeof(a_szInternal[0]) ; i++ )
    {
        if ( fn_bHoldsData(a_szInternal[i]) )
        {
            fn_vSelectRoot(a_szInternal[i]);
            return 1;
        }
    }

    /* 2. USB discovery + one-time native sceMsgDialog import to /data/rayman2/ */
    for ( i = 0 ; i < sizeof(a_szUsb) / sizeof(a_szUsb[0]) ; i++ )
    {
        if ( fn_bHoldsData(a_szUsb[i]) )
        {
            if ( fn_bTryImportFromUSB(a_szUsb[i]) )
            {
                fn_vSelectRoot("/data/rayman2");
            }
            else
            {
                fn_vSelectRoot(a_szUsb[i]);
            }
            return 1;
        }
    }

    PS4_fn_vLogError("No Rayman 2 Data/Game.dsb found in /data/rayman2, /app0/assets/rayman2, or USB");
    PS4_fn_iShowMessageDialog(
        0,
        "Rayman 2: Game Data Not Found",
        "Copy the Data folder from your PC (GOG) copy of Rayman 2: The Great Escape to:\n\n"
        "  USB drive:  rayman2/Data/  (or Data/ at USB root)\n"
        "  or FTP:     /data/rayman2/Data/\n\n"
        "Required file: Data/Game.dsb\n\n"
        "When launched with a USB drive, Rayman 2 can copy the files automatically.\n"
        "Once copied, relaunch Rayman 2."
    );
    return 0;
}

#endif /* PS4 */
