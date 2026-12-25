#ifndef _SNDXD_H_
#define _SNDXD_H_

	SND_tdxHandle		SND_CALL SND_fn_lPlaySxd(tduRefRes res,SoundParam *par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback);
	void		SND_CALL SND_fn_vRemoveCallbackSxd(SND_tdxHandle voice);
	SndBool	SND_CALL SND_fn_bSetParamSxd(SND_tdxHandle voice,SoundParam *par);
	SndBool	SND_CALL SND_fn_bTestIsPlayingSxd(SND_tdxHandle voice);
	void		SND_CALL SND_fn_vStopSxd(SND_tdxHandle voice);
	void		SND_CALL SND_fn_vPauseSxd(SND_tdxHandle voice);
	void		SND_CALL SND_fn_vResumeSxd(SND_tdxHandle voice);

	SndBool   SND_CALL SND_fn_bIsResourceLoopingSxd(tduRefRes res);
	SndReal	SND_CALL SND_fn_rGetPosSxd(SND_tdxHandle voice);
	SndReal	SND_CALL SND_fn_rGetLengthSxd(SND_tdxHandle voice);
	void		SND_CALL SND_fn_vSetSoundVolumeSxd(unsigned char vol);
	unsigned char SND_CALL SND_fn_ucGetSoundVolumeSxd();

	void		SND_CALL SND_fn_vSetStereoSxd(SndBool active);
	SndBool	SND_CALL SND_fn_bGetStereoSxd(void);
	void		SND_CALL SND_fn_vSetReverseStereoSxd(SndBool active);
	SndBool	SND_CALL SND_fn_bGetReverseStereoSxd(void);

	int		SND_CALL SND_fn_iInitSxd(SND_tdstInitStruct *pInitStruct);
	SndBool	SND_CALL SND_fn_bTestInitSxd(void);
	void		SND_CALL SND_fn_vDesInitSxd(void);

	void		SND_CALL SND_fn_vSetDopplerFactorSxd(SndReal factor);

	void		SND_CALL SND_fn_vSetEffectSxd(long num);

	SND_tdxHandle		SND_CALL SND_fn_lCreateMicroSxd(MicroParam* par);
	void		SND_CALL SND_fn_vSetMicroParamSxd(SND_tdxHandle sxdId,MicroParam* par);
	void		SND_CALL SND_fn_vDestroyMicroSxd(SND_tdxHandle sxdId);

	SND_tdxHandle		SND_CALL SND_fn_lCreateNewBufferSxd(unsigned long nb_samples,unsigned short uwResolution,unsigned short uwNbChannels,unsigned long ulFreq,SoundParam* par,td_pfn_vRefreshBufferClient callback,SND_tdxHandle user_id);
	void		SND_CALL SND_fn_vSetParamBufferSxd(SND_tdxHandle id_buffer,SoundParam *par);
	void		SND_CALL SND_fn_vDeleteBufferSxd(SND_tdxHandle id_buffer);
	void		SND_CALL SND_fn_vPauseBufferSxd(SND_tdxHandle id_buffer);
	void		SND_CALL SND_fn_vResumeBufferSxd(SND_tdxHandle id_buffer);
	void*		SND_CALL SND_fn_pvGetPtrBufferSxd(SND_tdxHandle id_buffer);
	SndReal	SND_CALL SND_fn_rGetPosBufferSxd(SND_tdxHandle id_buffer);
	SND_tdxHandle		SND_CALL SND_fn_lCreateNewBufferExSxd(SND_tdstFormat* pformat,SND_tdstCallback* pCallback,SoundParam* par,SND_tdxHandle user_id);
	long		SND_CALL SND_fn_lGetPosBufferExSxd(SND_tdxHandle id_buffer);
	long		SND_CALL SND_fn_lPushBufferExSxd(SND_tdxHandle id_buffer,SND_tdstStackBuffer* pStack);

	void SND_CALL SND_fn_vConvertResDiskToMemSxd(tdstBlockResourceDisk *disk
							 ,tdstBlockResourceMem *mem
							 ,void* ptrBegin);

	SndBool SND_CALL SND_fn_bLoadResScriptSxd(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem);
	SndBool SND_CALL SND_fn_bLoadResBinarySxd(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

	void SND_CALL SND_fn_vUnLoadResSxd(tdstBlockResourceMem* mem);
	SndBool SND_CALL SND_fn_bIsResLoadedSxd(tdstBlockResourceMem *mem);

	SND_tdxHandle SND_CALL SND_fn_lPlayTransitionExSxd(tduRefRes FirstRes,tduRefRes NextRes,SND_td_pfn_vSoundCallback transition_callback,SND_tdxHandle param_callback,SoundParam* par);
	SndBool SND_CALL SND_fn_bSetParamTransitionSxd(SND_tdxHandle voice,SoundParam *par);
	SndBool SND_CALL SND_fn_bSetNextTransitionSxd(SND_tdxHandle voice,tduRefRes new_res);
	SndBool SND_CALL SND_fn_bDoTransitionWithFadeSxd(SND_tdxHandle voice,tduRefRes new_res);
	SndBool SND_CALL SND_fn_bDoTransitionWithFadeSxd2( SND_tdxHandle voice, tduRefRes new_res, SndReal rDuration );
	void SND_CALL SND_fn_vStopTransitionSxd(SND_tdxHandle voice);
	void SND_CALL SND_fn_vPauseTransitionSxd(SND_tdxHandle voice);
	void SND_CALL SND_fn_vResumeTransitionSxd(SND_tdxHandle voice);

	SndBool SND_CALL SND_fn_bCanFreeDataSample(void);

	void SND_CALL SND_fn_vReleaseDriverSxd(void);
	void SND_CALL SND_fn_vRestoreDriverSxd(void);
	void SND_CALL SND_fn_vForceReleaseDriverSxd(void);
	void SND_CALL SND_fn_vForceRestoreDriverSxd(void);

	void SND_CALL SND_fn_vGetTargetLabelSxd(char* name,int nb_char);
	void SND_CALL SND_fn_vSetupTargetSxd();
	SndBool SND_CALL SND_fn_bCanSetupTargetSxd();

	void SND_CALL SND_fn_vSynchroSxd();

	void		SND_CALL SND_fn_vParam3Dto2D(SoundParam *par3D,SampleParam *par2D);
	SndReal	SND_CALL SND_fn_rGetNormeSxd(SoundParam *par3D);

	void		SND_CALL SND_fn_vSetDefaultRollOffSxd(RollOffParam* rolloff);

	SndBool	SND_CALL SND_fn_bCheckVersionResourceSxd(tdstBlockResourceDisk* disk);

	int		SND_CALL SND_fn_iInitBnkSxd(long num);
	SndBool	SND_CALL SND_fn_bTestInitBnkSxd(long num);
	void		SND_CALL SND_fn_vDesInitBnkSxd(long num);
	void		SND_CALL SND_fn_vDesInitAllBnkSxd(void);
	SND_tdxHandle		SND_CALL SND_fn_lPlayTransitionSxd(tduRefRes FirstRes,tduRefRes NextRes,SND_td_pfn_vSoundCallback transition_callback,SoundParam* par);

	long		SND_CALL SND_fn_lGetNbVoiceOptimumSxd();
	long		SND_CALL SND_fn_lGetNbVoiceWishedSxd();
	void		SND_CALL SND_fn_vSetNbVoiceWishedSxd(tdeTypeZip ezip,long nb);
	tdeTypeZip	SND_CALL SND_fn_eGetMainFormatSxd();
	/* 0x1000CE60 */
	SndBool	SND_CALL SND_fn_bSetResourceStaticVolumeSxd(tduRefRes res,unsigned char ucVolume);

#endif
