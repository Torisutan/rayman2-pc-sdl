#ifndef SND_SPECIF_PC_WIN32_H
#define SND_SPECIF_PC_WIN32_H
#include "SND/Specif/PC_SndFile.h"

/* SDL backend (SND/sdl_snd.c): locks, events, the critical section, threads, the assert box and
 * the driver tests. The init struct's instance is only passed on; the PCM format a driver hands
 * SND_fn_bTestSnd_WinMM has WAVEFORMATEX's layout (SND/sdl_snd.h). */
#include "SND/sdl_snd.h"
#define SND_PC_tdhLock					void *
#define SND_PC_tdhEvent					void *
#define SND_PC_tdhWaitable				void *
#define SND_PC_tdstCriticalSection		void *
#define SND_PC_tdhWindow				HWND
#define SND_PC_tdhInstance				void *
#define SND_PC_tdstThreadSecurity		int		/* SDL threads have no security attributes */
#define SND_PC_tdpfnThreadProc			SND_tdpfnThreadProcSnd
#define SND_PC_tdstOsVersion			SND_tdstOsVersionSnd
#define SND_PC_tdstWaveFormat			SND_tdstWaveFormatSnd
#define SND_PC_tdstDeviceCaps			SND_tdstDeviceCapsSnd

/* one bit per PCM format in SND_tdstDeviceCapsSnd: rate 11/22/44 kHz, mono/stereo, 8/16 bit */
#define SND_PC_C_ulFormat1M08			0x00000001UL
#define SND_PC_C_ulFormat1S08			0x00000002UL
#define SND_PC_C_ulFormat1M16			0x00000004UL
#define SND_PC_C_ulFormat1S16			0x00000008UL
#define SND_PC_C_ulFormat2M08			0x00000010UL
#define SND_PC_C_ulFormat2S08			0x00000020UL
#define SND_PC_C_ulFormat2M16			0x00000040UL
#define SND_PC_C_ulFormat2S16			0x00000080UL
#define SND_PC_C_ulFormat4M08			0x00000100UL
#define SND_PC_C_ulFormat4S08			0x00000200UL
#define SND_PC_C_ulFormat4M16			0x00000400UL
#define SND_PC_C_ulFormat4S16			0x00000800UL

#define SND_PC_C_ulWaitForever			SND_C_ulWaitForeverSnd
#define SND_PC_C_ulPlatformWin32s		SND_C_ulPlatformWin32sSnd
#define SND_PC_C_ulPlatformWin32NT		SND_C_ulPlatformWin32NTSnd

#define SND_PC_M_hCreateLock(bOwned)			SND_fn_hCreateLockSnd(bOwned)
#define SND_PC_M_ulWaitLock(hLock,ulMs)			SND_fn_ulWaitOneSnd((hLock),(ulMs))
#define SND_PC_M_bReleaseLock(hLock)			SND_fn_bReleaseLockSnd(hLock)
#define SND_PC_M_bDeleteLock(hLock)				SND_fn_bDeleteLockSnd(hLock)

#define SND_PC_M_vInitCriticalSection(p_stCs)	SND_fn_vInitCriticalSectionSnd(p_stCs)
#define SND_PC_M_vDeleteCriticalSection(p_stCs)	SND_fn_vDeleteCriticalSectionSnd(p_stCs)
#define SND_PC_M_vEnterCriticalSection(p_stCs)	SND_fn_vEnterCriticalSectionSnd(p_stCs)
#define SND_PC_M_vLeaveCriticalSection(p_stCs)	SND_fn_vLeaveCriticalSectionSnd(p_stCs)

#define SND_PC_M_hCreateManualEvent()			SND_fn_hCreateManualEventSnd()
#define SND_PC_M_bSetEvent(hEvent)				SND_fn_bSetEventSnd(hEvent)
#define SND_PC_M_bResetEvent(hEvent)			SND_fn_bResetEventSnd(hEvent)
#define SND_PC_M_ulWaitEvent(hEvent,ulMs)		SND_fn_ulWaitOneSnd((hEvent),(ulMs))
#define SND_PC_M_bDeleteEvent(hEvent)			SND_fn_bDeleteEventSnd(hEvent)

#define SND_PC_M_ulWaitAny(ulNb,a_hObjects,ulMs)	SND_fn_ulWaitAnySnd((ulNb),(a_hObjects),(ulMs))

#define SND_PC_M_vSleep(ulMs)					SND_fn_vSleepSnd(ulMs)
#define SND_PC_M_ulGetCurrentThreadId()			SND_fn_ulGetCurrentThreadIdSnd()
#define SND_PC_M_ulGetLastError()				SND_fn_ulGetLastErrorSnd()

#define SND_PC_M_vInitThreadSecurity(stSecurity)	((stSecurity) = 0)
#define SND_PC_M_hCreateThread(p_stSecurity,pfnProc,pvParam,p_ulId)	SND_fn_hCreateThreadSnd((pfnProc),(pvParam),(p_ulId))

#define SND_PC_M_vAssertBox(hWnd,szText,szCaption)	SND_fn_vAssertBoxSnd((szText),(szCaption))
#define SND_PC_M_vBreak()						SND_fn_vBreakSnd()

#define SND_PC_M_bGetOsVersion(p_stVersion)		SND_fn_bGetOsVersionSnd(p_stVersion)
#define SND_PC_M_ulGetDeviceCaps(p_stCaps)		SND_fn_ulGetDeviceCapsSnd(p_stCaps)

#endif
