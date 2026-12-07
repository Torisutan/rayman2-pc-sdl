#ifndef _SNDXD_H_
#define _SNDXD_H_

#ifdef __cplusplus
extern "C" {
#endif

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

#if defined(_DLL_COMPILATION_MODE) && !defined(DLLWAV_MODULE)
    #pragma message("-> sndxd : functions pointers defined in SNDDLL.H")
#else
	DLL_IMPEXP CPA_EXPORT SND_tdxHandle		SND_CALL SND_fn_lPlaySxd(tduRefRes res,SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vRemoveCallbackSxd(SND_tdxHandle voice);
	DLL_IMPEXP CPA_EXPORT SndBool	SND_CALL SND_fn_bSetParamSxd(SND_tdxHandle voice,SoundParam *par);
	DLL_IMPEXP CPA_EXPORT SndBool	SND_CALL SND_fn_bTestIsPlayingSxd(SND_tdxHandle voice);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vStopSxd(SND_tdxHandle voice);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vPauseSxd(SND_tdxHandle voice);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vResumeSxd(SND_tdxHandle voice);

	DLL_IMPEXP CPA_EXPORT SndBool   SND_CALL SND_fn_bIsResourceLoopingSxd(tduRefRes res);
	DLL_IMPEXP CPA_EXPORT SndReal	SND_CALL SND_fn_rGetPosSxd(SND_tdxHandle voice);
	DLL_IMPEXP CPA_EXPORT SndReal	SND_CALL SND_fn_rGetLengthSxd(SND_tdxHandle voice);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vSetSoundVolumeSxd(unsigned char vol);
	DLL_IMPEXP CPA_EXPORT unsigned char SND_CALL SND_fn_ucGetSoundVolumeSxd();

	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vSetStereoSxd(SndBool active);
	DLL_IMPEXP CPA_EXPORT SndBool	SND_CALL SND_fn_bGetStereoSxd(void);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vSetReverseStereoSxd(SndBool active);
	DLL_IMPEXP CPA_EXPORT SndBool	SND_CALL SND_fn_bGetReverseStereoSxd(void);

	DLL_IMPEXP CPA_EXPORT int		SND_CALL SND_fn_iInitSxd(SND_tdstInitStruct *pInitStruct);
	DLL_IMPEXP CPA_EXPORT SndBool	SND_CALL SND_fn_bTestInitSxd(void);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vDesInitSxd(void);

	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vSetDopplerFactorSxd(SndReal factor);

	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vSetEffectSxd(long num);

	DLL_IMPEXP CPA_EXPORT SND_tdxHandle		SND_CALL SND_fn_lCreateMicroSxd(MicroParam* par);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vSetMicroParamSxd(SND_tdxHandle sxdId,MicroParam* par);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vDestroyMicroSxd(SND_tdxHandle sxdId);

	DLL_IMPEXP CPA_EXPORT SND_tdxHandle		SND_CALL SND_fn_lCreateNewBufferSxd(unsigned long nb_samples,unsigned short uwResolution,unsigned short uwNbChannels,unsigned long ulFreq,SoundParam* par,td_pfn_vRefreshBufferClient callback,SND_tdxHandle user_id);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vSetParamBufferSxd(SND_tdxHandle id_buffer,SoundParam *par);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vDeleteBufferSxd(SND_tdxHandle id_buffer);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vPauseBufferSxd(SND_tdxHandle id_buffer);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vResumeBufferSxd(SND_tdxHandle id_buffer);
	DLL_IMPEXP CPA_EXPORT void*		SND_CALL SND_fn_pvGetPtrBufferSxd(SND_tdxHandle id_buffer);
	DLL_IMPEXP CPA_EXPORT SndReal	SND_CALL SND_fn_rGetPosBufferSxd(SND_tdxHandle id_buffer);
	DLL_IMPEXP CPA_EXPORT SND_tdxHandle		SND_CALL SND_fn_lCreateNewBufferExSxd(SND_tdstFormat* pformat,SND_tdstCallback* pCallback,SoundParam* par,SND_tdxHandle user_id);
	DLL_IMPEXP CPA_EXPORT long		SND_CALL SND_fn_lGetPosBufferExSxd(SND_tdxHandle id_buffer);
	DLL_IMPEXP CPA_EXPORT long		SND_CALL SND_fn_lPushBufferExSxd(SND_tdxHandle id_buffer,SND_tdstStackBuffer* pStack);

	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vConvertResDiskToMemSxd(tdstBlockResourceDisk *disk
							 ,tdstBlockResourceMem *mem
							 ,void* ptrBegin);

	DLL_IMPEXP CPA_EXPORT SndBool SND_CALL SND_fn_bLoadResScriptSxd(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem);
	DLL_IMPEXP CPA_EXPORT SndBool SND_CALL SND_fn_bLoadResBinarySxd(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vUnLoadResSxd(tdstBlockResourceMem* mem);
	DLL_IMPEXP CPA_EXPORT SndBool SND_CALL SND_fn_bIsResLoadedSxd(tdstBlockResourceMem *mem);

	DLL_IMPEXP CPA_EXPORT SND_tdxHandle SND_CALL SND_fn_lPlayTransitionExSxd(tduRefRes FirstRes,tduRefRes NextRes,SND_td_pfn_vSoundCallback transition_callback,SND_tdxHandle param_callback,SoundParam* par);
	DLL_IMPEXP CPA_EXPORT SndBool SND_CALL SND_fn_bSetParamTransitionSxd(SND_tdxHandle voice,SoundParam *par);
	DLL_IMPEXP CPA_EXPORT SndBool SND_CALL SND_fn_bSetNextTransitionSxd(SND_tdxHandle voice,tduRefRes new_res);
	DLL_IMPEXP CPA_EXPORT SndBool SND_CALL SND_fn_bDoTransitionWithFadeSxd(SND_tdxHandle voice,tduRefRes new_res);
	DLL_IMPEXP CPA_EXPORT SndBool SND_CALL SND_fn_bDoTransitionWithFadeSxd2( SND_tdxHandle voice, tduRefRes new_res, SndReal rDuration );
	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vStopTransitionSxd(SND_tdxHandle voice);
	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vPauseTransitionSxd(SND_tdxHandle voice);
	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vResumeTransitionSxd(SND_tdxHandle voice);

#ifndef NO_ACP_LDBIN
	DLL_IMPEXP CPA_EXPORT SndBool SND_CALL SND_fn_bCanFreeDataSample(void);
#endif

	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vReleaseDriverSxd(void);
	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vRestoreDriverSxd(void);
	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vForceReleaseDriverSxd(void);
	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vForceRestoreDriverSxd(void);

	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vGetTargetLabelSxd(char* name,int nb_char);
	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vSetupTargetSxd();
	DLL_IMPEXP CPA_EXPORT SndBool SND_CALL SND_fn_bCanSetupTargetSxd();

	DLL_IMPEXP CPA_EXPORT void SND_CALL SND_fn_vSynchroSxd();

	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vParam3Dto2D(SoundParam *par3D,SampleParam *par2D);
	DLL_IMPEXP CPA_EXPORT SndReal	SND_CALL SND_fn_rGetNormeSxd(SoundParam *par3D);

	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vSetDefaultRollOffSxd(RollOffParam* rolloff);

	DLL_IMPEXP CPA_EXPORT SndBool	SND_CALL SND_fn_bCheckVersionResourceSxd(tdstBlockResourceDisk* disk);

	DLL_IMPEXP CPA_EXPORT int		SND_CALL SND_fn_iInitBnkSxd(long num);
	DLL_IMPEXP CPA_EXPORT SndBool	SND_CALL SND_fn_bTestInitBnkSxd(long num);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vDesInitBnkSxd(long num);
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vDesInitAllBnkSxd(void);
	DLL_IMPEXP CPA_EXPORT SND_tdxHandle		SND_CALL SND_fn_lPlayTransitionSxd(tduRefRes FirstRes,tduRefRes NextRes,SND_td_pfn_vSoundCallback transition_callback,SoundParam* par);

	DLL_IMPEXP CPA_EXPORT long		SND_CALL SND_fn_lGetNbVoiceOptimumSxd();
	DLL_IMPEXP CPA_EXPORT long		SND_CALL SND_fn_lGetNbVoiceWishedSxd();
	DLL_IMPEXP CPA_EXPORT void		SND_CALL SND_fn_vSetNbVoiceWishedSxd(tdeTypeZip ezip,long nb);
	DLL_IMPEXP CPA_EXPORT tdeTypeZip	SND_CALL SND_fn_eGetMainFormatSxd();
	/* 0x1000CE60 */
	DLL_IMPEXP CPA_EXPORT SndBool	SND_CALL SND_fn_bSetResourceStaticVolumeSxd(tduRefRes res,unsigned char ucVolume);
#endif

#ifdef __cplusplus
}
#endif

#endif
