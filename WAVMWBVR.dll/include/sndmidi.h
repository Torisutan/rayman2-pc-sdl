#ifndef _SNDMIDI_H_
#define _SNDMIDI_H_

#ifdef __cplusplus
extern "C" {
#endif

extern char SND_gszMidiMDXFakePartName[13];

#undef DLL_IMPEXP
#undef CPA_EXPORT
#ifdef _DLL_COMPILATION_MODE
	#define DLL_IMPEXP __declspec(dllexport)
	#define CPA_EXPORT
#else
	#define DLL_IMPEXP

	#if defined(CPA_WANTS_IMPORT)
	#define CPA_EXPORT __declspec(dllimport)
	#elif defined(CPA_WANTS_EXPORT)
	#define CPA_EXPORT __declspec(dllexport)
	#else
	#define CPA_EXPORT
	#endif

#endif

#if defined(_DLL_COMPILATION_MODE) && !defined(DLLCD_MODULE)
    #pragma message("-> sndmidi : functions pointers defined in SNDDLL.H")
#else

DLL_IMPEXP SndBool  SND_CALL SND_fn_bLoadResScriptMidi(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem);
DLL_IMPEXP SndBool  SND_CALL SND_fn_bLoadResBinaryMidi(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);
DLL_IMPEXP SndBool  SND_CALL SND_fn_bIsResLoadedMidi(tdstBlockResourceMem* _pBRMem);
DLL_IMPEXP SndBool  SND_CALL SND_fn_bSetParamMidi(SND_tdxHandle voice,SoundParam *par);
DLL_IMPEXP SndBool  SND_CALL SND_fn_bTestInitMidi(void);
DLL_IMPEXP SndBool  SND_CALL SND_fn_bTestIsPlayingMidi(SND_tdxHandle voice);

DLL_IMPEXP int      SND_CALL SND_fn_iInitMidi(SND_tdstInitStruct *pInitStruct);
DLL_IMPEXP SND_tdxHandle	    SND_CALL SND_fn_lPlayMidi(tduRefRes res,SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback);
DLL_IMPEXP SND_tdxHandle     SND_CALL SND_fn_lPlayMidiWithFade(tduRefRes res,SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback,unsigned long ulFadeIn,unsigned long ulFadeOut);
DLL_IMPEXP SND_tdxHandle     SND_CALL SND_fn_lPlayMidiWithFadeIn(tduRefRes res,SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback,unsigned long ulFadeIn);

DLL_IMPEXP void     SND_CALL SND_fn_vDesInitMidi(void);

DLL_IMPEXP void		SND_CALL SND_fn_vPauseMidi(SND_tdxHandle voice);
DLL_IMPEXP void     SND_CALL SND_fn_vResumeMidi(SND_tdxHandle voice);
DLL_IMPEXP void     SND_CALL SND_fn_vRemoveCallbackMidi(SND_tdxHandle voice);

DLL_IMPEXP void     SND_CALL SND_fn_vStopMidi(SND_tdxHandle voice);
DLL_IMPEXP void     SND_CALL SND_fn_vStopMidiWithFadeOut(SND_tdxHandle voice,unsigned long ulFadeOut);
void SND_fn_vDoFadeMidi(SND_tdxHandle voice,SndReal rDuration );

DLL_IMPEXP void	    SND_CALL SND_fn_vUnLoadResMidi(tdstBlockResourceMem* mem);
DLL_IMPEXP SndReal	SND_CALL SND_fn_rGetPosMidi(SND_tdxHandle voice);
DLL_IMPEXP SndReal	SND_CALL SND_fn_rGetLengthMidi(SND_tdxHandle voice);

#ifndef NO_ACP_LDBIN
DLL_IMPEXP SndBool  SND_CALL SND_fn_bCanFreeDataMidi(void);
#endif
DLL_IMPEXP void		SND_CALL SND_fn_vReleaseDriverMidi(void);
DLL_IMPEXP void		SND_CALL SND_fn_vRestoreDriverMidi(void);

DLL_IMPEXP void			SND_CALL SND_fn_vSynchroMidi();

DLL_IMPEXP SND_tdxHandle		SND_CALL 	SND_fn_lPlayTransitionMidi(tduRefRes FirstRes,tduRefRes NextRes,SND_td_pfn_vSoundCallback transition_callback,SND_tdxHandle param_callback,SoundParam* par);
DLL_IMPEXP SndBool	SND_CALL SND_fn_bSetParamTransitionMidi(SND_tdxHandle voice,SoundParam* par);
DLL_IMPEXP SndBool	SND_CALL SND_fn_bSetNextTransitionMidi(SND_tdxHandle voice,tduRefRes new_res);
DLL_IMPEXP void			SND_CALL SND_fn_vStopTransitionMidi(SND_tdxHandle voice);
DLL_IMPEXP void			SND_CALL SND_fn_vResumeTransitionMidi(SND_tdxHandle voice);
DLL_IMPEXP void			SND_CALL SND_fn_vPauseTransitionMidi(SND_tdxHandle voice);
DLL_IMPEXP SndBool	SND_CALL  SND_fn_bDoTransitionWithFadeMidi(SND_tdxHandle voice,tduRefRes new_res);
DLL_IMPEXP SndBool	SND_CALL  SND_fn_bDoTransitionWithFadeMidi2( SND_tdxHandle voice, tduRefRes new_res, SndReal rDuration );

DLL_IMPEXP SndBool SND_CALL  SND_fn_bCheckVersionResourceMidi(tdstBlockResourceDisk* disk);
#endif

#ifdef __cplusplus
}
#endif

#endif
