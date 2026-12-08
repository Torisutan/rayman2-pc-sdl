#ifndef RAYMAN2_FIL_FIL_PUB_H
#define RAYMAN2_FIL_FIL_PUB_H

#include <stdio.h>
#include "LST/LstDef2.h"

typedef struct FIL_tdstFileNameListElement_ *FIL_tdxHandleToFileNameListElement;
typedef struct FIL_tdstFileNameList_ *FIL_tdxHandleToFileNameList;
typedef struct FIL_tdstConcatFileElement_ *FIL_tdxHandleToConcatFileElement;
typedef struct FIL_tdstConcatFile_ *FIL_tdxHandleToConcatFile;
typedef struct FIL_tdstFileInConcatFile_ *FIL_tdxHandleToFileInConcatFile;

LST2_M_DynamicUseListOf(FIL_tdxHandleToFileNameListElement);

typedef struct FIL_tdstFileNameListElement_
{
 LST2_M_DynamicElementDeclaration(FIL_tdxHandleToFileNameListElement)
 char *szFileName;
} FIL_tdstFileNameListElement_;

typedef struct FIL_tdstFileNameList_
{
 LST2_M_DynamicAnchorDeclaration(FIL_tdxHandleToFileNameListElement) hFileNameListAnchor;
} FIL_tdstFileNameList;

typedef struct FIL_tdstConcatFileElement_
{
    char *p_szFileName;
    long lPathNumber;
    long lOffset;
    unsigned long ulFileLength;
    unsigned long ulXorCode;
    unsigned long ulCheckSum;
} FIL_tdstConcatFileElement;

typedef struct FIL_tdstConcatFile_
{
    FILE *p_stFile;

    unsigned long ulNumberOfPath;
    unsigned long ulNumberOfFile;
    unsigned char bUseXorCode;
    unsigned char bUseCheckSum;

    unsigned char ucPathXorCode;
    unsigned char ucPathCheckSum;
    char **d_szPathList;

    FIL_tdstConcatFileElement *d_stConcatFileElement;
} FIL_tdstConcatFile;

typedef struct FIL_tdstFileInConcatFile_
{
    unsigned char bUseConcatFile;
    FILE *p_stFile;

    unsigned long ulFileActualSeek;
    unsigned long ulFileEndSeek;
#if defined(LINUX)
    /* the file's 4-byte values (long has 8 bytes on x86_64 Linux) */
    unsigned int ulFileXorCode;
    unsigned int ulFileCheckSum;
#else /* LINUX */
    unsigned long ulFileXorCode;
    unsigned long ulFileCheckSum;
#endif /* LINUX */

    unsigned long ulCacheSeek;
    unsigned long ulCacheSize;
#if defined(LINUX)
    unsigned int ulCacheCheckSum;
#else /* LINUX */
    unsigned long ulCacheCheckSum;
#endif /* LINUX */
    unsigned char *p_ucCache;
} FIL_tdstFileInConcatFile;

/* 0x00492C30 */
void FIL_fn_vSaveBMPInFile(char *p_szFileName,unsigned char *p_ucSource,unsigned long ulWidth,unsigned long ulHeight,unsigned char ucNumberOfBytesInFile,unsigned char ucNumberOfBytesInSource);

#endif
