#ifndef SND_SNDDEF_H
#define SND_SNDDEF_H

/* Platform selection as in the original engine's snddef.h (docs/PLAN.md Phase 5, platform macros) */
#if defined(U64) || defined(NITRO) || defined(PSX) || defined(DREAMCAST) || defined(PSP) || defined(WIIU)
#define GAMECONSOLE
#endif /* U64 || NITRO || PSX || DREAMCAST || PSP || WIIU */

#if defined(LINUX)
/* not a console, no Win32: the types come from LDR/Specif/u_types.h (cpa_std.h) */
#elif (!defined(GAMECONSOLE))  || defined(WIN32) || defined(WIN95)
#include <windows.h>
#endif /* LINUX */

#define NB_MICRO_MAX 2

/* Win32 API for files, ini files and memory (CreateFile, profile strings, GlobalAlloc), unless
   the SDL backend or RAYMAN2_C_RUNTIME asks for the C runtime */
#if (!defined(GAMECONSOLE)  || defined(GENERIC)) && !defined(USE_SDL) && !defined(RAYMAN2_C_RUNTIME)
#define FILE_MODE_C_WIN95
#endif

typedef struct _SND_tdstInitStruct
{
#if defined(LINUX)
        /* no Win32 instance or mutex on LINUX (module types of the USE_SDL branch below) */
        void *hProcessInstance;
        HWND hMainWindow;
        void *hMutexDX;
#elif !defined(GAMECONSOLE) && !defined(GENERIC)
        HINSTANCE hProcessInstance;
        HWND hMainWindow;
        HANDLE hMutexDX;
#else
        int bidon;
#endif

} SND_tdstInitStruct;

#if defined(LINUX)
#define SND_CALL
#elif !defined(GAMECONSOLE) || defined(WIN95) || defined(WIN32)

#define SND_CALL WINAPI
#else
#define SND_CALL
#endif

/* a handle the sound module hands out (volume line, micro, voice, sound object): an address in
   a long on the original's 32-bit targets; pointer-wide on WIN64, where long keeps 4 bytes
   (docs/DEVIATIONS.md 75) */
#ifndef SND_tdxHandle
#if defined(WIN64)
#define SND_tdxHandle __int64
#else /* WIN64 */
#define SND_tdxHandle long
#endif /* WIN64 */
#endif /* SND_tdxHandle */
typedef void (SND_CALL *SND_td_pfn_vSoundCallback)(SND_tdxHandle par);

#define SndBool_field_decl(x) SndBool x

#if defined(USE_SDL)
/* SDL backend (SND/sdl_snd.c): locks, events, the critical section, threads, the assert box and
 * the driver tests. The init struct's instance is only passed on; the PCM format a driver hands
 * SND_fn_bTestSnd_WinMM has WAVEFORMATEX's layout (SND/sdl_snd.h). */
#include "SND/sdl_snd.h"
#define SND_pc_tdhLock					void *
#define SND_pc_tdhEvent					void *
#define SND_pc_tdhWaitable				void *
#define SND_pc_tdstCriticalSection		void *
#define SND_pc_tdhWindow				HWND
#define SND_pc_tdhInstance				void *
#define SND_pc_tdstThreadSecurity		int		/* SDL threads have no security attributes */
#define SND_pc_tdpfnThreadProc			SND_tdpfnThreadProcSnd
#define SND_pc_tdstOsVersion			SND_tdstOsVersionSnd
#define SND_pc_tdstWaveFormat			SND_tdstWaveFormatSnd
#define SND_pc_tdstDeviceCaps			SND_tdstDeviceCapsSnd

/* one bit per PCM format in SND_tdstDeviceCapsSnd: rate 11/22/44 kHz, mono/stereo, 8/16 bit */
#define SND_pc_C_ulFormat1M08			0x00000001UL
#define SND_pc_C_ulFormat1S08			0x00000002UL
#define SND_pc_C_ulFormat1M16			0x00000004UL
#define SND_pc_C_ulFormat1S16			0x00000008UL
#define SND_pc_C_ulFormat2M08			0x00000010UL
#define SND_pc_C_ulFormat2S08			0x00000020UL
#define SND_pc_C_ulFormat2M16			0x00000040UL
#define SND_pc_C_ulFormat2S16			0x00000080UL
#define SND_pc_C_ulFormat4M08			0x00000100UL
#define SND_pc_C_ulFormat4S08			0x00000200UL
#define SND_pc_C_ulFormat4M16			0x00000400UL
#define SND_pc_C_ulFormat4S16			0x00000800UL

#define SND_pc_C_ulWaitForever			SND_C_ulWaitForeverSnd
#define SND_pc_C_ulPlatformWin32s		SND_C_ulPlatformWin32sSnd
#define SND_pc_C_ulPlatformWin32NT		SND_C_ulPlatformWin32NTSnd

#define SND_pc_M_hCreateLock(bOwned)			SND_fn_hCreateLockSnd(bOwned)
#define SND_pc_M_ulWaitLock(hLock,ulMs)			SND_fn_ulWaitOneSnd((hLock),(ulMs))
#define SND_pc_M_bReleaseLock(hLock)			SND_fn_bReleaseLockSnd(hLock)
#define SND_pc_M_bDeleteLock(hLock)				SND_fn_bDeleteLockSnd(hLock)

#define SND_pc_M_vInitCriticalSection(p_stCs)	SND_fn_vInitCriticalSectionSnd(p_stCs)
#define SND_pc_M_vDeleteCriticalSection(p_stCs)	SND_fn_vDeleteCriticalSectionSnd(p_stCs)
#define SND_pc_M_vEnterCriticalSection(p_stCs)	SND_fn_vEnterCriticalSectionSnd(p_stCs)
#define SND_pc_M_vLeaveCriticalSection(p_stCs)	SND_fn_vLeaveCriticalSectionSnd(p_stCs)

#define SND_pc_M_hCreateManualEvent()			SND_fn_hCreateManualEventSnd()
#define SND_pc_M_bSetEvent(hEvent)				SND_fn_bSetEventSnd(hEvent)
#define SND_pc_M_bResetEvent(hEvent)			SND_fn_bResetEventSnd(hEvent)
#define SND_pc_M_ulWaitEvent(hEvent,ulMs)		SND_fn_ulWaitOneSnd((hEvent),(ulMs))
#define SND_pc_M_bDeleteEvent(hEvent)			SND_fn_bDeleteEventSnd(hEvent)

#define SND_pc_M_ulWaitAny(ulNb,a_hObjects,ulMs)	SND_fn_ulWaitAnySnd((ulNb),(a_hObjects),(ulMs))

#define SND_pc_M_vSleep(ulMs)					SND_fn_vSleepSnd(ulMs)
#define SND_pc_M_ulGetCurrentThreadId()			SND_fn_ulGetCurrentThreadIdSnd()
#define SND_pc_M_ulGetLastError()				SND_fn_ulGetLastErrorSnd()

#define SND_pc_M_vInitThreadSecurity(stSecurity)	((stSecurity) = 0)
#define SND_pc_M_hCreateThread(p_stSecurity,pfnProc,pvParam,p_ulId)	SND_fn_hCreateThreadSnd((pfnProc),(pvParam),(p_ulId))

#define SND_pc_M_vAssertBox(hWnd,szText,szCaption)	SND_fn_vAssertBoxSnd((szText),(szCaption))
#define SND_pc_M_vBreak()						SND_fn_vBreakSnd()

#define SND_pc_M_bGetOsVersion(p_stVersion)		SND_fn_bGetOsVersionSnd(p_stVersion)
#define SND_pc_M_ulGetDeviceCaps(p_stCaps)		SND_fn_ulGetDeviceCapsSnd(p_stCaps)
#else /* original Win32 */
#define SND_pc_tdhLock					HANDLE
#define SND_pc_tdhEvent					HANDLE
#define SND_pc_tdhWaitable				HANDLE
#define SND_pc_tdstCriticalSection		CRITICAL_SECTION
#define SND_pc_tdhWindow				HWND
#define SND_pc_tdhInstance				HINSTANCE
#define SND_pc_tdstThreadSecurity		SECURITY_ATTRIBUTES
#define SND_pc_tdpfnThreadProc			LPTHREAD_START_ROUTINE
#define SND_pc_tdstOsVersion			OSVERSIONINFOA
#define SND_pc_tdstWaveFormat			WAVEFORMATEX
#define SND_pc_tdstDeviceCaps			WAVEOUTCAPSA

#define SND_pc_C_ulFormat1M08			WAVE_FORMAT_1M08
#define SND_pc_C_ulFormat1S08			WAVE_FORMAT_1S08
#define SND_pc_C_ulFormat1M16			WAVE_FORMAT_1M16
#define SND_pc_C_ulFormat1S16			WAVE_FORMAT_1S16
#define SND_pc_C_ulFormat2M08			WAVE_FORMAT_2M08
#define SND_pc_C_ulFormat2S08			WAVE_FORMAT_2S08
#define SND_pc_C_ulFormat2M16			WAVE_FORMAT_2M16
#define SND_pc_C_ulFormat2S16			WAVE_FORMAT_2S16
#define SND_pc_C_ulFormat4M08			WAVE_FORMAT_4M08
#define SND_pc_C_ulFormat4S08			WAVE_FORMAT_4S08
#define SND_pc_C_ulFormat4M16			WAVE_FORMAT_4M16
#define SND_pc_C_ulFormat4S16			WAVE_FORMAT_4S16

#define SND_pc_C_ulWaitForever			INFINITE
#define SND_pc_C_ulPlatformWin32s		VER_PLATFORM_WIN32s
#define SND_pc_C_ulPlatformWin32NT		VER_PLATFORM_WIN32_NT

#define SND_pc_C_ulPlatformWin32s		VER_PLATFORM_WIN32s
#define SND_pc_C_ulPlatformWin32NT		VER_PLATFORM_WIN32_NT

#define SND_pc_M_hCreateLock(bOwned)			CreateMutexA(NULL,(bOwned),NULL)
#define SND_pc_M_ulWaitLock(hLock,ulMs)			WaitForSingleObject((hLock),(ulMs))
#define SND_pc_M_bReleaseLock(hLock)			ReleaseMutex(hLock)
#define SND_pc_M_bDeleteLock(hLock)				CloseHandle(hLock)

#define SND_pc_M_vInitCriticalSection(p_stCs)	InitializeCriticalSection(p_stCs)
#define SND_pc_M_vDeleteCriticalSection(p_stCs)	DeleteCriticalSection(p_stCs)
#define SND_pc_M_vEnterCriticalSection(p_stCs)	EnterCriticalSection(p_stCs)
#define SND_pc_M_vLeaveCriticalSection(p_stCs)	LeaveCriticalSection(p_stCs)

#define SND_pc_M_hCreateManualEvent()			CreateEventA(NULL,1,0,NULL)
#define SND_pc_M_bSetEvent(hEvent)				SetEvent(hEvent)
#define SND_pc_M_bResetEvent(hEvent)			ResetEvent(hEvent)
#define SND_pc_M_ulWaitEvent(hEvent,ulMs)		WaitForSingleObject((hEvent),(ulMs))
#define SND_pc_M_bDeleteEvent(hEvent)			CloseHandle(hEvent)

#define SND_pc_M_ulWaitAny(ulNb,a_hObjects,ulMs)	WaitForMultipleObjects((ulNb),(a_hObjects),0,(ulMs))

#define SND_pc_M_vSleep(ulMs)					Sleep(ulMs)
#define SND_pc_M_ulGetCurrentThreadId()			GetCurrentThreadId()
#define SND_pc_M_ulGetLastError()				GetLastError()

#define SND_pc_M_vInitThreadSecurity(stSecurity)	((stSecurity).nLength = sizeof(SECURITY_ATTRIBUTES), \
	(stSecurity).bInheritHandle = TRUE, (stSecurity).lpSecurityDescriptor = NULL)
#define SND_pc_M_hCreateThread(p_stSecurity,pfnProc,pvParam,p_ulId)	CreateThread((p_stSecurity),0,(pfnProc),(pvParam),0,(p_ulId))

#define SND_pc_M_vAssertBox(hWnd,szText,szCaption)	MessageBoxA((hWnd),(szText),(szCaption),0x40000)
#define SND_pc_M_vBreak()						DebugBreak()

#define SND_pc_M_bGetOsVersion(p_stVersion)		GetVersionExA(p_stVersion)
#define SND_pc_M_ulGetDeviceCaps(p_stCaps)		waveOutGetDevCapsA(WAVE_MAPPER,(p_stCaps),sizeof(*(p_stCaps)))
#endif /* USE_SDL */

#endif
