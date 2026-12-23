#ifndef __MMG_SPECIF_PC_SNAFILE_H__
#define __MMG_SPECIF_PC_SNAFILE_H__

#include "MMG/Specif/PC_Stub.h"
#include "SND/snddef.h"
#ifndef FILE_MODE_C_WIN95
/* Level data files on the C runtime's streams (MMG/SNA_file.c). The values keep the Win32
   numbers of the other branch (the seek origins keep End = Current + 1, SNA.c relies on it);
   creation and attributes have no C runtime meaning. */
typedef void *SNA_PC_tdhFile;

#define SNA_PC_C_hInvalidFile           ((SNA_PC_tdhFile)(long)-1)
#define SNA_PC_C_ulAccessRead           0x80000000UL
#define SNA_PC_C_ulAccessWrite          0x40000000UL
#define SNA_PC_C_ulOpenExisting         3UL
#define SNA_PC_C_ulCreateAlways         2UL
#define SNA_PC_C_ulAttributeNormal      0x80UL
#define SNA_PC_C_ulAttributeReadOnly    0x01UL
#define SNA_PC_C_ulSeekBegin            0UL
#define SNA_PC_C_ulSeekCurrent          1UL
#define SNA_PC_C_ulSeekEnd              2UL

SNA_PC_tdhFile __cdecl SNA_fn_hOpenFile(const char *szPath, unsigned long ulAccess);
int __cdecl SNA_fn_bReadFile(SNA_PC_tdhFile hFile, void *p_vBuffer, unsigned long ulBytes,
                                 unsigned long *p_ulRead);
unsigned long __cdecl SNA_fn_ulSeekFile(SNA_PC_tdhFile hFile, long lDistance,
                                            unsigned long ulOrigin);
int __cdecl SNA_fn_bCloseFile(SNA_PC_tdhFile hFile);
unsigned long __cdecl SNA_fn_ulGetFileAttributes(const char *szPath);
int __cdecl SNA_fn_bSetFileAttributes(const char *szPath, unsigned long ulAttributes);
#define SNA_PC_M_hOpenFile(szPath, ulAccess, ulCreation, ulFlags) \
    SNA_fn_hOpenFile((szPath), (ulAccess))
#define SNA_PC_M_bReadFile(hFile, p_vBuffer, ulBytes, p_ulRead) \
    SNA_fn_bReadFile((hFile), (p_vBuffer), (ulBytes), (p_ulRead))
#define SNA_PC_M_ulSeekFile(hFile, lDistance, ulOrigin) \
    SNA_fn_ulSeekFile((hFile), (lDistance), (ulOrigin))
#define SNA_PC_M_bCloseFile(hFile) SNA_fn_bCloseFile(hFile)
#define SNA_PC_M_ulGetFileAttributes(szPath) SNA_fn_ulGetFileAttributes(szPath)
#define SNA_PC_M_bSetFileAttributes(szPath, ulAttributes) \
    SNA_fn_bSetFileAttributes((szPath), (ulAttributes))
#else /* original Win32 */

typedef HANDLE SNA_PC_tdhFile;

#define SNA_PC_C_hInvalidFile           INVALID_HANDLE_VALUE
#define SNA_PC_C_ulAccessRead           GENERIC_READ
#define SNA_PC_C_ulAccessWrite          GENERIC_WRITE
#define SNA_PC_C_ulOpenExisting         OPEN_EXISTING
#define SNA_PC_C_ulCreateAlways         CREATE_ALWAYS
#define SNA_PC_C_ulAttributeNormal      FILE_ATTRIBUTE_NORMAL
#define SNA_PC_C_ulAttributeReadOnly    FILE_ATTRIBUTE_READONLY
#define SNA_PC_C_ulSeekBegin            FILE_BEGIN
#define SNA_PC_C_ulSeekCurrent          FILE_CURRENT
#define SNA_PC_C_ulSeekEnd              FILE_END

#if defined(RAYMAN2_REGRESS)
/* parallel regression runs (one instance per sandbox) read the same data files: reads are shared
   while the harness runs (docs/DEVIATIONS.md 70) */
int __cdecl REGRESS_fn_bActive(void);
#define SNA_PC_M_hOpenFile(szPath, ulAccess, ulCreation, ulFlags) \
    CreateFileA((szPath), (ulAccess), REGRESS_fn_bActive() ? FILE_SHARE_READ : 0, NULL, (ulCreation), (ulFlags), NULL)
#else /* RAYMAN2_REGRESS */
#define SNA_PC_M_hOpenFile(szPath, ulAccess, ulCreation, ulFlags) \
    CreateFileA((szPath), (ulAccess), 0, NULL, (ulCreation), (ulFlags), NULL)
#endif /* RAYMAN2_REGRESS */
#define SNA_PC_M_bReadFile(hFile, p_vBuffer, ulBytes, p_ulRead) \
    ReadFile((hFile), (p_vBuffer), (ulBytes), (p_ulRead), NULL)
#define SNA_PC_M_ulSeekFile(hFile, lDistance, ulOrigin) \
    SetFilePointer((hFile), (lDistance), NULL, (ulOrigin))
#define SNA_PC_M_bCloseFile(hFile) CloseHandle(hFile)
#define SNA_PC_M_ulGetFileAttributes(szPath) GetFileAttributesA(szPath)
#define SNA_PC_M_bSetFileAttributes(szPath, ulAttributes) SetFileAttributesA((szPath), (ulAttributes))
#endif /* FILE_MODE_C_WIN95 */

#ifndef RAYMAN2_NO_PROTECTION   /* Win32 calls through code-pool stubs, called only by the protection */
/* 0x0044E750 */
__inline BOOL __stdcall SNA_PC_fn_bReadFile(HANDLE hFile, LPVOID lpBuffer, DWORD dwToRead,
                                            LPDWORD lpRead, LPOVERLAPPED lpOverlapped)
{
    unsigned char *p_ucStub;
    BOOL bResult;

    p_ucStub = MMG_PC_fn_p_ucRandomSlot();
    MMG_PC_M_vWriteStub(p_ucStub, MMG_PC_C_ImpReadFile, 0x50, 0xC3);
    MMG_PC_fn_bFlushInstructionCache(MMG_PC_fn_hGetCurrentProcess(), &MMG_PC_g_uLcgPool, MMG_PC_C_PoolSize);
    bResult = ((BOOL (__stdcall *)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED))p_ucStub)(
        hFile, lpBuffer, dwToRead, lpRead, lpOverlapped);
    MMG_PC_M_vScrubStub(p_ucStub);
    return bResult;
}

/* 0x0044F220 */
__inline HANDLE __stdcall SNA_PC_fn_hCreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
                                                 LPSECURITY_ATTRIBUTES lpSecurityAttributes,
                                                 DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes,
                                                 HANDLE hTemplateFile)
{
    unsigned char *p_ucStub;
    long lSlot;
    HANDLE hResult;

    lSlot = MMG_PC_fn_lRandom(MMG_PC_C_PoolSlots);
    p_ucStub = &MMG_PC_g_uLcgPool.a_ucCode[lSlot];
    MMG_PC_M_vWriteStub(p_ucStub, MMG_PC_C_ImpCreateFileA, 0xFF, 0xE0);
    MMG_PC_fn_bFlushInstructionCache(MMG_PC_fn_hGetCurrentProcess(), &MMG_PC_g_uLcgPool, MMG_PC_C_PoolSize);
    hResult = ((HANDLE (__stdcall *)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE))p_ucStub)(
        lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition,
        dwFlagsAndAttributes, hTemplateFile);
    MMG_PC_M_vScrubStub(p_ucStub);
    return hResult;
}

/* 0x0044F380 */
__inline DWORD __stdcall SNA_PC_fn_dwSetFilePointer(HANDLE hFile, LONG lDistanceToMove,
                                                    PLONG lpDistanceToMoveHigh, DWORD dwMoveMethod)
{
    unsigned char *p_ucStub;
    long lSlot;
    DWORD dwResult;

    lSlot = MMG_PC_fn_lRandom(MMG_PC_C_PoolSlots);
    p_ucStub = &MMG_PC_g_uLcgPool.a_ucCode[lSlot];
    MMG_PC_M_vWriteStub(p_ucStub, MMG_PC_C_ImpSetFilePointer, 0x50, 0xC3);
    MMG_PC_fn_bFlushInstructionCache(MMG_PC_fn_hGetCurrentProcess(), &MMG_PC_g_uLcgPool, MMG_PC_C_PoolSize);
    dwResult = ((DWORD (__stdcall *)(HANDLE, LONG, PLONG, DWORD))p_ucStub)(
        hFile, lDistanceToMove, lpDistanceToMoveHigh, dwMoveMethod);
    MMG_PC_M_vScrubStub(p_ucStub);
    return dwResult;
}
#endif /* RAYMAN2_NO_PROTECTION */

#endif
