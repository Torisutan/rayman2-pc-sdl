#include "FIL/File.h"
#include "ERM/CpaError.h"
#include "GLI/Memory.h"

#ifdef WIN32
#include <direct.h>
#include <io.h>
#endif
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

typedef struct {
    unsigned int   attrib;
    unsigned int   time_create;
    unsigned int   time_access;
    unsigned int   time_write;
    unsigned int   size;
    char           name[260];
} FIL_tdstFindData32;

#define s_fseek       fseek
#define s_fread       fread
#define s_ftell       ftell
#define s_fclose      fclose
#define s_fopen       fopen
#if (defined(_MSC_VER) && _MSC_VER >= 1400) || defined(LINUX)
/* Current CRTs: _finddata_t has 64-bit times, so the name sits elsewhere; FIL_tdstFindData32
   is the 32-bit layout, struct _finddata32_t */
#define s_findfirst(p, d)  _findfirst32((p), (struct _finddata32_t *)(d))
#define s_findnext(h, d)   _findnext32((h), (struct _finddata32_t *)(d))
typedef char FIL_ct_assert_FindData32_size[(sizeof(FIL_tdstFindData32) == sizeof(struct _finddata32_t)) ? 1 : -1];
#else
#define s_findfirst(p, d)  _findfirst((p), (struct _finddata_t *)(d))
#define s_findnext(h, d)   _findnext((h), (struct _finddata_t *)(d))
#endif /* _MSC_VER >= 1400 */
#define s_findclose   _findclose

/* 0x004fb640 */
typedef struct {
    char     aucFourCc[4];     /* 0x004fb640 */
    uint32_t ulPayloadSize;    /* 0x004fb644 */
    char     aucType[4];       /* 0x004fb648 */
} FIL_tdstRiffHeaderScratch;
typedef struct {
    char     aucFourCc[4];     /* 0x004fb650 */
    uint32_t ulChunkSize;      /* 0x004fb654 */
} FIL_tdstRiffChunkScratch;
typedef char FIL_RiffScratch_size_check[
    (sizeof(FIL_tdstRiffHeaderScratch) == 0x0C &&
     sizeof(FIL_tdstRiffChunkScratch)  == 0x08) ? 1 : -1];

unsigned char FIL_PC_g_ucInitMarker;
static FIL_tdstRiffHeaderScratch FIL_g_stRiffHeaderScratch;
static FIL_tdstRiffChunkScratch  FIL_g_stRiffChunkScratch;
#define FIL_g_aucRiffHeaderScratch ((char *)&FIL_g_stRiffHeaderScratch)
#define FIL_g_ulRiffPayloadSize    (FIL_g_stRiffHeaderScratch.ulPayloadSize)
#define FIL_g_aucRiffTypeScratch   ((char *)FIL_g_stRiffHeaderScratch.aucType)
#define FIL_g_aucRiffChunkScratch  ((char *)&FIL_g_stRiffChunkScratch)
#define FIL_g_ulRiffChunkSize      (FIL_g_stRiffChunkScratch.ulChunkSize)

static const char FIL_PC_C_szAviFourCc[]  = "AVI ";   /* 0x004A6914 */
static const char FIL_PC_C_szRiffFourCc[] = "RIFF";   /* 0x004A691C */

static const char FIL_PC_C_szCntExt[] = ".CNT";   /* 0x004A6924 */
static const char FIL_PC_C_szModeRb[] = "rb";     /* 0x0049F75C */

#include "FIL/FIL_Pub.h"

FIL_tdstFileInConcatFile *FIL_g_hGlobalFileInConcatFile;   /* 0x004b9c48 */

/* 0x004a68ec */
unsigned char FIL_g_ucFILModuleId = 0xFF;

static void __cdecl FIL_vSearchOneDirectory(FIL_tdxHandleToFileNameList hFileNameList, char *szPattern, unsigned long ulAttrib);

void __cdecl FIL_vFillCacheFromFile(FIL_tdstFileInConcatFile *hHandleToFile);

void __cdecl FIL_fn_vCloseFileInConcatFile(FIL_tdstFileInConcatFile **hHandleToFile);

long __cdecl FIL_fn_lReadFileInConcatFile(void *p_vBuffer, long lSize, long lNumber, FIL_tdstFileInConcatFile *hHandleToFile);

#define FIL_g_szSearchPathPrefix ("")

void __cdecl FIL_vAddMatchToFileNameList(FIL_tdxHandleToFileNameList hFileNameList, char *szBase, FIL_tdstFindData32 *p_stFindData, unsigned long ulAttribMask);

#pragma pack(push, 1)
typedef struct
{
    unsigned short usType;
    unsigned long  ulSize;
    unsigned long  ulReserved;
    unsigned long  ulOffBits;
} FIL_tdstPcBmpFileHeader;
#pragma pack(pop)

typedef struct
{
    unsigned long  ulSize;
    long           lWidth;
    long           lHeight;
    unsigned short usPlanes;
    unsigned short usBitCount;
    unsigned long  ulCompression;
    unsigned long  ulSizeImage;
    unsigned long  ulXPelsPerMeter;
    unsigned long  ulYPelsPerMeter;
    unsigned long  ulClrUsed;
    unsigned long  ulClrImportant;
} FIL_tdstPcBmpInfoHeader;

long __cdecl fn_lCheckForFileinAVI(FILE *pFile, const char *szSectionName, const char *szExtension);

/* 0x00493170 */
FILE * __cdecl fn_p_stExtendedFopenForCNTinAVI(char *szSectionAtPath, long *p_lOffset)
{
    char *pcAt;
    char *pcDot;
    FILE *pFile;
    long  lOffset;

    char szSection[260];
    char szFilePath[260];
    char szExtension[8];

    *p_lOffset = 0;

    pcAt = strrchr(szSectionAtPath, '@');
    if (pcAt == NULL) {

        strcpy(szFilePath, szSectionAtPath);
        szSection[0] = '\0';

        memcpy(szExtension, FIL_PC_C_szCntExt, 5);
    } else {

        strcpy(szFilePath, pcAt + 1);
        memcpy(szSection, szSectionAtPath, (size_t)(pcAt - szSectionAtPath));
        szSection[pcAt - szSectionAtPath] = '\0';

        pcDot = strrchr(szSection, '.');
        if (pcDot == NULL) {

            memcpy(szExtension, FIL_PC_C_szCntExt, 5);
        } else {

            memset(szExtension, 0, 5);
            strncpy(szExtension, pcDot, 4);
            *pcDot = '\0';
        }
    }

    _strupr(szSection);
    _strupr(szExtension);

    pFile = s_fopen(szFilePath, FIL_PC_C_szModeRb);
    if (pFile != NULL) {
        lOffset = fn_lCheckForFileinAVI(pFile, szSection, szExtension);
        *p_lOffset = lOffset;
        if (lOffset == -1) {

            *p_lOffset = 0;
            rewind(pFile);
        }
    }
    return pFile;
}

unsigned char __cdecl FIL_fn_bSetConcatFileElement(void *hConcatFile, unsigned long ulFileNumber, char *p_szFileName);

void *__cdecl FIL_fn_hCreateConcatFileHandle(unsigned long ulNumberOfPath, unsigned long ulNumberOfFiles);

void __cdecl fn_vDestroyConcatFileHandle(struct FIL_tdstConcatFile_ *hConcatFile);

unsigned long __cdecl FIL_fn_ulGetFileSize(char *szFileName);

void __cdecl FIL_fn_vBuildConcatCompleteFileName(char *szCompleteFilename, void *hConcatFile, unsigned long ulIndex);

void * __cdecl FIL_fn_hOpenFileInConcatFile( void *hConcatFile, char *p_szPath, char *p_szFilename);

#if defined(RAYMAN2_PERFORMANCE)
/* The RLE decode of FIL_fn_vLoadGFFromConcatFileWithoutInvertPicture with the header values, the stream's cache and
   the write position in locals: a byte store into the bitmap no longer makes the compiler reload
   them, and the write steps by the bytes per pixel instead of a product per byte. A byte comes
   straight from the cache while it holds one, otherwise through the read, which refills the
   cache and answers the end of the file (the byte then keeps its value, as with the read alone).
   Same bytes written in the same order, same reads and seeks (RAYMAN2_PERFORMANCE,
   docs/PLAN.md Performance). */
#define M_FIL_vReadByteOfDecode(_ucByte) \
    if (ulCacheSeek < ulCacheSize) { \
        (_ucByte) = p_ucCache[ulCacheSeek++]; \
    } else { \
        hStream->ulCacheSeek = ulCacheSeek; \
        FIL_fn_lReadFileInConcatFile(&(_ucByte), 1, 1, hStream); \
        p_ucCache   = hStream->p_ucCache; \
        ulCacheSeek = hStream->ulCacheSeek; \
        ulCacheSize = hStream->ulCacheSize; \
    }

static void FIL_fn_vDecodeGFPlanes(unsigned char *p_ucBitMap, unsigned long ulBpp,
                                   unsigned long ulImageSize, unsigned char ucRLECode,
                                   struct FIL_tdstFileInConcatFile_ *hStream)
{
    unsigned char *p_ucCache   = hStream->p_ucCache;
    unsigned long  ulCacheSeek = hStream->ulCacheSeek;
    unsigned long  ulCacheSize = hStream->ulCacheSize;
    unsigned char *p_ucDst;
    unsigned long  ulPlane, ulPixel, ulCount;
    unsigned char  ucByte = 0, ucRepeatVal = 0, ucRepeatCount = 0;

    for (ulPlane = 0; ulPlane < ulBpp; ulPlane++) {
        p_ucDst = p_ucBitMap + ulPlane;
        ulPixel = 0;
        while (ulPixel < ulImageSize) {
            M_FIL_vReadByteOfDecode(ucByte);
            if (ucByte == ucRLECode) {
                M_FIL_vReadByteOfDecode(ucRepeatVal);
                M_FIL_vReadByteOfDecode(ucRepeatCount);
                for (ulCount = ucRepeatCount; ulCount != 0; ulCount--) {
                    *p_ucDst = ucRepeatVal;
                    p_ucDst += ulBpp;
                }
                ulPixel += (unsigned long)ucRepeatCount;
            } else {
                *p_ucDst = ucByte;
                p_ucDst += ulBpp;
                ulPixel++;
            }
        }
    }
    hStream->ulCacheSeek = ulCacheSeek;
}

#undef M_FIL_vReadByteOfDecode
#endif /* RAYMAN2_PERFORMANCE */

/* 0x00493a40 */
void __cdecl FIL_fn_vLoadGFFromConcatFileWithoutInvertPicture(void       *hConcatFile,
                                         char       *p_szPath,
                                         char       *p_szFilename,
                                         FIL_tdstGF *pGF)
{
    struct FIL_tdstFileInConcatFile_ *hStream;
    FIL_tdstRealGFFileHeader hdr;
    unsigned char *pBitMap;
    unsigned long  uPlane, uPixel, k;
    unsigned char  ucByte, ucRepeatVal, ucRepeatCount;

    /* 0x493a5a */
    pGF->p_ucBitMap                      = (unsigned char *)0;
    pGF->p_ucPalette                     = (unsigned char *)0;
    pGF->stFileHeader.uwNbColorInPalette = 0;
    pGF->stFileHeader.ulWidth            = 0;
    pGF->stFileHeader.ulHeight           = 0;
    pGF->stFileHeader.ucBpp              = 0;
    pGF->stFileHeader.ucBpcInPalette     = 0;
    pGF->stFileHeader.ulImageSize        = 0;
    pGF->stFileHeader.ucFormat           = 0xff;

    hStream = (struct FIL_tdstFileInConcatFile_ *)
        FIL_fn_hOpenFileInConcatFile(hConcatFile, p_szPath, p_szFilename);
    if (hStream == NULL)
        return;

    FIL_fn_lReadFileInConcatFile(&hdr, sizeof(hdr), 1, hStream);

    pGF->stFileHeader.ulWidth     = hdr.ulWidth;
    pGF->stFileHeader.ulHeight    = hdr.ulHeight;
    pGF->stFileHeader.ulImageSize = hdr.ulWidth * hdr.ulHeight;
    pGF->stFileHeader.ucBpp       = hdr.ucBpp;
    pGF->stFileHeader.ucRLECode   = hdr.ucRLECode;
    pGF->stFileHeader.ucVersion   = 1;

    if (hdr.ucBpp == 1) {
        pGF->stFileHeader.uwNbColorInPalette = 0x100;
        pGF->stFileHeader.ucBpcInPalette     = 4;
    }

    if (pGF->stFileHeader.lChromakeyIndex == -1) {
        pGF->stFileHeader.ucRed   = 0;
        pGF->stFileHeader.ucGreen = 0;
        pGF->stFileHeader.ucBlue  = 0;
    }

    pGF->p_ucBitMap = (unsigned char *)GLI_PC_fn_p_vAlloc(
        (unsigned long)hdr.ucBpp *
        hdr.ulWidth *
        hdr.ulHeight);

    if (pGF->stFileHeader.uwNbColorInPalette != 0 &&
        pGF->stFileHeader.ucBpcInPalette     != 0) {
        pGF->p_ucPalette = (unsigned char *)GLI_PC_fn_p_vAlloc(
            (unsigned long)pGF->stFileHeader.uwNbColorInPalette *
            (unsigned long)pGF->stFileHeader.ucBpcInPalette);
        FIL_fn_lReadFileInConcatFile(
            pGF->p_ucPalette,
            (long)pGF->stFileHeader.ucBpcInPalette,
            (long)pGF->stFileHeader.uwNbColorInPalette,
            hStream);
    }

    pBitMap = pGF->p_ucBitMap;
#if defined(RAYMAN2_PERFORMANCE)
    FIL_fn_vDecodeGFPlanes(pBitMap, (unsigned long)pGF->stFileHeader.ucBpp,
                           (unsigned long)pGF->stFileHeader.ulImageSize,
                           pGF->stFileHeader.ucRLECode, hStream);
    (void)uPlane; (void)uPixel; (void)k;
    (void)ucByte; (void)ucRepeatVal; (void)ucRepeatCount;
#else
    if (pGF->stFileHeader.ucBpp != 0) {
        for (uPlane = 0; uPlane < (unsigned long)pGF->stFileHeader.ucBpp; uPlane++) {
            uPixel = 0;
            while (uPixel < (unsigned long)pGF->stFileHeader.ulImageSize) {
                FIL_fn_lReadFileInConcatFile(&ucByte, 1, 1, hStream);
                if (ucByte == pGF->stFileHeader.ucRLECode) {
                    FIL_fn_lReadFileInConcatFile(&ucRepeatVal,   1, 1, hStream);
                    FIL_fn_lReadFileInConcatFile(&ucRepeatCount, 1, 1, hStream);
                    for (k = 0; k < (unsigned long)ucRepeatCount; k++) {
                        pBitMap[(uPixel + k) *
                                (unsigned long)pGF->stFileHeader.ucBpp + uPlane] = ucRepeatVal;
                    }
                    uPixel += (unsigned long)ucRepeatCount;
                } else {
                    pBitMap[uPixel * (unsigned long)pGF->stFileHeader.ucBpp + uPlane] = ucByte;
                    uPixel++;
                }
            }
        }
    }
#endif /* RAYMAN2_PERFORMANCE */

    FIL_fn_vCloseFileInConcatFile(&hStream);
}

/* 0x00494040 */
void __cdecl FIL_vAddMatchToFileNameList(FIL_tdxHandleToFileNameList hFileNameList,
                                                char *szBase,
                                                FIL_tdstFindData32 *p_stFindData,
                                                unsigned long ulAttribMask)
{
    FIL_tdxHandleToFileNameListElement p_stElem;

    if ((p_stFindData->attrib & ulAttribMask) == 0)
        return;

    if (strcmp(p_stFindData->name, ".") == 0 ||
        strcmp(p_stFindData->name, "..") == 0)
        return;

    p_stElem = (FIL_tdxHandleToFileNameListElement)GLI_PC_fn_p_vAlloc(sizeof(struct FIL_tdstFileNameListElement_));

    if (*szBase == '\0') {
        p_stElem->szFileName =
            (char *)GLI_PC_fn_p_vAlloc(strlen(p_stFindData->name) + 1);
        sprintf(p_stElem->szFileName, "%s", p_stFindData->name);
    } else {
        p_stElem->szFileName =
            (char *)GLI_PC_fn_p_vAlloc((strlen(szBase) + 1) +
                                     (strlen(p_stFindData->name) + 1));
        sprintf(p_stElem->szFileName, "%s\\%s", szBase, p_stFindData->name);
    }

    LST2_M_DynamicAddTail(&hFileNameList->hFileNameListAnchor, p_stElem);
}

char FIL_g_aaszPathRegistry[FIL_PATH_BUFFER_COUNT][FIL_PATH_BUFFER_SIZE];

/* 0x00492650 */
void __cdecl FIL_PC_fn_vSetSoundDir(char *szDirectory)
{
    strcpy(FIL_PATH_BUFFER(1), szDirectory);
}

/* 0x00492680 */
char *__cdecl FIL_PC_fn_szGetSoundDir(void)
{
    return FIL_PATH_BUFFER(1);
}

/* 0x00492690 */
void __cdecl FIL_PC_fn_vSetDataDir(char *szDirectory)
{
    strcpy(FIL_PATH_BUFFER(0), szDirectory);
}

/* 0x004926c0 */
char *__cdecl FIL_PC_fn_szGetDataDir(void)
{
    return FIL_PATH_BUFFER(0);
}

/* 0x004926d0 */
void  __cdecl FIL_PC_fn_vSetDirectoryOfSaveGame(char *szDirectory) { strcpy(FIL_PATH_BUFFER(2), szDirectory); }
char *__cdecl FIL_PC_fn_szGetDirectoryOfSaveGame(void)          { return FIL_PATH_BUFFER(2); }

/* 0x00492710 */
void  __cdecl FIL_PC_fn_vSetDirectoryOfWorld(char *szDirectory) { strcpy(FIL_PATH_BUFFER(3), szDirectory); }

/* 0x00492740 */
void  __cdecl FIL_PC_fn_vSetDirectoryOfLevels(char *szDirectory) { strcpy(FIL_PATH_BUFFER(4), szDirectory); }
char *__cdecl fn_szGetLevelsDataPath(void)          { return FIL_PATH_BUFFER(4); }

/* 0x00492780 */
void  __cdecl FIL_PC_fn_vSetSecondDirectoryOfSound(char *szDirectory) { strcpy(FIL_PATH_BUFFER(5), szDirectory); }

/* 0x004927b0 */
void  __cdecl FIL_PC_fn_vSetDirectoryOfSound(char *szDirectory) { strcpy(FIL_PATH_BUFFER(6), szDirectory); }

/* 0x004927e0 */
void  __cdecl FIL_PC_fn_vSetDirectoryOfVignettes(char *szDirectory) { strcpy(FIL_PATH_BUFFER(8), szDirectory); }
char *__cdecl FIL_PC_fn_szGetDirectoryOfVignettes(void)          { return FIL_PATH_BUFFER(8); }

/* 0x00492820 */
void  __cdecl FIL_PC_fn_vSetDirectoryOfOptions(char *szDirectory) { strcpy(FIL_PATH_BUFFER(9), szDirectory); }
char *__cdecl FIL_PC_fn_szGetDirectoryOfOptions(void)          { return FIL_PATH_BUFFER(9); }
#include "FIL/FIL_pc.h"

/* 0x00492860 */
void FIL_PC_fn_vInitTempPath(void)
{
    char  *szTemp = FIL_PATH_BUFFER(10);   /* 0x004fb508 */
    size_t ulLen;

    FIL_PC_M_ulGetTempPath(FIL_PATH_BUFFER_SIZE, szTemp);

#ifdef RAYMAN2_FIX_BUGS
    /* FIX(BUGS.md#5) */
    /* an empty path (GetTempPathA failed) indexed the byte before the buffer */
    if (szTemp[0] == '\0')
        return;
#endif /* RAYMAN2_FIX_BUGS */
    if (szTemp[strlen(szTemp) - 1] == '\\' || szTemp[strlen(szTemp) - 1] == '/')
        szTemp[strlen(szTemp) - 1] = '\0';
}

/* 0x004928c0 */
char *__cdecl FIL_PC_fn_szGetTempPath(void)          { return FIL_PATH_BUFFER(10); }

/* 0x004928d0 */
void FIL_fn_vFirstInit(void)
{
    if (FIL_g_ucFILModuleId == C_ucModuleNotInitialized)
        FIL_g_ucFILModuleId = Erm_fn_ucInitErrMsg();
    FIL_PC_g_ucInitMarker = 0xff;
}

static unsigned char __cdecl FIL_fn_bDestroyFileOrDirectory_impl(char *szPath);

/* 0x004928f0 */
unsigned char __cdecl FIL_fn_bDestroyFileOrDirectory(char *_szFileName)
{
    return FIL_fn_bDestroyFileOrDirectory_impl(_szFileName);
}

/* 0x00492900 */
FIL_tdxHandleToFileNameList __cdecl FIL_fn_hSearchFile(char *_szFileName, unsigned long ulAttrib)
{
    FIL_tdxHandleToFileNameList hFileNameList;

    hFileNameList = (FIL_tdxHandleToFileNameList)GLI_PC_fn_p_vAlloc(sizeof(struct FIL_tdstFileNameList_));
    LST2_M_DynamicInitAnchor(&hFileNameList->hFileNameListAnchor);

    FIL_vSearchOneDirectory(hFileNameList, _szFileName, ulAttrib);
    return hFileNameList;
}

/* 0x00492930 */
void __cdecl FIL_fn_vDestroyOnElementInFileNameList(FIL_tdxHandleToFileNameListElement hFileNameListElement)
{
    LST2_M_DynamicIsolate(hFileNameListElement);

    GLI_PC_fn_vFree((void **)&hFileNameListElement->szFileName);
    GLI_PC_fn_vFree((void **)&hFileNameListElement);
}

/* 0x004929c0 */
unsigned char __cdecl FIL_fn_bIsFileExist(char *_szFileName)
{
    FILE *p_stFile;
    unsigned char bExists;

    bExists = 0;
    p_stFile = fopen(_szFileName, FIL_PC_C_szModeRb);
    if (p_stFile != NULL) {
        fclose(p_stFile);
        bExists = 1;
    }
    return bExists;
}

/* 0x004929f0 */
unsigned char __cdecl FIL_fn_bIsValidPath(char *_szFileName)
{
    struct _stat local_stat;
    return (unsigned char)(_stat(_szFileName, &local_stat) == 0);
}

/* 0x00492a10 */
unsigned char __cdecl FIL_fn_bValidatePath(char *_p_szStartPath, char *_p_szFileName)
{
    char *pcVar;
    int   iVar;
    char *pcComp;
    size_t uLen;
    volatile unsigned char ucResult;
    unsigned char ucSavedDrv2;
    unsigned char ucSavedDrv3;
    char szFullPath[260];
    char szSavedCwd[260];

    ucResult = 1;

    while (strchr(_p_szStartPath, '/') != NULL) {
        *strchr(_p_szStartPath, '/') = '\\';
    }
    while (strchr(_p_szFileName, '/') != NULL) {
        *strchr(_p_szFileName, '/') = '\\';
    }

    uLen = strlen(_p_szStartPath);

#if defined(RAYMAN2_USER_FOLDER)

    if ((_p_szFileName[0] == '\\') || ((_p_szFileName[0] != '\0') && (_p_szFileName[1] == ':'))) {
        strcpy(szFullPath, _p_szFileName);
    } else
#endif
    if ((_p_szStartPath[uLen - 1] == '\\') || (_p_szStartPath[0] == '\0')) {
        sprintf(szFullPath, "%s%s", _p_szStartPath, _p_szFileName);
    } else {
        sprintf(szFullPath, "%s\\%s", _p_szStartPath, _p_szFileName);
    }

    pcVar = strrchr(szFullPath, '\\');
    *pcVar = '\0';

    if (_access(szFullPath, 0) != -1) {
        return ucResult;
    }

    *pcVar = '\\';
    pcComp = szFullPath;
    _getcwd(szSavedCwd, (int)sizeof(szSavedCwd));

    if ((szFullPath[0] != '\0') && (szFullPath[1] == ':')) {
        ucSavedDrv2 = (unsigned char)szFullPath[2];
        ucSavedDrv3 = (unsigned char)szFullPath[3];
        szFullPath[2] = '\\';
        szFullPath[3] = '\0';
        iVar = _chdir(szFullPath);
        ucResult = (unsigned char)(iVar != -1);
        szFullPath[2] = (char)ucSavedDrv2;
        szFullPath[3] = (char)ucSavedDrv3;
    }

    while (ucResult && (pcVar = strchr(pcComp, '\\')) != NULL) {
        *pcVar = '\0';
        if (*pcComp == '\0') {

            _chdir("\\");
#if defined(RAYMAN2_USER_FOLDER)

            *pcVar = '\\';
            pcComp = pcVar + 1;
#endif

        } else {
            iVar = _chdir(pcComp);
            if (iVar == -1) {
                _mkdir(pcComp);
                iVar = _chdir(pcComp);
                if (iVar == -1) {
                    ucResult = 0;
                }
            }
            *pcVar  = '\\';
            pcComp  = pcVar + 1;

        }
    }

    iVar = _chdir(szSavedCwd);
    if (iVar == -1) {
        ucResult = 0;
    }

    return ucResult;
}

unsigned long __cdecl FIL_fn_ulGetFileSize(char *szFileName)
{
    int iHandle;
    long lLength = 0;

    iHandle = _open(szFileName, _O_BINARY, _S_IREAD);
    if (iHandle != -1) {
        lLength = _filelength(iHandle);
        _close(iHandle);
    }

    return (unsigned long)lLength;
}

void FIL_fn_vSaveBMPInFile(char *p_szFileName,unsigned char *p_ucSource,unsigned long ulWidth,unsigned long ulHeight,unsigned char ucNumberOfBytesInFile,unsigned char ucNumberOfBytesInSource)
{
    FILE                    *pFile;
    unsigned long            ulRowOffset;
    unsigned long            ulPixelOffset;
    unsigned long            ulCount;
    unsigned long            ulImageSize;
    FIL_tdstPcBmpFileHeader  stFileHeader;
    FIL_tdstPcBmpInfoHeader  stInfoHeader;

    ulImageSize = ulHeight * ulWidth * ucNumberOfBytesInFile;

    stFileHeader.usType     = 0x4d42;
    stFileHeader.ulSize     = ulImageSize + (sizeof(stFileHeader) + sizeof(stInfoHeader));
    stFileHeader.ulReserved = 0;
    stFileHeader.ulOffBits  = sizeof(stFileHeader) + sizeof(stInfoHeader);

    stInfoHeader.ulSize          = sizeof(stInfoHeader);
    stInfoHeader.lWidth          = ulWidth;
    stInfoHeader.lHeight         = ulHeight;
    stInfoHeader.usPlanes        = 1;
    stInfoHeader.usBitCount      = (unsigned short)(ucNumberOfBytesInFile << 3);
    stInfoHeader.ulCompression   = 0;
    stInfoHeader.ulSizeImage     = ulImageSize;
    stInfoHeader.ulXPelsPerMeter = 0;
    stInfoHeader.ulYPelsPerMeter = 0;
    stInfoHeader.ulClrUsed       = 0;
    stInfoHeader.ulClrImportant  = 0;

    FIL_fn_bValidatePath(FIL_g_szSearchPathPrefix, p_szFileName);

    pFile = fopen(p_szFileName, "wb");
    if (pFile != NULL) {
        fwrite(&stFileHeader, sizeof(stFileHeader), 1, pFile);
        fwrite(&stInfoHeader, sizeof(stInfoHeader), 1, pFile);
        if (ulHeight != 0) {
            ulRowOffset = (ulHeight - 1) * ulWidth;
            do {
                if (ulWidth != 0) {
                    ulPixelOffset = ulRowOffset * ucNumberOfBytesInSource;
                    ulCount = ulWidth;
                    do {
                        fwrite(p_ucSource + ulPixelOffset, 1, ucNumberOfBytesInFile, pFile);
                        ulPixelOffset += ucNumberOfBytesInSource;
                        ulCount--;
                    } while (ulCount != 0);
                }
                ulRowOffset -= ulWidth;
                ulHeight--;
            } while (ulHeight != 0);
        }
        fclose(pFile);
    }
}

void __cdecl GLI_PC_fn_vFreeIfNotNull(void **ppUser)
{
    if (*ppUser != NULL) {
        GLI_PC_fn_vFree(ppUser);
    }
    *ppUser = NULL;
}

void *__cdecl FIL_fn_hCreateConcatFileHandle(unsigned long ulNumberOfPath,
                                             unsigned long ulNumberOfFiles)
{
    FIL_tdstConcatFile *hConcatFile;

    hConcatFile = (FIL_tdstConcatFile *)GLI_PC_fn_p_vAlloc(sizeof(FIL_tdstConcatFile));
    hConcatFile->ulNumberOfPath = ulNumberOfPath;
    hConcatFile->ulNumberOfFile = ulNumberOfFiles;

    if (ulNumberOfPath != 0) {
        hConcatFile->d_szPathList =
            (char **)GLI_PC_fn_p_vAlloc(ulNumberOfPath * sizeof(char *));
    } else {
        hConcatFile->d_szPathList = NULL;
    }

    hConcatFile->d_stConcatFileElement =
        (FIL_tdstConcatFileElement *)GLI_PC_fn_p_vAlloc(
            ulNumberOfFiles * sizeof(FIL_tdstConcatFileElement));

    return hConcatFile;
}

void __cdecl fn_vDestroyConcatFileHandle(struct FIL_tdstConcatFile_ *hConcatFile)
{
    unsigned long i;

    if (hConcatFile->d_szPathList != NULL) {
        for (i = 0; i < hConcatFile->ulNumberOfPath; ++i) {
            GLI_PC_fn_vFree((void **)&hConcatFile->d_szPathList[i]);
        }
        GLI_PC_fn_vFree((void **)&hConcatFile->d_szPathList);
    }

    if (hConcatFile->d_stConcatFileElement != NULL) {
        for (i = 0; i < hConcatFile->ulNumberOfFile; ++i) {
            GLI_PC_fn_vFree((void **)&hConcatFile->d_stConcatFileElement[i].p_szFileName);
        }
        GLI_PC_fn_vFree((void **)&hConcatFile->d_stConcatFileElement);
    }

    GLI_PC_fn_vFree((void **)&hConcatFile);
}

/* 0x00492e80 */
unsigned char __cdecl FIL_fn_bSetConcatPathElement(FIL_tdxHandleToConcatFile hConcatFile,
                                                    unsigned long ulPathNumber,
                                                    char *p_szPathName)
{
    unsigned char bResult;

    bResult = 0;
    if (ulPathNumber < hConcatFile->ulNumberOfPath) {
        hConcatFile->d_szPathList[ulPathNumber] = (char *)GLI_PC_fn_p_vAlloc(strlen(p_szPathName) + 1);
        strcpy(hConcatFile->d_szPathList[ulPathNumber], p_szPathName);
        bResult = 1;
    }
    return bResult;
}

/* 0x00492ef0 */
unsigned char __cdecl FIL_fn_bSetConcatFileElement(void *hConcatFile,
                                                    unsigned long ulFileNumber,
                                                    char *p_szFileName)
{
    FIL_tdstConcatFile *pConcat;
    unsigned long ulOffset;
    char *pDst;
    unsigned char bResult;

    pConcat = (FIL_tdstConcatFile *)hConcatFile;
    bResult = 0;
    if (ulFileNumber < pConcat->ulNumberOfFile) {
        ulOffset = ulFileNumber * sizeof(FIL_tdstConcatFileElement);
        pDst = (char *)GLI_PC_fn_p_vAlloc(strlen(p_szFileName) + 1);
        ((FIL_tdstConcatFileElement *)((char *)pConcat->d_stConcatFileElement + ulOffset))->p_szFileName = pDst;
        strcpy(((FIL_tdstConcatFileElement *)((char *)pConcat->d_stConcatFileElement + ulOffset))->p_szFileName,
               p_szFileName);
        bResult = 1;
    }
    return bResult;
}

/* 0x00492f60 */
void __cdecl FIL_fn_vBuildConcatCompleteFileName(char *szCompleteFilename,
                                                  void *hConcatFile,
                                                  unsigned long ulIndex)
{
    FIL_tdstConcatFile *pConcatFile = (FIL_tdstConcatFile *)hConcatFile;
    FIL_tdstConcatFileElement *pEntry = &pConcatFile->d_stConcatFileElement[ulIndex];

    if (pEntry->lPathNumber == -1L) {
        strcpy(szCompleteFilename, pEntry->p_szFileName);
    } else {
        sprintf(szCompleteFilename, "%s\\%s",
                pConcatFile->d_szPathList[pEntry->lPathNumber],
                pEntry->p_szFileName);
    }
}

long __cdecl fn_lCheckForFileinAVI(FILE *pFile,
                              const char *szSectionName,
                              const char *szExtension)
{
    uint32_t ulNameLength;
    long lScanEnd;
    long lPos;
    char szRecordName[260];

    if (s_fseek(pFile, 0, SEEK_SET) != 0) {
        return -1;
    }

    if (s_fread(FIL_g_aucRiffHeaderScratch, 1, sizeof(FIL_g_stRiffHeaderScratch), pFile) != sizeof(FIL_g_stRiffHeaderScratch)) {
        return -1;
    }

    if (strncmp(FIL_g_aucRiffHeaderScratch, FIL_PC_C_szRiffFourCc, 4) != 0) {
        return -1;
    }

    if (strncmp(FIL_g_aucRiffTypeScratch, FIL_PC_C_szAviFourCc, 4) != 0) {
        return -1;
    }

    lScanEnd = (long)(FIL_g_ulRiffPayloadSize + 8u);
    lPos = s_ftell(pFile);
    if (lPos == -1) {
        return -1;
    }

    while (lPos < lScanEnd) {
        if (s_fread(FIL_g_aucRiffChunkScratch, 1, 8, pFile) != 8) {
            return -1;
        }

        if (strncmp(FIL_g_aucRiffChunkScratch, szExtension, 4) == 0) {
            ulNameLength = 0;
            if (s_fread(&ulNameLength, 1, 1, pFile) == 1 &&
                s_fread(szRecordName, 1, ulNameLength & UCHAR_MAX, pFile) ==
                    (ulNameLength & UCHAR_MAX)) {
                if (szSectionName[0] == '\0' ||
                    _stricmp(szRecordName, szSectionName) == 0) {
                    return s_ftell(pFile);
                }
            }
        }

        if (s_fseek(pFile,
                    (long)((FIL_g_ulRiffChunkSize & 1u) +
                           FIL_g_ulRiffChunkSize),
                    SEEK_CUR) != 0) {
            return -1;
        }

        lPos = s_ftell(pFile);
        if (lPos == -1) {
            return -1;
        }
    }

    return -1;
}

/* 0x00493300 */
void *__cdecl FIL_fn_vOpenConcatFile(char *p_szFilename)
{
    FILE               *pFile;
    long                lSectionBase;
#if defined(LINUX)
    /* the file's 4-byte values (long has 8 bytes on x86_64 Linux) */
    unsigned int        ulNumberOfPath;
    unsigned int        ulNumberOfFile;
#else /* LINUX */
    unsigned long       ulNumberOfPath;
    unsigned long       ulNumberOfFile;
#endif /* LINUX */
    void               *hConcatFile;
    FIL_tdstConcatFile *pConcat;
    unsigned char       ucComputedCheckSum;
    unsigned long       i;
#if defined(LINUX)
    int                 lNameLen;
#else /* LINUX */
    long                lNameLen;
#endif /* LINUX */
    char                szNameBuf[260];
#if defined(LINUX)
    int                 lPathNumber;
    unsigned int        ulXorCode;
    unsigned int        ulCheckSum;
    int                 lOffset;
    unsigned int        ulFileLength;
#else /* LINUX */
    long                lPathNumber;
    unsigned long       ulXorCode;
    unsigned long       ulCheckSum;
    long                lOffset;
    unsigned long       ulFileLength;
#endif /* LINUX */

    pFile = fn_p_stExtendedFopenForCNTinAVI(p_szFilename, &lSectionBase);
    if (pFile == NULL)
        return NULL;

    s_fread(&ulNumberOfPath, 4, 1, pFile);
    s_fread(&ulNumberOfFile, 4, 1, pFile);

    hConcatFile = FIL_fn_hCreateConcatFileHandle(ulNumberOfPath, ulNumberOfFile);
    pConcat     = (FIL_tdstConcatFile *)hConcatFile;

    s_fread(&pConcat->bUseXorCode,   1, 1, pFile);
    s_fread(&pConcat->bUseCheckSum,  1, 1, pFile);
    s_fread(&pConcat->ucPathXorCode, 1, 1, pFile);

    ucComputedCheckSum = 0;
    for (i = 0; i < ulNumberOfPath; i++) {
        long j;
        s_fread(&lNameLen, 4, 1, pFile);
        s_fread(szNameBuf, 1, (size_t)lNameLen, pFile);
        szNameBuf[lNameLen] = '\0';
        if (pConcat->bUseXorCode) {
            for (j = 0; j < lNameLen; j++)
                ((unsigned char *)szNameBuf)[j] ^= pConcat->ucPathXorCode;
        }
        if (pConcat->bUseCheckSum) {
            for (j = 0; j < lNameLen; j++)
                ucComputedCheckSum += ((unsigned char *)szNameBuf)[j];
        }
        FIL_fn_bSetConcatPathElement(hConcatFile, i, szNameBuf);
    }

    s_fread(&pConcat->ucPathCheckSum, 1, 1, pFile);

    if (pConcat->ucPathCheckSum != ucComputedCheckSum) {
        Erm_fn_ClearLastError(0);
        Erm_fn_v_UpdateLastError(6, FIL_g_ucFILModuleId, 0, 4,
                                (long)-1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, p_szFilename);
    }

    for (i = 0; i < ulNumberOfFile; i++) {
        FIL_tdstConcatFileElement *pElem = &pConcat->d_stConcatFileElement[i];

        s_fread(&lPathNumber, 4, 1, pFile);

        s_fread(&lNameLen, 4, 1, pFile);
        s_fread(szNameBuf, 1, (size_t)lNameLen, pFile);
        szNameBuf[lNameLen] = '\0';
        if (pConcat->bUseXorCode) {
            long j;
            for (j = 0; j < lNameLen; j++)
                ((unsigned char *)szNameBuf)[j] ^= pConcat->ucPathXorCode;
        }
        FIL_fn_bSetConcatFileElement(hConcatFile, i, szNameBuf);

        s_fread(&ulXorCode,    4, 1, pFile);
        s_fread(&ulCheckSum,   4, 1, pFile);
        s_fread(&lOffset,      4, 1, pFile);
        s_fread(&ulFileLength, 4, 1, pFile);

        pElem->lPathNumber  = lPathNumber;
        pElem->ulXorCode    = ulXorCode;
        pElem->ulCheckSum   = ulCheckSum;
        pElem->lOffset      = lOffset + lSectionBase;
        pElem->ulFileLength = ulFileLength;
    }

    pConcat->p_stFile = pFile;

    return hConcatFile;
}

/* 0x00493590 */
void __cdecl FIL_fn_vCloseConcatFile(void **hConcatFile)
{
    if (*hConcatFile != NULL) {
        fclose(((FIL_tdstConcatFile *)*hConcatFile)->p_stFile);
        fn_vDestroyConcatFileHandle(*hConcatFile);
        *hConcatFile = NULL;
    }
}

/* 0x004935c0 */
void * __cdecl FIL_fn_hOpenFileInConcatFile(
    void *hConcatFile,
    char *p_szPath,
    char *p_szFilename)
{
    int bFound;
    char *pcBasename;
    char *pcSlash;
    int iCmp;
    FIL_tdstFileInConcatFile *pHandle;
    unsigned long uLen;
    FILE *pFile;
    FIL_tdstConcatFile *pConcat;
    FIL_tdstConcatFileElement *pElem;
    unsigned long ulIdx;
    char szCompleteName[260];

    pHandle = NULL;
    bFound  = 0;

    pcSlash = strchr(p_szFilename, '/');
    while (pcSlash != NULL) {
        *pcSlash = '\\';
        pcSlash  = strchr(p_szFilename, '/');
    }

    pcBasename = p_szFilename;
    pcSlash    = strrchr(p_szFilename, '\\');
    if (pcSlash != NULL) {
        pcBasename = pcSlash + 1;
    }

    pConcat = (FIL_tdstConcatFile *)hConcatFile;
    if (pConcat != NULL && pConcat->ulNumberOfFile != 0) {
        ulIdx = 0;
        do {
            if (bFound) break;
            pElem = pConcat->d_stConcatFileElement + ulIdx;
            iCmp  = _stricmp(pcBasename, pElem->p_szFileName);
            if (iCmp == 0) {

                FIL_fn_vBuildConcatCompleteFileName(szCompleteName, hConcatFile, ulIdx);
                iCmp = _stricmp(p_szFilename, szCompleteName);
                if (iCmp == 0) {
                    bFound  = 1;
                    pHandle = (FIL_tdstFileInConcatFile *)GLI_PC_fn_p_vAlloc(sizeof(FIL_tdstFileInConcatFile));
                    pHandle->bUseConcatFile   = 1;
                    pHandle->p_stFile         = pConcat->p_stFile;
                    pHandle->ulFileActualSeek = (unsigned long)pElem->lOffset;
                    pHandle->ulFileEndSeek    = (unsigned long)(pElem->lOffset +
                                                               (long)pElem->ulFileLength);

                    if (pConcat->bUseXorCode == 0 && pConcat->bUseCheckSum == 0) {
                        pHandle->ulFileXorCode  = 0;
                        pHandle->ulFileCheckSum = 0;
                    } else {
                        pHandle->ulFileXorCode  = pElem->ulXorCode;
                        pHandle->ulFileCheckSum = pElem->ulCheckSum;
                    }
                    pHandle->ulCacheCheckSum = 0;

                    uLen = pElem->ulFileLength;
                    if (uLen < 0x40001) {
                        pHandle->p_ucCache  = (unsigned char *)GLI_PC_fn_p_vAlloc(uLen);
                        pHandle->ulCacheSize = uLen;
                    } else {
                        pHandle->p_ucCache  = (unsigned char *)GLI_PC_fn_p_vAlloc(0x40000);
                        pHandle->ulCacheSize = 0x40000;
                    }
                    pHandle->ulCacheSeek = pHandle->ulCacheSize;
                }
            }
            ulIdx++;
        } while (ulIdx < pConcat->ulNumberOfFile);
    }

    if (!bFound) {
        sprintf(szCompleteName, "%s\\%s", p_szPath, p_szFilename);
        uLen  = FIL_fn_ulGetFileSize(szCompleteName);
        pFile = s_fopen(szCompleteName, "rb");
        if (pFile != NULL) {
            pHandle = (FIL_tdstFileInConcatFile *)GLI_PC_fn_p_vAlloc(sizeof(FIL_tdstFileInConcatFile));
            pHandle->bUseConcatFile   = 0;
            pHandle->p_stFile         = pFile;
            pHandle->ulFileActualSeek = 0;
            pHandle->ulFileEndSeek    = uLen;
            pHandle->ulFileXorCode    = 0;
            pHandle->ulFileCheckSum   = 0;
            pHandle->ulCacheCheckSum  = 0;

            if (0x40000 < uLen) {
                pHandle->p_ucCache  = (unsigned char *)GLI_PC_fn_p_vAlloc(0x40000);
                pHandle->ulCacheSize = 0x40000;
                pHandle->ulCacheSeek = pHandle->ulCacheSize;
                return pHandle;
            }
            pHandle->p_ucCache  = (unsigned char *)GLI_PC_fn_p_vAlloc(uLen);
            pHandle->ulCacheSize = uLen;
            pHandle->ulCacheSeek = uLen;
        }
    }

    return pHandle;
}

/* 0x00493820 */
void __cdecl FIL_vFillCacheFromFile(FIL_tdstFileInConcatFile *hHandleToFile)
{
    size_t ulBytesToRead;
    size_t ulBytesRead;
    size_t ulIdx;
    size_t ulDwords;
#if defined(LINUX)
    /* the file's 4-byte values (long has 8 bytes on x86_64 Linux) */
    unsigned int *pul;
#else /* LINUX */
    unsigned long *pul;
#endif /* LINUX */

    fseek(hHandleToFile->p_stFile, (long)hHandleToFile->ulFileActualSeek, SEEK_SET);

    ulBytesToRead = hHandleToFile->ulCacheSize;
    if (hHandleToFile->ulFileEndSeek <
            (unsigned long)(ulBytesToRead + hHandleToFile->ulFileActualSeek)) {
        ulBytesToRead = hHandleToFile->ulFileEndSeek - hHandleToFile->ulFileActualSeek;
    }

    ulBytesRead = fread(hHandleToFile->p_ucCache, 1, ulBytesToRead, hHandleToFile->p_stFile);

    hHandleToFile->ulFileActualSeek += (unsigned long)ulBytesRead;
    hHandleToFile->ulCacheSeek       = 0;
    hHandleToFile->ulCacheSize       = (unsigned long)ulBytesRead;

    if ((hHandleToFile->ulFileXorCode != 0) || (hHandleToFile->ulFileCheckSum != 0)) {
#if defined(LINUX)
        /* the file's 4-byte values (long has 8 bytes on x86_64 Linux) */
        pul = (unsigned int *)hHandleToFile->p_ucCache;
#else /* LINUX */
        pul = (unsigned long *)hHandleToFile->p_ucCache;
#endif /* LINUX */
        ulIdx = 0;
        ulDwords = ulBytesRead >> 2;
        if (ulDwords != 0) {
            do {
                if (hHandleToFile->ulFileXorCode != 0) {
                    pul[ulIdx] ^= hHandleToFile->ulFileXorCode;
                }
                if (hHandleToFile->ulFileCheckSum != 0) {
                    hHandleToFile->ulCacheCheckSum += pul[ulIdx];
                }
                ulIdx++;
            } while (ulIdx < ulDwords);
        }
    }
}

/* 0x004938d0 */
void __cdecl FIL_fn_vCloseFileInConcatFile(FIL_tdstFileInConcatFile **hHandleToFile)
{

    if (((*hHandleToFile)->ulFileEndSeek == (*hHandleToFile)->ulFileActualSeek) &&
        ((*hHandleToFile)->ulFileCheckSum != 0) &&
        ((*hHandleToFile)->ulCacheCheckSum != (*hHandleToFile)->ulFileCheckSum)) {
        Erm_fn_ClearLastError(0);
        Erm_fn_v_UpdateLastError(6, FIL_g_ucFILModuleId, 0, 5,
                                (long)-1, C_ucErmOpenInfoWindow, C_ucAllowStopForDebug, NULL);
    }

    if ((*hHandleToFile)->bUseConcatFile == 0) {
        fclose((*hHandleToFile)->p_stFile);
    }

    if (hHandleToFile != NULL) {
        if ((*hHandleToFile)->p_ucCache != NULL) {
            GLI_PC_fn_vFree((void **)&(*hHandleToFile)->p_ucCache);
        }
        GLI_PC_fn_vFree((void **)hHandleToFile);
        *hHandleToFile = NULL;
    }
}

/* 0x00493960 */
long __cdecl FIL_fn_lReadFileInConcatFile(void *p_vBuffer, long lSize, long lNumber,
                                          FIL_tdstFileInConcatFile *hHandleToFile)
{
    unsigned long ulBytesNeeded;
    unsigned long ulAvailable;
    long          lItemsRead;
    unsigned long ulCacheSeek;
    unsigned long ulCacheSize;
    unsigned long ulBytesInCache;
    unsigned char *pOut;
    unsigned char *pCache;

    lItemsRead = 0;
    if (hHandleToFile == NULL) {
        return 0;
    }
    ulBytesNeeded = (unsigned long)(lSize * lNumber);
    if ((int)ulBytesNeeded <= 0) {
        return 0;
    }

    ulAvailable = (hHandleToFile->ulFileEndSeek   - hHandleToFile->ulFileActualSeek
                 + hHandleToFile->ulCacheSize)     - hHandleToFile->ulCacheSeek;

    if (ulAvailable < ulBytesNeeded) {
        ulBytesNeeded = ulAvailable;
    }
    lItemsRead = (long)ulBytesNeeded / lSize;

    pOut = (unsigned char *)p_vBuffer;

    while (ulBytesNeeded != 0) {
        ulCacheSeek = hHandleToFile->ulCacheSeek;
        ulCacheSize = hHandleToFile->ulCacheSize;

        if (ulCacheSize < ulBytesNeeded + ulCacheSeek) {

            if (ulCacheSeek < ulCacheSize) {

                ulBytesInCache = ulCacheSize - ulCacheSeek;
                pCache = hHandleToFile->p_ucCache + ulCacheSeek;

                memcpy(pOut, pCache, ulBytesInCache);
                pOut += ulBytesInCache;

                hHandleToFile->ulCacheSeek = ulCacheSize;
                ulBytesNeeded -= ulBytesInCache;
            } else {

                FIL_vFillCacheFromFile(hHandleToFile);
            }
        } else {

            pCache = hHandleToFile->p_ucCache + ulCacheSeek;

            memcpy(pOut, pCache, ulBytesNeeded);

            hHandleToFile->ulCacheSeek += ulBytesNeeded;
            ulBytesNeeded = 0;
        }
    }

    return lItemsRead;
}

/* 0x00493c20 */
void __cdecl FIL_fn_vInitGlobalHandleToFileInConcatFile(void)
{
    if (FIL_g_hGlobalFileInConcatFile == NULL) {
        FIL_g_hGlobalFileInConcatFile =
            (FIL_tdstFileInConcatFile *)GLI_PC_fn_p_vAlloc(sizeof(FIL_tdstFileInConcatFile));
        FIL_g_hGlobalFileInConcatFile->bUseConcatFile = 1;
        FIL_g_hGlobalFileInConcatFile->ulCacheCheckSum = 0;
        FIL_g_hGlobalFileInConcatFile->p_ucCache =
            (unsigned char *)GLI_PC_fn_p_vAlloc(0x40000);
        FIL_g_hGlobalFileInConcatFile->ulCacheSize = 0x40000;
        FIL_g_hGlobalFileInConcatFile->ulCacheSeek =
            FIL_g_hGlobalFileInConcatFile->ulCacheSize;
    }
}

/* 0x00493c80 */
void __cdecl FIL_fn_vFreeGlobalHandleToFileInConcatFile(void)
{
    if (FIL_g_hGlobalFileInConcatFile != NULL) {

        FIL_g_hGlobalFileInConcatFile->ulCacheCheckSum =
            FIL_g_hGlobalFileInConcatFile->ulFileCheckSum;

        FIL_g_hGlobalFileInConcatFile->ulCacheSize  = 0x40000;
        FIL_g_hGlobalFileInConcatFile->ulCacheSeek  =
            FIL_g_hGlobalFileInConcatFile->ulCacheSize;
        FIL_fn_vCloseFileInConcatFile(&FIL_g_hGlobalFileInConcatFile);
    }
}

/* 0x00493cc0 */
static unsigned char __cdecl FIL_fn_bDestroyFileOrDirectory_impl(char *szPath)
{
    intptr_t          _FindHandle;
    int               iNext;
    FIL_tdstFindData32 finddata;
    char             *pcStar;
    char             *pcSlash;
    unsigned char     bResult;
    char              szSubPath[260];

    bResult = 1;
    _FindHandle = s_findfirst(szPath, &finddata);
    if (_FindHandle != -1) {

    if ((finddata.attrib & _A_SUBDIR) != 0) {

        if (strcmp(finddata.name, ".") != 0 &&
            strcmp(finddata.name, "..") != 0) {

            strcpy(szSubPath, szPath);
            pcStar = strrchr(szSubPath, '*');
            if (pcStar != NULL) {
                pcSlash = strrchr(szSubPath, '/');

                if (pcSlash != NULL)
                    *pcSlash = '\0';
            }

            strcat(szSubPath, "/*");
            FIL_fn_bDestroyFileOrDirectory_impl(szSubPath);
            _rmdir(szPath);
        }
    } else {

        _unlink(szPath);
    }

    iNext = s_findnext(_FindHandle, &finddata);
    while (iNext != -1) {

        if ((finddata.attrib & _A_SUBDIR) == 0) {

            strcpy(szSubPath, szPath);
            pcStar = strrchr(szSubPath, '*');
            if (pcStar != NULL) {
                pcSlash = strrchr(szSubPath, '/');

                if (pcSlash != NULL)
                    *pcSlash = '\0';
            }

            strcat(szSubPath, "/");
            strcat(szSubPath, finddata.name);
            _unlink(szSubPath);
        } else {

            if (strcmp(finddata.name, ".") != 0 &&
                strcmp(finddata.name, "..") != 0) {
                strcpy(szSubPath, szPath);
                pcStar = strrchr(szSubPath, '*');
                if (pcStar != NULL) {
                    pcSlash = strrchr(szSubPath, '/');
                    if (pcSlash != NULL)
                        *pcSlash = '\0';
                }
                strcat(szSubPath, "/");
                strcat(szSubPath, finddata.name);
                FIL_fn_bDestroyFileOrDirectory_impl(szSubPath);
            }
        }

        iNext = s_findnext(_FindHandle, &finddata);
    }
    s_findclose(_FindHandle);
    }

    return bResult;
}

/* 0x004941d0 */
static void __cdecl FIL_vSearchOneDirectory(FIL_tdxHandleToFileNameList hFileNameList,
                                            char *szPattern,
                                            unsigned long ulAttrib)
{
    intptr_t           _FindHandle;
    FIL_tdstFindData32 finddata;

    _FindHandle = s_findfirst(szPattern, &finddata);
    if (_FindHandle != -1) {
        FIL_vAddMatchToFileNameList(hFileNameList, FIL_g_szSearchPathPrefix,
                                    &finddata, ulAttrib);
        while (s_findnext(_FindHandle, &finddata) != -1) {
            FIL_vAddMatchToFileNameList(hFileNameList, FIL_g_szSearchPathPrefix,
                                        &finddata, ulAttrib);
        }
        s_findclose(_FindHandle);
    }
}
