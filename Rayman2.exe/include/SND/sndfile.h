#ifndef _SNDFILE_H_
#define _SNDFILE_H_

#include "SND/snddef.h"
#include "SND/Specif/PC_Win32.h"
#include "SND/sndtype.h"
#include "cpa_expt.h"

#ifdef __cplusplus
extern "C" {
#endif

#undef DLL_IMPEXP
#undef CPA_EXPORT
#define DLL_IMPEXP
#define CPA_EXPORT

#ifdef FILE_MODE_C_WIN95
#include <windows.h>
#endif

#ifdef FILE_MODE_C_WIN95
	#define OPENFILESND_READ		GENERIC_READ
	#define OPENFILESND_WRITE		GENERIC_WRITE
	#define OPENFILESND_FAILED		INVALID_HANDLE_VALUE
	#define SEEKFILESND_BEGIN		FILE_BEGIN
	#define SEEKFILESND_CURRENT		FILE_CURRENT
#else
	#if defined(USE_SDL) || defined(RAYMAN2_C_RUNTIME)
		/* C-ANSI file mode (SND/SND_file.c): a handle is the C runtime's stream. The values keep the Win32
		 * numbers of the other branch: the drivers test a failed open against INVALID_HANDLE_VALUE and seek
		 * with 0 and 1 (sndldbin.c tests the open against -1 as well). The last error is SND/snddef.h's. */
		#define OPENFILESND_READ		0x80000000UL
		#define OPENFILESND_WRITE		0x40000000UL
		#define OPENFILESND_FAILED		((tdhSndFile)(long)-1)
		#define SEEKFILESND_BEGIN		0
		#define SEEKFILESND_CURRENT		1
	#elif defined(DREAMCAST)
		#define OPENFILESND_READ		0
		#define OPENFILESND_WRITE		0
		#define OPENFILESND_FAILED		NULL
		#define SEEKFILESND_BEGIN		FILE_SEEK_SET
		#define SEEKFILESND_CURRENT		FILE_SEEK_CUR
	#else
		#ifdef FILE_MODE_C_STANDARD
			#define OPENFILESND_READ		_O_RD|_O_BINARY
			#define OPENFILESND_WRITE		_O_CREAT|_O_RDWR|_O_BINARY
			#define OPENFILESND_FAILED		-1
			#define SEEKFILESND_BEGIN		FILE_BEGIN
			#define SEEKFILESND_CURRENT		FILE_CURRENT
		#else
			#define OPENFILESND_READ		1
			#define OPENFILESND_WRITE		2
			#define OPENFILESND_FAILED		3
			#define SEEKFILESND_BEGIN		4
			#define SEEKFILESND_CURRENT		5
		#endif
	#endif
#endif

typedef struct {
	unsigned char day;
	unsigned char	month;
	unsigned char	year;
}tdstDate;

typedef struct {
	unsigned char hour;
	unsigned char	minute;
	unsigned char	second;
}tdstTime;

DLL_IMPEXP CPA_EXPORT SndBool		SND_CALL SND_fn_bLoadDataInMem(void* adr,unsigned long ulNbBytes,char* czFileName,unsigned long ulOffset);
DLL_IMPEXP CPA_EXPORT SndBool		SND_CALL SND_fn_bLoadDataInMemAndSwap(void* adr,unsigned long ulNbBytes,char* czFileName,unsigned long ulOffset,SndBool bSwap);
DLL_IMPEXP CPA_EXPORT SndBool		SND_CALL SND_fn_bSetCurrentDirectory(char* czDir);
DLL_IMPEXP CPA_EXPORT SndBool		SND_CALL SND_fn_bGetCurrentDirectory(char* czDir,int iMaxChar);
DLL_IMPEXP CPA_EXPORT unsigned long	SND_CALL SND_fn_dwFileSndLength(tdhSndFile	hSndFile);
DLL_IMPEXP CPA_EXPORT unsigned long	SND_CALL SND_fn_dwWriteFileSnd(tdhSndFile hSndFile,unsigned long dwNbBytes,void * ptr);

DLL_IMPEXP CPA_EXPORT void      SND_CALL SND_fn_vAddDataDirectory(const char* czDir);
DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vRemoveDataDirectory(const char* cdDir);
DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vPurgeDataDirectory(void);
DLL_IMPEXP CPA_EXPORT SndBool   SND_CALL SND_fn_bGetOneDataDirectory(int id,char* czDir,int iMaxChar);
DLL_IMPEXP CPA_EXPORT int       SND_CALL SND_fn_iGetNumberOfDataDirectory(void);
DLL_IMPEXP CPA_EXPORT int       SND_CALL SND_fn_iGetIdDataDirectory(const char* szDir);
DLL_IMPEXP CPA_EXPORT SndBool   SND_CALL SND_fn_bIsDataDirectory(const char* szDir);
DLL_IMPEXP CPA_EXPORT void      SND_CALL SND_fn_vResolveFileName(char* RelativeName,char* AbsoluteName);

DLL_IMPEXP CPA_EXPORT void      SND_CALL SND_fn_vSetSoftDirectory(char* czDir);
DLL_IMPEXP CPA_EXPORT char*		SND_CALL SND_fn_szGetSoftDirectory(void);

DLL_IMPEXP CPA_EXPORT tdhSndFile	SND_CALL SND_fn_hOpenFileReadSnd(char * czFileName);
DLL_IMPEXP CPA_EXPORT unsigned long	SND_CALL SND_fn_dwReadFileSnd(tdhSndFile hSndFile,unsigned long dwNbBytes,void * ptr);
DLL_IMPEXP CPA_EXPORT unsigned long	SND_CALL SND_fn_dwSeekFileSnd(tdhSndFile hSndFile,unsigned long dwOffset,unsigned long dwOrigin);
DLL_IMPEXP CPA_EXPORT void			SND_CALL SND_fn_vCloseFileSnd(tdhSndFile hSndFile);
DLL_IMPEXP CPA_EXPORT unsigned long SND_fn_dwGetSizeFileSnd(tdhSndFile hSndFile);

DLL_IMPEXP CPA_EXPORT tdhSndFileAsync	SND_CALL SND_fn_hOpenFileReadAsyncSnd(char * czFileName);
DLL_IMPEXP CPA_EXPORT unsigned long		SND_CALL SND_fn_dwReadFileAsyncSnd(tdhSndFileAsync hSndFile,unsigned long dwNbBytes,unsigned long dwOffset,void * ptr);
DLL_IMPEXP CPA_EXPORT void				SND_CALL SND_fn_vCloseFileAsyncSnd(tdhSndFileAsync hSndFile);
DLL_IMPEXP CPA_EXPORT SndBool			SND_CALL SND_fn_bTestLastAsyncReadSnd(tdhSndFileAsync hSndFile);
DLL_IMPEXP CPA_EXPORT void				SND_CALL SND_fn_vAbortLastAsyncReadSnd(tdhSndFileAsync hSndFile);

#ifdef __cplusplus
}
#endif

#endif
