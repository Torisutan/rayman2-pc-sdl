#ifndef __ERRSND_H__
#define __ERRSND_H__

#ifdef __cplusplus
extern "C" {
#endif

#define C_szSndVersion "please cf version.txt"
#define C_szSndFullName "Sound Module for CPA"
#define C_szSndDate __DATE__

#undef CPA_EXPORT
#if defined(CPA_WANTS_IMPORT)
 #define CPA_EXPORT __declspec(dllimport)
#elif defined(CPA_WANTS_EXPORT)
 #define CPA_EXPORT __declspec(dllexport)
#else
 #define CPA_EXPORT
#endif

#ifndef NO_ACP_MEMORY
#include "ERM/CpaError.h"
#include "cpa_expt.h"
#else
#ifndef _MMG_H
#define C_ucErmOpenInfoWindow (0xFF)
#define C_lErmNoDebugData (0xFFFFFFFF)
#define C_ucAllowStopForDebug (0xFF)
#define C_ucModuleNotInitialized (0xff)
#define __MULTI_THREAD_ERROR_MANAGEMENT__
#define __DEBUG_ERROR__
#define __ERROR_STRINGS__
#endif
#endif

#ifdef NO_ACP_MEMORY
typedef struct tdstErrorMsg_{
        unsigned short uwErrorId;
        char *szErrorText;
}tdstErrorMsg;
#endif

#undef __ERRSND_EXTERN
#ifndef __DeclareGlobalVariableErrSnd_h__
#define __ERRSND_EXTERN extern
#else
#define __ERRSND_EXTERN
#endif

__ERRSND_EXTERN CPA_EXPORT  unsigned char g_ucSndModuleId
#if defined(__DeclareGlobalVariableErrSnd_h__) && !defined(CPA_WANTS_IMPORT)
= C_ucModuleNotInitialized
#endif
;

#ifdef __ERROR_STRINGS__

__ERRSND_EXTERN CPA_EXPORT  char * g_a_szSndInformationModule[]
#if defined(__DeclareGlobalVariableErrSnd_h__) && !defined(CPA_WANTS_IMPORT)
={
#include "SNDext\version.txt"
    , C_szSndFullName,C_szSndDate}
#endif
;

__ERRSND_EXTERN CPA_EXPORT  char * g_szSndModuleName
#if defined(__DeclareGlobalVariableErrSnd_h__) && !defined(CPA_WANTS_IMPORT)
= "Module Snd"
#endif
;

__ERRSND_EXTERN CPA_EXPORT tdstErrorMsg g_a_stSndTabErr[]
#if defined(__DeclareGlobalVariableErrSnd_h__) && !defined(CPA_WANTS_IMPORT)
={
#ifdef __FATAL_ERR_SND__

	E_uwSndMemoryBlockError, "Cannot allocate main memory-block for sound engine",
	E_uwSndThreadDeadLockError, "Possible DeadLock with Sound Engine",
	E_uwSndThreadReentranceDetectedError,"Detected Re-entrance in SoundLibrary",
    E_uwSndInitNotDoneError, "Sound Engine cannot be used before initialization",
    E_uwSndBadHostConfiguration, "Sound Engine cannot be runned on this Machine. Missing component:",
	E_uwSndFatalError4, " text of the error # E_uwSndFatalError4",
#endif
#ifdef __WARNING1_ERR_SND__

	E_uwSndMemoryAllocError, "Cannot allocate memory for sound data",
	E_uwSndMemoryReAllocError, "Cannot (re)allocate memory for sound data",
	E_uwSndCannotOpenFile, "Cannot open file",
	E_uwSndErrorReadingFile, "Error reading file",
	E_uwSndINIFileNotFound, "INI file for Sound options cannot be found",
#endif
#ifdef __WARNING2_ERR_SND__

	E_uwSndScriptLoadError, "error while loading from script ",
	E_uwSndDLLCannotFindFunction, "Cannot dynamically resolve function ",
	E_uwSndDLLCannotLoadDLL, "Cannot load DLL ",
#endif
#ifdef __WARNING3_ERR_SND__

	E_uwSndResourceMissing, " Missing Windows-Resource for Sound Library",
	E_uwSndTooManyEvents, " Too many Events for SOUND3D ",
	E_uwSndInvalidTypeOfEvent , " Invalid type of Sound Event ",
	E_uwSndTooManyVoices, " Too many Voices for SNDPLAY ",
	E_uwSndInvalidTypeOfResource , " Invalid type of Sound Resource ",
	E_uwSndTooManySequences, " Too many Voices for SNDSEQ",
	E_uwSndTooManySamples, " Too many Voices for SNDXD ",
	E_uwSndTooManySwitchs, " Too many Voices for SNDSwitch",
	E_uwSndTooManySplits, " Too many Voices for SNDSplits",
	E_uwSndInvalidDynParamForResource , " Invalid dynamic parameters for resource ",
	E_uwSndInvalidStaticParamForResource , " Invalid static parameters for resource ",
	E_uwSndThreadMultiThreadDetectedError,"Multi-threading not allowed with SoundLibrary",
	E_uwSndSystemError,"API-System error",
    E_uwSndWaveCreateThread,"Cannot create Wave thread",

  E_uwSndCDLoadTrack,"CD : Loading resource error",
  E_uwSndCDStatus,"CD : Status command error",
  E_uwSndCDSet,"CD : Set command error",
  E_uwSndCDPlay,"CD : Play command error",
  E_uwSndCDStop,"CD : Stop command error",
  E_uwSndCDNotifyFailure,"CD : Notify Failure",
  E_uwSndCDNotifyAborted,"CD : Notify aborted",
  E_uwSndCDNotifySuperseded,"CD : Notify superseded",
  E_uwSndCDCreateThread,"CD : Creating thread failed",
  E_uwSndCDClose,"CD : Close command error",
  E_uwSndCDFade,"CD : Fade error",
  E_uwSndCDSeek,"CD : Seek command error",
  E_uwSndCDNbTracks,"CD : Bad Cd error",
  E_uwSndCDRegisterWndClass,"CD : Register wnd class failed",

  E_uwSndMIDILoadTrack,"MIDI : Loading resource error",
  E_uwSndMIDIUnloadTrack,"MIDI : Unloading resource error",
  E_uwSndMIDIStatus,"MIDI : Status command error",
  E_uwSndMIDISet,"MIDI : Set command error",
  E_uwSndMIDIPlay,"MIDI : Play command error",
  E_uwSndMIDIStop,"MIDI : Stop command error",
  E_uwSndMIDINotifyFailure,"MIDI : Notify Failure",
  E_uwSndMIDINotifyAborted,"MIDI : Notify aborted",
  E_uwSndMIDINotifySuperseded,"MIDI : Notify superseded",
  E_uwSndMIDICreateThread,"MIDI : CreateThread failed",
  E_uwSndMIDIOpen,"MIDI : Open command error",
  E_uwSndMIDIClose,"MIDI : Close command error",
  E_uwSndMIDIFade,"MIDI : Fade error",
  E_uwSndMIDISeek,"MIDI : Seek command error",
  E_uwSndMIDINbTracks,"MIDI : Bad MIDI error",
  E_uwSndMIDIAllTracksUsed,"MIDI : All tracks used",

  E_uwSndMixerNoMixer,"Mixer : No mixer available",
  E_uwSndMixerNoId,"Mixer : No mixer Id available",
  E_uwSndMixerOpen,"Mixer : Open command",
  E_uwSndMixerCapacities,"Mixer : Getcaps command",
  E_uwSndMixerDesinit,"Mixer : close command",
  E_uwSndEventNotInABank,"Sound Event is in no sound bank",
  E_uwSndEventUsesUnloadedBank,"Bank containing sound event is not loaded",

#endif
	0xFFFF, "\0"
}
#endif
;

#endif

#ifdef __cplusplus
};
#endif

#endif
