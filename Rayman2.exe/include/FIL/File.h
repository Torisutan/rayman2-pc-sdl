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

typedef struct FIL_tdstFileHeader_ {
    unsigned long  ulWidth;
    unsigned long  ulHeight;
    unsigned long  ulImageSize;
    long           lChromakeyIndex;
    unsigned short uwNbColorInPalette;
    unsigned char  ucBpcInPalette;
    unsigned char  ucBpp;
    unsigned char  ucRLECode;
    unsigned char  ucRed;
    unsigned char  ucGreen;
    unsigned char  ucBlue;
    unsigned char  ucFormat;
    unsigned char  ucVersion;

} FIL_tdstFileHeader;

typedef struct FIL_tdstGF_ {
    FIL_tdstFileHeader  stFileHeader;
    unsigned char      *p_ucBitMap;
    unsigned char      *p_ucPalette;
} FIL_tdstGF;

#pragma pack(push, 1)
typedef struct FIL_tdstRealGFFileHeader_ {
#if defined(LINUX)
    /* the file's 4-byte values (long has 8 bytes on x86_64 Linux) */
    unsigned int   ulFormat;
    unsigned int   ulWidth;
    unsigned int   ulHeight;
#else /* LINUX */
    unsigned long  ulFormat;
    unsigned long  ulWidth;
    unsigned long  ulHeight;
#endif /* LINUX */
    unsigned char  ucBpp;
    unsigned char  ucRLECode;
} FIL_tdstRealGFFileHeader;
#pragma pack(pop)

/* 0x00492bf0 */
unsigned long __cdecl FIL_fn_ulGetFileSize(char *szFileName);

/* 0x00492da0 */
void *__cdecl FIL_fn_hCreateConcatFileHandle(unsigned long ulNumberOfPath,
                                             unsigned long ulNumberOfFiles);

/* 0x00492df0 */
struct FIL_tdstConcatFile_;
void __cdecl fn_vDestroyConcatFileHandle(struct FIL_tdstConcatFile_ *hConcatFile);

/* 0x00492fc0 */
long __cdecl FIL_PC_fn_lFindRiffSection(FILE *pFile,
                              const char *szSectionName,
                              const char *szExtension);

/* 0x004929c0 */
unsigned char __cdecl FIL_fn_bIsFileExist(char *_szFileName);

/* 0x00492f60 */
void __cdecl FIL_fn_vBuildConcatCompleteFileName(char *szCompleteFilename,
                                                  void *hConcatFile,
                                                  unsigned long ulIndex);

/* 0x004938d0 */
struct FIL_tdstFileInConcatFile_;
void __cdecl FIL_fn_vCloseFileInConcatFile(struct FIL_tdstFileInConcatFile_ **hHandleToFile);

/* 0x00493c20 */
void __cdecl FIL_fn_vInitGlobalHandleToFileInConcatFile(void);

/* 0x00493c80 */
void __cdecl FIL_fn_vFreeGlobalHandleToFileInConcatFile(void);

/* 0x004929f0 */
unsigned char __cdecl FIL_fn_bIsValidPath(char *_szFileName);

/* 0x00493820 */
void __cdecl FIL_vFillCacheFromFile(struct FIL_tdstFileInConcatFile_ *hHandleToFile);

/* 0x00492930 */
void __cdecl FIL_fn_vDestroyOnElementInFileNameList(FIL_tdxHandleToFileNameListElement hFileNameListElement);

/* 0x00493960 */
long __cdecl FIL_fn_lReadFileInConcatFile(void *p_vBuffer, long lSize, long lNumber,
                                          struct FIL_tdstFileInConcatFile_ *hHandleToFile);

/* 0x00492a10 */
unsigned char __cdecl FIL_fn_bValidatePath(char *_p_szStartPath, char *_p_szFileName);

/* 0x00492e80 */
unsigned char __cdecl FIL_fn_bSetConcatPathElement(FIL_tdxHandleToConcatFile hConcatFile,
                                                    unsigned long ulPathNumber,
                                                    char *p_szPathName);

/* 0x00492ef0 */
unsigned char __cdecl FIL_fn_bSetConcatFileElement(void *hConcatFile,
                                                    unsigned long ulFileNumber,
                                                    char *p_szFileName);

/* 0x00493590 */
void __cdecl FIL_fn_vCloseConcatFile(void **hConcatFile);

/* 0x004935c0 */
void *__cdecl FIL_fn_hOpenFileInConcatFile(
    void *hConcatFile, char *p_szPath, char *p_szFilename);

/* 0x00493300 */
void *__cdecl FIL_fn_vOpenConcatFile(char *p_szFilename);

/* 0x004928f0 */
unsigned char __cdecl FIL_fn_bDestroyFileOrDirectory(char *_szFileName);

/* 0x00492900 */
FIL_tdxHandleToFileNameList __cdecl FIL_fn_hSearchFile(char *_szFileName, unsigned long ulAttrib);

#define FIL_PATH_BUFFER_SIZE  0x104
#define FIL_PATH_BUFFER_COUNT 11
extern char FIL_g_aaszPathRegistry[FIL_PATH_BUFFER_COUNT][FIL_PATH_BUFFER_SIZE];
#define FIL_PATH_BUFFER(i) (FIL_g_aaszPathRegistry[i])

/* 0x004A68EC */
extern unsigned char FIL_g_ucFILModuleId;

/* 0x004928d0 */
void FIL_fn_vFirstInit(void);

/* 0x00492860 */
void FIL_PC_fn_vInitTempPath(void);

void  __cdecl FIL_PC_fn_vSetSoundDir(char *szDirectory);   /* 0x00492650 */
char *__cdecl FIL_PC_fn_szGetSoundDir(void);           /* 0x00492680 */
void  __cdecl FIL_PC_fn_vSetDataDir(char *szDirectory);    /* 0x00492690 */
char *__cdecl FIL_PC_fn_szGetDataDir(void);            /* 0x004926c0 */

void  __cdecl FIL_PC_fn_vSetDirectoryOfSaveGame(char *szDirectory);  char *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void);  /* 0x4face8 */
void  __cdecl FIL_PC_fn_vSetDirectoryOfWorld(char *szDirectory);                                                            /* 0x4fadec */
void  __cdecl FIL_PC_fn_vSetDirectoryOfLevels(char *szDirectory);    char *__cdecl FIL_PC_fn_szGetDirectoryOfLevels(void);    /* 0x4faef0 */
void  __cdecl FIL_PC_fn_vSetSecondDirectoryOfSound(char *szDirectory);                                                    /* 0x4faff4 */
void  __cdecl FIL_PC_fn_vSetDirectoryOfSound(char *szDirectory);                                                            /* 0x4fb0f8 */
void  __cdecl FIL_PC_fn_vSetDirectoryOfVignettes(char *szDirectory); char *__cdecl FIL_PC_fn_szGetDirectoryOfVignettes(void); /* 0x4fb300 */
void  __cdecl FIL_PC_fn_vSetDirectoryOfOptions(char *szDirectory);   char *__cdecl FIL_PC_fn_szGetDirectoryOfOptions(void);   /* 0x4fb404 */
char *__cdecl FIL_PC_fn_szGetTempPath(void);                                                                            /* 0x4fb508 */
