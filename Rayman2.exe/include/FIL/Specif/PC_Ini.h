#ifndef __FIL_SPECIF_PC_INI_H__
#define __FIL_SPECIF_PC_INI_H__

#include "SND/snddef.h"
#ifndef FILE_MODE_C_WIN95
/* Ini files on the C runtime (FIL/FIL_ini.c), same results as the Win32 profile string API */
unsigned long __cdecl FIL_fn_ulGetProfileString(const char *szSection, const char *szKey,
                                                    const char *szDefault, char *szReturn,
                                                    unsigned long ulSize, const char *szFileName);
int __cdecl FIL_fn_bWriteProfileString(const char *szSection, const char *szKey,
                                           const char *szValue, const char *szFileName);
#define FIL_PC_M_ulGetProfileString(szSection, szKey, szDefault, szOut, ulSize, szIniPath) \
    FIL_fn_ulGetProfileString((szSection), (szKey), (szDefault), (szOut), (ulSize), (szIniPath))
#define FIL_PC_M_bWriteProfileString(szSection, szKey, szValue, szIniPath) \
    FIL_fn_bWriteProfileString((szSection), (szKey), (szValue), (szIniPath))
#else /* original Win32 */
#define FIL_PC_M_ulGetProfileString(szSection, szKey, szDefault, szOut, ulSize, szIniPath) \
    GetPrivateProfileStringA((szSection), (szKey), (szDefault), (szOut), (ulSize), (szIniPath))
#define FIL_PC_M_bWriteProfileString(szSection, szKey, szValue, szIniPath) \
    WritePrivateProfileStringA((szSection), (szKey), (szValue), (szIniPath))
#endif /* FILE_MODE_C_WIN95 */

#ifndef FILE_MODE_C_WIN95
/* The temp folder on the C runtime (FIL/FIL_path.c) */
unsigned long __cdecl FIL_fn_ulGetTempPath(unsigned long ulSize, char *szOut);
#define FIL_PC_M_ulGetTempPath(ulSize, szOut) FIL_fn_ulGetTempPath((ulSize), (szOut))
#else /* original Win32 */
#define FIL_PC_M_ulGetTempPath(ulSize, szOut) GetTempPathA((ulSize), (szOut))
#endif /* FILE_MODE_C_WIN95 */

#ifndef FILE_MODE_C_WIN95
#include <stdint.h>
#include <stdio.h>
/* The save code's file calls on the C runtime: search through _findfirst & co (io.h; the
   LINUX target declares them in LDR/Specif/u_script.h), copy and current folder in
   FIL/FIL_file.c. Results as the Win32 calls: nonzero on success. */
#ifdef WIN32
#include <io.h>
#include <direct.h>
#endif /* WIN32 */
#define FIL_PC_tdhFind                              intptr_t
#define FIL_PC_tdstFindData                         struct _finddata_t
#define FIL_PC_C_hInvalidFind                       ((intptr_t)-1)
#define FIL_PC_M_hFindFirstFile(szPattern, p_stData) _findfirst((szPattern), (p_stData))
#define FIL_PC_M_bFindNextFile(hFind, p_stData)     (_findnext((hFind), (p_stData)) == 0)
#define FIL_PC_M_bFindClose(hFind)                  (_findclose(hFind) == 0)
#define FIL_PC_M_bFindIsDirectory(p_stData)         (((p_stData)->attrib & _A_SUBDIR) != 0)
#define FIL_PC_M_szFindName(p_stData)               ((p_stData)->name)
#define FIL_PC_M_bCopyFile(szSrc, szDst, bFailIfExists) FIL_fn_bCopyFile((szSrc), (szDst), (bFailIfExists))
#define FIL_PC_M_bDeleteFile(szPath)                (remove(szPath) == 0)
#define FIL_PC_M_bRemoveDirectory(szPath)           (_rmdir(szPath) == 0)
#define FIL_PC_M_ulGetCurrentDirectory(ulSize, szOut) FIL_fn_ulGetCurrentDirectory((ulSize), (szOut))
#define FIL_PC_M_bSetCurrentDirectory(szPath)       (_chdir(szPath) == 0)
int __cdecl FIL_fn_bCopyFile(const char *szSrc, const char *szDst, int bFailIfExists);
unsigned long __cdecl FIL_fn_ulGetCurrentDirectory(unsigned long ulSize, char *szOut);
#else /* original Win32 */
#define FIL_PC_tdhFind                              HANDLE
#define FIL_PC_tdstFindData                         WIN32_FIND_DATAA

#define FIL_PC_C_hInvalidFind                       INVALID_HANDLE_VALUE

#define FIL_PC_M_hFindFirstFile(szPattern, p_stData) FindFirstFileA((szPattern), (p_stData))

#define FIL_PC_M_bFindNextFile(hFind, p_stData)     FindNextFileA((hFind), (p_stData))

#define FIL_PC_M_bFindClose(hFind)                  FindClose(hFind)

#define FIL_PC_M_bFindIsDirectory(p_stData)         (((p_stData)->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)

#define FIL_PC_M_szFindName(p_stData)               ((p_stData)->cFileName)

#define FIL_PC_M_bCopyFile(szSrc, szDst, bFailIfExists) CopyFileA((szSrc), (szDst), (bFailIfExists))

#define FIL_PC_M_bDeleteFile(szPath)                DeleteFileA(szPath)

#define FIL_PC_M_bRemoveDirectory(szPath)           RemoveDirectoryA(szPath)

#define FIL_PC_M_ulGetCurrentDirectory(ulSize, szOut) GetCurrentDirectoryA((ulSize), (szOut))

#define FIL_PC_M_bSetCurrentDirectory(szPath)       SetCurrentDirectoryA(szPath)
#endif /* FILE_MODE_C_WIN95 */

#endif
