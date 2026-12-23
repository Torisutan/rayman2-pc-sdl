#ifndef __SND_PC_SNDFILE_H__
#define __SND_PC_SNDFILE_H__

#define SND_PC_C_iMaxDataDirectory  0x10
#define SND_PC_C_iMaxPathLength     0x100

#include "SND/sndtype.h"
#ifndef FILE_MODE_C_WIN95
tdhSndFile		SND_fn_hOpenFileSnd(const char *szName,unsigned long ulAccess);
int				SND_fn_bReadFileSnd(tdhSndFile hFile,void *pvDst,unsigned long ulNb,unsigned long *p_ulRead);
int				SND_fn_bWriteFileSnd(tdhSndFile hFile,const void *pvSrc,unsigned long ulNb,unsigned long *p_ulDone);
unsigned long	SND_fn_ulSeekFileSnd(tdhSndFile hFile,unsigned long ulOffset,unsigned long ulOrigin);
unsigned long	SND_fn_ulGetFileSizeSnd(tdhSndFile hFile);
int				SND_fn_bCloseFileSnd(tdhSndFile hFile);
int				SND_fn_bSetCurrentDirectorySnd(const char *szDir);
unsigned long	SND_fn_ulGetCurrentDirectorySnd(char *szDir,unsigned long ulMax);
unsigned long	SND_fn_ulFormatErrorTextSnd(char **pp_szText);
void			SND_fn_vFreeErrorTextSnd(char *szText);

#define SND_PC_M_hOpenFile(szName,ulAccess)				SND_fn_hOpenFileSnd((szName),(ulAccess))
#define SND_PC_M_bReadFile(hFile,pvDst,ulNb,p_ulRead)	SND_fn_bReadFileSnd((hFile),(pvDst),(ulNb),(p_ulRead))
#define SND_PC_M_bWriteFile(hFile,pvSrc,ulNb,p_ulDone)	SND_fn_bWriteFileSnd((hFile),(pvSrc),(ulNb),(p_ulDone))
#define SND_PC_M_ulSeekFile(hFile,ulOffset,ulOrigin)	SND_fn_ulSeekFileSnd((hFile),(ulOffset),(ulOrigin))
#define SND_PC_M_ulGetFileSize(hFile)					SND_fn_ulGetFileSizeSnd(hFile)
#define SND_PC_M_bCloseFile(hFile)						SND_fn_bCloseFileSnd(hFile)
#define SND_PC_M_bSetCurrentDirectory(szDir)			SND_fn_bSetCurrentDirectorySnd(szDir)
#define SND_PC_M_ulGetCurrentDirectory(szDir,ulMax)		SND_fn_ulGetCurrentDirectorySnd((szDir),(ulMax))
/* the C runtime's text of the failed call (errno); ulErr, the last error, gives no more */
#define SND_PC_M_ulFormatErrorText(ulErr,pp_szText)		SND_fn_ulFormatErrorTextSnd(pp_szText)
#define SND_PC_M_vFreeErrorText(szText)					SND_fn_vFreeErrorTextSnd(szText)
#else /* original Win32 */
#define SND_PC_M_hOpenFile(szName,ulAccess)				CreateFileA((szName),(ulAccess),FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL)

#define SND_PC_M_bReadFile(hFile,pvDst,ulNb,p_ulRead)	ReadFile((hFile),(pvDst),(ulNb),(p_ulRead),NULL)

#define SND_PC_M_bWriteFile(hFile,pvSrc,ulNb,p_ulDone)	WriteFile((hFile),(pvSrc),(ulNb),(p_ulDone),NULL)

#define SND_PC_M_ulSeekFile(hFile,ulOffset,ulOrigin)	SetFilePointer((hFile),(ulOffset),NULL,(ulOrigin))

#define SND_PC_M_ulGetFileSize(hFile)					GetFileSize((hFile),NULL)

#define SND_PC_M_bCloseFile(hFile)						CloseHandle(hFile)

#define SND_PC_M_bSetCurrentDirectory(szDir)			SetCurrentDirectoryA(szDir)

#define SND_PC_M_ulGetCurrentDirectory(szDir,ulMax)		GetCurrentDirectoryA((ulMax),(szDir))

#define SND_PC_M_ulGetLastError()						GetLastError()

#define SND_PC_M_ulFormatErrorText(ulErr,pp_szText)		FormatMessageA(0x1100,NULL,(ulErr),0x400,(LPSTR)(pp_szText),0,NULL)

#define SND_PC_M_vFreeErrorText(szText)					LocalFree(szText)
#endif /* FILE_MODE_C_WIN95 */

#endif
