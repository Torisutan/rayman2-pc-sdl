#pragma once

#include <stdint.h>
#include <stdio.h>
#include "FIL/FIL_Pub.h"

#include "SND/snddef.h"
#ifndef FILE_MODE_C_WIN95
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

/* 0x00492fc0 */
long __cdecl fn_lCheckForFileinAVI(FILE *pFile,
                              const char *szSectionName,
                              const char *szExtension);

/* 0x00493820 */
void __cdecl FIL_vFillCacheFromFile(struct FIL_tdstFileInConcatFile_ *hHandleToFile);

#define FIL_PATH_BUFFER_SIZE  0x104
#define FIL_PATH_BUFFER_COUNT 11
extern char FIL_g_aaszPathRegistry[FIL_PATH_BUFFER_COUNT][FIL_PATH_BUFFER_SIZE];
#define FIL_PATH_BUFFER(i) (FIL_g_aaszPathRegistry[i])

/* 0x004A68EC */
extern unsigned char g_ucFILModuleId;

/* 0x00492860 */
void fn_vComputeTempDataPath(void);

void  __cdecl fn_vSetEngineDLLPath(char *szDirectory);   /* 0x00492650 */
char *__cdecl fn_szGetEngineDLLPath(void);           /* 0x00492680 */
void  __cdecl fn_vSetGameDataPath(char *szDirectory);    /* 0x00492690 */
char *__cdecl fn_szGetGameDataPath(void);            /* 0x004926c0 */

void  __cdecl fn_vSetSaveGameDataPath(char *szDirectory);  char *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void);  /* 0x4face8 */
void  __cdecl fn_vSetWorldDataPath(char *szDirectory);                                                            /* 0x4fadec */
void  __cdecl fn_vSetLevelsDataPath(char *szDirectory);    char *__cdecl fn_szGetLevelsDataPath(void);    /* 0x4faef0 */
void  __cdecl fn_vSetSoundDataPath(char *szDirectory);                                                    /* 0x4faff4 */
void  __cdecl fn_vSetGraphicsClassesDataPath(char *szDirectory);                                                            /* 0x4fb0f8 */
void  __cdecl fn_vSetVignettesDataPath(char *szDirectory); char *__cdecl fn_szGetVignettesDataPath(void); /* 0x4fb300 */
void  __cdecl fn_vSetOptionsDataPath(char *szDirectory);   char *__cdecl FIL_PC_fn_szGetDirectoryOfOptions(void);   /* 0x4fb404 */
char *__cdecl FIL_PC_fn_szGetTempPath(void);                                                                            /* 0x4fb508 */
