#ifndef _SNDPLAY_H_
#define _SNDPLAY_H_

 SND_tdxHandle SND_fn_lPlaySnd(tduRefRes num_res,SoundParam* par,long prio,SND_td_pfn_vSoundCallback fn_callback,SND_tdxHandle par_callback,SndBool* active);
 SndBool SND_CALL SND_fn_bSetParamSnd(SND_tdxHandle voie,SoundParam* par);
 SndBool SND_fn_bTestIsPlayingSnd(SND_tdxHandle voie);
 void SND_CALL SND_fn_vStopSnd(SND_tdxHandle voie);
 void SND_CALL SND_fn_vPauseSnd(SND_tdxHandle voie);
 void SND_CALL SND_fn_vResumeSnd(SND_tdxHandle voie);
 void SND_fn_vRemoveCallbackSnd(SND_tdxHandle voie);
 SndReal SND_CALL SND_fn_rGetPosSnd(SND_tdxHandle voice);
 SndReal SND_CALL SND_fn_rGetLengthSnd(SND_tdxHandle voice);

 void SND_fn_vPauseAllSnd(void);
 void SND_fn_vResumeAllSnd(void);
 void SND_fn_bDoFadeSndTheme(SND_tdxHandle voice);

 void SND_fn_vSetSoundVolumeSnd(char new_vol);
 unsigned char SND_fn_ucGetSoundVolumeSnd(void);
 void SND_fn_vSetStereoSnd(SndBool active);
 SndBool SND_fn_bGetStereoSnd(void);
 SndBool	SND_fn_bIsMusicPlayingSnd(void);
 void SND_fn_vSetReverseStereoSnd(SndBool active);
 SndBool SND_fn_bGetReverseStereoSnd(void);

 void SND_fn_vSetDopplerFactorSnd(SndReal factor);
 void SND_fn_vSetDefaultRollOffSnd(RollOffParam *rolloff);

 int SND_fn_iInitSnd(SND_tdstInitStruct *pInitStruct);
 SndBool SND_fn_bTestFinInitSnd(void);
 void SND_fn_vDesInitSnd(void);

 int SND_fn_iInitBnkSnd(long num);
 SndBool SND_fn_bTestFinInitBnkSnd(long num);
 void SND_fn_vDesInitBnkSnd(long num);
 void SND_fn_vDesInitAllBnkSnd(void);

 void SND_fn_vSetEffectSnd(long id);

 SND_tdxHandle SND_fn_lCreateMicroSnd(MicroParam* par);
 void SND_fn_vSetMicroParamSnd(SND_tdxHandle sndId,MicroParam* par);
 void SND_fn_vDestroyMicroSnd(SND_tdxHandle sndId);

 SndBool SND_fn_bLoadResBinarySnd(tdstBlockResourceDisk *disk,tdstBlockResourceMem *mem,char *pDataBloc);

 void SND_fn_vUnLoadResSnd(tdstBlockResourceMem* mem);
 void SND_fn_vStopBeforeUnLoadResSnd(tdstBlockResourceMem* mem);

 void SND_fn_vConvertOneResDiskToMem(tdstBlockResourceDisk *disk,
																		tdstBlockResourceMem *mem,
																		void* ptrBegin);

 SndBool SND_fn_bIsResourceSwitch(tduRefRes res);

 SoundParam* SND_fn_pCreateSoundParam(int nb_micro);
 void SND_fn_vCopySoundParam(SoundParam*_pDest,SoundParam* _pSrc);
 void SND_fn_vDestroySoundParam(SoundParam* _pObj);
	void invalidate_ptrvalid_snd(SND_tdxHandle voice);

 SND_tdxHandle SND_fn_lPlayTransitionSnd(tduRefRes FirstRes,tduRefRes NextRes,SND_td_pfn_vSoundCallback transition_callback,SND_tdxHandle param_callback,SoundParam* par);
 SndBool SND_fn_bSetNextTransitionSnd(SND_tdxHandle voice,tduRefRes new_res);
 SndBool SND_fn_bDoTransitionWithFadeSnd(SND_tdxHandle voice,tduRefRes new_res);
 SndBool SND_fn_bDoTransitionWithFadeSnd2( SND_tdxHandle voice, tduRefRes new_res, SndReal rDuration );
 void SND_fn_vStopTransitionSnd(SND_tdxHandle voice);
 void SND_fn_vPauseTransitionSnd(SND_tdxHandle voice);
 void SND_fn_vResumeTransitionSnd(SND_tdxHandle voice);
 SndBool SND_fn_bSetParamTransitionSnd(SND_tdxHandle voice,SoundParam *par);

void SND_fn_vSynchroSnd();

void SND_fn_vReleaseDriverSnd();
void SND_fn_vRestoreDriverSnd();
void SND_fn_vForceReleaseDriverSnd();
void SND_fn_vForceRestoreDriverSnd();

void SND_fn_vGetTargetLabelSnd(char* name,int nb_char);
void SND_fn_vSetupTargetSnd();
SndBool SND_fn_bCanSetupTargetSnd();

SND_tdxHandle SND_fn_lCreateNewBufferSnd(unsigned long nb_samples,unsigned short uwResolution,unsigned short uwNbChannels,unsigned long ulFreq,SoundParam* par,td_pfn_vRefreshBufferClient callback,SND_tdxHandle user_id);
void	SND_fn_vDeleteBufferSnd(SND_tdxHandle id_buffer);
void SND_fn_vPauseBufferSnd(SND_tdxHandle id_buffer);
void SND_fn_vResumeBufferSnd(SND_tdxHandle id_buffer);
SndReal SND_fn_rGetPosBufferSnd(SND_tdxHandle id_buffer);
void SND_fn_vSetParamBufferSnd(SND_tdxHandle id_buffer,SoundParam* par);
SND_tdxHandle SND_fn_lCreateNewBufferExSnd(SND_tdstFormat* pformat,SND_tdstCallback* pCallback,SoundParam* par,SND_tdxHandle user_id);
long SND_fn_lGetPosBufferExSnd(SND_tdxHandle id_buffer);
long SND_fn_lPushBufferExSnd(SND_tdxHandle id_buffer,SND_tdstStackBuffer* pStack);
tduRefRes SND_fn_tduGetLowestResourceSnd(tduRefRes uHighRes,SoundParam* par,SndBool eval);

long	SND_fn_lGetNbVoiceOptimumSnd();
long	SND_fn_lGetNbVoiceWishedSnd();
void	SND_fn_vSetNbVoiceWishedSnd(long nb);

tduRefRes SND_fn_uGenerateResourceSnd(void* data,SND_tdstFormat* pformat,SndBool loop);
void SND_fn_vDestroyResourceSnd(tduRefRes uRes);

SndBool	SND_fn_bTestFormatRecordSnd(SND_tdstFormat* pformat,int flags);
SND_tdxHandle		SND_fn_lCreateBufferRecordSnd(SND_tdstFormat* pformat,SND_tdstCallback* pCallback);
SndBool	SND_fn_bIsBufferFullDuplexRecordSnd(SND_tdxHandle id_buffer);
SndBool	SND_fn_bStartRecordSnd(SND_tdxHandle id_buffer);
void		SND_fn_vStopRecordSnd(SND_tdxHandle id_buffer);
SndBool	SND_fn_bIsWorkingRecordSnd(SND_tdxHandle id_buffer);
long		SND_fn_lPushBufferToRecordSnd(SND_tdxHandle id_buffer,void* ptr,int size_ptr);
SndBool	SND_fn_bManageMsgForRecordSnd(long p_msg);
unsigned char SND_fn_ucGetInstantVuMeterRecordSnd(void);

#endif
